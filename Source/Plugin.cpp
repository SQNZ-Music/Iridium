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
        else if (d.id.rfind ("ly_lo", 0) == 0 || d.id.rfind ("ly_hi", 0) == 0) l.add (std::make_unique<AudioParameterInt> (id, d.name, (int) d.lo, (int) d.hi, (int) d.def, AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return MidiMessage::getMidiNoteName (v, true, true, 3); }).withValueFromStringFunction ([] (const String& t) { for (int k = 0; k < 128; ++k) if (MidiMessage::getMidiNoteName (k, true, true, 3).equalsIgnoreCase (t.trim())) return k; return t.getIntValue(); })));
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

OsmiaProcessor::OsmiaProcessor (OsmiaProcessor* owner)
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), state (*this, nullptr, "OSMIA", makeLayout())
{
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = state.getRawParameterValue (osmia::defs()[i].id);
    for (int o = 0; o < osmia::kOscs; ++o) setPatch (o, osmia::templatePatch (1));
    setPattern (osmia::initPattern()); root = owner; for (auto& a : sent) for (auto& z : a) z = -1; if (root == nullptr) { second = std::make_unique<OsmiaProcessor> (this); second->addListener (this); }
}
OsmiaProcessor::~OsmiaProcessor() { if (second) second->removeListener (this); }
void OsmiaProcessor::prepareToPlay (double rate, int block)
{
    engine.prepare (rate); aux.setSize (2, jmax (block, 4096)); mid1.ensureSize (4096); mid2.ensureSize (4096); if (second) { second->setPlayConfigDetails (0, 2, rate, block); second->prepareToPlay (rate, block); }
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
    else if (m.isResetAllControllers()) { engine.bend = engine.wheel = engine.touch = engine.breath = engine.expr = 0; engine.setPedal (false); }
    else if (m.isControllerOfType (1)) engine.wheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (2)) engine.breath = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (11)) engine.expr = (float) m.getControllerValue() / 127.0f;
    else if (m.isControllerOfType (64)) engine.setPedal (m.getControllerValue() >= 64);
}

void OsmiaProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& mid)
{
    ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    keys.processNextMidiBuffer (mid, 0, n, true); auto val = [this] (int id) { return raw[(size_t) id]->load (std::memory_order_relaxed); };
    const int mode = layerMode(); const bool two = mode > 0 && second != nullptr && buf.getNumChannels() >= 2; if (two != layered) { const SpinLock::ScopedTryLockType tl (lock); if (tl.isLocked()) { engine.allOff(); for (auto& a : sent) for (auto& z : a) z = -1; layered = two; if (! two) second->hush = true; } }      // Umschalten beendet klingende Noten
    if (! two) { part (buf, mid); if (second && second->hush.load()) { const SpinLock::ScopedTryLockType tl (second->lock); if (tl.isLocked()) { second->engine.silence(); second->hush = false; second->voices = 0; } } return; }

    // Noten nach Bereich verteilen. Note-Off geht immer an beide, damit nichts haengt, wenn sich ein Bereich aendert.
    mid1.clear(); mid2.clear(); const int ctl = (int) val (osmia::pLyCtl), tr[2] = { (int) val (osmia::pLyTr1), (int) val (osmia::pLyTr2) };
    for (const auto e : mid)
    {
        const auto m = e.getMessage(); MidiBuffer* out[2] = { &mid1, &mid2 };
        for (int k = 0; k < 2; ++k)
        {
            if (m.isNoteOn()) { const int q = m.getNoteNumber(); if (mode == 2 && (q < (int) val (k ? osmia::pLyLo2 : osmia::pLyLo1) || q > (int) val (k ? osmia::pLyHi2 : osmia::pLyHi1))) continue; const int z = jlimit (0, 127, q + tr[k]); sent[k][q] = (int8) z; out[k]->addEvent (MidiMessage::noteOn (m.getChannel(), z, m.getVelocity()), e.samplePosition); }
            else if (m.isNoteOff()) { auto& z = sent[k][m.getNoteNumber()]; if (z >= 0) { out[k]->addEvent (MidiMessage::noteOff (m.getChannel(), z), e.samplePosition); z = -1; } }      // auch nach geaenderter Transponierung die richtige Taste
            else if (ctl == 0 || ctl == k + 1 || m.isAllNotesOff() || m.isAllSoundOff() || m.isResetAllControllers()) out[k]->addEvent (m, e.samplePosition);
        }
    }
    if (aux.getNumSamples() < n) aux.setSize (2, n); AudioBuffer<float> b (aux.getArrayOfWritePointers(), 2, n); second->setPlayHead (getPlayHead()); part (buf, mid1); second->part (b, mid2);
    for (int c = 0; c < 2; ++c)
    {
        float* d = buf.getWritePointer (c); const float* s = b.getReadPointer (c); auto want = [&] (int k) { const float pan = val (k ? osmia::pLyPan2 : osmia::pLyPan1), db = val (k ? osmia::pLyVol2 : osmia::pLyVol1); return db <= -47.9f ? 0.0f : Decibels::decibelsToGain (db) * (c ? jmin (1.0f, 1 + pan) : jmin (1.0f, 1 - pan)); };
        const float w0 = want (0), w1 = want (1); for (int i = 0; i < n; ++i) { gain[0][c] += (w0 - gain[0][c]) * 0.003f; gain[1][c] += (w1 - gain[1][c]) * 0.003f; d[i] = osmia::Engine::lim (d[i] * gain[0][c] + s[i] * gain[1][c]); }
    }
}

