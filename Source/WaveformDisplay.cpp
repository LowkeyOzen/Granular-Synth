#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay()
    : thumbnail(512, formatManager, thumbnailCache)
{
    formatManager.registerBasicFormats();
    thumbnail.addChangeListener(this);
    setInterceptsMouseClicks(false, false);
}

WaveformDisplay::~WaveformDisplay()
{
    thumbnail.removeChangeListener(this);
}

void WaveformDisplay::loadFile(const juce::File& file)
{
    thumbnail.setSource(new juce::FileInputSource(file));
    fileLoaded = true;
    repaint();
}

void WaveformDisplay::setScanPosition(float normPos)
{
    scanPosition = juce::jlimit(0.0f, 1.0f, normPos);
    repaint();
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(juce::Colour(0xff1a1a2e));
    g.fillRoundedRectangle(bounds, 6.0f);

    if (!fileLoaded || thumbnail.getTotalLength() <= 0.0)
    {
        // Drop-zone hint
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.setFont(14.0f);
        g.drawText("Drop an audio file here", bounds, juce::Justification::centred);
        return;
    }

    // Waveform
    g.setColour(juce::Colour(0xff4cc9f0).withAlpha(0.85f));
    thumbnail.drawChannels(g, bounds.toNearestInt(),
                           0.0, thumbnail.getTotalLength(), 1.0f);

    // Scan position line
    const float xPos = bounds.getX() + scanPosition * bounds.getWidth();
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.drawLine(xPos, bounds.getY(), xPos, bounds.getBottom(), 1.5f);

    // Subtle glow around the position line
    g.setColour(juce::Colour(0xfff72585).withAlpha(0.3f));
    g.drawLine(xPos - 1.0f, bounds.getY(), xPos - 1.0f, bounds.getBottom(), 2.0f);
    g.drawLine(xPos + 1.0f, bounds.getY(), xPos + 1.0f, bounds.getBottom(), 2.0f);
}

bool WaveformDisplay::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        juce::File file(f);
        if (file.hasFileExtension("wav;aiff;aif;mp3;flac;ogg"))
            return true;
    }
    return false;
}

void WaveformDisplay::filesDropped(const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
    {
        juce::File file(f);
        if (file.existsAsFile())
        {
            if (onFileDropped) onFileDropped(file);
            break;  // load only the first valid file
        }
    }
}

void WaveformDisplay::changeListenerCallback(juce::ChangeBroadcaster*)
{
    repaint();
}
