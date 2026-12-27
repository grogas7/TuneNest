#include "PluginEditor.h"

namespace
{

constexpr int kWidth = 440, kHeight = 412;
constexpr int kMargin = 16;
constexpr int kRefreshRate = 30;

/** Hosts can stop sending audio altogether. After this long, the last note is out of date. */
constexpr int kMaxTicksWithoutAudio = kRefreshRate / 3;

} // namespace

TuneNestEditor::TuneNestEditor (TuneNestProcessor& p)
    : AudioProcessorEditor (p),
      tuner (p),
      tracker (std::make_unique<PitchTracker> (p.getInputSampleRate())),
      referenceAttachment (p.getParameterState(), parameters::kReferencePitch, referenceSlider),
      sensitivityAttachment (p.getParameterState(), parameters::kSensitivity, sensitivitySlider),
      muteAttachment (p.getParameterState(), parameters::kMuteOutput, muteButton)
{
    setOpaque (true);

    levelLabel.setText ("Input", juce::dontSendNotification);
    referenceLabel.setText ("A4 reference", juce::dontSendNotification);
    sensitivityLabel.setText ("Sensitivity", juce::dontSendNotification);

    for (auto* label : { &levelLabel, &referenceLabel, &sensitivityLabel })
    {
        label->setBorderSize ({});
        addAndMakeVisible (label);
    }

    referenceSlider.setTitle (referenceLabel.getText());
    referenceSlider.setTextValueSuffix (" Hz");
    sensitivitySlider.setTitle (sensitivityLabel.getText());
    sensitivitySlider.setTextValueSuffix (" %");

    for (auto* slider : { &referenceSlider, &sensitivitySlider })
    {
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 22);
        addAndMakeVisible (slider);
    }

    muteButton.setButtonText ("Mute output");

    addAndMakeVisible (muteButton);
    addAndMakeVisible (display);
    addAndMakeVisible (levelMeter);

    // After adding the controls, as sliders take the colours of their text boxes only when
    // the look and feel changes.
    setLookAndFeel (&lookAndFeel);
    setSize (kWidth, kHeight);

    // What was heard before the window opened is of no use.
    tuner.getInputCopy().pull ([] (const float*, int) {});
    tuner.takeInputPeak();

    startTimerHz (kRefreshRate);
}

TuneNestEditor::~TuneNestEditor()
{
    setLookAndFeel (nullptr);
}

void TuneNestEditor::paint (juce::Graphics& g)
{
    g.fillAll (palette::background);

    g.setColour (palette::text);
    g.setFont (makeFont (18.0f, true));
    g.drawText ("TuneNest", getLocalBounds().reduced (kMargin, 0).removeFromTop (46), juce::Justification::centredLeft);
}

void TuneNestEditor::resized()
{
    auto area = getLocalBounds().reduced (kMargin, 0).withTrimmedBottom (kMargin);

    muteButton.setBounds (area.removeFromTop (46).removeFromRight (140).withSizeKeepingCentre (140, 26));
    display.setBounds (area.removeFromTop (246));
    area.removeFromTop (12);

    const auto placeRow = [&area] (juce::Label& label, juce::Component& control)
    {
        auto row = area.removeFromTop (30);
        label.setBounds (row.removeFromLeft (96));
        control.setBounds (row);
    };

    placeRow (levelLabel, levelMeter);
    placeRow (referenceLabel, referenceSlider);
    placeRow (sensitivityLabel, sensitivitySlider);
}

//==============================================================================
void TuneNestEditor::timerCallback()
{
    const auto reading = listen();
    Note note;

    if (reading.state == PitchTracker::State::pitch)
    {
        note = Note::fromFrequency (reading.frequency, tuner.getReferencePitch(), shownNote);
        shownNote = note.midiNumber;
    }
    else
    {
        shownNote.reset();
    }

    display.show (reading, note);
    levelMeter.update (tuner.takeInputPeak(), 1.0 / kRefreshRate);
}

PitchTracker::Reading TuneNestEditor::listen()
{
    if (const auto rate = tuner.getInputSampleRate(); ! juce::approximatelyEqual (rate, tracker->getSampleRate()))
        tracker = std::make_unique<PitchTracker> (rate);

    tracker->setGate (tuner.getGateDecibels());

    const auto numHeard = tuner.getInputCopy().pull ([this] (const float* samples, int num) { tracker->process (samples, num); });
    ticksWithoutAudio = numHeard > 0 ? 0 : ticksWithoutAudio + 1;

    if (ticksWithoutAudio == kMaxTicksWithoutAudio)
        tracker->reset();

    return tracker->getReading();
}