void OsmiaProcessor::part (AudioBuffer<float>& buf, const MidiBuffer& mid)
{
    const int n = buf.getNumSamples(); auto& top = main();
    const SpinLock::ScopedTryLockType tl (lock);
    if (! tl.isLocked() || buf.getNumChannels() < 2) { buf.clear(); return; }
    for (size_t i = 0; i < raw.size(); ++i) engine.p[i] = raw[i]->load (std::memory_order_relaxed);
    if (root) for (int k : { (int) osmia::pMaster, (int) osmia::pBpm }) engine.p[k] = top.raw[(size_t) k]->load (std::memory_order_relaxed);
    engine.open = top.layered; engine.maxVoices = top.layered ? (int) top.raw[root ? osmia::pLyVoc2 : osmia::pLyVoc1]->load (std::memory_order_relaxed) : osmia::kVoices;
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
        if (d.id == "vol" || d.id == "bpm" || d.id.rfind ("ly_", 0) == 0) continue;
        auto* p = state.getParameter (d.id); const auto it = v.find (d.id); const float x = p->convertTo0to1 (it == v.end() ? d.def : it->second);
        if (std::abs (x - p->getValue()) < 1e-7f) continue;
        p->beginChangeGesture(); p->setValueNotifyingHost (x); p->endChangeGesture();
    }
}

void OsmiaProcessor::putParam (const String& id, float v) { auto* z = state.getParameter (id); z->beginChangeGesture(); z->setValueNotifyingHost (z->convertTo0to1 (v)); z->endChangeGesture(); }
// Nach einem fertigen Doppelklang ersetzt ein einfacher Klang wieder alles, solange man die Layer nicht selbst angefasst hat
void OsmiaProcessor::leaveCombo() { if (root == nullptr && (bool) state.state["combo"]) { for (auto& d : osmia::defs()) if (d.id.rfind ("ly_", 0) == 0) putParam (d.id, d.def); state.state.setProperty ("combo", false, nullptr); } }

void OsmiaProcessor::loadPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    if (const auto& q = presets()[(size_t) index]; q.cat == "Layer")      // Doppelklang aus zwei Werksklaengen
    {
        auto& m = main(); std::map<String, float> v; for (auto& [k, x] : q.v) v[k] = x; m.state.state.setProperty ("combo", false, nullptr); m.loadPreset ((int) v["ly1"]); m.second->loadPreset ((int) v["ly2"]);
        for (auto& d : osmia::defs()) if (d.id.rfind ("ly_", 0) == 0) { const auto it = v.find (d.id); m.putParam (d.id, it == v.end() ? d.def : it->second); }
        for (auto* p : { &m, m.second.get() }) { p->state.state.setProperty ("preset", String (q.name), nullptr); p->state.state.setProperty ("user", false, nullptr); } m.state.state.setProperty ("combo", true, nullptr); return;
    }
    leaveCombo();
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
    for (int o = 0; o < osmia::kOscs; ++o)                   // sprechende Klaenge: Tabelle erst hier bauen
        if (const auto it = v.find ("say" + String (o + 1)); it != v.end()) { bool de = false; const char* t = osmia::sayText ((int) it->second, de); double sec = 0; auto c = osmia::speak (t, de, sec); setTable (o, osmia::UserTable::make (t, std::move (c))); if (v.count ("sayfree") == 0) v["osc" + String (o + 1) + "_m4"] = osmia::travelKnob (sec); }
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
    if (root) return root->saveUser (name, category);         // ein Klang umfasst immer beide Layer
    XmlElement x ("OSMIA_PRESET"); x.setAttribute ("version", 1); x.setAttribute ("name", n); x.setAttribute ("category", category); writeSound (x);
    if (layerMode() > 0)
    {
        auto* l = x.createNewChildElement ("LAYERS"); for (auto& d : osmia::defs()) if (d.id.rfind ("ly_", 0) == 0) l->setAttribute (Identifier (String (d.id)), (double) state.getRawParameterValue (d.id)->load());
        auto* q = x.createNewChildElement ("LAYER2"); for (auto* a : { "preset" }) q->setAttribute ("name", second->state.state[a].toString()); second->writeSound (*q); l->setAttribute ("name1", state.state["preset"].toString());
    }
    if (! x.writeTo (f)) return false;                       // schreibt erst in eine Nebendatei und tauscht dann
    state.state.setProperty ("preset", n, nullptr); state.state.setProperty ("user", true, nullptr); if (layerMode() > 0) { second->state.state.setProperty ("preset", n, nullptr); second->state.state.setProperty ("user", true, nullptr); } return true;
}

