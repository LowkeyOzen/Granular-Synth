#include "Grain.h"

// ---------------------------------------------------------------------------
// activate
// ---------------------------------------------------------------------------
void Grain::activate(const juce::AudioBuffer<float>& sourceBuffer,
                     int    startSample,
                     int    durationSamples,
                     float  pitchRatio_,
                     float  pan,
                     EnvelopeShape envelopeShape)
{
    source            = &sourceBuffer;
    sourceNumSamples  = sourceBuffer.getNumSamples();
    sourceNumChannels = sourceBuffer.getNumChannels();
    grainStartSample  = startSample;
    grainDuration     = durationSamples;
    pitchRatio        = pitchRatio_;
    shape             = envelopeShape;

    // Equal-power panning (constant-power law)
    // pan in [-1, 1] → angle in [0, pi/2]
    const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    panLeft  = std::cos(angle);
    panRight = std::sin(angle);

    // Start the read head at the requested source position
    readHead      = static_cast<float>(grainStartSample);
    samplesRendered = 0;
    active        = true;
}

// ---------------------------------------------------------------------------
// process — additive mix into outputBuffer
// ---------------------------------------------------------------------------
void Grain::process(juce::AudioBuffer<float>& outputBuffer,
                    int startSample,
                    int numSamples)
{
    if (!active || source == nullptr) return;

    float* outL = outputBuffer.getWritePointer(0, startSample);
    float* outR = outputBuffer.getWritePointer(
        outputBuffer.getNumChannels() > 1 ? 1 : 0, startSample);

    for (int i = 0; i < numSamples; ++i)
    {
        if (samplesRendered >= grainDuration)
        {
            active = false;
            break;
        }

        // Normalised position [0, 1) within this grain
        const float t = static_cast<float>(samplesRendered) /
                        static_cast<float>(grainDuration);

        const float env = envelope(t);

        // Read from source — mono-fold if source is mono, else read L+R
        float sampleL = interpolate(0, readHead) * env;
        float sampleR = (sourceNumChannels > 1)
                      ? interpolate(1, readHead) * env
                      : sampleL;

        outL[i] += sampleL * panLeft;
        outR[i] += sampleR * panRight;

        readHead += pitchRatio;

        // Wrap read head if it goes past the end of the source
        if (readHead >= static_cast<float>(sourceNumSamples))
            readHead -= static_cast<float>(sourceNumSamples);

        ++samplesRendered;
    }

    if (samplesRendered >= grainDuration)
        active = false;
}

// ---------------------------------------------------------------------------
// envelope — amplitude window at normalised position t in [0, 1]
// ---------------------------------------------------------------------------
float Grain::envelope(float t) const noexcept
{
    switch (shape)
    {
        case EnvelopeShape::Hann:
            // Raised cosine — the gold standard for granular synthesis
            return 0.5f * (1.0f - std::cos(juce::MathConstants<float>::twoPi * t));

        case EnvelopeShape::Triangular:
            // Simple tent shape
            return (t < 0.5f) ? (2.0f * t) : (2.0f * (1.0f - t));

        case EnvelopeShape::Trapezoid:
        {
            // 10% fade-in / 10% fade-out, flat in the middle
            constexpr float ramp = 0.1f;
            if (t < ramp)        return t / ramp;
            if (t > 1.0f - ramp) return (1.0f - t) / ramp;
            return 1.0f;
        }

        case EnvelopeShape::Gaussian:
        {
            // Gaussian bell centred at 0.5
            constexpr float sigma = 0.2f;
            const float x = t - 0.5f;
            return std::exp(-(x * x) / (2.0f * sigma * sigma));
        }

        default:
            return 1.0f;
    }
}

// ---------------------------------------------------------------------------
// interpolate — linear interpolation at a fractional index
// ---------------------------------------------------------------------------
float Grain::interpolate(int channel, float index) const noexcept
{
    if (source == nullptr) return 0.0f;

    const int   i0 = static_cast<int>(index);
    const float frac = index - static_cast<float>(i0);
    const int   i1 = i0 + 1;

    const float* data = source->getReadPointer(channel);
    const float s0 = (i0 >= 0 && i0 < sourceNumSamples) ? data[i0] : 0.0f;
    const float s1 = (i1 >= 0 && i1 < sourceNumSamples) ? data[i1] : 0.0f;

    return s0 + frac * (s1 - s0);
}
