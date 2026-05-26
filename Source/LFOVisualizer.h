#pragma once
#include <JuceHeader.h>

// ---------------------------------------------------------------------------
// LFOVisualizer
//
// Draws an animated mini waveform for one LFO.
// The waveform scrolls left over time, giving a real-time oscilloscope feel.
// The current output value is shown as a dot on the right edge.
//
// Usage:
//   lfoViz.setLFOOutput(engine.getLFORawOutput(0));  // call from timer
// ---------------------------------------------------------------------------

class LFOVisualizer : public juce::Component
{
public:
    LFOVisualizer() = default;

    // Call once after construction (replaces the constructor argument)
    void setIndex(int i);

    // Push a new output sample [-1, 1] — call at ~30 Hz from a timer
    void pushSample(float value);

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    int lfoIndex = 0;

    // Ring buffer of recent output values for the scrolling display
    static constexpr int HISTORY = 128;
    std::array<float, HISTORY> history {};
    int writeIndex = 0;

    juce::Colour lineColour;
};