void OsmiaProcessor::writeSound (XmlElement& x)
{
    for (auto& d : osmia::defs()) if (d.id != "vol" && d.id.rfind ("ly_", 0) != 0) { auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", String (d.id)); e->setAttribute ("v", (double) state.getRawParameterValue (d.id)->load()); }
    x.addChildElement (kernelTree().createXml().release());
    if (const auto t = patternTree(); t.getNumProperties()) x.addChildElement (t.createXml().release());
    if (const auto s = assetTree(); s.isValid()) x.addChildElement (s.createXml().release());
}

bool OsmiaProcessor::loadUser (const File& f)
{
    const auto x = parseXML (f); if (x == nullptr || ! x->hasTagName ("OSMIA_PRESET")) return false;
    const auto name = x->getStringAttribute ("name", f.getFileNameWithoutExtension()); auto mark = [&] (OsmiaProcessor& p) { p.state.state.setProperty ("preset", name, nullptr); p.state.state.setProperty ("user", true, nullptr); };
    if (auto* q = x->getChildByName ("LAYER2"))               // Doppelklang: ersetzt beide Layer samt Aufteilung
    {
        auto& m = main(); m.readSound (*x); m.second->readSound (*q); if (auto* l = x->getChildByName ("LAYERS")) for (auto& d : osmia::defs()) if (d.id.rfind ("ly_", 0) == 0 && l->hasAttribute (Identifier (String (d.id)))) { auto* z = m.state.getParameter (d.id); const double v = l->getDoubleAttribute (Identifier (String (d.id))); if (std::isfinite (v)) { z->beginChangeGesture(); z->setValueNotifyingHost (z->convertTo0to1 ((float) v)); z->endChangeGesture(); } }
        mark (m); mark (*m.second); m.state.state.setProperty ("combo", true, nullptr); return true;
    }
    leaveCombo(); readSound (*x); mark (*this); return true;
}

void OsmiaProcessor::readSound (const XmlElement& xml)
{
    const auto* x = &xml;
    std::map<String, float> v; for (auto* e : x->getChildWithTagNameIterator ("P")) { const float z = (float) e->getDoubleAttribute ("v"); if (std::isfinite (z)) v[e->getStringAttribute ("id")] = z; }
    for (int o = 1; o <= osmia::kOscs; ++o)                   // vor 0.10 begann eine einzelne Welle immer in Phase 0
        if (const auto id = "osc" + String (o) + "_"; v.count (id + "rst") == 0 && v[id + "m1"] < 0.001f) v[id + "rst"] = 1;
    if (v.count ("dr_gn") == 0)                               // vor 0.16: Regler auf die gemessenen Gesetze umrechnen
    {
        for (int o = 1; o <= osmia::kOscs; ++o) { const auto id = "osc" + String (o) + "_"; if ((int) v[id + "mode"] == 3) { auto& k = v.try_emplace (id + "skew", 0.25f).first->second; k = osmia::oldSkew (k); } if (v.count (id + "m1") == 0 || (v.count (id + "mode") && (int) v[id + "mode"] != 0)) continue; v[id + "m1"] = osmia::oldSpectrum (v[id + "m1"]); if ((int) v[id + "fx"] == 0 && v.count (id + "m2")) v[id + "m2"] = osmia::oldWaveDrive (v[id + "m2"]); }
        if (v.count ("dr_am")) v["dr_am"] = osmia::oldDriveAmount (v["dr_am"]);
    }
    if (v.count ("ph_md") == 0) for (auto& q : osmia::oldEffects()) { auto& z = v.try_emplace (q.id, q.def).first->second; z = q.f (z); }      // vor 0.17: Effekte umrechnen
    if (v.count ("co_in") == 0) osmia::before18 ([&] (const std::string& id, float d) { const auto z = v.find (String (id)); return z == v.end() ? d : z->second; }, [&] (const std::string& id, float z) { v[String (id)] = z; });
    if (auto* k = x->getChildByName ("KERNEL")) readKernel (ValueTree::fromXml (*k));
    else for (int o = 0; o < osmia::kOscs; ++o)               // Klang aus 0.7: alter Kernel
    {
        const auto id = "osc" + String (o + 1) + "_"; setPatch (o, osmia::templatePatch (1)); if (const auto m = v.find (id + "mode"); m == v.end() || (int) m->second != osmia::mKernel) continue;
        float q[osmia::kMacros]; for (int j = 0; j < osmia::kMacros; ++j) q[j] = v[id + "m" + String (j)];
        setPatch (o, osmia::legacyPatch (q)); for (int j = 0; j < osmia::kMacros; ++j) v[id + "m" + String (j)] = q[j];
    }
    auto part = [&] (const char* n) { auto* c = x->getChildByName (n); return c ? ValueTree::fromXml (*c) : ValueTree(); }; readPattern (part ("PATTERN")); readAssets (part ("ASSETS"), part ("SAMPLE"), v.count ("root") ? (int) v["root"] : 57); apply (v);
}

void OsmiaProcessor::setSet (int o, Set s)
{
    sets[(size_t) o] = s; { const SpinLock::ScopedLockType sl (lock); std::swap (engine.set[(size_t) o], s); } ++assets;
}   // das alte Material wird hier freigegeben, nicht im Audio-Thread
void OsmiaProcessor::setTable (int o, Table t)
{
    tables[(size_t) o] = t; { const SpinLock::ScopedLockType sl (lock); std::swap (engine.own[(size_t) o], t); } ++assets;
}

// Auf Spitze 1 gebracht, ohne stereo als Mono-Summe. z: Bereich und Schleife aus der Datei
static std::shared_ptr<osmia::Sample> readFile (const File& f, double maxSeconds, osmia::Zone* z = nullptr, int* note = nullptr, bool stereo = false)
{
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 16 || r->sampleRate < 1000) return nullptr;
    const int n = (int) jmin (r->lengthInSamples, (int64) (r->sampleRate * maxSeconds)); AudioBuffer<float> b (2, n); if (! r->read (&b, 0, n, 0, true, true)) return nullptr;
    auto s = std::make_shared<osmia::Sample>(); s->rate = r->sampleRate; s->name = f.getFileNameWithoutExtension().toStdString(); s->data.resize ((size_t) n); float pk = 1e-6f;
    for (int i = 0; i < n; ++i) { const float x = 0.5f * (b.getSample (0, i) + b.getSample (1, i)); s->data[(size_t) i] = std::isfinite (x) ? x : 0; pk = jmax (pk, std::abs (s->data[(size_t) i])); }
    if (stereo && r->numChannels > 1)
    {
        double diff = 0, sum = 1e-12; auto ok = [&] (int c, int i) { const float x = b.getSample (c, i); return std::isfinite (x) ? x : 0.0f; }; for (int i = 0; i < n; ++i) { const float x = ok (0, i), y = ok (1, i); diff += (x - y) * (x - y); sum += x * x + y * y; }
        if (diff > 1e-6 * sum) { s->right.resize ((size_t) n); pk = 1e-6f; for (int i = 0; i < n; ++i) { s->data[(size_t) i] = ok (0, i); s->right[(size_t) i] = ok (1, i); pk = jmax (pk, std::abs (ok (0, i)), std::abs (ok (1, i))); } }      // gleiche Kanaele bleiben mono
    }
    for (auto* c : { &s->data, &s->right }) for (auto& x : *c) x /= pk;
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
    int bad = 0; const size_t before = set->z.size(); double used = 0; for (auto& z : set->z) used += (double) (z.s->data.size() + z.s->right.size()) / z.s->rate;
    const int n = jmin (files.size(), 64 - (int) before); if (n <= 0) return String::fromUTF8 ("Mehr als 64 Samples passen nicht in einen Oszillator.");
    const double left = 240.0 - used; if (left / n < 0.5) return String::fromUTF8 ("Der Speicher dieses Oszillators ist voll (240 Sekunden).");
    for (int i = 0; i < n; ++i)
    {
        osmia::Zone z; int note = -1; const double room = jmax (0.0, 240.0 - used) / (n - i); auto s = readFile (files[i], jmin (20.0, room), &z, &note, true); if (s && s->stereo() && (double) s->data.size() / s->rate > room / 2 + 0.01) s = readFile (files[i], jmin (20.0, room / 2), &z, &note, true);      // Stereo zaehlt doppelt
        if (s == nullptr || s->data.size() < 64) { ++bad; continue; }
        used += (double) (s->data.size() + s->right.size()) / s->rate; z.root = osmia::guessRoot (*s, note); z.s = s; set->z.push_back (z);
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

//==============================================================================
// Hardware-Patches
void SampleFinder::add (const File& folder, bool deep)
{
    if (! folder.isDirectory()) return; const auto until = Time::getMillisecondCounter() + 20000;
    for (const auto& q : RangedDirectoryIterator (folder, deep, "*", File::findFiles, File::FollowSymlinks::no)) { const auto f = q.getFile(); if (f.hasFileExtension ("wav;aif;aiff;flac") && ! f.getFileName().startsWithChar ('.')) index.insert ({ f.getFileName().toLowerCase(), f }); if (Time::getMillisecondCounter() > until || index.size() > 300000) break; }
}
File SampleFinder::find (const String& path) const
{
    auto want = StringArray::fromTokens (path.replaceCharacter ('\\', '/').toLowerCase(), "/", ""); want.removeEmptyStrings(); if (want.isEmpty()) return {}; const auto r = index.equal_range (want[want.size() - 1]); File best; int top = -1;
    for (auto i = r.first; i != r.second; ++i) { int n = 0; auto d = i->second.getParentDirectory(); for (int k = want.size() - 2; k >= 0 && d.getFileName().toLowerCase() == want[k]; --k) { ++n; d = d.getParentDirectory(); } if (n > top) { top = n; best = i->second; } }
    return best;
}
static std::vector<osmia::PatchLayer> openPatch (const File& f) { MemoryBlock mb; if (f.getSize() > 8 << 20 || ! f.loadFileAsData (mb)) return {}; return osmia::readPatch (static_cast<const unsigned char*> (mb.getData()), mb.getSize()); }
StringArray OsmiaProcessor::patchNeeds (const Array<File>& files, const SampleFinder& finder)
{
    StringArray r; for (auto& f : files) for (auto& l : openPatch (f)) for (int o = 0; o < osmia::kOscs; ++o) if (l.used[(size_t) o]) for (auto& s : l.smp[(size_t) o]) if (const auto n = String::fromUTF8 (s.path.c_str()); ! finder.find (n).existsAsFile()) r.addIfNotAlreadyThere (n); return r;
}

// Ausschnitt, Richtung, Schleife, Ueberblendung, Pan und Lautstaerke werden in das Sample eingerechnet, Osmia braucht dafuer keine eigenen Regler
static bool readZone (const File& f, const osmia::PatchSample& p, double maxSeconds, osmia::Zone& z, bool& cut)
{
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f)); if (r == nullptr || r->lengthInSamples < 128 || r->sampleRate < 1000) return false;
    const double T = (double) r->lengthInSamples; const auto from = (int64) (p.start * T); const int64 want = jmax ((int64) 64, jmin (r->lengthInSamples - from, (int64) ((p.end - p.start) * T)));
    double la = p.ls * T - (double) from, lb = p.le * T - (double) from; const bool wide = r->numChannels > 1 || std::abs (p.pan - 0.5) > 0.01; auto most = (int64) (r->sampleRate * maxSeconds / (wide ? 2 : 1)); if (p.loop == 2) most /= 2;
    const int n = (int) jmin (want, most, (int64) 1 << 28); if (n < 64) return false; cut = n < want; AudioBuffer<float> b (2, n); if (! r->read (&b, 0, n, from, true, true)) return false;
    auto s = std::make_shared<osmia::Sample>(); s->name = f.getFileNameWithoutExtension().toStdString(); std::vector<float> ch[2]; double diff = 0, sum = 1e-12; const float gl = (float) (p.gain * jmin (1.0, 2 - 2 * p.pan)), gr = (float) (p.gain * jmin (1.0, 2 * p.pan));
    for (int c = 0; c < 2; ++c) { ch[c].resize ((size_t) n); for (int i = 0; i < n; ++i) { const float x = b.getSample (c, i); ch[c][(size_t) i] = std::isfinite (x) ? x * (c ? gr : gl) : 0; } }
    for (size_t i = 0; i < (size_t) n; ++i) { const double a = ch[0][i], q = ch[1][i]; diff += (a - q) * (a - q); sum += a * a + q * q; } const int C = diff > 1e-6 * sum ? 2 : 1;
    if (p.loop > 0)
    {
        la = jlimit (0.0, (double) n - 32, la); lb = jlimit (la + 32, (double) n, lb); if (p.reverse) { const double q = la; la = n - lb; lb = n - q; }
    }
    if (p.reverse) for (auto& x : ch) std::reverse (x.begin(), x.end());
    if (p.loop > 0) for (int c = 0; c < C; ++c)
    {
        auto& x = ch[c]; const auto A = (size_t) la, B = (size_t) lb; if (p.loop == 2) { x.resize (B); x.reserve (2 * B - A); for (size_t i = B; i-- > A;) x.push_back (x[i]); }
        else if (const auto len = jmin ((size_t) (p.xfade * (double) (B - A)), A, B - A); len > 8) for (size_t i = 0; i < len; ++i) { const float w = (float) i / (float) len; x[B - len + i] = x[B - len + i] * std::cos (w * 1.5707963f) + x[A - len + i] * std::sin (w * 1.5707963f); }
    }
    if (p.loop > 0) { z.la = std::floor (la); z.lb = std::floor (lb); if (p.loop == 2) z.lb += z.lb - z.la; }
    s->data = std::move (ch[0]); if (C == 2) s->right = std::move (ch[1]); z.root = jlimit (0, 127, roundToInt (p.root)); s->rate = r->sampleRate * std::exp2 ((z.root - p.root) / 12); z.lo = p.lo; z.hi = p.hi; z.vlo = jmax (1, p.vlo); z.vhi = jmax (1, p.vhi); z.s = s; return true;
}

