#pragma once
#include <JuceHeader.h>

// ---------------------------------------------------------------------------
// Grain
//
// Represents a single audio grain. A grain reads a short window of samples
// from a shared source buffer, applies an amplitude envelope, and produces
// stereo output at an arbitrary pitch ratio and pan position.
//
// Lifecycle:
//   1. GrainPool calls activate() to arm the grain with its parameters.
//   2. process() is called each audio block until isFinished() returns true.
//   3. GrainPool marks the slot as free and reuses it.
//
// All methods are called on the audio thread — no allocations, no locks.
// ---------------------------------------------------------------------------

class Grain
{
public:
    // Envelope shapes applied across the grain duration
    enum class EnvelopeShape { Hann, Trapezoid, Gaussian, Triangular };

    Grain() = default;

    // Arm this grain with a full parameter set.
    // sourceBuffer  — the loaded sample (shared, read-only)
    // startSample   — read head start position in the source
    // durationSamples — total grain length in samples
    // pitchRatio    — resampling ratio (1.0 = original pitch)
    // pan           — stereo position [-1, 1]
    // envelopeShape — amplitude window shape
    void activate(const juce::AudioBuffer<float>& sourceBuffer,
                  int    startSample,
                  int    durationSamples,
                  float  pitchRatio,
                  float  pan,
                  EnvelopeShape envelopeShape);

    // Write this grain's contribution into outputBuffer (additive mix).
    // startSample / numSamples refer to the output buffer's range.
    void process(juce::AudioBuffer<float>& outputBuffer,
                 int startSample,
                 int numSamples);

    bool isActive()   const noexcept { return active; }
    bool isFinished() const noexcept { return !active; }

private:
    // Compute the envelope amplitude at normalised position t in [0, 1]
    float envelope(float t) const noexcept;

    // Linear interpolation into the source buffer at a fractional index
    float interpolate(int channel, float index) const noexcept;

    // --- State set on activate() ---
    const juce::AudioBuffer<float>* source = nullptr;
    int   sourceNumSamples  = 0;
    int   sourceNumChannels = 0;
    int   grainStartSample  = 0;
    int   grainDuration     = 0;

    float pitchRatio   = 1.0f;
    float panLeft      = 1.0f;   // pre-computed L/R gains from pan
    float panRight     = 1.0f;
    EnvelopeShape shape = EnvelopeShape::Hann;

    // --- Running state ---
    float readHead = 0.0f;   // fractional position into source
    int   samplesRendered = 0;
    bool  active = false;
};
