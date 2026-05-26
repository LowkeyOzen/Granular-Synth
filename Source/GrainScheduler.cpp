#include "GrainScheduler.h"

void GrainScheduler::prepare(double sr)
{
    sampleRate = sr;
    samplesUntilNextGrain = nextInterOnset();
    rng.setSeedRandomly();
}

void GrainScheduler::process(GrainPool& pool,
                             const juce::AudioBuffer<float>& source,
                             int numSamples)
{
    if (!active || source.getNumSamples() == 0) return;

    int offset = 0;

    while (offset < numSamples)
    {
        if (samplesUntilNextGrain > numSamples - offset)
        {
            // Next grain fires after this block
            samplesUntilNextGrain -= (numSamples - offset);
            break;
        }

        offset += samplesUntilNextGrain;

        // --- Compute grain parameters ---
        const int sourceLen    = source.getNumSamples();
        const int grainSamples = juce::jmax(1,
            static_cast<int>(grainSizeSec * sampleRate));

        // Base read position + small random jitter offset in samples
        const float posJitter = jitter
            * static_cast<float>(grainSamples)
            * (rng.nextFloat() * 2.0f - 1.0f);

        int startSample = static_cast<int>(positionNorm * sourceLen + posJitter);
        startSample = juce::jlimit(0, juce::jmax(0, sourceLen - grainSamples), startSample);

        // Random pan within spread range
        const float pan = panSpread * (rng.nextFloat() * 2.0f - 1.0f);

        pool.activateNext(source, startSample, grainSamples,
                          pitchRatio, pan, envelope);

        samplesUntilNextGrain = nextInterOnset();
    }
}

int GrainScheduler::nextInterOnset() noexcept
{
    // Base interval from density
    const float baseSamples = static_cast<float>(sampleRate)
                            / juce::jmax(0.01f, density);

    // Add timing jitter: ± jitter * baseSamples
    const float jitterSamples = jitter * baseSamples
                              * (rng.nextFloat() * 2.0f - 1.0f);

    return juce::jmax(1, static_cast<int>(baseSamples + jitterSamples));
}
