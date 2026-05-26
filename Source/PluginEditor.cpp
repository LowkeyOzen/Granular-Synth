#include "PluginEditor.h"

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
GranularSynthEditor::GranularSynthEditor(GranularSynthProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(620, 500);

    // --- Waveform display ---
    addAndMakeVisible(waveformDisplay);
    waveformDisplay.onFileDropped = [this](const juce::File& f)
        {
            processor.loadFile(f);
            waveformDisplay.loadFile(f);
        };

    // --- Load button ---
    addAndMakeVisible(loadButton);

    // --- Free Run toggle ---
    freeRunButton.setClickingTogglesState(true);
    freeRunButton.setToggleState(true, juce::dontSendNotification);
    freeRunAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), ParamID::FreeRun, freeRunButton);
    addAndMakeVisible(freeRunButton);
    loadButton.onClick = [this]
        {
            fileChooser = std::make_unique<juce::FileChooser>(
                "Load audio file", juce::File{},
                "*.wav;*.aiff;*.aif;*.mp3;*.flac;*.ogg");

            fileChooser->launchAsync(
                juce::FileBrowserComponent::openMode |
                juce::FileBrowserComponent::canSelectFiles,
                [this](const juce::FileChooser& fc)
                {
                    auto f = fc.getResult();
                    if (f.existsAsFile())
                    {
                        processor.loadFile(f);
                        waveformDisplay.loadFile(f);
                    }
                });
        };

    buildGranularSection();
    buildLFOSection();

    // 30 Hz UI refresh for waveform position + LFO visualisers
    startTimerHz(30);
}

GranularSynthEditor::~GranularSynthEditor()
{
    stopTimer();
}

// ---------------------------------------------------------------------------
// buildGranularSection
// ---------------------------------------------------------------------------
void GranularSynthEditor::buildGranularSection()
{
    auto& apvts = processor.getAPVTS();

    auto setup = [&](LabelledSlider& ls, const char* paramID, const juce::String& labelText)
        {
            ls.slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            ls.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
            ls.label.setText(labelText, juce::dontSendNotification);
            ls.label.setJustificationType(juce::Justification::centred);
            ls.label.setFont(juce::Font(11.0f));
            ls.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, paramID, ls.slider);
            addAndMakeVisible(ls.slider);
            addAndMakeVisible(ls.label);
        };

    setup(positionSlider, ParamID::Position, "Position");
    setup(grainSizeSlider, ParamID::GrainSize, "Grain Size");
    setup(densitySlider, ParamID::Density, "Density");
    setup(panSpreadSlider, ParamID::PanSpread, "Pan Spread");
    setup(jitterSlider, ParamID::Jitter, "Jitter");
    setup(gainSlider, ParamID::MasterGain, "Gain");

    envelopeBox.addItem("Hann", 1);
    envelopeBox.addItem("Triangular", 2);
    envelopeBox.addItem("Trapezoid", 3);
    envelopeBox.addItem("Gaussian", 4);
    envelopeLabel.setText("Envelope", juce::dontSendNotification);
    envelopeLabel.setFont(juce::Font(11.0f));
    envelopeLabel.setJustificationType(juce::Justification::centred);
    envelopeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, ParamID::Envelope, envelopeBox);
    addAndMakeVisible(envelopeBox);
    addAndMakeVisible(envelopeLabel);
}

// ---------------------------------------------------------------------------
// buildLFOSection
// ---------------------------------------------------------------------------
void GranularSynthEditor::buildLFOSection()
{
    auto& apvts = processor.getAPVTS();

    const char* rateIDs[] = { ParamID::LFO0Rate,   ParamID::LFO1Rate,   ParamID::LFO2Rate };
    const char* depthIDs[] = { ParamID::LFO0Depth,  ParamID::LFO1Depth,  ParamID::LFO2Depth };
    const char* shapeIDs[] = { ParamID::LFO0Shape,  ParamID::LFO1Shape,  ParamID::LFO2Shape };
    const char* targetIDs[] = { ParamID::LFO0Target, ParamID::LFO1Target, ParamID::LFO2Target };

    for (int i = 0; i < 3; ++i)
    {
        auto& lc = lfoControls[i];

        // Rate
        lc.rateSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        lc.rateSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 16);
        lc.rateLabel.setText("Rate", juce::dontSendNotification);
        lc.rateLabel.setFont(juce::Font(10.0f));
        lc.rateLabel.setJustificationType(juce::Justification::centred);
        lc.rateAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, rateIDs[i], lc.rateSlider);

        // Depth
        lc.depthSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        lc.depthSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 16);
        lc.depthLabel.setText("Depth", juce::dontSendNotification);
        lc.depthLabel.setFont(juce::Font(10.0f));
        lc.depthLabel.setJustificationType(juce::Justification::centred);
        lc.depthAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, depthIDs[i], lc.depthSlider);

        // Shape
        lc.shapeBox.addItem("Sine", 1);
        lc.shapeBox.addItem("Tri", 2);
        lc.shapeBox.addItem("Saw", 3);
        lc.shapeBox.addItem("S&H", 4);
        lc.shapeLabel.setText("Shape", juce::dontSendNotification);
        lc.shapeLabel.setFont(juce::Font(10.0f));
        lc.shapeLabel.setJustificationType(juce::Justification::centred);
        lc.shapeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, shapeIDs[i], lc.shapeBox);

        // Target
        lc.targetBox.addItem("Position", 1);
        lc.targetBox.addItem("Grain Size", 2);
        lc.targetBox.addItem("Pan Spread", 3);
        lc.targetBox.addItem("None", 4);
        lc.targetLabel.setText("Target", juce::dontSendNotification);
        lc.targetLabel.setFont(juce::Font(10.0f));
        lc.targetLabel.setJustificationType(juce::Justification::centred);
        lc.targetAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, targetIDs[i], lc.targetBox);

        addAndMakeVisible(lfoViz[i]);
        addAndMakeVisible(lc.rateSlider);  addAndMakeVisible(lc.rateLabel);
        addAndMakeVisible(lc.depthSlider); addAndMakeVisible(lc.depthLabel);
        addAndMakeVisible(lc.shapeBox);    addAndMakeVisible(lc.shapeLabel);
        addAndMakeVisible(lc.targetBox);   addAndMakeVisible(lc.targetLabel);
    }
}

