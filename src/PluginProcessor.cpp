#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace
{

/** Long enough that muting does not click. */
constexpr double kMuteRampSeconds = 0.02;

} // namespace

TuneNestProcessor::TuneNestProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      state (*this, nullptr, "TuneNest", createLayout()),
      referencePitch (*state.getRawParameterValue (parameters::kReferencePitch)),
      sensitivity (*state.getRawParameterValue (parameters::kSensitivity)),
      muteOutput (*state.getRawParameterValue (parameters::kMuteOutput))
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TuneNestProcessor::createLayout()
{
    using juce::ParameterID;

    // Saved projects and automation refer to the IDs, so they must not change.
    return {
        std::make_unique<juce::AudioParameterFloat> (ParameterID { parameters::kReferencePitch, 1 }, "Reference A4",
                                                     juce::NormalisableRange<float> (430.0f, 450.0f, 0.1f), 440.0f,
                                                     juce::AudioParameterFloatAttributes().withLabel ("Hz")),
        std::make_unique<juce::AudioParameterFloat> (ParameterID { parameters::kSensitivity, 1 }, "Sensitivity",
                                                     juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f,
                                                     juce::AudioParameterFloatAttributes().withLabel ("%")),
        std::make_unique<juce::AudioParameterBool> (ParameterID { parameters::kMuteOutput, 1 }, "Mute Output", true)
    };
}

float TuneNestProcessor::getGateDecibels() const noexcept
{
    return juce::jmap (sensitivity.load(), 0.0f, 100.0f, -30.0f, -80.0f);
}

//==============================================================================
bool TuneNestProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == layouts.getMainInputChannelSet()
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void TuneNestProcessor::prepareToPlay (double sampleRate, int)
{
    inputSampleRate = sampleRate;
    inputPeak = 0.0f;

    // Starts at the right gain, so that a muted plugin lets nothing through at first.
    outputGain.reset (sampleRate, kMuteRampSeconds);
    outputGain.setCurrentAndTargetValue (muteOutput > 0.5f ? 0.0f : 1.0f);
}

void TuneNestProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;
    const auto numSamples = buffer.getNumSamples();
    const auto numInputs = juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels());

    inputCopy.push (buffer, numInputs, numSamples);

    auto peak = 0.0f;

    for (int channel = 0; channel < numInputs; ++channel)
        peak = juce::jmax (peak, buffer.getMagnitude (channel, 0, numSamples));

    if (peak > inputPeak)
        inputPeak = peak;

    outputGain.setTargetValue (muteOutput > 0.5f ? 0.0f : 1.0f);
    outputGain.applyGain (buffer, numSamples);
}

//==============================================================================
void TuneNestProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void TuneNestProcessor::setStateInformation (const void* data, int size)
{
    if (const auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TuneNestProcessor::createEditor()
{
    return new TuneNestEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TuneNestProcessor();
}
