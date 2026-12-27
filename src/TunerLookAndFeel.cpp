#include "TunerLookAndFeel.h"

#include <cmath>

juce::Colour tuning::getColour (double cents)
{
    const auto distance = std::abs (cents);
    return distance <= kInTuneCents ? palette::green : distance <= kFarOffCents ? palette::yellow : palette::red;
}

juce::Font makeFont (float height, bool isBold)
{
   #if JUCE_WINDOWS
    const juce::String name ("Segoe UI");
   #elif JUCE_MAC
    const juce::String name ("Helvetica Neue");
   #else
    const auto name = juce::Font::getDefaultSansSerifFontName();
   #endif

    return juce::Font (juce::FontOptions (name, height, isBold ? juce::Font::bold : juce::Font::plain));
}

TunerLookAndFeel::TunerLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, palette::background);
    setColour (juce::Label::textColourId, palette::secondaryText);
    setColour (juce::Slider::textBoxTextColourId, palette::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, palette::accent.withAlpha (0.5f));
    setColour (juce::TextEditor::backgroundColourId, palette::well);
    setColour (juce::TextEditor::focusedOutlineColourId, palette::accent);
    setColour (juce::CaretComponent::caretColourId, palette::accent);
    setColour (juce::ToggleButton::textColourId, palette::text);
}

void TunerLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float position, float, float,
                                         juce::Slider::SliderStyle, juce::Slider& slider)
{
    const auto centreY = (float) y + (float) height * 0.5f;
    const auto track = juce::Rectangle<float> ((float) x, centreY - 2.0f, (float) width, 4.0f);

    g.setColour (palette::raised);
    g.fillRoundedRectangle (track, 2.0f);

    g.setColour (palette::accent);
    g.fillRoundedRectangle (track.withRight (position), 2.0f);

    const auto diameter = slider.isMouseOverOrDragging() ? 14.0f : 12.0f;
    g.setColour (palette::text);
    g.fillEllipse (juce::Rectangle<float> (diameter, diameter).withCentre ({ position, centreY }));
}

void TunerLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool isHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    const auto pill = bounds.removeFromRight (34.0f).withSizeKeepingCentre (34.0f, 18.0f);
    const auto isOn = button.getToggleState();
    const auto colour = isOn ? palette::accent : palette::border;

    g.setColour (isHighlighted ? colour.brighter (0.15f) : colour);
    g.fillRoundedRectangle (pill, pill.getHeight() * 0.5f);

    const auto knob = pill.withWidth (pill.getHeight()).translated (isOn ? pill.getWidth() - pill.getHeight() : 0.0f, 0.0f);
    g.setColour (palette::text);
    g.fillEllipse (knob.reduced (3.0f));

    g.setColour (button.findColour (juce::ToggleButton::textColourId));
    g.setFont (makeFont (15.0f));
    g.drawText (button.getButtonText(), bounds.withTrimmedRight (10.0f), juce::Justification::centredRight);
}

juce::Font TunerLookAndFeel::getLabelFont (juce::Label&)
{
    return makeFont (15.0f);
}
