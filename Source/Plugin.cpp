#include "Plugin.h"
#include "Presets.h"
using namespace juce;

static AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& d : osmia::defs())
    {
        const ParameterID id { d.id, 1 };
        if (d.type == 2) { StringArray c; for (auto& s : d.choices) c.add (s); l.add (std::make_unique<AudioParameterChoice> (id, d.name, c, (int) d.def)); }
        else if (d.type == 1) l.add (std::make_unique<AudioParameterInt> (id, d.name, (int) d.lo, (int) d.hi, (int) d.def));
        else
        {
            NormalisableRange<float> r (d.lo, d.hi);
            if (d.unit == "Hz" && d.hi > 1000)      // Cutoff: Reglerweg exakt wie am Geraet
                r = { d.lo, d.hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); } };
            else if (d.mid > 0) r.setSkewForCentre (d.mid);
            const bool plain = d.unit.empty();
            const auto unit = String (d.unit);
            const bool deg = String (d.id).endsWith ("_phase");
            auto text = [unit, plain, deg] (float v, int)
            {
                if (deg) return v > 0.999f ? String ("Frei") : String (roundToInt (v * 360)) + String::fromUTF8 (" \xc2\xb0");
                if (plain) return String (roundToInt (v * 100)) + " %";
                if (unit == "Hz" && v >= 1000) return String (v / 1000, 2) + " kHz";
                if (unit == "s" && v < 1) return String (roundToInt (v * 1000)) + " ms";
                return String (v, v >= 100 || unit == "ct" ? 0 : unit == "dB" ? 1 : 2) + " " + unit;
            };
            auto parse = [unit, plain, deg] (const String& t)
            {
                const float v = t.replaceCharacter (',', '.').getFloatValue();
                if (deg) return t.startsWithIgnoreCase ("f") ? 1.0f : v / 360;
                if (plain) return v / 100;
                if (t.containsIgnoreCase ("k")) return v * 1000;
                if (unit == "s" && t.containsIgnoreCase ("ms")) return v / 1000;
                return v;
            };
            l.add (std::make_unique<AudioParameterFloat> (id, d.name, r, d.def, AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (parse)));
        }
    }
    return l;
}

OsmiaProcessor::OsmiaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), state (*this, nullptr, "OSMIA", makeLayout())
{
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = state.getRawParameterValue (osmia::defs()[i].id);
    for (int o = 0; o < osmia::kOscs; ++o) setPatch (o, osmia::templatePatch (1));
}

void OsmiaProcessor::midi (const MidiMessage& m)
{
    if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) engine.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isChannelPressure()) engine.touch = (float) m.getChannelPressureValue() / 127.0f;
    else if (m.isAftertouch()) engine.touch = (float) m.getAfterTouchValue() / 127.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    else if (m.isControllerOfType (1)) engine.wheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (64)) engine.setPedal (m.getControllerValue() >= 64);
}

void OsmiaProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& mid)
{
    ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    keys.processNextMidiBuffer (mid, 0, n, true);
    const SpinLock::ScopedTryLockType tl (lock);
    if (! tl.isLocked() || buf.getNumChannels() < 2) { buf.clear(); return; }
    for (size_t i = 0; i < raw.size(); ++i) engine.p[i] = raw[i]->load (std::memory_order_relaxed);
    if (const auto v = kver.load (std::memory_order_acquire); v != kseen) { kseen = v; for (size_t o = 0; o < kernel.size(); ++o) for (size_t i = 0; i < (size_t) osmia::kPatch; ++i) engine.kp[o][i] = kernel[o][i].load (std::memory_order_relaxed); }
    auto *l = buf.getWritePointer (0), *r = buf.getWritePointer (1);
    int at = 0;
    for (const auto m : mid)
    {
        const int s = jlimit (at, n, m.samplePosition);
        engine.render (l + at, r + at, s - at); at = s; midi (m.getMessage());
    }
    engine.render (l + at, r + at, n - at);
    voices = engine.activeVoices();
}

// Alles ausser Master setzen; was fehlt, geht auf die Grundstellung
void OsmiaProcessor::apply (const std::map<String, float>& v)
{
    for (auto& d : osmia::defs())
    {
        if (d.id == "vol") continue;
        auto* p = state.getParameter (d.id); const auto it = v.find (d.id); const float x = p->convertTo0to1 (it == v.end() ? d.def : it->second);
        if (std::abs (x - p->getValue()) < 1e-7f) continue;
        p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture();
    }
}

void OsmiaProcessor::loadPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    const auto& q = presets()[(size_t) index]; std::map<String, float> v; for (auto& [k, x] : q.v) v[k] = x;
    for (int o = 1; o <= osmia::kOscs; ++o)                  // Klangregler: Standard der gewaehlten Synthese
    {
        const auto s = "osc" + String (o) + "_"; const auto m = v.find (s + "mode"); const int mode = m == v.end() ? 0 : (int) m->second;
        for (int j = 0; j < osmia::kMacros; ++j) v.insert ({ s + "m" + String (j), osmia::macroDefault (mode, j) });
        v.insert ({ s + "warp", osmia::jitterDefault (mode) });
    }
    if (sample != osmia::builtInSample()) setSample (osmia::builtInSample());
    for (int o = 0; o < osmia::kOscs; ++o) setPatch (o, osmia::presetPatch (o, q.v));
    apply (v); state.state.setProperty ("preset", String (q.name), nullptr); state.state.setProperty ("user", false, nullptr);
}

