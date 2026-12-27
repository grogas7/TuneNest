#pragma once

#include <juce_core/juce_core.h>

#include <optional>

/** A frequency as a tuner shows it: the nearest note, and how far away that note is. */
struct Note
{
    int midiNumber = 69;
    double cents = 0.0; // From -50 to 50.

    /** Without the octave, for example "C#". */
    juce::String getName() const;

    /** Middle C is C4. */
    int getOctave() const noexcept;

    /** Passing the note that is on show keeps it there until the pitch is clearly closer to
        another one, so that a pitch halfway between two notes does not flicker. */
    static Note fromFrequency (double frequency, double a4, std::optional<int> shownMidiNumber = {});
};
