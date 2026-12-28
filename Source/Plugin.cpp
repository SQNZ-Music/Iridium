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
            const bool deg = (String (d.id).endsWith ("_phase") || d.id == "kx_ph" || (d.id.rfind ("lfo", 0) == 0 && String (d.id).endsWith ("_ph")));
            const bool endless = String (d.id).endsWith ("_dc");
            auto text = [unit, plain, deg, endless] (float v, int)
            {
                if (endless && v > 29.9f) return String ("Aus");
                if (deg) return v > 0.999f ? String ("Frei") : String (roundToInt (v * 360)) + String::fromUTF8 (" \xc2\xb0");
                if (plain) return String (roundToInt (v * 100)) + " %";
                if (unit == "Hz" && v >= 1000) return String (v / 1000, 2) + " kHz";
                if (unit == "s" && v < 1) return String (roundToInt (v * 1000)) + " ms";
                return String (v, v >= 100 || unit == "ct" ? 0 : unit == "dB" ? 1 : 2) + " " + unit;
            };
            auto parse = [unit, plain, deg, endless] (const String& t)
            {
                if (endless && t.startsWithIgnoreCase ("a")) return 30.0f;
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
    setPattern (osmia::initPattern());
}

void OsmiaProcessor::midi (const MidiMessage& m)
{
    if (m.isNoteOn()) if (const int k = recStep.load(); k >= 0)      // Aufnahme: jede Taste fuellt einen Schritt, C3 ist 0
    {
        pset (osmia::sq (osmia::qPitch, k), (float) (m.getNoteNumber() - 60)); pset (osmia::sq (osmia::qVel, k), m.getFloatVelocity()); pset (osmia::sq (osmia::qOn, k), 1); const int n = (int) engine.p[osmia::pSeqN]; recStep = k + 1 < n ? k + 1 : 0;
    }
    if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) engine.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isChannelPressure()) engine.touch = (float) m.getChannelPressureValue() / 127.0f;
    else if (m.isAftertouch()) engine.touch = (float) m.getAfterTouchValue() / 127.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    else if (m.isControllerOfType (1)) engine.wheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (2)) engine.breath = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (11)) engine.expr = (float) m.getControllerValue() / 127.0f;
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
    if (const auto v = pver.load (std::memory_order_acquire); v != pseen) { pseen = v; for (size_t i = 0; i < pattern.size(); ++i) engine.pat[i] = pattern[i].load (std::memory_order_relaxed); }
    {   // Tempo vom Host, sonst der eigene Regler
        float tempo = 0; double ppq = 0; bool run = false; if (auto* h = getPlayHead()) if (const auto q = h->getPosition()) { if (const auto b = q->getBpm()) tempo = (float) *b; if (const auto z = q->getPpqPosition(); z && q->getIsPlaying()) { ppq = *z; run = std::isfinite (ppq); } }
        engine.transport (std::isfinite (tempo) ? jlimit (0.0f, 999.0f, tempo) : 0.0f, ppq, run); tempoNow = engine.bpm; hostTempo = tempo > 1;
    }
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
        if (d.id == "vol" || d.id == "bpm") continue;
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
    readAssets ({}, {}, 57);
    for (int o = 0; o < osmia::kOscs; ++o) setPatch (o, osmia::presetPatch (o, q.v));
    setPattern (osmia::presetPattern (q.v)); recStep = -1;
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
    if (const auto t = patternTree(); t.getNumProperties()) x.addChildElement (t.createXml().release());
    if (const auto s = assetTree(); s.isValid()) x.addChildElement (s.createXml().release());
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
    auto part = [&] (const char* n) { auto* c = x->getChildByName (n); return c ? ValueTree::fromXml (*c) : ValueTree(); }; readPattern (part ("PATTERN")); readAssets (part ("ASSETS"), part ("SAMPLE"), v.count ("root") ? (int) v["root"] : 57); apply (v);
    state.state.setProperty ("preset", x->getStringAttribute ("name", f.getFileNameWithoutExtension()), nullptr); state.state.setProperty ("user", true, nullptr); return true;
}

void OsmiaProcessor::setSet (int o, Set s)
{
    sets[(size_t) o] = s; { const SpinLock::ScopedLockType sl (lock); std::swap (engine.set[(size_t) o], s); } ++assets;
}   // das alte Material wird hier freigegeben, nicht im Audio-Thread
void OsmiaProcessor::setTable (int o, Table t)
{
    tables[(size_t) o] = t; { const SpinLock::ScopedLockType sl (lock); std::swap (engine.own[(size_t) o], t); } ++assets;
}

