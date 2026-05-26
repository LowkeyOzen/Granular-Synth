#pragma once
#include <JuceHeader.h>
#include <array>

// ---------------------------------------------------------------------------
// LFOEngine
//
// Manages 3 independent LFOs running on the audio thread.
// Each LFO produces a value in [-1, 1] that is scaled by its depth and
// added to the target parameter.
//
// Targets: Position, GrainSize, PanSpread  (extend as needed)
// Shapes:  Sine, Triangle, Sawtooth, SampleAndHold
//
// Usage:
//   lfoEngine.prepare(sampleRate);
//   lfoEngine.setRate(0, 2.0f);         // LFO 0 at 2 Hz
//   lfoEngine.setDepth(0, 0.3f);        // 30% depth
//   lfoEngine.setTarget(0, LFOTarget::Position);
//
//   // In processBlock:
//   lfoEngine.process(numSamples);
//   float posOffset = lfoEngine.getOutput(LFOTarget::Position);
// ---------------------------------------------------------------------------

enum class LFOShape  { Sine, Triangle, Sawtooth, SampleAndHold };
enum class LFOTarget { Position, GrainSize, PanSpread, None };

struct LFO
{
    LFOShape  shape  = LFOShape::Sine;
    LFOTarget target = LFOTarget::None;
    float rate       = 0.5f;   // Hz
    float depth      = 0.0f;   // 0..1
    float phase      = 0.0f;   // 0..1 internal accumulator
    float output     = 0.0f;   // current value in [-1, 1]
    float heldValue  = 0.0f;   // for S&H
};

class LFOEngine
{
public:
    static constexpr int NUM_LFOS = 3;

    void prepare(double sampleRate);

    // Advance all LFOs by numSamples, updating their output values.
    // Call once per processBlock before reading outputs.
    void process(int numSamples);

    // Returns the combined (summed + clamped) depth-scaled output
    // for a given target across all LFOs assigned to it.
    // Result is in [-1, 1].
    float getOutput(LFOTarget target) const noexcept;

    // --- Per-LFO setters ---
    void setShape (int lfoIndex, LFOShape  shape)  noexcept;
    void setTarget(int lfoIndex, LFOTarget target) noexcept;
    void setRate  (int lfoIndex, float hz)         noexcept;
    void setDepth (int lfoIndex, float depth)      noexcept;

    // Read current raw output of a single LFO (for visualiser)
    float getRawOutput(int lfoIndex) const noexcept;

private:
    float advanceLFO(LFO& lfo) noexcept;

    std::array<LFO, NUM_LFOS> lfos;
    double sampleRate   = 44100.0;
    double phasePerSample = 0.0;  // not used directly; computed per-LFO in process
};
