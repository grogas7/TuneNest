#pragma once

#include "PitchDetector.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <memory>
#include <vector>

/** Follows the pitch of a stream of audio and gives a reading steady enough to show.

    Allocates memory and takes its time, so it must not run on the audio thread.
*/
class PitchTracker
{
public:
    enum class State
    {
        listening,  // Too quiet, or too early to tell.
        noPitch,    // There is a signal, but not a steady note in range.
        pitch
    };

    struct Reading
    {
        State state = State::listening;
        double frequency = 0.0; // Only valid in the pitch state.
    };

    explicit PitchTracker (double sampleRate);

    double getSampleRate() const noexcept       { return sampleRate; }

    /** Signals below this RMS level are ignored. */
    void setGate (float decibels) noexcept;

    void process (const float* samples, int numSamples);

    /** Forgets everything heard so far. */
    void reset();

    Reading getReading() const noexcept;

private:
    void addDecimated (float sample);
    void analyse();
    bool follow (double pitch) noexcept;
    double getMedianOfRecent() const noexcept;

    static constexpr int kChunkSize = 512;

    double sampleRate;
    int decimation;
    std::array<juce::IIRFilter, 4> lowPass;
    juce::IIRFilter highPass;
    std::array<float, (size_t) kChunkSize> chunk {};
    int samplesToSkip = 0;

    PitchDetector detector;
    std::vector<float> history; // The latest window, oldest sample first.
    int hopSize, numNewSamples = 0;

    float gate = 0.0f;
    bool isGateOpen = false;

    // Pitches here are in semitones from 440 Hz, so that smoothing acts on cents.
    std::array<double, 5> recent {};
    int numRecent = 0, nextRecent = 0;
    double smoothed = 0.0;
    double candidate = 0.0;
    int candidateCount = 0;

    State state = State::listening;
    int hopsSincePitch = 0, unpitchedHops = 0;
};
