#include "NoteDisplay.h"

#include "TunerLookAndFeel.h"

namespace
{

constexpr int kGaugeHeight = 64;
constexpr int kReadoutHeight = 26;
constexpr int kPadding = 14;

juce::String describeCents (int cents)
{
    return (cents > 0 ? "+" : "") + juce::String (cents) + (std::abs (cents) == 1 ? " cent" : " cents");
}

} // namespace

NoteDisplay::NoteDisplay()
{
    setInterceptsMouseClicks (false, false);
    addAndMakeVisible (gauge);
}

void NoteDisplay::show (const PitchTracker::Reading& newReading, const Note& newNote)
{
    const auto isPitch = newReading.state == PitchTracker::State::pitch;
    gauge.setCents (isPitch ? std::optional (newNote.cents) : std::nullopt);

    if (! isPitch && newReading.state == reading.state)
        return;

    reading = newReading;
    note = newNote;
    repaint();
}

void NoteDisplay::resized()
{
    gauge.setBounds (getLocalBounds().reduced (kPadding).removeFromBottom (kGaugeHeight));
}

void NoteDisplay::paint (juce::Graphics& g)
{
    const auto panel = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (palette::well);
    g.fillRoundedRectangle (panel, 8.0f);
    g.setColour (palette::border);
    g.drawRoundedRectangle (panel, 8.0f, 1.0f);

    auto area = getLocalBounds().reduced (kPadding).withTrimmedBottom (kGaugeHeight).toFloat();

    if (reading.state == PitchTracker::State::pitch)
    {
        drawReadouts (g, area.removeFromBottom ((float) kReadoutHeight));
        drawNote (g, area);
        return;
    }

    g.setColour (palette::mutedText);
    g.setFont (makeFont (30.0f));
    g.drawText (reading.state == PitchTracker::State::noPitch ? "No pitch" : "Listening...", area, juce::Justification::centred);
}

void NoteDisplay::drawNote (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto name = note.getName();
    const auto letter = name.substring (0, 1);
    const auto letterFont = makeFont (150.0f, true);
    const auto letterWidth = juce::GlyphArrangement::getStringWidth (letterFont, letter);

    // The letter itself is centred, so that it stays in place when a sharp comes or goes.
    const auto letterArea = area.withSizeKeepingCentre (letterWidth + 4.0f, area.getHeight());
    g.setColour (tuning::getColour (note.cents));
    g.setFont (letterFont);
    g.drawText (letter, letterArea, juce::Justification::centred, false);

    auto side = area.withLeft (letterArea.getRight() + 2.0f).withWidth (60.0f).withSizeKeepingCentre (60.0f, 108.0f);
    g.setFont (makeFont (56.0f, true));
    g.drawText (name.substring (1), side.removeFromTop (54.0f), juce::Justification::centredLeft, false);

    g.setColour (palette::secondaryText);
    g.setFont (makeFont (46.0f));
    g.drawText (juce::String (note.getOctave()), side, juce::Justification::centredLeft, false);
}

void NoteDisplay::drawReadouts (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // The verdict in words, so that it does not depend on telling the colours apart.
    const auto isInTune = std::abs (note.cents) <= tuning::kInTuneCents;
    const auto verdict = isInTune ? "In tune" : note.cents < 0.0 ? "Flat" : "Sharp";

    g.setFont (makeFont (19.0f));
    g.setColour (palette::text);
    g.drawText (juce::String (reading.frequency, 1) + " Hz", area, juce::Justification::centredLeft);
    g.drawText (describeCents (juce::roundToInt (note.cents)), area, juce::Justification::centredRight);

    g.setColour (tuning::getColour (note.cents));
    g.setFont (makeFont (19.0f, true));
    g.drawText (verdict, area, juce::Justification::centred);
}
