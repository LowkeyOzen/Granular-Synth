#pragma once
#include <JuceHeader.h>

// ---------------------------------------------------------------------------
// WaveformDisplay
//
// Draws the loaded audio file as a waveform using JUCE's AudioThumbnail.
// Overlays a vertical line showing the current grain read position.
// Supports drag-and-drop file loading.
//
// Updates:
//   - Waveform redraws when a new file is loaded (thumbnailChanged callback)
//   - Position line redraws on a 30Hz timer (set by PluginEditor)
// ---------------------------------------------------------------------------

class WaveformDisplay : public juce::Component,
                        public juce::FileDragAndDropTarget,
                        private juce::ChangeListener
{
public:
    // Callback fired when the user drops a file
    std::function<void(const juce::File&)> onFileDropped;

    WaveformDisplay();
    ~WaveformDisplay() override;

    // Load a file into the thumbnail (call from message thread)
    void loadFile(const juce::File& file);

    // Update the scan position line [0, 1] — call from a timer
    void setScanPosition(float normPos);

    // juce::Component
    void paint(juce::Graphics&) override;
    void resized() override {}

    // juce::FileDragAndDropTarget
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    juce::AudioFormatManager        formatManager;
    juce::AudioThumbnailCache       thumbnailCache { 5 };
    juce::AudioThumbnail            thumbnail;

    float scanPosition = 0.0f;   // 0..1
    bool  fileLoaded   = false;
};
