#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "WaveformDisplay.h"
#include "LFOVisualizer.h"

class GranularSynthEditor : public juce::AudioProcessorEditor,
    private juce::Timer
{
public:
    explicit GranularSynthEditor(GranularSynthProcessor&);
    ~GranularSynthEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildGranularSection();
    void buildLFOSection();

    struct LabelledSlider
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    GranularSynthProcessor& processor;

    // --- Waveform ---

    WaveformDisplay waveformDisplay;
    juce::TextButton loadButton{ "Load" };

    juce::TextButton freeRunButton{ "Free Run" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freeRunAttachment;

    // --- Granular sliders ---

    LabelledSlider positionSlider, grainSizeSlider, densitySlider,
        panSpreadSlider, jitterSlider, gainSlider;

    juce::ComboBox envelopeBox;
    juce::Label    envelopeLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> envelopeAttachment;

    // --- LFO section ---
    // Default-constructed; indices assigned in buildLFOSection(
    std::array<LFOVisualizer, 3> lfoViz{ LFOVisualizer(), LFOVisualizer(), LFOVisualizer() };

    struct LFOControls
    {
        juce::Slider rateSlider, depthSlider;
        juce::Label  rateLabel, depthLabel;
        juce::ComboBox shapeBox, targetBox;
        juce::Label    shapeLabel, targetLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAtt, depthAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> shapeAtt, targetAtt;
    };

    std::array<LFOControls, 3> lfoControls;

    // FIX: Typo corrected
    std::unique_ptr<juce::FileChooser> fileChooser;

    // FIX: Macro typo corrected
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GranularSynthEditor)
};