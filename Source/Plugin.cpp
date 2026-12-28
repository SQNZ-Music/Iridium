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
            auto text = [unit, plain] (float v, int)
            {
                if (plain) return String (roundToInt (v * 100)) + " %";
                if (unit == "Hz" && v >= 1000) return String (v / 1000, 2) + " kHz";
                if (unit == "s" && v < 1) return String (roundToInt (v * 1000)) + " ms";
                return String (v, v >= 100 || unit == "ct" ? 0 : unit == "dB" ? 1 : 2) + " " + unit;
            };
            auto parse = [unit, plain] (const String& t)
            {
                const float v = t.replaceCharacter (',', '.').getFloatValue();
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

void OsmiaProcessor::loadPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    state.state.setProperty ("preset", String (presets()[(size_t) index].name), nullptr);
    std::map<std::string, float> v; for (auto& [k, x] : presets()[(size_t) index].v) v[k] = x;
    for (auto& d : osmia::defs())
    {
        if (d.id == "vol" || d.id == "root") continue;      // Lautstaerke und Sample-Grundton bleiben
        auto* p = state.getParameter (d.id); const auto it = v.find (d.id); float def = d.def;
        if (d.id.rfind ("osc", 0) == 0 && d.id.size() == 7 && d.id[5] == 'm') { const auto m = v.find (d.id.substr (0, 5) + "mode"); def = osmia::macroDefault (m == v.end() ? 0 : (int) m->second, d.id[6] - '0'); }
        if (d.id.rfind ("osc", 0) == 0 && d.id.size() == 9 && d.id.substr (5) == "warp") { const auto m = v.find (d.id.substr (0, 5) + "mode"); def = osmia::jitterDefault (m == v.end() ? 0 : (int) m->second); }
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (it == v.end() ? def : it->second)); p->endChangeGesture();
    }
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

void OsmiaProcessor::getStateInformation (MemoryBlock& out)
{
    auto t = state.copyState();
    t.removeChild (t.getChildWithName ("SAMPLE"), nullptr);
    if (sample != osmia::builtInSample())                    // Sample als 16 Bit im Projekt mitspeichern
    {
        MemoryBlock mb (sample->data.size() * 2); auto* d = static_cast<int16*> (mb.getData());
        for (size_t i = 0; i < sample->data.size(); ++i) d[i] = (int16) roundToInt (jlimit (-1.0f, 1.0f, sample->data[i]) * 32767.0f);
        ValueTree s ("SAMPLE"); s.setProperty ("name", String (sample->name), nullptr); s.setProperty ("rate", sample->rate, nullptr); s.setProperty ("data", var (mb), nullptr);
        t.appendChild (s, nullptr);
    }
    MemoryOutputStream os (out, false); t.writeToStream (os);
}

void OsmiaProcessor::setStateInformation (const void* data, int size)
{
    auto t = ValueTree::readFromData (data, (size_t) size);
    if (! t.hasType (state.state.getType())) return;
    auto c = t.getChildWithName ("SAMPLE");
    if (auto* mb = c.getProperty ("data").getBinaryData(); mb != nullptr && mb->getSize() >= 128)
    {
        auto s = std::make_shared<osmia::Sample>(); s->name = c["name"].toString().toStdString(); s->rate = jmax (1000.0, (double) c["rate"]);
        s->data.resize (mb->getSize() / 2); auto* d = static_cast<const int16*> (mb->getData());
        for (size_t i = 0; i < s->data.size(); ++i) s->data[i] = (float) d[i] / 32767.0f;
        setSample (s);
    }
    else setSample (osmia::builtInSample());
    t.removeChild (c, nullptr);
    state.replaceState (t);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OsmiaProcessor(); }
