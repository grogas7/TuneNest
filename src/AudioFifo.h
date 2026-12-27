#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <vector>

/** Carries audio from the audio thread to one other thread, without locks or allocations. */
class AudioFifo
{
public:
    /** Audio thread only. Adds the channels together. A block that does not fit is dropped,
        which is what happens all the time while nothing is reading. */
    void push (const juce::AudioBuffer<float>& buffer, int numChannels, int numSamples) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0 || numSamples > fifo.getFreeSpace())
            return;

        const auto scope = fifo.write (numSamples);

        const auto copy = [&] (int destination, int source, int num)
        {
            if (num <= 0)
                return;

            juce::FloatVectorOperations::copy (samples.data() + destination, buffer.getReadPointer (0, source), num);

            for (int channel = 1; channel < numChannels; ++channel)
                juce::FloatVectorOperations::add (samples.data() + destination, buffer.getReadPointer (channel, source), num);
        };

        copy (scope.startIndex1, 0, scope.blockSize1);
        copy (scope.startIndex2, scope.blockSize1, scope.blockSize2);
    }

    /** Reader only. Calls the function with each run of waiting samples, and returns how many
        there were in total. */
    template <typename Function>
    int pull (Function&& function)
    {
        const auto scope = fifo.read (fifo.getNumReady());

        if (scope.blockSize1 > 0)
            function (samples.data() + scope.startIndex1, scope.blockSize1);

        if (scope.blockSize2 > 0)
            function (samples.data() + scope.startIndex2, scope.blockSize2);

        return scope.blockSize1 + scope.blockSize2;
    }

private:
    static constexpr int kCapacity = 1 << 16; // A third of a second at 192 kHz.

    juce::AbstractFifo fifo { kCapacity };
    std::vector<float> samples = std::vector<float> ((size_t) kCapacity);
};
