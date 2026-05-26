#include "GrainPool.h"

bool GrainPool::activateNext(const juce::AudioBuffer<float>& source,
                             int   startSample,
                             int   durationSamples,
                             float pitchRatio,
                             float pan,
                             Grain::EnvelopeShape envelope)
{
    for (auto& grain : grains)
    {
        if (!grain.isActive())
        {
            grain.activate(source, startSample, durationSamples,
                           pitchRatio, pan, envelope);
            return true;
        }
    }
    // Pool exhausted — caller can choose to drop this grain or log
    return false;
}

void GrainPool::process(juce::AudioBuffer<float>& outputBuffer,
                        int startSample,
                        int numSamples)
{
    for (auto& grain : grains)
        if (grain.isActive())
            grain.process(outputBuffer, startSample, numSamples);
}

int GrainPool::activeGrainCount() const noexcept
{
    int count = 0;
    for (const auto& grain : grains)
        if (grain.isActive()) ++count;
    return count;
}