// Mono, auf Spitze 1 gebracht. low/high: Bereich aus der Datei, la/lb: Schleife
static std::shared_ptr<osmia::Sample> readFile (const File& f, double maxSeconds, osmia::Zone* z = nullptr, int* note = nullptr)
{
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 16 || r->sampleRate < 1000) return nullptr;
    const int n = (int) jmin (r->lengthInSamples, (int64) (r->sampleRate * maxSeconds)); AudioBuffer<float> b (2, n); if (! r->read (&b, 0, n, 0, true, true)) return nullptr;
    auto s = std::make_shared<osmia::Sample>(); s->rate = r->sampleRate; s->name = f.getFileNameWithoutExtension().toStdString(); s->data.resize ((size_t) n); float pk = 1e-6f;
    for (int i = 0; i < n; ++i) { const float x = 0.5f * (b.getSample (0, i) + b.getSample (1, i)); s->data[(size_t) i] = std::isfinite (x) ? x : 0; pk = jmax (pk, std::abs (s->data[(size_t) i])); }
    for (auto& x : s->data) x /= pk;
    const auto& m = r->metadataValues; if (note != nullptr) *note = m.containsKey ("MidiUnityNote") ? jlimit (0, 127, m["MidiUnityNote"].getIntValue()) : -1;
    if (z != nullptr)
    {
        if (m["NumSampleLoops"].getIntValue() > 0) { const double a = m["Loop0Start"].getDoubleValue(), e = m["Loop0End"].getDoubleValue() + 1; if (a >= 0 && e > a + 8 && e <= n) { z->la = a; z->lb = e; } }
        if (m.containsKey ("HighVelocity")) { const int lo = m["LowVelocity"].getIntValue(), hi = m["HighVelocity"].getIntValue(); if (hi >= lo && hi > 0 && hi <= 127) { z->vlo = jmax (1, lo); z->vhi = hi; } }
    }
    return s;
}

String OsmiaProcessor::importSamples (int o, const Array<File>& files, bool add)
{
    auto set = std::make_shared<osmia::SampleSet>(); if (add && sets[(size_t) o] != osmia::builtInSet()) set->z = sets[(size_t) o]->z;
    int bad = 0; const size_t before = set->z.size(); double used = 0; for (auto& z : set->z) used += (double) z.s->data.size() / z.s->rate;
    const int n = jmin (files.size(), 64 - (int) before); if (n <= 0) return String::fromUTF8 ("Mehr als 64 Samples passen nicht in einen Oszillator.");
    const double each = jmin (20.0, (240.0 - used) / n); if (each < 0.5) return String::fromUTF8 ("Der Speicher dieses Oszillators ist voll (240 Sekunden).");
    for (int i = 0; i < n; ++i)
    {
        osmia::Zone z; int note = -1; const auto s = readFile (files[i], each, &z, &note); if (s == nullptr || s->data.size() < 64) { ++bad; continue; }
        z.root = osmia::guessRoot (*s, note); z.s = s; set->z.push_back (z);
    }
    if (set->z.size() == before) return "Diese Datei konnte nicht gelesen werden.";
    osmia::spreadZones (set->z); setSet (o, set); kernelEdited();
    return bad ? String (bad) + (bad == 1 ? " Datei konnte" : " Dateien konnten") + " nicht gelesen werden." : files.size() > n ? String::fromUTF8 ("Nur die ersten ") + String (n) + " Dateien wurden geladen." : String();
}

String OsmiaProcessor::importTable (int o, const File& f, bool analyse)
{
    const auto s = readFile (f, 24); if (s == nullptr) return "Diese Datei konnte nicht gelesen werden.";
    std::vector<float> c;
    if (! analyse)
    {
        size_t cycle = 0; { FileInputStream in (f); MemoryBlock head; if (in.openedOk()) in.readIntoMemoryBlock (head, 65536); const auto* d = static_cast<const char*> (head.getData());      // viele Synths vermerken die Wellenlaenge als "clm <!>2048"
            for (size_t i = 0; i + 24 < head.getSize(); ++i) if (std::memcmp (d + i, "clm ", 4) == 0 && std::memcmp (d + i + 8, "<!>", 3) == 0) { const int v = String (d + i + 11, 5).getIntValue(); if (v >= 64 && v <= 4096) cycle = (size_t) v; break; } }
        c = osmia::cutCycles (s->data, cycle);
    }
    if (c.empty()) c = osmia::analyse (*s);                      // keine fertigen Wellen: als Aufnahme behandeln
    const auto t = c.empty() ? nullptr : osmia::UserTable::make (s->name, std::move (c)); if (t == nullptr) return String::fromUTF8 ("Daraus l\xc3\xa4sst sich keine Wavetable bauen. Die Datei ist zu kurz oder still.");
    setTable (o, t); auto* p = state.getParameter ("osc" + String (o + 1) + "_table"); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) osmia::Tables::count)); p->endChangeGesture(); kernelEdited(); return {};
}