File OsmiaProcessor::presetFolder()
{
   #if JUCE_MAC
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Library/Audio/Presets/Osmia");
   #else
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Osmia/Presets");
   #endif
}
File OsmiaProcessor::userFile (const String& name) { return presetFolder().getChildFile (File::createLegalFileName (name.trim()) + ".osmia"); }

bool OsmiaProcessor::saveUser (const String& name, const String& category)
{
    const auto n = name.trim(); const auto f = userFile (n);
    if (n.isEmpty() || f.getFileNameWithoutExtension().isEmpty() || ! presetFolder().createDirectory()) return false;
    XmlElement x ("OSMIA_PRESET"); x.setAttribute ("version", 1); x.setAttribute ("name", n); x.setAttribute ("category", category);
    for (auto& d : osmia::defs()) if (d.id != "vol") { auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", String (d.id)); e->setAttribute ("v", (double) state.getRawParameterValue (d.id)->load()); }
    x.addChildElement (kernelTree().createXml().release());
    if (const auto s = sampleTree(); s.isValid()) x.addChildElement (s.createXml().release());
    if (! x.writeTo (f)) return false;                       // schreibt erst in eine Nebendatei und tauscht dann
    state.state.setProperty ("preset", n, nullptr); state.state.setProperty ("user", true, nullptr); return true;
}

bool OsmiaProcessor::loadUser (const File& f)
{
    const auto x = parseXML (f); if (x == nullptr || ! x->hasTagName ("OSMIA_PRESET")) return false;
    std::map<String, float> v; for (auto* e : x->getChildWithTagNameIterator ("P")) { const float z = (float) e->getDoubleAttribute ("v"); if (std::isfinite (z)) v[e->getStringAttribute ("id")] = z; }
    for (int o = 1; o <= osmia::kOscs; ++o)                   // vor 0.10 begann eine einzelne Welle immer in Phase 0
        if (const auto id = "osc" + String (o) + "_"; v.count (id + "rst") == 0 && v[id + "m1"] < 0.001f) v[id + "rst"] = 1;
    if (auto* k = x->getChildByName ("KERNEL")) readKernel (ValueTree::fromXml (*k));
    else for (int o = 0; o < osmia::kOscs; ++o)               // Klang aus 0.7: alter Kernel
    {
        const auto id = "osc" + String (o + 1) + "_"; setPatch (o, osmia::templatePatch (1)); if (const auto m = v.find (id + "mode"); m == v.end() || (int) m->second != osmia::mKernel) continue;
        float q[osmia::kMacros]; for (int j = 0; j < osmia::kMacros; ++j) q[j] = v[id + "m" + String (j)];
        setPatch (o, osmia::legacyPatch (q)); for (int j = 0; j < osmia::kMacros; ++j) v[id + "m" + String (j)] = q[j];
    }
    readSample (x->getChildByName ("SAMPLE") ? ValueTree::fromXml (*x->getChildByName ("SAMPLE")) : ValueTree()); apply (v);
    state.state.setProperty ("preset", x->getStringAttribute ("name", f.getFileNameWithoutExtension()), nullptr); state.state.setProperty ("user", true, nullptr); return true;
}

void OsmiaProcessor::setSample (std::shared_ptr<const osmia::Sample> s)
{
    sample = s;
    { const SpinLock::ScopedLockType sl (lock); std::swap (engine.sample, s); }
}   // das alte Sample wird hier freigegeben, nicht im Audio-Thread

bool OsmiaProcessor::loadSample (const File& f)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 64 || r->sampleRate < 1000) return false;
    const int n = (int) jmin (r->lengthInSamples, (int64) (r->sampleRate * 20));     // hoechstens 20 s
    AudioBuffer<float> b (2, n); r->read (&b, 0, n, 0, true, true);
    auto s = std::make_shared<osmia::Sample>(); s->rate = r->sampleRate; s->name = f.getFileNameWithoutExtension().toStdString(); s->data.resize ((size_t) n);
    float pk = 1e-6f;
    for (int i = 0; i < n; ++i) { s->data[(size_t) i] = 0.5f * (b.getSample (0, i) + b.getSample (1, i)); pk = jmax (pk, std::abs (s->data[(size_t) i])); }
    for (auto& x : s->data) x /= pk;
    setSample (s); return true;
}

void OsmiaProcessor::setPatch (int o, const osmia::KPatch& p) { for (size_t i = 0; i < p.size(); ++i) kernel[(size_t) o][i].store (p[i], std::memory_order_relaxed); kver.fetch_add (1, std::memory_order_release); ++setCount; }

