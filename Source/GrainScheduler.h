#pragma once
#include <JuceHeader.h>
#include "GrainPool.h"

// ---------------------------------------------------------------------------
// GrainScheduler
//
// Decides *when* to fire a new grain and with what position/pan/pitch.
// It maintains a sample-accurate countdown timer. Every time the timer
// expires a new grain is requested from the pool.
//
// Key parameters (all set from the audio thread via setters):
//   density       — grains per second  [0.5, 200]
//   positionNorm  — read position in source [0, 1]  (can be LFO-modulated)
//   grainSizeSec  — grain duration in seconds [0.01, 2.0]
//   pitchRatio    — base pitch ratio (1.0 = original, set from MIDI)
//   panSpread     — max random stereo spread [0, 1]
//   jitter        — timing randomness [0, 1]
//   envelopeShape — forwarded to Grain
// ---------------------------------------------------------------------------

class GrainScheduler
{
public:
    GrainScheduler() = default;

    void prepare(double sampleRate);

    // Called every audio block. Fires grains into the pool as needed.
    void process(GrainPool& pool,
                 const juce::AudioBuffer<float>& source,
                 int numSamples);

    // --- Parameter setters (safe to call from audio thread) ---
    void setDensity      (float grainsPerSec)  noexcept { density       = grainsPerSec; }
    void setPosition     (float normPosition)  noexcept { positionNorm  = normPosition; }
    void setGrainSize    (float seconds)       noexcept { grainSizeSec  = seconds;      }
    void setPitchRatio   (float ratio)         noexcept { pitchRatio    = ratio;        }
    void setPanSpread    (float spread)        noexcept { panSpread     = spread;       }
    void setJitter       (float j)             noexcept { jitter        = j;            }
    void setEnvelope     (Grain::EnvelopeShape s) noexcept { envelope   = s;            }
    void setActive       (bool on)             noexcept { active        = on;           }

private:
    // Returns next inter-onset interval in samples, with optional jitter
    int nextInterOnset() noexcept;

    double sampleRate   = 44100.0;

    // Parameters
    float density      = 8.0f;    // grains/sec
    float positionNorm = 0.0f;    // 0..1 in source buffer
    float grainSizeSec = 0.1f;    // seconds
    float pitchRatio   = 1.0f;
    float panSpread    = 0.3f;
    float jitter       = 0.05f;
    bool  active       = false;
    Grain::EnvelopeShape envelope = Grain::EnvelopeShape::Hann;

    // Internal countdown (samples until next grain fires)
    int samplesUntilNextGrain = 0;

    juce::Random rng;
};
