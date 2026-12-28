// Spielt Presets offline ab und speichert jede Display-Seite als Bild.
#include "../Source/Plugin.h"
using namespace juce;
namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool); }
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
        if (String (s.page) == "osc1") if (auto* k = dynamic_cast<Button*> (find (*e, "sub1"))) { k->onClick(); while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} e->setSize (1280, 848); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("timbre_" + String (s.preset) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); if (auto* z = dynamic_cast<Button*> (find (*e, "sub0"))) { z->onClick(); while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} } }
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile (String (s.page) + "_" + String (s.preset) + ".png"); f.deleteFile(); FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
        // Zustand speichern und wieder laden muss identische Werte ergeben
        MemoryBlock mb; p.getStateInformation (mb); OsmiaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        for (auto& d : osmia::defs()) if (std::abs (p.state.getRawParameterValue (d.id)->load() - q.state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("STATE %s\n", d.id.c_str()); return 2; }
    }
    // Kernel-Seiten zeichnen
    {
        OsmiaProcessor p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); int i = 0; for (; i < 300; ++i) { p.loadPreset (i); if (p.state.state["preset"].toString() == "Kernel Carillon") break; }
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (1280, 848); auto press = [&] (const String& id) { if (auto* b = dynamic_cast<Button*> (find (*e, id))) b->onClick(); while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} };
        for (int t : { 0, 1 })
        {
            for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == (t ? "Ring Stepper" : "Wave Three")) break; }
            if (t == 0) press ("filter"); else press ("filter"); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("modell_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os);
        }
        for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == "Kernel Carillon") break; }
        for (auto* n : { "Formant Prism", "Endless Table", "Random Pollen", "Square Chime", "Four Lane Chord" })
        {
            for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == n) break; } AudioBuffer<float> b (2, 512); for (int k = 0; k < 120; ++k) { MidiBuffer m; if (k == 0) for (int z : { 48, 55, 64 }) m.addEvent (MidiMessage::noteOn (1, z, 0.8f), 0); b.clear(); p.processBlock (b, m); }
            press ("osc1"); for (int t : { 0, 1 }) { press ("sub" + String (t)); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile (String (n).replaceCharacter (' ', '_') + "_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
        }
        for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == "Kernel Carillon") break; }
        press ("osc1");
        for (int t : { 0, 3, 7 }) { press ("ktab" + String (t)); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("kernel_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
    }
    // Alle Werksklaenge laden, dann einen eigenen Klang samt Sample speichern und zuruecklesen
    {
        OsmiaProcessor p; for (int i = 0; i < 300; ++i) p.loadPreset (i);
        p.loadPreset (12); auto smp = std::make_shared<osmia::Sample>(); smp->name = "Probe"; smp->rate = 44100; for (int i = 0; i < 5000; ++i) smp->data.push_back (std::sin ((float) i * 0.05f)); p.setSample (smp); p.setPatch (1, osmia::templatePatch (4)); p.kset (1, osmia::kern (3, osmia::kRat), 9.5f); p.kset (1, osmia::kmac (4, 5, 0), 17);
        const auto n = String::fromUTF8 ("Selbsttest \xc3\xa4/1"); const auto f = OsmiaProcessor::userFile (n); if (! p.saveUser (n, "Pad") || ! f.existsAsFile()) { puts ("SPEICHERN"); return 3; }
        OsmiaProcessor q; q.state.getParameter ("vol")->setValueNotifyingHost (0.3f); const float vol = q.state.getRawParameterValue ("vol")->load();
        if (! q.loadUser (f) || q.getSample()->name != "Probe" || q.getSample()->data.size() != 5000 || std::abs (q.getSample()->data[777] - smp->data[777]) > 1e-3f || q.state.getRawParameterValue ("vol")->load() != vol) { puts ("LADEN"); return 4; }
        for (auto& d : osmia::defs()) if (d.id != "vol" && std::abs (p.state.getRawParameterValue (d.id)->load() - q.state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("WERT %s\n", d.id.c_str()); return 5; }
        MemoryBlock mb; p.getStateInformation (mb); OsmiaProcessor z; z.setStateInformation (mb.getData(), (int) mb.getSize());
        for (int o = 0; o < 3; ++o) if (p.getPatch (o) != q.getPatch (o) || p.getPatch (o) != z.getPatch (o)) { puts ("KERNEL"); return 7; }
        std::unique_ptr<AudioProcessorEditor> e (q.createEditor()); auto* k = dynamic_cast<Button*> (find (*e, "sounds")); k->onClick(); e->setSize (1280, 848);
        for (int t : { 0, 1 }) { dynamic_cast<Button*> (find (*e, "cat" + String (t)))->onClick(); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("klaenge_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
        {   // Klang aus 0.7: ohne KERNEL-Eintrag, alte Reglerwerte
            auto x = parseXML (f); x->deleteAllChildElementsWithTagName ("KERNEL"); for (auto* c : x->getChildIterator()) { const auto id = c->getStringAttribute ("id"); if (id == "osc1_mode") c->setAttribute ("v", 4); if (id == "osc1_m0") c->setAttribute ("v", 0.5); if (id == "osc1_m1") c->setAttribute ("v", 0.4); }
            XmlElement alt (*x); for (int i = alt.getNumChildElements(); --i >= 0;) if (alt.getChildElement (i)->getStringAttribute ("id") == "osc3_rst") alt.removeChildElement (alt.getChildElement (i), true); else if (alt.getChildElement (i)->getStringAttribute ("id") == "osc3_m1") alt.getChildElement (i)->setAttribute ("v", 0.0);
            alt.writeTo (f); { OsmiaProcessor b; if (! b.loadUser (f) || b.state.getRawParameterValue ("osc3_rst")->load() < 0.5f) { puts ("PHASE"); return 9; } }
            x->writeTo (f); OsmiaProcessor a; if (! a.loadUser (f) || (int) a.kget (0, osmia::kTpl) != 2 || std::abs (a.kget (0, osmia::kern (1, osmia::kRat)) - 3) > 0.01f || std::abs (a.state.getRawParameterValue ("osc1_m0")->load() - 0.179f) > 0.002f) { puts ("ALT"); return 8; }
        }
        f.deleteFile(); q.loadPreset (1); if (q.getSample() != osmia::builtInSample()) { puts ("SAMPLE"); return 6; }
    }
    puts ("ok"); return 0;
}