// ---------------------------------------------------------------------------
// paint
// ---------------------------------------------------------------------------
void GranularSynthEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d0d1a));

    // Section dividers
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.drawHorizontalLine(32, 0.0f, (float)getWidth());
    g.drawHorizontalLine(140, 0.0f, (float)getWidth());
    g.drawVerticalLine(310, 140.0f, (float)getHeight());

    // Section labels
    g.setColour(juce::Colours::white.withAlpha(0.35f));
    g.setFont(juce::Font(10.5f));
    g.drawText("GRANULAR", juce::Rectangle<int>(10, 142, 120, 14), juce::Justification::left);
    g.drawText("LFO", juce::Rectangle<int>(320, 142, 60, 14), juce::Justification::left);

    // Title
    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(juce::Font(15.0f, juce::Font::bold));
    g.drawText("GRANULAR SYNTH", juce::Rectangle<int>(10, 0, 300, 32), juce::Justification::centredLeft);
}

// ---------------------------------------------------------------------------
// resized
// ---------------------------------------------------------------------------
void GranularSynthEditor::resized()
{
    const int w = getWidth();

    // Title bar
    loadButton.setBounds(w - 80, 4, 70, 24);
    freeRunButton.setBounds(w - 170, 4, 82, 24);

    // Waveform
    waveformDisplay.setBounds(8, 36, w - 16, 96);

    // --- Granular sliders (left panel) ---
    const int sliderSize = 64;
    const int labelH = 16;
    const int sliderTop = 158;

    auto placeSlider = [&](LabelledSlider& ls, int col, int row)
        {
            const int x = 10 + col * (sliderSize + 6);
            const int y = sliderTop + row * (sliderSize + labelH + 8);
            ls.label.setBounds(x, y, sliderSize, labelH);
            ls.slider.setBounds(x, y + labelH, sliderSize, sliderSize);
        };

    placeSlider(positionSlider, 0, 0);
    placeSlider(grainSizeSlider, 1, 0);
    placeSlider(densitySlider, 2, 0);
    placeSlider(panSpreadSlider, 0, 1);
    placeSlider(jitterSlider, 1, 1);
    placeSlider(gainSlider, 2, 1);

    const int envY = sliderTop + 2 * (sliderSize + labelH + 8) + 4;
    envelopeLabel.setBounds(10, envY, 200, 14);
    envelopeBox.setBounds(10, envY + 14, 200, 22);

    // --- LFO section (right panel) ---
    const int lfoLeft = 318;
    const int lfoW = w - lfoLeft - 8;
    const int vizH = 48;
    const int rowH = vizH + 80;

    for (int i = 0; i < 3; ++i)
    {
        const int y = 158 + i * rowH;
        auto& lc = lfoControls[i];

        lfoViz[i].setBounds(lfoLeft, y, lfoW, vizH);

        const int ctrlY = y + vizH + 2;
        const int knobW = 52;
        const int comboW = 80;
        const int ctrlGap = 4;

        lc.rateLabel.setBounds(lfoLeft, ctrlY, knobW, 12);
        lc.rateSlider.setBounds(lfoLeft, ctrlY + 12, knobW, knobW);
        lc.depthLabel.setBounds(lfoLeft + knobW + ctrlGap, ctrlY, knobW, 12);
        lc.depthSlider.setBounds(lfoLeft + knobW + ctrlGap, ctrlY + 12, knobW, knobW);

        const int cbX = lfoLeft + 2 * (knobW + ctrlGap);
        lc.shapeLabel.setBounds(cbX, ctrlY, comboW, 12);
        lc.shapeBox.setBounds(cbX, ctrlY + 14, comboW, 20);
        lc.targetLabel.setBounds(cbX + comboW + ctrlGap, ctrlY, comboW, 12);
        lc.targetBox.setBounds(cbX + comboW + ctrlGap, ctrlY + 14, comboW, 20);
    }
}

// ---------------------------------------------------------------------------
// timerCallback — 30 Hz UI refresh
// ---------------------------------------------------------------------------
void GranularSynthEditor::timerCallback()
{
    auto& engine = processor.getEngine();

    // Update waveform scan position
    waveformDisplay.setScanPosition(engine.getCurrentPosition());

    // Push LFO samples to visualisers
    for (int i = 0; i < 3; ++i)
        lfoViz[i].pushSample(engine.getLFORawOutput(i));
}