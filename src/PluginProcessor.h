#pragma once

#include "AudioFifo.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace parameters
{
    inline constexpr auto kReferencePitch = "referencePitch"; // The frequency of A4, in Hz.
    inline constexpr auto kSensitivity = "sensitivity";       // In percent.
    inline constexpr auto kMuteOutput = "muteOutput";
}

/** Passes audio through or mutes it, and hands a copy to the editor.

    The pitch is found by the editor, from that copy. It is only ever needed for display, so
    nothing is spent on it while the window is closed, and none of it runs on the audio thread.
*/
class TuneNestProcessor final : public juce::AudioProcessor
{
public:
    TuneNestProcessor();

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override                            {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override                             { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    const juce::String getName() const override                 { return JucePlugin_Name; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    double getTailLengthSeconds() const override                { return 0.0; }

    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void* data, int size) override;

    //==============================================================================
    // For the editor.
    juce::AudioProcessorValueTreeState& getParameterState() noexcept    { return state; }
    AudioFifo& getInputCopy() noexcept                                  { return inputCopy; }
    double getInputSampleRate() const noexcept                          { return inputSampleRate; }

    /** Returns the highest input level since the last call, as a gain. */
    float takeInputPeak() noexcept                                      { return inputPeak.exchange (0.0f); }

    float getReferencePitch() const noexcept                            { return referencePitch; }

    /** The level that the sensitivity stands for, below which the tuner ignores the input. */
    float getGateDecibels() const noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    const std::atomic<float>& referencePitch;
    const std::atomic<float>& sensitivity;
    const std::atomic<float>& muteOutput;

    AudioFifo inputCopy;
    std::atomic<double> inputSampleRate { 44100.0 };
    std::atomic<float> inputPeak { 0.0f };
    juce::SmoothedValue<float> outputGain;

    static_assert (std::atomic<double>::is_always_lock_free && std::atomic<float>::is_always_lock_free);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuneNestProcessor)
};