void OsmiaProcessor::takeLayer (const osmia::PatchLayer& l, const SampleFinder& finder, StringArray& report)
{
    std::map<String, float> v; for (auto& [k, x] : l.v) v[k] = x; std::array<Set, osmia::kOscs> ns { osmia::builtInSet(), osmia::builtInSet(), osmia::builtInSet() }; std::array<float, osmia::kOscs> peak { 1, 1, 1 };
    for (int o = 0; o < osmia::kOscs; ++o)
    {
        const auto& in = l.smp[(size_t) o]; if (in.empty() || ! l.used[(size_t) o]) continue; auto set = std::make_shared<osmia::SampleSet>(); double left = 240; const int n = jmin (64, (int) in.size()); float pk = 1; std::vector<std::shared_ptr<osmia::Sample>> own;
        for (int i = 0; i < n; ++i)
        {
            const auto& p = in[(size_t) i]; const auto name = String::fromUTF8 (p.path.c_str()), shortName = name.fromLastOccurrenceOf ("/", false, false); const auto f = finder.find (name); osmia::Zone z; bool cut = false;
            if (! f.existsAsFile() || ! readZone (f, p, jmin (120.0, left / (n - i)), z, cut)) { report.add (String::fromUTF8 ("Sample fehlt: ") + shortName); continue; }
            if (cut) report.add (shortName + String::fromUTF8 (" ist sehr lang und wurde gek\xc3\xbcrzt")); left -= (double) (z.s->data.size() + z.s->right.size()) / z.s->rate; for (auto* c : { &z.s->data, &z.s->right }) for (float x : *c) pk = jmax (pk, std::abs (x)); set->z.push_back (z);
        }
        if (set->z.empty()) { v["osc" + String (o + 1) + "_exc"] = 0; continue; }
        if (pk > 1) for (auto& z : set->z) { auto s = std::make_shared<osmia::Sample> (*z.s); for (auto* c : { &s->data, &s->right }) for (auto& x : *c) x /= pk; z.s = s; } peak[(size_t) o] = pk; ns[(size_t) o] = set;
    }
    // Samples ueber Vollaussteuerung: gemeinsam leiser speichern, dafuer den ganzen Klang lauter
    if (const float top = jmax (peak[0], peak[1], peak[2]); top > 1) { for (int o = 0; o < osmia::kOscs; ++o) v["osc" + String (o + 1) + "_lvl"] *= std::sqrt (peak[(size_t) o] / top); v["plvl"] += Decibels::gainToDecibels (top); }
    v["plvl"] = jlimit (-24.0f, 24.0f, v["plvl"]); apply (v); for (int o = 0; o < osmia::kOscs; ++o) { setSet (o, ns[(size_t) o]); if (l.kern[(size_t) o]) setPatch (o, l.k[(size_t) o]); } for (auto& [i, x] : l.pat) pset (i, x); for (auto& m : l.miss) report.add (String::fromUTF8 (m.c_str()));
}

