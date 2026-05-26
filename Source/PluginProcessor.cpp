#include "PluginProcessor.h"
#include "PluginEditor.h"

// ---------------------------------------------------------------------------
// Parameter layout
// ---------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout
GranularSynthProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // --- Granular core ---
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::Position,   "Position",   0.0f,  1.0f,  0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::GrainSize,  "Grain Size", 0.01f, 2.0f,  0.1f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::Density,    "Density",    0.5f,  200.0f, 8.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::PanSpread,  "Pan Spread", 0.0f,  1.0f,  0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::Jitter,     "Jitter",     0.0f,  1.0f,  0.05f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamID::MasterGain, "Gain",       0.0f,  1.0f,  0.8f));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        ParamID::Envelope,   "Envelope",   0,     3,     0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        ParamID::FreeRun, "Free Run", true));   // default ON

    // --- LFO factory helper ---
    auto addLFO = [&](const char* rate, const char* depth,
                      const char* shape, const char* target,
                      const juce::String& name)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            rate,  name + " Rate",  0.01f, 30.0f, 0.5f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            depth, name + " Depth", 0.0f,  1.0f,  0.0f));
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            shape,  name + " Shape",  0, 3, 0));
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            target, name + " Target", 0, 3, 3)); // 3 = None
    };

    addLFO(ParamID::LFO0Rate, ParamID::LFO0Depth,
           ParamID::LFO0Shape, ParamID::LFO0Target, "LFO 1");
    addLFO(ParamID::LFO1Rate, ParamID::LFO1Depth,
           ParamID::LFO1Shape, ParamID::LFO1Target, "LFO 2");
    addLFO(ParamID::LFO2Rate, ParamID::LFO2Depth,
           ParamID::LFO2Shape, ParamID::LFO2Target, "LFO 3");

    return { params.begin(), params.end() };
}

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
GranularSynthProcessor::GranularSynthProcessor()
    : AudioProcessor(BusesProperties()
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

// ---------------------------------------------------------------------------
// prepareToPlay
// ---------------------------------------------------------------------------
void GranularSynthProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);
}

// ---------------------------------------------------------------------------
// processBlock
// ---------------------------------------------------------------------------
void GranularSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    updateEngineParameters();
    engine.process(buffer, midi);
}

// ---------------------------------------------------------------------------
// updateEngineParameters — reads APVTS raw pointers (fastest, audio-safe)
// ---------------------------------------------------------------------------
void GranularSynthProcessor::updateEngineParameters()
{
    engine.setPosition  (*apvts.getRawParameterValue(ParamID::Position));
    engine.setGrainSize (*apvts.getRawParameterValue(ParamID::GrainSize));
    engine.setDensity   (*apvts.getRawParameterValue(ParamID::Density));
    engine.setPanSpread (*apvts.getRawParameterValue(ParamID::PanSpread));
    engine.setJitter    (*apvts.getRawParameterValue(ParamID::Jitter));
    engine.setMasterGain(*apvts.getRawParameterValue(ParamID::MasterGain));
    engine.setEnvelope  (static_cast<Grain::EnvelopeShape>(
        (int)*apvts.getRawParameterValue(ParamID::Envelope)));

    engine.setFreeRun(*apvts.getRawParameterValue(ParamID::FreeRun) > 0.5f);

    // LFO parameters
    auto updateLFO = [&](int idx,
                         const char* rateID, const char* depthID,
                         const char* shapeID, const char* targetID)
    {
        engine.setLFORate  (idx, *apvts.getRawParameterValue(rateID));
        engine.setLFODepth (idx, *apvts.getRawParameterValue(depthID));
        engine.setLFOShape (idx, static_cast<LFOShape>(
            (int)*apvts.getRawParameterValue(shapeID)));
        engine.setLFOTarget(idx, static_cast<LFOTarget>(
            (int)*apvts.getRawParameterValue(targetID)));
    };

    updateLFO(0, ParamID::LFO0Rate, ParamID::LFO0Depth,
                 ParamID::LFO0Shape, ParamID::LFO0Target);
    updateLFO(1, ParamID::LFO1Rate, ParamID::LFO1Depth,
                 ParamID::LFO1Shape, ParamID::LFO1Target);
    updateLFO(2, ParamID::LFO2Rate, ParamID::LFO2Depth,
                 ParamID::LFO2Shape, ParamID::LFO2Target);
}

// ---------------------------------------------------------------------------
// State save / restore
// ---------------------------------------------------------------------------
void GranularSynthProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void GranularSynthProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

// ---------------------------------------------------------------------------
// Required by JUCE plugin wrapper
// ---------------------------------------------------------------------------
juce::AudioProcessorEditor* GranularSynthProcessor::createEditor()
{
    return new GranularSynthEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GranularSynthProcessor();
}
