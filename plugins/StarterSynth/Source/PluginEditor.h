// PluginEditor.h
//
// The window you see in the DAW: a waveform menu and five labelled knobs
// with value readouts.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "StarterLook.h"

class StarterSynthEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit StarterSynthEditor (StarterSynthProcessor&);
    ~StarterSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Checks a few times a second whether the safety stage has muted the
    // output, and shows a message in the title bar if so.
    void timerCallback() override;
    OutputSafety::State shownSafetyState = OutputSafety::State::ok;

    // One knob with its name above it and its value below it.
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setUpKnob (Knob&, const juce::String& parameterID, const juce::String& name);

    StarterSynthProcessor& pluginProcessor;
    StarterLook look;

    juce::Label waveLabel;
    juce::ComboBox waveMenu;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;

    Knob cutoff, resonance, attack, release, volume;

    // The size the layout is designed at. The window can be resized and
    // everything scales from this.
    static constexpr int baseWidth = 640, baseHeight = 300;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StarterSynthEditor)
};
