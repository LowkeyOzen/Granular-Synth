#pragma once
#include <JuceHeader.h>
#include "GrainPool.h"
#include "GrainScheduler.h"
#include "LFOEngine.h"

// ---------------------------------------------------------------------------
// GranularEngine
//
// The top-level DSP object. Owned by PluginProcessor.
// Coordinates the GrainPool, GrainScheduler, and LFOEngine.
//
// Parameter flow:
//   PluginProcessor reads APVTS → calls setters on GranularEngine each block
//   GranularEngine applies LFO modulation on top of base values
//   GranularEngine passes modulated values to GrainScheduler
//
// Thread safety:
//   All setters and process() must be called from the audio thread only.
//   Use AudioProcessorValueTreeState::Listener or getRawParameterValue()
//   in processBlock to feed parameters safely.
// ---------------------------------------------------------------------------

class GranularEngine
{
public:
    GranularEngine() = default;

    // Call from prepareToPlay
    void prepare(double sampleRate, int samplesPerBlock);

    // Call from processBlock — writes into outputBuffer additively
    void process(juce::AudioBuffer<float>& outputBuffer,
                 juce::MidiBuffer& midiMessages);

    // Load a new audio file (call from message thread, swaps atomically)
    void loadFile(const juce::File& file);

    // --- Base parameter setters (call from audio thread each block) ---
    void setPosition    (float normPos)          noexcept;
    void setGrainSize   (float seconds)          noexcept;
    void setDensity     (float grainsPerSec)     noexcept;
    void setPanSpread   (float spread)           noexcept;
    void setJitter      (float jitter)           noexcept;
    void setMasterGain  (float gain)             noexcept { masterGain = gain; }
    void setEnvelope    (Grain::EnvelopeShape s) noexcept;

    void setFreeRun(bool on) noexcept { freeRun = on; }

    // LFO configuration — forwarded to LFOEngine
    void setLFORate  (int idx, float hz)          noexcept { lfoEngine.setRate(idx, hz);    }
    void setLFODepth (int idx, float depth)       noexcept { lfoEngine.setDepth(idx, depth);}
    void setLFOShape (int idx, LFOShape shape)    noexcept { lfoEngine.setShape(idx, shape);}
    void setLFOTarget(int idx, LFOTarget target)  noexcept { lfoEngine.setTarget(idx, target);}

    // Read LFO output for the visualiser (audio thread or timer callback)
    float getLFORawOutput(int idx) const noexcept { return lfoEngine.getRawOutput(idx); }

    // Read the current source buffer (for WaveformDisplay)
    const juce::AudioBuffer<float>& getSourceBuffer() const noexcept { return sourceBuffer; }
    bool hasFile() const noexcept { return sourceBuffer.getNumSamples() > 0; }

    // Current scan position in [0,1] — for the waveform overlay
    float getCurrentPosition() const noexcept { return currentPosition; }

private:
    // Handle MIDI note-on / note-off inside processBlock
    void handleMidi(const juce::MidiBuffer& midi, int blockSize);

    // --- Sub-systems ---
    GrainPool       grainPool;
    GrainScheduler  scheduler;
    LFOEngine       lfoEngine;

    // --- Source audio ---
    juce::AudioBuffer<float>    sourceBuffer;
    juce::AudioFormatManager    formatManager;

    // --- Base parameters (before LFO modulation) ---
    float basePosition  = 0.0f;
    float baseGrainSize = 0.1f;
    float baseDensity   = 8.0f;
    float basePanSpread = 0.3f;
    float baseJitter    = 0.05f;
    float masterGain    = 0.8f;
    float currentPosition = 0.0f;   // after LFO applied

    // --- MIDI state ---
    float midiPitchRatio = 1.0f;    // from most recent note-on
    bool  noteIsHeld     = false;
    bool freeRun = true;

    double sampleRate = 44100.0;
};
