// Spielt Presets offline ab und speichert jede Display-Seite als Bild.
#include "../Source/Plugin.h"
using namespace juce;
static Component* find (Component& c, const String& id) { if (c.getComponentID() == id) return &c; for (auto* k : c.getChildren()) if (auto* r = find (*k, id)) return r; return nullptr; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File out (File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "."));
    struct Shot { int preset; const char* page; const char* tab; }; const Shot shots[] = { { 1, "osc1", "" }, { 7, "osc1", "" }, { 2, "osc1", "" }, { 3, "osc1", "" }, { 4, "osc1", "" }, { 9, "filter", "" }, { 1, "env", "" }, { 8, "lfo", "" }, { 1, "matrix", "" }, { 10, "filter", "x" } };
    for (auto& s : shots)
    {
        OsmiaProcessor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); p.loadPreset (s.preset);
        AudioBuffer<float> b (2, 512);
        for (int i = 0; i < 60; ++i) { MidiBuffer m; if (i == 0) for (int n : { 45, 57, 60, 64 }) m.addEvent (MidiMessage::noteOn (1, n, 0.8f), 0); b.clear(); p.processBlock (b, m); }
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor());
        if (auto* k = dynamic_cast<Button*> (find (*e, s.page))) { k->onClick(); if (*s.tab) k->onClick(); } else return 1;
        e->setSize (1280, 848);
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile (String (s.page) + "_" + String (s.preset) + ".png"); f.deleteFile(); FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
        // Zustand speichern und wieder laden muss identische Werte ergeben
        MemoryBlock mb; p.getStateInformation (mb); OsmiaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        for (auto& d : osmia::defs()) if (std::abs (p.state.getRawParameterValue (d.id)->load() - q.state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("STATE %s\n", d.id.c_str()); return 2; }
    }
    // Alle Werksklaenge laden, dann einen eigenen Klang samt Sample speichern und zuruecklesen
    {
        OsmiaProcessor p; for (int i = 0; i < 200; ++i) p.loadPreset (i);
        p.loadPreset (12); auto smp = std::make_shared<osmia::Sample>(); smp->name = "Probe"; smp->rate = 44100; for (int i = 0; i < 5000; ++i) smp->data.push_back (std::sin ((float) i * 0.05f)); p.setSample (smp);
        const auto n = String::fromUTF8 ("Selbsttest \xc3\xa4/1"); const auto f = OsmiaProcessor::userFile (n); if (! p.saveUser (n, "Pad") || ! f.existsAsFile()) { puts ("SPEICHERN"); return 3; }
        OsmiaProcessor q; q.state.getParameter ("vol")->setValueNotifyingHost (0.3f); const float vol = q.state.getRawParameterValue ("vol")->load();
        if (! q.loadUser (f) || q.getSample()->name != "Probe" || q.getSample()->data.size() != 5000 || std::abs (q.getSample()->data[777] - smp->data[777]) > 1e-3f || q.state.getRawParameterValue ("vol")->load() != vol) { puts ("LADEN"); return 4; }
        for (auto& d : osmia::defs()) if (d.id != "vol" && std::abs (p.state.getRawParameterValue (d.id)->load() - q.state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("WERT %s\n", d.id.c_str()); return 5; }
        std::unique_ptr<AudioProcessorEditor> e (q.createEditor()); auto* k = dynamic_cast<Button*> (find (*e, "sounds")); k->onClick(); e->setSize (1280, 848);
        for (int t : { 0, 1 }) { dynamic_cast<Button*> (find (*e, "cat" + String (t)))->onClick(); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("klaenge_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
        f.deleteFile(); q.loadPreset (1); if (q.getSample() != osmia::builtInSample()) { puts ("SAMPLE"); return 6; }
    }
    puts ("ok"); return 0;
}
