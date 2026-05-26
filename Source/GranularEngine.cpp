#include "GranularEngine.h"
#include <cmath> // Added for std::pow

static constexpr float A4_FREQ = 440.0f;
static constexpr int   A4_MIDI = 69;

void GranularEngine::prepare(double sr, int /*samplesPerBlock*/)
{
    sampleRate = sr;
    scheduler.prepare(sr);
    lfoEngine.prepare(sr);
    formatManager.registerBasicFormats();
}

void GranularEngine::process(juce::AudioBuffer<float>& outputBuffer,
    juce::MidiBuffer& midiMessages)
{
    const int numSamples = outputBuffer.getNumSamples();
    outputBuffer.clear();

    if (!hasFile()) return;

    // 1. Handle MIDI
    handleMidi(midiMessages, numSamples);

    // 2. Advance LFOs
    lfoEngine.process(numSamples);

    // 3. Apply LFO modulation
    currentPosition = juce::jlimit(0.0f, 1.0f,
        basePosition + lfoEngine.getOutput(LFOTarget::Position) * 0.5f);

    const float modGrainSize = juce::jlimit(0.01f, 2.0f,
        baseGrainSize + lfoEngine.getOutput(LFOTarget::GrainSize) * 0.5f);

    const float modPanSpread = juce::jlimit(0.0f, 1.0f,
        basePanSpread + lfoEngine.getOutput(LFOTarget::PanSpread) * 0.5f);

    // 4. Push modulated values
    scheduler.setPosition(currentPosition);
    scheduler.setGrainSize(modGrainSize);
    scheduler.setDensity(baseDensity);
    scheduler.setPanSpread(modPanSpread);
    scheduler.setJitter(baseJitter);
    scheduler.setPitchRatio(midiPitchRatio);
    // In free-run mode the scheduler always fires; in MIDI-gated mode it only
    // fires while a note is held. Either way, pitch is controlled by MIDI.
    const bool shouldPlay = freeRun || noteIsHeld;
    scheduler.setActive(shouldPlay);

    // 5. Schedule + render
    scheduler.process(grainPool, sourceBuffer, numSamples);
    grainPool.process(outputBuffer, 0, numSamples);

    // 6. Master gain
    outputBuffer.applyGain(masterGain);
}

void GranularEngine::handleMidi(const juce::MidiBuffer& midi, int /*blockSize*/)
{
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();

        if (msg.isNoteOn())
        {
            const float semitones = static_cast<float>(msg.getNoteNumber() - A4_MIDI);
            midiPitchRatio = std::pow(2.0f, semitones / 12.0f);
            noteIsHeld = true;
        }
        else if (msg.isNoteOff())
        {
            noteIsHeld = false;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            noteIsHeld = false;
            midiPitchRatio = 1.0f;
        }
    }
}

void GranularEngine::loadFile(const juce::File& file)
{
    // FIX: Replaced raw pointer with unique_ptr
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr) return;

    const int numChannels = static_cast<int>(juce::jmin((int)reader->numChannels, 2));
    const int numSamples = static_cast<int>(reader->lengthInSamples);

    juce::AudioBuffer<float> newBuffer(numChannels, numSamples);
    reader->read(&newBuffer, 0, numSamples, 0, true, true);

    // FIX: Get peak correctly across all active channels
    float peak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch) {
        peak = juce::jmax(peak, newBuffer.getMagnitude(ch, 0, numSamples));
    }

    if (peak > 0.0f)
        newBuffer.applyGain(0.9f / peak);

    sourceBuffer = std::move(newBuffer);
}

void GranularEngine::setPosition(float p)  noexcept { basePosition = juce::jlimit(0.0f, 1.0f, p); }
void GranularEngine::setGrainSize(float s) noexcept { baseGrainSize = juce::jlimit(0.01f, 2.0f, s); }
void GranularEngine::setDensity(float d)   noexcept { baseDensity = juce::jlimit(0.5f, 200.0f, d); }
void GranularEngine::setPanSpread(float s) noexcept { basePanSpread = juce::jlimit(0.0f, 1.0f, s); }
void GranularEngine::setJitter(float j)    noexcept { baseJitter = juce::jlimit(0.0f, 1.0f, j); }
void GranularEngine::setEnvelope(Grain::EnvelopeShape s) noexcept { scheduler.setEnvelope(s); }