void OsmiaProcessor::setPatch (int o, const osmia::KPatch& p) { for (size_t i = 0; i < p.size(); ++i) kernel[(size_t) o][i].store (p[i], std::memory_order_relaxed); kver.fetch_add (1, std::memory_order_release); ++setCount; }

ValueTree OsmiaProcessor::patternTree() const                // nur, was von der Grundstellung abweicht
{
    ValueTree t ("PATTERN"); const auto& d = osmia::initPattern(); for (int i = 0; i < osmia::kPatN; ++i) if (const float v = pget (i); ! approximatelyEqual (v, d[(size_t) i])) t.setProperty (Identifier (String (osmia::patId (i))), (double) v, nullptr); return t;
}
void OsmiaProcessor::readPattern (const ValueTree& t)
{
    auto p = osmia::initPattern(); for (int i = 0; i < osmia::kPatN; ++i) if (const Identifier id (String (osmia::patId (i))); t.hasProperty (id)) { const float v = (float) (double) t[id]; if (std::isfinite (v)) p[(size_t) i] = jlimit (osmia::patLo (i), osmia::patHi (i), v); } setPattern (p); recStep = -1;
}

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

static var pack (const std::vector<float>& d, float gain = 1)      // 16 Bit
{
    MemoryBlock mb (d.size() * 2); auto* p = static_cast<int16*> (mb.getData()); for (size_t i = 0; i < d.size(); ++i) p[i] = (int16) roundToInt (jlimit (-1.0f, 1.0f, d[i] * gain) * 32767.0f); return var (mb);
}
static std::vector<float> unpack (const var& v)
{
    MemoryBlock own; auto* mb = v.getBinaryData(); if (mb == nullptr && v.isString() && own.fromBase64Encoding (v.toString())) mb = &own;      // aus XML kommt Text zurueck
    std::vector<float> d (mb != nullptr ? mb->getSize() / 2 : 0); if (! d.empty()) { auto* p = static_cast<const int16*> (mb->getData()); for (size_t i = 0; i < d.size(); ++i) d[i] = (float) p[i] / 32767.0f; } return d;
}

ValueTree OsmiaProcessor::assetTree() const                 // eigene Samples und Wavetables, sonst leer
{
    ValueTree t ("ASSETS"); bool any = false;
    for (int o = 0; o < osmia::kOscs; ++o)
    {
        ValueTree c ("OSC"); const auto& s = sets[(size_t) o]; int same = -1; for (int q = 0; q < o; ++q) if (sets[(size_t) q] == s) { same = q; break; }
        if (s != osmia::builtInSet() && same >= 0) c.setProperty ("same", same, nullptr);
        else if (s != osmia::builtInSet()) for (auto& z : s->z)
        {
            ValueTree q ("ZONE"); const bool in = z.s == osmia::builtInSample(); q.setProperty ("name", String::fromUTF8 (z.s->name.c_str()), nullptr); for (auto [n, v] : { std::pair { "root", z.root }, { "lo", z.lo }, { "hi", z.hi }, { "vlo", z.vlo }, { "vhi", z.vhi }, { "intern", (int) in } }) q.setProperty (n, v, nullptr);
            q.setProperty ("la", z.la, nullptr); q.setProperty ("lb", z.lb, nullptr); if (! in) { q.setProperty ("rate", z.s->rate, nullptr); q.setProperty ("data", pack (z.s->data), nullptr); } c.appendChild (q, nullptr);
        }
        if (const auto& w = tables[(size_t) o]; w != nullptr) { float pk = 1e-6f; for (auto x : w->raw) pk = jmax (pk, std::abs (x)); ValueTree q ("TABLE"); q.setProperty ("name", String::fromUTF8 (w->name.c_str()), nullptr); q.setProperty ("data", pack (w->raw, 1 / pk), nullptr); c.appendChild (q, nullptr); }
        any |= c.getNumChildren() > 0 || c.getNumProperties() > 0; t.appendChild (c, nullptr);
    }
    return any ? t : ValueTree();
}

