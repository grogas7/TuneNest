#pragma once

#include "CentsGauge.h"
#include "Note.h"
#include "PitchTracker.h"

/** The large note name, with its frequency and how far out of tune it is. */
class NoteDisplay final : public juce::Component
{
public:
    NoteDisplay();

    /** The note is only used in the pitch state. */
    void show (const PitchTracker::Reading&, const Note&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void drawNote (juce::Graphics&, juce::Rectangle<float>) const;
    void drawReadouts (juce::Graphics&, juce::Rectangle<float>) const;

    PitchTracker::Reading reading;
    Note note;
    CentsGauge gauge;
};
