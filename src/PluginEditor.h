#pragma once

#include "LevelMeter.h"
#include "NoteDisplay.h"
#include "PluginProcessor.h"
#include "TunerLookAndFeel.h"

/** The plugin's window. Also runs the pitch tracker, on the message thread. */
class TuneNestEditor final : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit TuneNestEditor (TuneNestProcessor&);
    ~TuneNestEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using State = juce::AudioProcessorValueTreeState;

    void timerCallback() override;
    PitchTracker::Reading listen();

    TuneNestProcessor& tuner;
    TunerLookAndFeel lookAndFeel;

    std::unique_ptr<PitchTracker> tracker;
    std::optional<int> shownNote;
    int ticksWithoutAudio = 0;

    NoteDisplay display;
    juce::Label levelLabel, referenceLabel, sensitivityLabel;
    LevelMeter levelMeter;
    juce::Slider referenceSlider, sensitivitySlider;
    juce::ToggleButton muteButton;

    // After the controls, so that these go first.
    State::SliderAttachment referenceAttachment, sensitivityAttachment;
    State::ButtonAttachment muteAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuneNestEditor)
};
