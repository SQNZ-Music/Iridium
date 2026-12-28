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
        // Dateien wirklich schreiben und einlesen: fuenf Samples mit Notennamen, eine Wavetable, eine Aufnahme
        {
            const auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("osmia-test"); dir.deleteRecursively(); dir.createDirectory(); auto write = [&] (const String& n, int len, auto fn) { auto w = dir.getChildFile (n); AudioBuffer<float> b (1, len); for (int i = 0; i < len; ++i) b.setSample (0, i, fn (i)); WavAudioFormat fmt; auto os = std::make_unique<FileOutputStream> (w); std::unique_ptr<AudioFormatWriter> wr (fmt.createWriterFor (os.get(), 44100, 1, 16, {}, 0)); os.release(); wr->writeFromAudioSampleBuffer (b, 0, len); wr.reset(); return w; };
            Array<File> fs; int k = 0; for (int n : { 36, 48, 60, 72, 84 }) { const float hz = 440 * std::exp2 ((float) (n - 69) / 12); fs.add (write ("Probe_C" + String (1 + k++) + ".wav", 44100, [hz] (int i) { float v = 0; for (int q = 1; q < 8; ++q) v += std::sin (6.2831853f * std::fmod (hz * (float) q * (float) i / 44100, 1.0f)) / (float) q; return v * 0.4f * std::exp (-(float) i / 20000); })); }
            for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == "Random Pollen") break; }
            if (const auto t = p.importSamples (0, fs, false); t.isNotEmpty() || p.getSet (0)->z.size() != 5 || p.getSet (0)->z[1].root != 48 || p.getSet (0)->z[1].lo != 43 || p.getSet (0)->z[1].hi != 54) { puts ("IMPORT"); return 12; }
            press ("osc1"); auto shot = [&] (const String& n) { while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile (n + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }; press ("sub2"); shot ("samples_2"); press ("sub3"); shot ("samples_3"); press ("sub0"); shot ("samples_0");
            const auto wt = write ("Eigene Welle.wav", 2048 * 12, [] (int i) { const float x = (float) (i % 2048) / 2048; const int f = i / 2048; float v = 0; for (int q = 1; q < 2 + f * 3; ++q) v += std::sin (6.2831853f * x * (float) q) / (float) q; return v * 0.5f; });
            for (int t = 1; t < osmia::kFxTypes; ++t)
            {
                p.loadPreset (1); auto set = [&] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }; set ("fx1", (float) t); set ("fx2", 0); set ("fx3", 0); set ("cho", 0.5f); set ("dm", 0.6f); set ("dl_lk", 0); set ("dl_sy", 1); set ("dl_pp", 0); set ("eq_lg", 8); set ("eq_g1", -9); set ("eq_g2", 5); set ("arp", 1); set ("arp_pt", 9); set ("rm", 0.5f); set ("rv_pd", 0.1f);
                AudioBuffer<float> b (2, 512); for (int q = 0; q < 90; ++q) { MidiBuffer m; if (q == 0) for (int z : { 48, 55, 64 }) m.addEvent (MidiMessage::noteOn (1, z, 0.8f), 0); b.clear(); p.processBlock (b, m); } press ("fx"); press ("fxtab0"); shot ("fx_" + String (t)); if (t == 1) { press ("arp"); shot ("arp"); { set ("arp", 2); set ("sq_n", 16); const int mel[16] = { 0, 12, 7, 3, 0, 10, 7, -5, 0, 15, 12, 7, 3, 5, 7, 10 }; for (int k = 0; k < 16; ++k) { p.pset (osmia::sq (0, k), (float) mel[k]); p.pset (osmia::sq (3, k), k != 6 && k != 11); p.pset (osmia::sq (5, k), std::sin ((float) k)); } for (int q = 0; q < 60; ++q) { MidiBuffer m; if (q == 0) m.addEvent (MidiMessage::noteOn (1, 50, 0.8f), 0); b.clear(); p.processBlock (b, m); } press ("seq1"); shot ("seq_noten"); press ("seq5"); shot ("seq_param"); press ("lfo"); press ("lfotab1"); set ("kx_bl", 0.35f); p.pset (osmia::kxb (0, 2), 2); p.pset (osmia::kxb (0, 4), 0.8f); shot ("komplex"); press ("lfotab0"); press ("matrix"); shot ("matrix_neu"); press ("arp"); press ("seq0"); } press ("lfo"); shot ("lfo_neu"); press ("fx"); press ("fxtab5"); set ("fxrt", 3); set ("fx2", 5); set ("fx4", 7); shot ("fx_routing"); } press ("osc1");
            }
            p.loadPreset (1); if (p.importTable (0, wt, false).isNotEmpty() || p.getTable (0)->frames != 12 || (int) p.state.getRawParameterValue ("osc1_table")->load() != 8) { puts ("TABELLE"); return 13; } press ("osc1"); shot ("tabelle_0");
            if (p.importTable (0, fs[2], true).isNotEmpty() || p.getTable (0)->frames != 64) { puts ("ANALYSE"); return 14; } shot ("tabelle_1"); dir.deleteRecursively();
        }
        for (int q = 0; q < 300; ++q) { p.loadPreset (q); if (p.state.state["preset"].toString() == "Kernel Carillon") break; }
        press ("osc1");
        for (int t : { 0, 3, 7 }) { press ("ktab" + String (t)); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("kernel_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
    }
    // Alle Werksklaenge laden, dann einen eigenen Klang samt Sample speichern und zuruecklesen
    {
        OsmiaProcessor p; for (int i = 0; i < 300; ++i) p.loadPreset (i);
        p.loadPreset (12); auto smp = std::make_shared<osmia::Sample>(); smp->name = "Probe"; smp->rate = 44100; for (int i = 0; i < 5000; ++i) smp->data.push_back (std::sin ((float) i * 0.05f)); { auto st = std::make_shared<osmia::SampleSet>(); osmia::Zone z; z.s = smp; z.root = 62; z.hi = 80; z.vlo = 20; z.lb = 900; z.la = 100; st->z = { z, z }; st->z[1].lo = 81; st->z[1].hi = 127; p.setSet (0, st); p.setSet (2, st); std::vector<float> w (2048 * 5); for (size_t i = 0; i < w.size(); ++i) w[i] = std::sin ((float) (i % 2048) * 6.2831853f / 2048 * (float) (1 + i / 2048)); p.setTable (1, osmia::UserTable::make ("Eigen", w)); } p.setPatch (1, osmia::templatePatch (4)); p.pset (osmia::sq (osmia::qPitch, 5), -7); p.pset (osmia::kxb (1, 3), 2); p.pset (osmia::sq (osmia::qParam + 7, 63), 0.25f); p.kset (1, osmia::kern (3, osmia::kRat), 9.5f); p.kset (1, osmia::kmac (4, 5, 0), 17);
        const auto n = String::fromUTF8 ("Selbsttest \xc3\xa4/1"); const auto f = OsmiaProcessor::userFile (n); if (! p.saveUser (n, "Pad") || ! f.existsAsFile()) { puts ("SPEICHERN"); return 3; }
        OsmiaProcessor q; q.state.getParameter ("vol")->setValueNotifyingHost (0.3f); const float vol = q.state.getRawParameterValue ("vol")->load();
        if (! q.loadUser (f) || q.getSet (0)->z.size() != 2 || q.getSet (2) != q.getSet (0) || q.getSet (1) != osmia::builtInSet() || q.getSet (0)->z[0].root != 62 || q.getSet (0)->z[0].vlo != 20 || q.getSet (0)->z[1].lo != 81 || q.getSet (0)->z[0].lb != 900 || q.getSet (0)->z[0].s->name != "Probe" || q.getSet (0)->z[0].s->data.size() != 5000 || std::abs (q.getSet (0)->z[0].s->data[777] - smp->data[777]) > 1e-3f || q.getTable (1) == nullptr || q.getTable (1)->frames != 5 || q.getTable (0) != nullptr || q.state.getRawParameterValue ("vol")->load() != vol) { puts ("LADEN"); return 4; }
        for (auto& d : osmia::defs()) if (d.id != "vol" && std::abs (p.state.getRawParameterValue (d.id)->load() - q.state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("WERT %s\n", d.id.c_str()); return 5; }
        MemoryBlock mb; p.getStateInformation (mb); OsmiaProcessor z; z.setStateInformation (mb.getData(), (int) mb.getSize());
        if (z.getSet (2) != z.getSet (0) || z.getSet (0)->z.size() != 2 || z.getTable (1) == nullptr || std::abs (z.getTable (1)->raw[3000] - p.getTable (1)->raw[3000]) > 1e-3f) { puts ("ZUSTAND"); return 10; }
        for (int o = 0; o < 3; ++o) if (p.getPatch (o) != q.getPatch (o) || p.getPatch (o) != z.getPatch (o) || p.getPattern() != q.getPattern() || p.getPattern() != z.getPattern()) { puts ("KERNEL"); return 7; }
        std::unique_ptr<AudioProcessorEditor> e (q.createEditor()); auto* k = dynamic_cast<Button*> (find (*e, "sounds")); k->onClick(); e->setSize (1280, 848);
        for (int t : { 0, 1 }) { dynamic_cast<Button*> (find (*e, "cat" + String (t)))->onClick(); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); auto o = out.getChildFile ("klaenge_" + String (t) + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); }
        {   // Klang aus 0.7: ohne KERNEL-Eintrag, alte Reglerwerte
            auto x = parseXML (f); x->deleteAllChildElementsWithTagName ("KERNEL"); for (auto* c : x->getChildIterator()) { const auto id = c->getStringAttribute ("id"); if (id == "osc1_mode") c->setAttribute ("v", 4); if (id == "osc1_m0") c->setAttribute ("v", 0.5); if (id == "osc1_m1") c->setAttribute ("v", 0.4); }
            XmlElement alt (*x); for (int i = alt.getNumChildElements(); --i >= 0;) if (alt.getChildElement (i)->getStringAttribute ("id") == "osc3_rst") alt.removeChildElement (alt.getChildElement (i), true); else if (alt.getChildElement (i)->getStringAttribute ("id") == "osc3_m1") alt.getChildElement (i)->setAttribute ("v", 0.0);
            alt.writeTo (f); { OsmiaProcessor b; if (! b.loadUser (f) || b.state.getRawParameterValue ("osc3_rst")->load() < 0.5f) { puts ("PHASE"); return 9; } }
            {   // bis 0.10: ein Sample fuer alle Oszillatoren, Grundton als Parameter
                XmlElement u (*x); u.deleteAllChildElementsWithTagName ("ASSETS"); auto* c = u.createNewChildElement ("SAMPLE"); c->setAttribute ("name", "Frueher"); c->setAttribute ("rate", 44100); MemoryBlock mb (4000); mb.fillWith (17); c->setAttribute ("data", mb.toBase64Encoding()); auto* e2 = u.createNewChildElement ("P"); e2->setAttribute ("id", "root"); e2->setAttribute ("v", 60);
                u.writeTo (f); OsmiaProcessor b; if (! b.loadUser (f) || b.getSet (1)->z[0].s->name != "Frueher" || b.getSet (1)->z[0].root != 60 || b.getSet (1)->z[0].s->data.size() != 2000) { puts ("SAMPLEALT"); return 11; }
            }
            x->writeTo (f); OsmiaProcessor a; if (! a.loadUser (f) || (int) a.kget (0, osmia::kTpl) != 2 || std::abs (a.kget (0, osmia::kern (1, osmia::kRat)) - 3) > 0.01f || std::abs (a.state.getRawParameterValue ("osc1_m0")->load() - 0.179f) > 0.002f) { puts ("ALT"); return 8; }
        }
        {   // Aufnahme: drei Tasten fuellen drei Schritte
            OsmiaProcessor w; w.setPlayConfigDetails (0, 2, 48000, 512); w.prepareToPlay (48000, 512); w.recStep = 0; AudioBuffer<float> b (2, 512); for (int k : { 62, 55, 67 }) { MidiBuffer m; m.addEvent (MidiMessage::noteOn (1, k, 0.5f), 0); b.clear(); w.processBlock (b, m); } if (w.pget (0) != 2 || w.pget (1) != -5 || w.pget (2) != 7 || w.recStep != 3) { puts ("AUFNAHME"); return 15; }
        }
        {   // Zwei Layer: Aufteilung, Transponierung, Speichern, Zustand, keine haengenden Noten
            OsmiaProcessor w; w.setPlayConfigDetails (0, 2, 48000, 512); w.prepareToPlay (48000, 512); auto set = [&] (OsmiaProcessor& o, const char* id, float v) { auto* q2 = o.state.getParameter (id); q2->setValueNotifyingHost (q2->convertTo0to1 (v)); };
            auto& l2 = w.layer (1); w.loadPreset (12); l2.loadPreset (40); for (auto* o : { &w, &l2 }) { set (*o, "arp", 0); set (*o, "env0_r", 0.01f); set (*o, "voice", 0); } AudioBuffer<float> b (2, 512); auto go = [&] (std::vector<std::pair<int, bool>> ev, int blocks) { float pk = 0; for (int i = 0; i < blocks; ++i) { MidiBuffer m; if (i == 0) for (auto [k, on] : ev) m.addEvent (on ? MidiMessage::noteOn (1, k, 0.9f) : MidiMessage::noteOff (1, k), 0); b.clear(); w.processBlock (b, m); pk = jmax (pk, b.getMagnitude (0, 512)); } return pk; };
            set (w, "ly_mode", 2); go ({ { 48, true } }, 6); if (w.voices != 1 || l2.voices != 0) { puts ("SPLIT1"); return 16; } go ({ { 72, true }, { 76, true } }, 6); if (w.voices != 1 || l2.voices != 2) { puts ("SPLIT2"); return 16; }
            set (w, "ly_tr2", 12); set (w, "ly_lo2", 90); go ({ { 48, false }, { 72, false }, { 76, false } }, 150); if (w.voices != 0 || l2.voices != 0) { printf ("HAENGT %d %d\n", w.voices.load(), l2.voices.load()); return 17; }
            set (w, "ly_mode", 1); set (w, "ly_vc2", 2); if (const float pk = go ({ { 60, true }, { 64, true }, { 67, true } }, 40); pk > 1.0f || pk < 0.02f || w.voices != 3 || l2.voices != 2) { printf ("LAYER %g %d %d\n", pk, w.voices.load(), l2.voices.load()); return 18; }
            MemoryBlock mb2; w.getStateInformation (mb2); OsmiaProcessor y; y.setStateInformation (mb2.getData(), (int) mb2.getSize()); const auto f2 = OsmiaProcessor::userFile ("Selbsttest Layer"); if (! l2.saveUser ("Selbsttest Layer", "Pad")) return 19; OsmiaProcessor x2; if (! x2.loadUser (f2)) return 19; f2.deleteFile();
            for (auto* o : { &y, &x2 }) for (int k : { 0, 1 }) for (auto& d : osmia::defs()) if (d.id != "vol" && (k == 0 || d.id.rfind ("ly_", 0) != 0) && std::abs (o->layer (k).state.getRawParameterValue (d.id)->load() - w.layer (k).state.getRawParameterValue (d.id)->load()) > 1e-3f * (d.hi - d.lo)) { printf ("LAYERWERT %d %s\n", k, d.id.c_str()); return 20; }
            const float a1 = w.state.getRawParameterValue ("cut1")->load(), a2 = l2.state.getRawParameterValue ("cut1")->load(); w.copyLayer (true); if (std::abs (w.state.getRawParameterValue ("cut1")->load() - a2) > 1 || std::abs (l2.state.getRawParameterValue ("cut1")->load() - a1) > 1 || w.layerMode() != 1) { puts ("TAUSCH"); return 21; }
            set (w, "ly_mode", 0); go ({}, 4); if (w.voices != 0 || l2.voices != 0) { puts ("SINGLE"); return 22; } if (go ({ { 60, true } }, 20) < 0.005f || l2.voices != 0) { puts ("SINGLE2"); return 22; }
            set (w, "ly_mode", 2); set (w, "ly_lo2", 55); set (w, "ly_hi1", 59); go ({ { 45, true }, { 57, true }, { 72, true } }, 30); std::unique_ptr<AudioProcessorEditor> e2 (w.createEditor()); e2->setSize (1280, 848); auto wait = [] { while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} }; auto press = [&] (const String& id) { if (auto* bb = dynamic_cast<Button*> (find (*e2, id))) bb->onClick(); wait(); }; auto shot = [&] (const String& nm) { auto img = e2->createComponentSnapshot (e2->getLocalBounds(), true, 1.0f); auto o = out.getChildFile (nm + ".png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (img, os); };
            for (int k = 0; k < (int) 300; ++k) { w.loadPreset (k); if (w.state.state["preset"].toString() == "Bass and Keys") break; } go ({ { 45, false }, { 57, false }, { 72, false }, { 60, false } }, 600); if (w.layerMode() != 2 || go ({ { 40, true } }, 20) < 0.01f || go ({ { 70, true } }, 20) < 0.01f || l2.voices != 1) { puts ("DOPPEL"); return 23; }
            w.loadPreset (3); if (w.layerMode() != 0) { puts ("DOPPEL2"); return 23; } for (int k = 0; k < 300; ++k) { w.loadPreset (k); if (w.state.state["preset"].toString() == "Bass and Keys") break; } w.keepLayers(); w.loadPreset (3); if (w.layerMode() != 2 || l2.state.state["preset"].toString() != "Bass and Keys") { puts ("DOPPEL3"); return 23; }
            for (int k = 196; k < 206; ++k) { w.loadPreset (k); if (w.layerMode() == 0) continue; go ({}, 400); const float pk = go ({ { 48, true }, { 55, true }, { 60, true }, { 64, true } }, 300); go ({ { 48, false }, { 55, false }, { 60, false }, { 64, false } }, 1); printf ("%s %.1f dB, Stimmen %d+%d\n", w.state.state["preset"].toString().toRawUTF8(), Decibels::gainToDecibels (pk), w.voices.load(), l2.voices.load()); if (pk < 0.03f) return 24; }
            for (int k = 0; k < 300; ++k) { w.loadPreset (k); if (w.state.state["preset"].toString() == "Bass and Keys") break; }
            press ("layer"); shot ("layer_1"); press ("layer2"); Thread::sleep (80); wait(); shot ("layer_2"); press ("osc1"); shot ("layer_osc");
        }
        f.deleteFile(); q.loadPreset (1); if (q.getSet (0) != osmia::builtInSet() || q.getTable (1) != nullptr) { puts ("SAMPLE"); return 6; }
    }
    puts ("ok"); return 0;
}
