#include "PitchTracker.h"

#include <algorithm>
#include <cmath>

namespace
{

/** Low enough to analyse cheaply, and high enough to be accurate to a fraction of a cent. */
constexpr double kMinAnalysisRate = 22050.0;

/** Removes what would alias, along with overtones that say little about the pitch. */
constexpr double kLowPassFrequency = 4000.0;
constexpr double kHighPassFrequency = 20.0;

/** The Q of each section of an 8th-order Butterworth filter. */
constexpr std::array<double, 4> kButterworthQs { 0.5098, 0.6013, 0.9000, 2.5629 };

constexpr double kHopSeconds = 0.02;

/** The gate closes at a lower level than it opens, so that a fading note does not flicker. */
constexpr float kGateHysteresis = 0.5f;

/** How far the pitch may move at once and still be the same note, in semitones. */
constexpr double kMaxStep = 0.5;

/** A new note must be heard this many times in a row before it is shown. */
constexpr int kHopsToConfirm = 3;

/** How long the last reading stays after the note ends: 300 ms. */
constexpr int kHopsToHold = 15;

/** How long a signal may go without a pitch before saying so: 160 ms. */
constexpr int kHopsToGiveUp = 8;

constexpr double kSmoothing = 0.25;

int getDecimation (double sampleRate)
{
    return juce::jmax (1, (int) (sampleRate / kMinAnalysisRate));
}

} // namespace

PitchTracker::PitchTracker (double rate)
    : sampleRate (rate),
      decimation (getDecimation (rate)),
      detector (rate / decimation),
      history ((size_t) detector.getWindowSize()),
      hopSize (juce::roundToInt (rate / decimation * kHopSeconds))
{
    for (size_t i = 0; i < lowPass.size(); ++i)
        lowPass[i].setCoefficients (juce::IIRCoefficients::makeLowPass (sampleRate, juce::jmin (kLowPassFrequency, sampleRate * 0.45),
                                                                        kButterworthQs[i]));

    highPass.setCoefficients (juce::IIRCoefficients::makeHighPass (sampleRate / decimation, kHighPassFrequency));
}

void PitchTracker::setGate (float decibels) noexcept
{
    gate = juce::Decibels::decibelsToGain (decibels);
}

void PitchTracker::reset()
{
    for (auto& filter : lowPass)
        filter.reset();

    highPass.reset();
    samplesToSkip = 0;
    std::fill (history.begin(), history.end(), 0.0f);
    numNewSamples = 0;
    isGateOpen = false;
    numRecent = nextRecent = candidateCount = 0;
    state = State::listening;
    hopsSincePitch = unpitchedHops = 0;
}

PitchTracker::Reading PitchTracker::getReading() const noexcept
{
    return { state, state == State::pitch ? 440.0 * std::exp2 (smoothed / 12.0) : 0.0 };
}

//==============================================================================
void PitchTracker::process (const float* samples, int numSamples)
{
    while (numSamples > 0)
    {
        const auto num = juce::jmin (numSamples, kChunkSize);

        // One bad value would stay in the filters for good.
        for (int i = 0; i < num; ++i)
            chunk[(size_t) i] = std::isfinite (samples[i]) ? juce::jlimit (-100.0f, 100.0f, samples[i]) : 0.0f;

        for (auto& filter : lowPass)
            filter.processSamples (chunk.data(), num);

        for (; samplesToSkip < num; samplesToSkip += decimation)
            addDecimated (chunk[(size_t) samplesToSkip]);

        samplesToSkip -= num;
        samples += num;
        numSamples -= num;
    }
}

void PitchTracker::addDecimated (float sample)
{
    // The newest samples collect at the end of the window, over the oldest ones, which
    // the shift below has made room for.
    history[history.size() - (size_t) hopSize + (size_t) numNewSamples] = highPass.processSingleSampleRaw (sample);

    if (++numNewSamples < hopSize)
        return;

    analyse();
    std::copy (history.begin() + hopSize, history.end(), history.begin());
    numNewSamples = 0;
}

void PitchTracker::analyse()
{
    auto sumOfSquares = 0.0;

    for (auto i = history.size() - (size_t) hopSize; i < history.size(); ++i)
        sumOfSquares += history[i] * history[i];

    isGateOpen = std::sqrt (sumOfSquares / hopSize) > gate * (isGateOpen ? kGateHysteresis : 1.0f);

    const auto frequency = isGateOpen ? detector.detect (history.data()) : std::nullopt;

    if (frequency.has_value() && follow (12.0 * std::log2 (*frequency / 440.0)))
    {
        state = State::pitch;
        hopsSincePitch = unpitchedHops = 0;
        return;
    }

    if (! frequency.has_value())
        candidateCount = 0;

    ++hopsSincePitch;
    unpitchedHops = isGateOpen ? unpitchedHops + 1 : 0;

    if (state != State::pitch || hopsSincePitch > kHopsToHold)
        state = unpitchedHops > kHopsToGiveUp ? State::noPitch : State::listening;
}

/** Returns true if the pitch belongs to the note on show, or has just become that note. */
bool PitchTracker::follow (double pitch) noexcept
{
    const auto addRecent = [this] (double value)
    {
        recent[(size_t) nextRecent] = value;
        nextRecent = (nextRecent + 1) % (int) recent.size();
        numRecent = juce::jmin (numRecent + 1, (int) recent.size());
    };

    if (state == State::pitch && std::abs (pitch - smoothed) < kMaxStep)
    {
        candidateCount = 0;
        addRecent (pitch);
        smoothed += kSmoothing * (getMedianOfRecent() - smoothed);
        return true;
    }

    // A single wrong reading must not move the display, so wait until others agree.
    candidateCount = candidateCount > 0 && std::abs (pitch - candidate) < kMaxStep ? candidateCount + 1 : 1;
    candidate = pitch;

    if (candidateCount < kHopsToConfirm)
        return false;

    candidateCount = numRecent = nextRecent = 0;
    addRecent (pitch);
    smoothed = pitch;
    return true;
}

double PitchTracker::getMedianOfRecent() const noexcept
{
    auto sorted = recent;
    const auto end = sorted.begin() + numRecent;
    std::sort (sorted.begin(), end);

    const auto middle = (size_t) numRecent / 2;
    return numRecent % 2 == 1 ? sorted[middle] : 0.5 * (sorted[middle - 1] + sorted[middle]);
}
