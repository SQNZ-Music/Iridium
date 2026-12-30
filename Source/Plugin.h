#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Speech.h"
#include "Patch.h"

// Findet die Samples eines Hardware-Patches nach Namen, egal in welchem Unterordner
struct SampleFinder
{
    void add (const juce::File& folder, bool deep = true);
    juce::File find (const juce::String& path) const;          // bei gleichen Namen gewinnt der Pfad mit den meisten gleichen Ordnern
    std::multimap<juce::String, juce::File> index;
};

// Ein zweites, inneres Exemplar traegt Layer 2. Host-Parameter und Automation gehoeren zu Layer 1.
class OsmiaProcessor : public juce::AudioProcessor, private juce::AudioProcessorListener
{
public:
    explicit OsmiaProcessor (OsmiaProcessor* owner = nullptr);
    ~OsmiaProcessor() override;
    void prepareToPlay (double rate, int) override;
    OsmiaProcessor& layer (int i) { return i && second ? *second : *this; }
    OsmiaProcessor& main() { return root ? *root : *this; }
    int layerMode() const { return (int) raw[osmia::pLyMode]->load(); }
    void keepLayers() { main().state.state.setProperty ("combo", false, nullptr); }      // ab jetzt tauscht Laden nur den gewaehlten Layer
    void copyLayer (bool swap);                                // Layer 1 nach 2, oder tauschen
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Osmia"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Osmia"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int index);
    // Eigene Klaenge: je Klang eine XML-Datei im Preset-Ordner des Benutzers, geladenes Sample inklusive
    static juce::File presetFolder();
    static juce::File userFile (const juce::String& name);
    bool saveUser (const juce::String& name, const juce::String& category);
    bool loadUser (const juce::File&);
    // Hardware-Patches (.qpat): umrechnen und als eigene Klaenge ablegen. report: was fehlt oder ersetzt wurde. Rueckgabe: angelegte Dateien
    static juce::StringArray patchNeeds (const juce::Array<juce::File>&, const SampleFinder&);      // Namen der Samples, die noch fehlen
    static juce::Array<juce::File> importPatches (const juce::Array<juce::File>&, const SampleFinder&, juce::StringArray& report);
    float loudness();                                          // lautester Moment eines Akkords in dB
    // Samples und eigene Wavetables, je Oszillator. Alles nur vom Message-Thread. Rueckgabe: Fehlertext oder leer.
    using Set = std::shared_ptr<const osmia::SampleSet>; using Table = std::shared_ptr<const osmia::UserTable>;
    juce::String importSamples (int o, const juce::Array<juce::File>&, bool add);
    juce::String importTable (int o, const juce::File&, bool analyse);
    juce::String importSpeech (int o, const juce::String& text, bool german);      // Text sprechen, stellt Travel und Keytrack passend ein
    void setSet (int o, Set); void setTable (int o, Table);
    Set getSet (int o) const { return sets[(size_t) o]; }
    Table getTable (int o) const { return tables[(size_t) o]; }
    std::atomic<juce::uint32> assets { 0 };                    // zaehlt mit, damit die Oberflaeche nachzieht

    // Kernel-Oszillatoren: 247 Werte je Oszillator, ausserhalb der Host-Parameter (automatisierbar sind die fuenf Makros)
    float kget (int o, int i) const { return kernel[(size_t) o][(size_t) i].load (std::memory_order_relaxed); }
    void kset (int o, int i, float v) { kernel[(size_t) o][(size_t) i].store (v, std::memory_order_relaxed); kver.fetch_add (1, std::memory_order_release); }
    void setPatch (int o, const osmia::KPatch&);
    osmia::KPatch getPatch (int o) const { osmia::KPatch p; for (int i = 0; i < osmia::kPatch; ++i) p[(size_t) i] = kget (o, i); return p; }
    void kernelEdited() { main().updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
    std::atomic<juce::uint32> kver { 1 }, setCount { 0 };      // setCount: ganze Vorlage oder neuer Klang, die Oberflaeche baut sich neu auf

    // Sequencer-Schritte und Komplex-Kurven, ebenfalls ausserhalb der Host-Parameter
    float pget (int i) const { return pattern[(size_t) i].load (std::memory_order_relaxed); }
    void pset (int i, float v) { pattern[(size_t) i].store (juce::jlimit (osmia::patLo (i), osmia::patHi (i), v), std::memory_order_relaxed); pver.fetch_add (1, std::memory_order_release); }
    void setPattern (const osmia::Pattern& p) { for (int i = 0; i < osmia::kPatN; ++i) pattern[(size_t) i].store (p[(size_t) i], std::memory_order_relaxed); pver.fetch_add (1, std::memory_order_release); }
    osmia::Pattern getPattern() const { osmia::Pattern p; for (int i = 0; i < osmia::kPatN; ++i) p[(size_t) i] = pget (i); return p; }
    std::atomic<juce::uint32> pver { 1 }; std::atomic<int> recStep { -1 };      // recStep: naechster Schritt der Aufnahme, -1 = aus

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keys;
    std::atomic<int> voices { 0 }; std::atomic<float> tempoNow { 120 }; std::atomic<bool> hostTempo { false };
    const osmia::Live& live() const { return engine.live; }
    double rate() const { return getSampleRate() > 0 ? getSampleRate() : 48000.0; }

private:
    OsmiaProcessor* root = nullptr; std::unique_ptr<OsmiaProcessor> second; bool layered = false; juce::AudioBuffer<float> aux; juce::MidiBuffer mid1, mid2; float gain[2][2] { { 1, 1 }, { 1, 1 } }; std::atomic<bool> hush { false }; juce::int8 sent[2][128];
    void part (juce::AudioBuffer<float>&, const juce::MidiBuffer&);      // ein Layer
    juce::ValueTree makeTree(); void readTree (juce::ValueTree);
    void putParam (const juce::String& id, float v); void leaveCombo();
    void takeLayer (const osmia::PatchLayer&, const SampleFinder&, juce::StringArray& report);
    void writeSound (juce::XmlElement&); void readSound (const juce::XmlElement&);
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureEnd (juce::AudioProcessor*, int) override { kernelEdited(); }
    void apply (const std::map<juce::String, float>&);
    std::array<std::array<std::atomic<float>, osmia::kPatch>, osmia::kOscs> kernel; juce::uint32 kseen = 0, pseen = 0; std::array<std::atomic<float>, osmia::kPatN> pattern;
    juce::ValueTree patternTree() const;
    void readPattern (const juce::ValueTree&);
    juce::ValueTree kernelTree() const;
    void readKernel (const juce::ValueTree&);
    juce::ValueTree assetTree() const;
    void readAssets (const juce::ValueTree& neu, const juce::ValueTree& alt, int altRoot);      // alt: ein Sample fuer alle, bis 0.10
    void midi (const juce::MidiMessage&);
    osmia::Engine engine;
    std::array<std::atomic<float>*, osmia::kParams> raw {};
    std::array<Set, osmia::kOscs> sets { osmia::builtInSet(), osmia::builtInSet(), osmia::builtInSet() }; std::array<Table, osmia::kOscs> tables;
    juce::SpinLock lock;
};
