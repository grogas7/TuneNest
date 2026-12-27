#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <optional>

/** A scale from 50 cents flat to 50 cents sharp, with a needle. */
class CentsGauge final : public juce::Component
{
public:
    CentsGauge();

    /** Without a value, the needle is hidden and the scale is dimmed. */
    void setCents (std::optional<double> newCents);

    void paint (juce::Graphics&) override;

private:
    std::optional<double> cents;
};
