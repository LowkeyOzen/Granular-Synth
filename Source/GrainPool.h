#pragma once
#include "Grain.h"
#include <array>

// ---------------------------------------------------------------------------
// GrainPool
//
// A fixed-size pool of Grain objects. Avoids any dynamic allocation on the
// audio thread. The pool is simply a flat array; activateNext() finds the
// first inactive slot in O(N) — fast enough for N=64.
//
// 64 simultaneous grains is enough for dense clouds (density ~50 grains/sec,
// grain size ~500ms → ~25 grains alive at once, headroom for peaks).
// Increase MAX_GRAINS if you need denser textures.
// ---------------------------------------------------------------------------

class GrainPool
{
public:
    static constexpr int MAX_GRAINS = 64;

    GrainPool() = default;

    // Attempt to activate the next free grain with the given parameters.
    // Returns true if a free slot was found, false if the pool is exhausted.
    bool activateNext(const juce::AudioBuffer<float>& source,
                      int   startSample,
                      int   durationSamples,
                      float pitchRatio,
                      float pan,
                      Grain::EnvelopeShape envelope);

    // Mix all active grains into outputBuffer.
    // Called once per audio block.
    void process(juce::AudioBuffer<float>& outputBuffer,
                 int startSample,
                 int numSamples);

    // Diagnostic: how many grains are currently alive?
    int activeGrainCount() const noexcept;

private:
    std::array<Grain, MAX_GRAINS> grains;
};