ValueTree OsmiaProcessor::kernelTree() const                 // nur, was von der Vorlage abweicht
{
    ValueTree t ("KERNEL"); auto& d = osmia::kdefs();
    for (int o = 0; o < osmia::kOscs; ++o)
    {
        ValueTree c ("OSC"); const auto p = getPatch (o), b = osmia::templatePatch ((int) p[(size_t) osmia::kTpl]); c.setProperty ("tpl", (int) p[(size_t) osmia::kTpl], nullptr);
        for (size_t i = 0; i < (size_t) osmia::kTpl; ++i) if (! exactlyEqual (p[i], b[i])) c.setProperty (Identifier (String (d[i].id)), (double) p[i], nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

void OsmiaProcessor::readKernel (const ValueTree& t)
{
    auto& d = osmia::kdefs();
    for (int o = 0; o < osmia::kOscs; ++o)
    {
        const auto c = t.getChild (o); auto p = osmia::templatePatch (c.isValid() ? (int) c["tpl"] : 1);
        for (size_t i = 0; i < (size_t) osmia::kTpl; ++i) if (const Identifier id (String (d[i].id)); c.hasProperty (id)) { const float x = (float) (double) c[id]; if (std::isfinite (x)) p[i] = jlimit (d[i].lo, d[i].hi, x); }
        setPatch (o, p);
    }
}

ValueTree OsmiaProcessor::sampleTree() const                 // eigenes Sample als 16 Bit, sonst leer
{
    if (sample == osmia::builtInSample()) return {};
    MemoryBlock mb (sample->data.size() * 2); auto* d = static_cast<int16*> (mb.getData());
    for (size_t i = 0; i < sample->data.size(); ++i) d[i] = (int16) roundToInt (jlimit (-1.0f, 1.0f, sample->data[i]) * 32767.0f);
    ValueTree s ("SAMPLE"); s.setProperty ("name", String (sample->name), nullptr); s.setProperty ("rate", sample->rate, nullptr); s.setProperty ("data", var (mb), nullptr);
    return s;
}

void OsmiaProcessor::readSample (const ValueTree& c)
{
    MemoryBlock own; const auto data = c["data"]; auto* mb = data.getBinaryData();
    if (mb == nullptr && data.isString() && own.fromBase64Encoding (data.toString())) mb = &own;      // aus XML kommt Text zurueck
    if (mb == nullptr || mb->getSize() < 128) { setSample (osmia::builtInSample()); return; }
    auto s = std::make_shared<osmia::Sample>(); s->name = c["name"].toString().toStdString(); s->rate = jlimit (1000.0, 768000.0, (double) c["rate"]);
    s->data.resize (mb->getSize() / 2); auto* d = static_cast<const int16*> (mb->getData());
    for (size_t i = 0; i < s->data.size(); ++i) s->data[i] = (float) d[i] / 32767.0f;
    setSample (s);
}

void OsmiaProcessor::getStateInformation (MemoryBlock& out)
{
    auto t = state.copyState(); t.removeChild (t.getChildWithName ("SAMPLE"), nullptr);
    if (const auto s = sampleTree(); s.isValid()) t.appendChild (s, nullptr);
    t.appendChild (kernelTree(), nullptr);
    MemoryOutputStream os (out, false); t.writeToStream (os);
}

void OsmiaProcessor::setStateInformation (const void* data, int size)
{
    auto t = ValueTree::readFromData (data, (size_t) size);
    if (! t.hasType (state.state.getType())) return;
    const auto c = t.getChildWithName ("SAMPLE"); readSample (c); t.removeChild (c, nullptr);
    if (const auto k = t.getChildWithName ("KERNEL"); k.isValid()) { readKernel (k); t.removeChild (k, nullptr); }
    else for (int o = 0; o < osmia::kOscs; ++o)               // Projekt aus 0.7 oder aelter: alter Kernel
    {
        const auto id = "osc" + String (o + 1) + "_"; setPatch (o, osmia::templatePatch (1)); auto par = [&] (const String& n) { return t.getChildWithProperty ("id", id + n); };
        if ((int) par ("mode")["value"] != osmia::mKernel) continue;
        float q[osmia::kMacros]; for (int j = 0; j < osmia::kMacros; ++j) q[j] = (float) (double) par ("m" + String (j))["value"];
        setPatch (o, osmia::legacyPatch (q)); for (int j = 0; j < osmia::kMacros; ++j) par ("m" + String (j)).setProperty ("value", (double) q[j], nullptr);
    }
    for (int o = 1; o <= osmia::kOscs; ++o)                   // vor 0.10 begann eine einzelne Welle immer in Phase 0
    {
        const auto id = "osc" + String (o) + "_"; if (t.getChildWithProperty ("id", id + "rst").isValid() || (double) t.getChildWithProperty ("id", id + "m1")["value"] >= 0.001) continue;
        ValueTree q ("PARAM"); q.setProperty ("id", id + "rst", nullptr); q.setProperty ("value", 1.0, nullptr); t.appendChild (q, nullptr);
    }
    state.replaceState (t);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OsmiaProcessor(); }
