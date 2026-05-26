#pragma once
#include <JuceHeader.h>
#include "GranularEngine.h"

// ---------------------------------------------------------------------------
// Parameter IDs — single source of truth used by Processor and Editor
// ---------------------------------------------------------------------------
namespace ParamID
{
    inline constexpr const char* Position = "position";
    inline constexpr const char* GrainSize = "grainSize"; // Fixed typo
    inline constexpr const char* Density = "density";   // Fixed typo
    inline constexpr const char* PanSpread = "panSpread";
    inline constexpr const char* Jitter = "jitter";
    inline constexpr const char* MasterGain = "masterGain";
    inline constexpr const char* Envelope = "envelope";    // 0-3 → enum
    inline constexpr const char* FreeRun = "freeRun";     // 0 = MIDI-gated, 1 = free-run

    // LFO 0
    inline constexpr const char* LFO0Rate = "lfo0Rate";
    inline constexpr const char* LFO0Depth = "lfo0Depth";
    inline constexpr const char* LFO0Shape = "lfo0Shape";   // 0-3
    inline constexpr const char* LFO0Target = "lfo0Target";  // 0-3

    // LFO 1
    inline constexpr const char* LFO1Rate = "lfo1Rate";
    inline constexpr const char* LFO1Depth = "lfo1Depth";
    inline constexpr const char* LFO1Shape = "lfo1Shape";
    inline constexpr const char* LFO1Target = "lfo1Target";

    // LFO 2
    inline constexpr const char* LFO2Rate = "lfo2Rate";
    inline constexpr const char* LFO2Depth = "lfo2Depth";
    inline constexpr const char* LFO2Shape = "lfo2Shape";
    inline constexpr const char* LFO2Target = "lfo2Target";
}

// ---------------------------------------------------------------------------
// PluginProcessor
// ---------------------------------------------------------------------------
class GranularSynthProcessor : public juce::AudioProcessor
{
public:
    GranularSynthProcessor();
    ~GranularSynthProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    // Fixed typo: procesBlock -> processBlock
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    // Fixed typo: overriude -> override
    bool hasEditor() const override { return true; }

    // Fixed typo: jJuc::String -> juce::String
    const juce::String getName() const override { return "GranularSynth"; }
    bool acceptsMidi()  const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int  getNumPrograms()    override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& dest) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    GranularEngine& getEngine() { return engine; }

    void loadFile(const juce::File& file) { engine.loadFile(file); }

private:
    juce::AudioProcessorValueTreeState apvts;
    GranularEngine engine;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateEngineParameters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GranularSynthProcessor)
};