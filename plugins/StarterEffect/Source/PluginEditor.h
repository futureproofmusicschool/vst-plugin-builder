// PluginEditor.h
//
// The window you see in the DAW: three labelled knobs with value readouts.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "StarterLook.h"

class StarterEffectEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit StarterEffectEditor (StarterEffectProcessor&);
    ~StarterEffectEditor() override;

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

    StarterEffectProcessor& pluginProcessor;
    StarterLook look;
    Knob drive, tone, mix;

    // The size the layout is designed at. The window can be resized and
    // everything scales from this.
    static constexpr int baseWidth = 520, baseHeight = 260;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StarterEffectEditor)
};
