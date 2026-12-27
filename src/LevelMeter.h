#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Shows a peak level, which rises at once and falls slowly. */
class LevelMeter final : public juce::Component
{
public:
    LevelMeter();

    /** Call this regularly with the peak since the last call, as a gain. */
    void update (float peak, double secondsSinceLastUpdate);

    void paint (juce::Graphics&) override;

private:
    float decibels;
};
