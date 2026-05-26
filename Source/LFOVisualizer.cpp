#include "LFOVisualizer.h"

static const juce::Colour kLFOColours[] = {
    juce::Colour(0xfff72585),   // LFO 0 — pink
    juce::Colour(0xff7209b7),   // LFO 1 — purple
    juce::Colour(0xff4cc9f0),   // LFO 2 — cyan
};

// Removed the LFOVisualizer() = default; redefinition here!

void LFOVisualizer::setIndex(int i)
{
    lfoIndex = i;
    lineColour = kLFOColours[juce::jlimit(0, 2, i)];
}

void LFOVisualizer::pushSample(float value)
{
    history[writeIndex] = value;
    writeIndex = (writeIndex + 1) % HISTORY;
    repaint();
}

void LFOVisualizer::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(juce::Colour(0xff12122a));
    g.fillRoundedRectangle(bounds, 4.0f);

    // Zero line
    const float midY = bounds.getCentreY();
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawHorizontalLine(static_cast<int>(midY),
        bounds.getX(), bounds.getRight());

    // Build the waveform path
    juce::Path path;
    const float xStep = bounds.getWidth() / static_cast<float>(HISTORY - 1);
    const float halfH = bounds.getHeight() * 0.45f;

    for (int i = 0; i < HISTORY; ++i)
    {
        const int   bufIdx = (writeIndex + i) % HISTORY;
        const float x = bounds.getX() + static_cast<float>(i) * xStep;
        const float y = midY - history[bufIdx] * halfH;

        if (i == 0) path.startNewSubPath(x, y);
        else        path.lineTo(x, y);
    }

    g.setColour(lineColour.withAlpha(0.85f));
    g.strokePath(path, juce::PathStrokeType(1.5f));

    // Current value dot
    const float current = history[(writeIndex - 1 + HISTORY) % HISTORY];
    const float dotX = bounds.getRight() - 4.0f;
    const float dotY = midY - current * halfH;
    g.setColour(lineColour);
    g.fillEllipse(dotX - 3.0f, dotY - 3.0f, 6.0f, 6.0f);

    // Label
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.setFont(10.0f);
    g.drawText("LFO " + juce::String(lfoIndex + 1),
        bounds.withHeight(14.0f), juce::Justification::topLeft);
}

void LFOVisualizer::resized() {}