void OsmiaProcessor::readAssets (const ValueTree& t, const ValueTree& alt, int altRoot)
{
    std::array<Set, osmia::kOscs> ns { osmia::builtInSet(), osmia::builtInSet(), osmia::builtInSet() }; std::array<Table, osmia::kOscs> nt;
    if (t.isValid()) for (int o = 0; o < osmia::kOscs; ++o)
    {
        const auto c = t.getChild (o); if (c.hasProperty ("same")) { ns[(size_t) o] = ns[(size_t) jlimit (0, o, (int) c["same"])]; }
        auto set = std::make_shared<osmia::SampleSet>();
        for (const auto& q : c)
        {
            if (q.hasType ("TABLE")) { auto d = unpack (q["data"]); d.resize (jmin (d.size() / osmia::Tables::size, osmia::kMaxWaves) * osmia::Tables::size); if (! d.empty()) nt[(size_t) o] = osmia::UserTable::make (q["name"].toString().toStdString(), std::move (d)); continue; }
            osmia::Zone z; auto num = [&] (const char* n, int lo, int hi) { return jlimit (lo, hi, (int) q[n]); }; z.root = num ("root", 0, 127); z.lo = num ("lo", 0, 127); z.hi = num ("hi", 0, 127); z.vlo = num ("vlo", 1, 127); z.vhi = num ("vhi", 1, 127);
            if ((int) q["intern"]) z.s = osmia::builtInSample(); else { auto s = std::make_shared<osmia::Sample>(); s->name = q["name"].toString().toStdString(); s->rate = jlimit (1000.0, 768000.0, (double) q["rate"]); s->data = unpack (q["data"]); if (s->data.size() < 64) continue; z.s = s; }
            const double n = (double) z.s->data.size(); z.la = jlimit (0.0, n, (double) q["la"]); z.lb = jlimit (0.0, n, (double) q["lb"]); set->z.push_back (z);
        }
        if (! set->z.empty()) ns[(size_t) o] = set;
    }
    else if (auto d = unpack (alt["data"]); d.size() >= 64 || altRoot != 57)
    {
        auto set = std::make_shared<osmia::SampleSet>(); osmia::Zone z; z.root = altRoot; if (d.size() >= 64) { auto s = std::make_shared<osmia::Sample>(); s->name = alt["name"].toString().toStdString(); s->rate = jlimit (1000.0, 768000.0, (double) alt["rate"]); s->data = std::move (d); z.s = s; } else z.s = osmia::builtInSample();
        set->z.push_back (z); ns.fill (set);
    }
    for (int o = 0; o < osmia::kOscs; ++o) { if (sets[(size_t) o] != ns[(size_t) o]) setSet (o, ns[(size_t) o]); if (tables[(size_t) o] != nt[(size_t) o]) setTable (o, nt[(size_t) o]); }
}

void OsmiaProcessor::getStateInformation (MemoryBlock& out)
{
    auto t = state.copyState(); for (auto* n : { "SAMPLE", "ASSETS" }) t.removeChild (t.getChildWithName (n), nullptr);
    if (const auto s = assetTree(); s.isValid()) t.appendChild (s, nullptr);
    t.appendChild (kernelTree(), nullptr); t.removeChild (t.getChildWithName ("PATTERN"), nullptr); t.appendChild (patternTree(), nullptr);
    MemoryOutputStream os (out, false); t.writeToStream (os);
}

void OsmiaProcessor::setStateInformation (const void* data, int size)
{
    auto t = ValueTree::readFromData (data, (size_t) size);
    if (! t.hasType (state.state.getType())) return;
    { const auto a = t.getChildWithName ("ASSETS"), c = t.getChildWithName ("SAMPLE"), q = t.getChildWithProperty ("id", "root"); readAssets (a, c, q.isValid() ? (int) q["value"] : 57); for (auto& z : { a, c, q }) t.removeChild (z, nullptr); }
    { const auto q = t.getChildWithName ("PATTERN"); readPattern (q); t.removeChild (q, nullptr); }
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
