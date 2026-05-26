#include "LFOEngine.h"

void LFOEngine::prepare(double sr)
{
    sampleRate = sr;
    for (auto& lfo : lfos)
    {
        lfo.phase = 0.0f;
        lfo.output = 0.0f;
        lfo.heldValue = 0.0f;
    }
}

void LFOEngine::process(int numSamples)
{
    for (auto& lfo : lfos)
    {
        if (lfo.target == LFOTarget::None || lfo.depth == 0.0f)
        {
            lfo.output = 0.0f;
            continue;
        }

        const float phaseInc = static_cast<float>(lfo.rate / sampleRate);
        lfo.phase += phaseInc * static_cast<float>(numSamples);

        // FIX: Handle wrap-around and S&H trigger here block-accurately
        if (lfo.phase >= 1.0f)
        {
            lfo.phase -= std::floor(lfo.phase);

            if (lfo.shape == LFOShape::SampleAndHold)
                lfo.heldValue = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
        }

        lfo.output = advanceLFO(lfo) * lfo.depth;
    }
}

float LFOEngine::advanceLFO(LFO& lfo) noexcept
{
    const float p = lfo.phase;

    switch (lfo.shape)
    {
    case LFOShape::Sine:
        return std::sin(p * juce::MathConstants<float>::twoPi);

    case LFOShape::Triangle:
        return (p < 0.5f) ? (4.0f * p - 1.0f) : (3.0f - 4.0f * p);

    case LFOShape::Sawtooth:
        return 2.0f * p - 1.0f;

    case LFOShape::SampleAndHold:
        // Value is now safely updated in the process loop above
        return lfo.heldValue;

    default: return 0.0f;
    }
}

float LFOEngine::getOutput(LFOTarget target) const noexcept
{
    float sum = 0.0f;
    for (const auto& lfo : lfos)
        if (lfo.target == target)
            sum += lfo.output;

    return juce::jlimit(-1.0f, 1.0f, sum);
}

float LFOEngine::getRawOutput(int lfoIndex) const noexcept
{
    if (lfoIndex < 0 || lfoIndex >= NUM_LFOS) return 0.0f;
    return lfos[lfoIndex].output;
}

void LFOEngine::setShape(int i, LFOShape shape) noexcept
{
    if (i >= 0 && i < NUM_LFOS) lfos[i].shape = shape;
}

void LFOEngine::setTarget(int i, LFOTarget target) noexcept
{
    if (i >= 0 && i < NUM_LFOS) lfos[i].target = target;
}

void LFOEngine::setRate(int i, float hz) noexcept
{
    if (i >= 0 && i < NUM_LFOS)
        lfos[i].rate = juce::jlimit(0.01f, 30.0f, hz);
}

void LFOEngine::setDepth(int i, float depth) noexcept
{
    if (i >= 0 && i < NUM_LFOS)
        lfos[i].depth = juce::jlimit(0.0f, 1.0f, depth);
}