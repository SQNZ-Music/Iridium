#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class OsmiaProcessor : public juce::AudioProcessor
{
public:
    OsmiaProcessor();
    void prepareToPlay (double rate, int) override { engine.prepare (rate); }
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
    bool loadSample (const juce::File&);                 // nur vom Message-Thread
    void setSample (std::shared_ptr<const osmia::Sample>);
    std::shared_ptr<const osmia::Sample> getSample() const { return sample; }

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keys;
    std::atomic<int> voices { 0 };
    const osmia::Live& live() const { return engine.live; }
    double rate() const { return getSampleRate() > 0 ? getSampleRate() : 48000.0; }

private:
    void apply (const std::map<juce::String, float>&);
    juce::ValueTree sampleTree() const;
    void readSample (const juce::ValueTree&);
    void midi (const juce::MidiMessage&);
    osmia::Engine engine;
    std::array<std::atomic<float>*, osmia::kParams> raw {};
    std::shared_ptr<const osmia::Sample> sample = osmia::builtInSample();
    juce::SpinLock lock;
};
