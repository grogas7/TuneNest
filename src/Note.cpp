#include "Note.h"

#include <array>
#include <cmath>

namespace
{

constexpr double kHysteresisCents = 6.0;

} // namespace

juce::String Note::getName() const
{
    static constexpr std::array<const char*, 12> names { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[(size_t) juce::negativeAwareModulo (midiNumber, 12)];
}

int Note::getOctave() const noexcept
{
    return (int) std::floor (midiNumber / 12.0) - 1;
}

Note Note::fromFrequency (double frequency, double a4, std::optional<int> shownMidiNumber)
{
    const auto exact = 69.0 + 12.0 * std::log2 (frequency / a4);
    auto nearest = juce::roundToInt (exact);

    if (shownMidiNumber.has_value() && std::abs (exact - *shownMidiNumber) * 100.0 <= 50.0 + kHysteresisCents)
        nearest = *shownMidiNumber;

    return { nearest, juce::jlimit (-50.0, 50.0, (exact - nearest) * 100.0) };
}
