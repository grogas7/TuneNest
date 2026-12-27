#include "Note.h"
#include "PitchTracker.h"

#include <cmath>
#include <functional>

namespace
{

using State = PitchTracker::State;
using Signal = std::function<double (double seconds)>;

constexpr double kTwoPi = juce::MathConstants<double>::twoPi;

Signal makeSine (double frequency, double gain = 0.25)
{
    return [=] (double t) { return gain * std::sin (kTwoPi * frequency * t); };
}

/** A plucked string: overtones that are slightly sharp and die away sooner than the
    fundamental, which is itself weaker than the second harmonic, as on a low guitar string. */
Signal makePluck (double frequency)
{
    return [=] (double t)
    {
        constexpr double levels[] { 0.4, 1.0, 0.7, 0.5, 0.35, 0.25, 0.15, 0.1 };
        auto sum = 0.0;

        for (int n = 1; n <= 8; ++n)
        {
            const auto partial = n * frequency * std::sqrt (1.0 + 0.00005 * n * n);
            sum += levels[n - 1] * std::exp (-0.6 * n * t) * std::sin (kTwoPi * partial * t + n);
        }

        return 0.15 * sum;
    };
}

/** Feeds the tracker in blocks of an awkward size, as a host might. */
void play (PitchTracker& tracker, const Signal& signal, double seconds, double startTime = 0.0)
{
    std::vector<float> block (333);
    const auto numSamples = (int) (seconds * tracker.getSampleRate());

    for (int start = 0; start < numSamples; start += (int) block.size())
    {
        const auto num = juce::jmin ((int) block.size(), numSamples - start);

        for (int i = 0; i < num; ++i)
            block[(size_t) i] = (float) signal (startTime + (start + i) / tracker.getSampleRate());

        tracker.process (block.data(), num);
    }
}

PitchTracker makeTracker (double sampleRate = 48000.0)
{
    PitchTracker tracker (sampleRate);
    tracker.setGate (-55.0f);
    return tracker;
}

} // namespace

/** How close the reading is to the note being played. */
class AccuracyTests final : public juce::UnitTest
{
public:
    AccuracyTests() : UnitTest ("Accuracy", "TuneNest") {}

    void runTest() override
    {
        beginTest ("Sines give the right note, at every sample rate");

        for (const auto sampleRate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            expectNote (makeSine (440.0), "A4", 0.0, 0.5, sampleRate);
            expectNote (makeSine (110.0), "A2", 0.0, 0.5, sampleRate);
            expectNote (makeSine (880.0), "A5", 0.0, 0.5, sampleRate);
            expectNote (makeSine (82.407), "E2", 0.0, 0.5, sampleRate);
        }

        beginTest ("Every note in range is within one cent");

        for (int midiNumber = 26; midiNumber <= 90; ++midiNumber)
        {
            const auto frequency = 440.0 * std::exp2 ((midiNumber - 69) / 12.0);
            const Note expected { midiNumber, 0.0 };
            expectNote (makeSine (frequency), expected.getName() + juce::String (expected.getOctave()), 0.0, 1.0);
        }

        beginTest ("Strings with a weak fundamental are not an octave off");

        // From below a bass's low E to the top of a guitar.
        for (const auto midiNumber : { 26, 28, 33, 38, 40, 45, 50, 55, 59, 64, 76, 88 })
        {
            const auto frequency = 440.0 * std::exp2 ((midiNumber - 69) / 12.0);
            const Note expected { midiNumber, 0.0 };
            expectNote (makePluck (frequency), expected.getName() + juce::String (expected.getOctave()), 0.0, 4.0);
        }

        beginTest ("Detuning is measured in cents");

        for (const auto cents : { -45.0, -20.0, -5.0, 5.0, 20.0, 45.0 })
            expectNote (makeSine (440.0 * std::exp2 (cents / 1200.0)), "A4", cents, 0.5);

        beginTest ("The reference moves the scale");
        expectNote (makeSine (432.0), "A4", 0.0, 0.5, 48000.0, 432.0);
        expectNote (makeSine (440.0), "A4", -7.85, 0.5, 48000.0, 442.0);
    }

private:
    void expectNote (const Signal& signal, const juce::String& expected, double cents, double tolerance,
                     double sampleRate = 48000.0, double a4 = 440.0)
    {
        auto tracker = makeTracker (sampleRate);
        play (tracker, signal, 0.6);

        const auto reading = tracker.getReading();
        expect (reading.state == State::pitch, expected + " was not found");

        if (reading.state != State::pitch)
            return;

        const auto note = Note::fromFrequency (reading.frequency, a4);
        expectEquals (note.getName() + juce::String (note.getOctave()), expected);
        expectWithinAbsoluteError (note.cents, cents, tolerance, expected + " at " + juce::String (sampleRate) + " Hz");
    }
};

