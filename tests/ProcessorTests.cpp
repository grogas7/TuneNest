#include "Note.h"
#include "PitchTracker.h"
#include "PluginProcessor.h"

#if JUCE_MSVC && JUCE_DEBUG
 #include <crtdbg.h>
#endif

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize = 512;

void setParameter (TuneNestProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.getParameterState().getParameter (id);
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float getParameter (TuneNestProcessor& processor, const char* id)
{
    return *processor.getParameterState().getRawParameterValue (id);
}

juce::AudioBuffer<float> makeSine (double frequency, int startSample)
{
    juce::AudioBuffer<float> buffer (2, kBlockSize);

    for (int i = 0; i < kBlockSize; ++i)
        for (int channel = 0; channel < 2; ++channel)
            buffer.setSample (channel, i, 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi * frequency * (startSample + i) / kSampleRate));

    return buffer;
}

#if JUCE_MSVC && JUCE_DEBUG
int numAllocations = 0;

/** Sees every use of the heap, whether through new or malloc. */
int countAllocation (int, void*, size_t, int, long, const unsigned char*, int)
{
    ++numAllocations;
    return 1;
}
#endif

} // namespace

class ProcessorTests final : public juce::UnitTest
{
public:
    ProcessorTests() : UnitTest ("Processor", "TuneNest") {}

    void runTest() override
    {
        juce::MidiBuffer midi;

        beginTest ("Output is muted by default");
        {
            TuneNestProcessor processor;
            processor.prepareToPlay (kSampleRate, kBlockSize);

            auto buffer = makeSine (440.0, 0);
            processor.processBlock (buffer, midi);
            expectEquals (buffer.getMagnitude (0, kBlockSize), 0.0f);
            expectWithinAbsoluteError (processor.takeInputPeak(), 0.25f, 0.001f);
        }

        beginTest ("Audio passes through unchanged when not muted");
        {
            TuneNestProcessor processor;
            setParameter (processor, parameters::kMuteOutput, 0.0f);
            processor.prepareToPlay (kSampleRate, kBlockSize);

            const auto original = makeSine (440.0, 0);
            auto buffer = original;
            processor.processBlock (buffer, midi);

            for (int channel = 0; channel < 2; ++channel)
                expect (std::equal (buffer.getReadPointer (channel), buffer.getReadPointer (channel) + kBlockSize,
                                    original.getReadPointer (channel)));
        }

        beginTest ("Muting fades instead of clicking");
        {
            TuneNestProcessor processor;
            setParameter (processor, parameters::kMuteOutput, 0.0f);
            processor.prepareToPlay (kSampleRate, kBlockSize);
            setParameter (processor, parameters::kMuteOutput, 1.0f);

            juce::AudioBuffer<float> buffer (2, 2048);

            for (int channel = 0; channel < 2; ++channel)
                juce::FloatVectorOperations::fill (buffer.getWritePointer (channel), 1.0f, 2048);

            processor.processBlock (buffer, midi);
            auto largestStep = 0.0f;

            for (int i = 1; i < 2048; ++i)
                largestStep = juce::jmax (largestStep, std::abs (buffer.getSample (0, i) - buffer.getSample (0, i - 1)));

            expectLessThan (largestStep, 0.01f);
            expectEquals (buffer.getSample (0, 2047), 0.0f);
        }

        beginTest ("The input reaches the tracker, muted or not");
        {
            TuneNestProcessor processor;
            processor.prepareToPlay (kSampleRate, kBlockSize);

            PitchTracker tracker (processor.getInputSampleRate());
            tracker.setGate (processor.getGateDecibels());

            for (int block = 0; block < 100; ++block)
            {
                auto buffer = makeSine (440.0, block * kBlockSize);
                processor.processBlock (buffer, midi);
                processor.getInputCopy().pull ([&tracker] (const float* samples, int num) { tracker.process (samples, num); });
            }

            const auto reading = tracker.getReading();
            expect (reading.state == PitchTracker::State::pitch);
            expectWithinAbsoluteError (reading.frequency, 440.0, 0.1);
        }

        beginTest ("Settings are saved and restored");
        {
            juce::MemoryBlock saved;
            {
                TuneNestProcessor processor;
                setParameter (processor, parameters::kReferencePitch, 442.5f);
                setParameter (processor, parameters::kSensitivity, 80.0f);
                setParameter (processor, parameters::kMuteOutput, 0.0f);
                processor.getStateInformation (saved);
            }

            TuneNestProcessor processor;
            expectEquals (getParameter (processor, parameters::kReferencePitch), 440.0f);
            expectEquals (getParameter (processor, parameters::kMuteOutput), 1.0f);

            processor.setStateInformation (saved.getData(), (int) saved.getSize());
            expectWithinAbsoluteError (getParameter (processor, parameters::kReferencePitch), 442.5f, 0.01f);
            expectEquals (getParameter (processor, parameters::kSensitivity), 80.0f);
            expectEquals (getParameter (processor, parameters::kMuteOutput), 0.0f);

            processor.setStateInformation ("nonsense", 8);
            expectEquals (getParameter (processor, parameters::kSensitivity), 80.0f);
        }

        beginTest ("The window opens and closes");
        {
            TuneNestProcessor processor;
            const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
            expect (editor != nullptr && editor->getWidth() > 0);
        }

       #if JUCE_MSVC && JUCE_DEBUG
        beginTest ("Processing does not use the heap");
        {
            TuneNestProcessor processor;
            processor.prepareToPlay (kSampleRate, kBlockSize);
            auto buffer = makeSine (440.0, 0);

            numAllocations = 0;
            const auto previousHook = _CrtSetAllocHook (countAllocation);

            // Enough to fill the FIFO, and to fade in between.
            for (int block = 0; block < 300; ++block)
            {
                if (block == 100)
                {
                    _CrtSetAllocHook (previousHook);
                    setParameter (processor, parameters::kMuteOutput, 0.0f);
                    _CrtSetAllocHook (countAllocation);
                }

                processor.processBlock (buffer, midi);
            }

            _CrtSetAllocHook (previousHook);
            expectEquals (numAllocations, 0);
        }
       #endif
    }
};

static ProcessorTests processorTests;
