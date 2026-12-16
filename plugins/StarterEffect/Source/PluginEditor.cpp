// PluginEditor.cpp

#include "PluginEditor.h"

StarterEffectEditor::StarterEffectEditor (StarterEffectProcessor& p)
    : AudioProcessorEditor (&p), pluginProcessor (p)
{
    setLookAndFeel (&look);

    setUpKnob (drive, "drive", "Drive");
    setUpKnob (tone,  "tone",  "Tone");
    setUpKnob (mix,   "mix",   "Mix");

    // Resizable by dragging the corner, keeping the same shape.
    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 3, baseHeight * 3);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setSize (baseWidth, baseHeight);
    startTimerHz (10);
}

StarterEffectEditor::~StarterEffectEditor()
{
    setLookAndFeel (nullptr);
}

void StarterEffectEditor::setUpKnob (Knob& knob, const juce::String& parameterID, const juce::String& name)
{
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (knob.label);
    addAndMakeVisible (knob.slider);

    // The attachment keeps the knob and the parameter in step, in both
    // directions, and gives the readout the parameter's own text (like "6.0 dB").
    knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        pluginProcessor.parameters, parameterID, knob.slider);
}

void StarterEffectEditor::paint (juce::Graphics& g)
{
    const float scale = (float) getWidth() / baseWidth;

    g.fillAll (Palette::background);

    // Title
    g.setColour (Palette::text);
    g.setFont (juce::FontOptions (22.0f * scale, juce::Font::bold));
    g.drawText (JucePlugin_Name, getLocalBounds().removeFromTop (juce::roundToInt (48 * scale)).reduced (juce::roundToInt (20 * scale), 0),
                juce::Justification::centredLeft);

    // Panel behind the knobs
    // Safety message, shown only while the output is muted by a fault.
    if (shownSafetyState != OutputSafety::State::ok)
    {
        g.setColour (juce::Colour (0xffff5a5a));
        g.setFont (juce::FontOptions (13.0f * scale, juce::Font::bold));
        g.drawText (shownSafetyState == OutputSafety::State::latched
                        ? "Muted: sound kept going out of range. Reload the plugin."
                        : "Muted for a moment: sound went out of range",
                    getLocalBounds().removeFromTop (juce::roundToInt (48 * scale)).reduced (juce::roundToInt (20 * scale), 0),
                    juce::Justification::centredRight);
    }

    g.setColour (Palette::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().withTrimmedTop (48.0f * scale).reduced (12.0f * scale), 10.0f * scale);
}

void StarterEffectEditor::resized()
{
    const float scale = (float) getWidth() / baseWidth;
    look.scale = scale;
    auto area = getLocalBounds().withTrimmedTop (juce::roundToInt (48 * scale)).reduced (juce::roundToInt (24 * scale));

    Knob* knobs[] = { &drive, &tone, &mix };
    const int columnWidth = area.getWidth() / 3;

    for (auto* knob : knobs)
    {
        auto column = area.removeFromLeft (columnWidth).reduced (juce::roundToInt (6 * scale), 0);
        knob->label.setFont (juce::FontOptions (15.0f * scale, juce::Font::bold));
        knob->label.setBounds (column.removeFromTop (juce::roundToInt (22 * scale)));
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                                      column.getWidth(), juce::roundToInt (22 * scale));
        knob->slider.setBounds (column);
    }
}

void StarterEffectEditor::timerCallback()
{
    const auto state = pluginProcessor.getSafetyState();
    if (state != shownSafetyState)
    {
        shownSafetyState = state;
        repaint();
    }
}