// Lautester Moment eines Akkords in dB, fuer einen einheitlichen Pegel der importierten Klaenge
float OsmiaProcessor::loudness()
{
    AudioBuffer<float> b (2, 512); double e = 0, best = 0; for (int i = 0; i < 48000 * 5 / 512; ++i) { MidiBuffer m; if (i == 0) for (int n : { 48, 55, 60 }) m.addEvent (MidiMessage::noteOn (1, n, 0.8f), 0); b.clear(); processBlock (b, m); const double r = 0.5 * (square (b.getRMSLevel (0, 0, 512)) + square (b.getRMSLevel (1, 0, 512))); e += (r - e) * 0.027; best = jmax (best, e); }
    return Decibels::gainToDecibels ((float) std::sqrt (best), -120.0f);
}

Array<File> OsmiaProcessor::importPatches (const Array<File>& files, const SampleFinder& finder, StringArray& report)
{
    Array<File> made;
    for (auto& f : files)
    {
        const auto L = openPatch (f); if (L.empty()) { report.add (f.getFileName() + ": kein lesbarer Patch"); continue; }
        auto q = std::make_unique<OsmiaProcessor>(); q->setPlayConfigDetails (0, 2, 48000, 512); q->prepareToPlay (48000, 512); StringArray miss;
        for (size_t i = 0; i < L.size(); ++i) { StringArray m; q->layer ((int) i).takeLayer (L[i], finder, m); for (auto& x : m) miss.addIfNotAlreadyThere ((L.size() > 1 ? "Layer " + String ((int) i + 1) + ", " : String()) + x); } if (L.size() > 1) q->putParam ("ly_mode", 1);
        if (const float db = q->loudness(); db > -90) for (size_t i = 0; i < L.size(); ++i) { auto& p = q->layer ((int) i); p.putParam ("plvl", jlimit (-24.0f, 24.0f, p.state.getRawParameterValue ("plvl")->load() + jlimit (-24.0f, 18.0f, -25 - db))); }
        String cat ("Synth"); static const std::pair<const char*, const char*> C[] = { { "bass", "Bass" }, { "lead", "Lead" }, { "pluck", "Pluck" }, { "bell", "Bells" }, { "mallet", "Bells" }, { "string", "Strings" }, { "orch", "Strings" }, { "drum", "Drums & FX" }, { "perc", "Drums & FX" }, { "fx", "Drums & FX" }, { "effect", "Drums & FX" }, { "key", "Keys" }, { "piano", "Keys" }, { "organ", "Keys" }, { "pad", "Pad" }, { "seq", "Motion" }, { "arp", "Motion" }, { "loop", "Motion" }, { "atmo", "Atmo" }, { "drone", "Atmo" }, { "cinem", "Atmo" } };
        for (auto& [w, c] : C) { bool hit = false; for (auto& t : L[0].tags) hit |= String (t).containsIgnoreCase (w); if (hit) { cat = c; break; } }
        auto name = String::fromUTF8 (L[0].name.c_str()).trim(); if (name.isEmpty()) name = f.getFileNameWithoutExtension(); const auto base = name; for (int i = 2; userFile (name).existsAsFile() && i < 1000; ++i) name = base + " " + String (i);
        if (! q->saveUser (name, cat)) { report.add (name + ": konnte nicht gespeichert werden"); continue; } made.add (userFile (name)); if (! miss.isEmpty()) report.add (name + ":\n   " + miss.joinIntoString ("\n   "));
    }
    return made;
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

String OsmiaProcessor::importSpeech (int o, const String& text, bool german)
{
    double sec = 0; auto c = osmia::speak (text.toStdString(), german, sec); const auto t = c.empty() ? nullptr : osmia::UserTable::make (text.trim().substring (0, 40).toStdString(), std::move (c)); if (t == nullptr) return String::fromUTF8 ("Daraus l\xc3\xa4sst sich nichts sprechen. Bitte W\xc3\xb6rter eingeben.");
    setTable (o, t); const auto id = "osc" + String (o + 1) + "_"; putParam (id + "table", (float) osmia::Tables::count); putParam (id + "trvm", 2); putParam (id + "step", 0); putParam (id + "ktrk", 0); putParam (id + "m0", 0); putParam (id + "m1", 0.3f); putParam (id + "m4", osmia::travelKnob (sec)); kernelEdited(); return {};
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
            q.setProperty ("la", z.la, nullptr); q.setProperty ("lb", z.lb, nullptr); if (! in) { q.setProperty ("rate", z.s->rate, nullptr); q.setProperty ("data", pack (z.s->data), nullptr); if (z.s->stereo()) q.setProperty ("right", pack (z.s->right), nullptr); } c.appendChild (q, nullptr);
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
            if ((int) q["intern"]) z.s = osmia::builtInSample(); else { auto s = std::make_shared<osmia::Sample>(); s->name = q["name"].toString().toStdString(); s->rate = jlimit (1000.0, 768000.0, (double) q["rate"]); s->data = unpack (q["data"]); s->right = unpack (q["right"]); if (s->right.size() != s->data.size()) s->right.clear(); if (s->data.size() < 64) continue; z.s = s; }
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

ValueTree OsmiaProcessor::makeTree()
{
    auto t = state.copyState(); for (auto* n : { "SAMPLE", "ASSETS", "PATTERN", "KERNEL", "LAYER2" }) t.removeChild (t.getChildWithName (n), nullptr);
    if (const auto s = assetTree(); s.isValid()) t.appendChild (s, nullptr); t.appendChild (kernelTree(), nullptr); t.appendChild (patternTree(), nullptr); return t;
}
void OsmiaProcessor::getStateInformation (MemoryBlock& out)
{
    auto t = makeTree(); if (second) { ValueTree q ("LAYER2"); q.appendChild (second->makeTree(), nullptr); t.appendChild (q, nullptr); }
    MemoryOutputStream os (out, false); t.writeToStream (os);
}
void OsmiaProcessor::setStateInformation (const void* data, int size)
{
    auto t = ValueTree::readFromData (data, (size_t) size); if (! t.hasType (state.state.getType())) return;
    const auto q = t.getChildWithName ("LAYER2"); t.removeChild (q, nullptr); readTree (t); if (second && q.getNumChildren() > 0) { auto c = q.getChild (0).createCopy(); second->readTree (c); }
}
void OsmiaProcessor::copyLayer (bool swap)
{
    if (! second) return; auto a = makeTree(), b = second->makeTree(); auto keep = [&] (ValueTree& t, OsmiaProcessor& p) { for (auto& d : osmia::defs()) if (d.id.rfind ("ly_", 0) == 0 || d.id == "vol" || d.id == "bpm") if (auto c = t.getChildWithProperty ("id", String (d.id)); c.isValid()) c.setProperty ("value", (double) p.state.getRawParameterValue (d.id)->load(), nullptr); };
    keep (a, *second); keep (b, *this); second->readTree (a); if (swap) readTree (b); kernelEdited();
}

void OsmiaProcessor::readTree (ValueTree t)
{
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
    if (! t.getChildWithProperty ("id", "dr_gn").isValid())    // vor 0.16: Regler auf die gemessenen Gesetze umrechnen
    {
        auto conv = [&] (const String& id, float (*f) (float)) { if (auto q = t.getChildWithProperty ("id", id); q.isValid()) q.setProperty ("value", (double) f ((float) (double) q["value"]), nullptr); };
        for (int o = 1; o <= osmia::kOscs; ++o) { const auto id = "osc" + String (o) + "_"; const int md = (int) t.getChildWithProperty ("id", id + "mode")["value"]; if (md == 3) conv (id + "skew", osmia::oldSkew); if (md != 0) continue; conv (id + "m1", osmia::oldSpectrum); if ((int) t.getChildWithProperty ("id", id + "fx")["value"] == 0) conv (id + "m2", osmia::oldWaveDrive); }
        conv ("dr_am", osmia::oldDriveAmount);
    }
    if (! t.getChildWithProperty ("id", "ph_md").isValid()) for (auto& q : osmia::oldEffects())      // vor 0.17: Effekte umrechnen
    {
        auto z = t.getChildWithProperty ("id", q.id); if (! z.isValid()) { z = ValueTree ("PARAM", { { "id", q.id }, { "value", q.def } }); t.appendChild (z, nullptr); } z.setProperty ("value", (double) q.f ((float) (double) z["value"]), nullptr);
    }
    if (! t.getChildWithProperty ("id", "co_in").isValid())    // vor 0.18
        osmia::before18 ([&] (const std::string& id, float d) { const auto z = t.getChildWithProperty ("id", String (id)); return z.isValid() ? (float) (double) z["value"] : d; },
                         [&] (const std::string& id, float x) { auto z = t.getChildWithProperty ("id", String (id)); if (! z.isValid()) { z = ValueTree ("PARAM", { { "id", String (id) } }); t.appendChild (z, nullptr); } z.setProperty ("value", (double) x, nullptr); });
    state.replaceState (t);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OsmiaProcessor(); }