/** When there is a reading, and how it changes over time. */
class TrackingTests final : public juce::UnitTest
{
public:
    TrackingTests() : UnitTest ("Tracking", "TuneNest") {}

    void runTest() override
    {
        beginTest ("Silence, quiet signals and noise have no pitch");
        {
            auto tracker = makeTracker();
            play (tracker, [] (double) { return 0.0; }, 1.0);
            expect (tracker.getReading().state == State::listening, "silence");

            play (tracker, makeSine (440.0, 0.0005), 1.0);
            expect (tracker.getReading().state == State::listening, "below the gate");

            play (tracker, [] (double) { return 0.5; }, 1.0);
            expect (tracker.getReading().state == State::listening, "constant offset");

            auto random = juce::Random (1);
            play (tracker, [&random] (double) { return random.nextDouble() - 0.5; }, 2.0);
            expect (tracker.getReading().state == State::noPitch, "noise");
        }

        beginTest ("Notes outside the range are not reported as other notes");

        for (const auto frequency : { 25.0, 1700.0, 2000.0, 3000.0, 4400.0 })
        {
            auto tracker = makeTracker();
            play (tracker, makeSine (frequency), 1.0);
            expect (tracker.getReading().state != State::pitch, juce::String (frequency) + " Hz");
        }

        beginTest ("A noisy note is still steady");
        {
            auto tracker = makeTracker();
            auto random = juce::Random (2);
            const auto noisy = [&random, sine = makeSine (196.0)] (double t) { return sine (t) + 0.05 * (random.nextDouble() - 0.5); };

            play (tracker, noisy, 0.5);

            for (int i = 0; i < 100; ++i)
            {
                play (tracker, noisy, 0.02, 0.5 + i * 0.02);
                const auto reading = tracker.getReading();
                expect (reading.state == State::pitch);
                expectWithinAbsoluteError (Note::fromFrequency (reading.frequency, 440.0).cents, 0.0, 2.0);
            }
        }

        beginTest ("The reading follows a new note, and ends after the note does");
        {
            auto tracker = makeTracker();
            play (tracker, makeSine (110.0), 0.5);
            play (tracker, makeSine (880.0), 0.25);
            expectWithinAbsoluteError (tracker.getReading().frequency, 880.0, 1.0);

            play (tracker, [] (double) { return 0.0; }, 0.2);
            expect (tracker.getReading().state == State::pitch, "held for a moment");

            play (tracker, [] (double) { return 0.0; }, 0.4);
            expect (tracker.getReading().state == State::listening);
        }

        beginTest ("Bad samples do no lasting harm");
        {
            auto tracker = makeTracker();
            play (tracker, [] (double) { return std::numeric_limits<double>::quiet_NaN(); }, 0.1);
            play (tracker, [] (double) { return std::numeric_limits<double>::infinity(); }, 0.1);
            play (tracker, makeSine (440.0), 1.0);
            expectWithinAbsoluteError (tracker.getReading().frequency, 440.0, 0.2);
        }

        beginTest ("Halfway between two notes, the one on show stays");
        {
            const auto cents = [] (double value) { return 440.0 * std::exp2 (value / 1200.0); };

            expectEquals (Note::fromFrequency (cents (53.0), 440.0).midiNumber, 70);
            expectEquals (Note::fromFrequency (cents (53.0), 440.0, 69).midiNumber, 69);
            expectEquals (Note::fromFrequency (cents (53.0), 440.0, 69).cents, 50.0);
            expectEquals (Note::fromFrequency (cents (60.0), 440.0, 69).midiNumber, 70);
        }
    }
};

static AccuracyTests accuracyTests;
static TrackingTests trackingTests;
