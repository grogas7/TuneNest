#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace palette
{
    inline const juce::Colour background { 0xff18191c };
    inline const juce::Colour well { 0xff0f1012 };
    inline const juce::Colour raised { 0xff2a2c31 };
    inline const juce::Colour border { 0xff34363c };
    inline const juce::Colour text { 0xffe9e9ee };
    inline const juce::Colour secondaryText { 0xffaeb0b8 };
    inline const juce::Colour mutedText { 0xff8b8e97 };
    inline const juce::Colour accent { 0xff47b5b0 };
    inline const juce::Colour green { 0xff3fbf6f };
    inline const juce::Colour yellow { 0xffe2c044 };
    inline const juce::Colour red { 0xffe5484d };
}

/** How far out of tune a note is, for choosing colours and words. */
namespace tuning
{
    inline constexpr double kInTuneCents = 5.0;
    inline constexpr double kFarOffCents = 20.0;

    juce::Colour getColour (double cents);
}

juce::Font makeFont (float height, bool isBold = false);

class TunerLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TunerLookAndFeel();

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float position, float minPosition,
                           float maxPosition, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool isHighlighted, bool isDown) override;
    juce::Font getLabelFont (juce::Label&) override;
};
