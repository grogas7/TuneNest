#include "LevelMeter.h"

#include "TunerLookAndFeel.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace
{

constexpr float kMinDecibels = -60.0f;
constexpr float kHighDecibels = -6.0f;
constexpr double kFallPerSecond = 30.0;

} // namespace

LevelMeter::LevelMeter()
    : decibels (kMinDecibels)
{
    setInterceptsMouseClicks (false, false);
}

void LevelMeter::update (float peak, double secondsSinceLastUpdate)
{
    const auto fallen = decibels - (float) (kFallPerSecond * secondsSinceLastUpdate);
    const auto level = juce::jmax (juce::Decibels::gainToDecibels (peak, kMinDecibels), fallen, kMinDecibels);

    if (! juce::approximatelyEqual (level, decibels))
    {
        decibels = level;
        repaint();
    }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto isSilent = decibels <= kMinDecibels;

    g.setFont (makeFont (15.0f));
    g.setColour (palette::text);
    g.drawText (isSilent ? juce::String ("-inf dB") : juce::String (juce::roundToInt (decibels)) + " dB",
                bounds.removeFromRight (60.0f), juce::Justification::centredRight);

    const auto bar = bounds.withSizeKeepingCentre (bounds.getWidth(), 8.0f);
    g.setColour (palette::raised);
    g.fillRoundedRectangle (bar, 4.0f);

    if (isSilent)
        return;

    juce::Path outline;
    outline.addRoundedRectangle (bar, 4.0f);
    g.reduceClipRegion (outline);

    const auto proportion = juce::jmap (juce::jmin (decibels, 0.0f), kMinDecibels, 0.0f, 0.0f, 1.0f);
    g.setColour (decibels >= 0.0f ? palette::red : decibels > kHighDecibels ? palette::yellow : palette::green);
    g.fillRect (bar.withWidth (bar.getWidth() * proportion));
}
