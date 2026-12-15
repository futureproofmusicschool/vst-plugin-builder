// PluginEditor.cpp

#include "PluginEditor.h"

StarterSynthEditor::StarterSynthEditor (StarterSynthProcessor& p)
    : AudioProcessorEditor (&p), pluginProcessor (p)
{
    setLookAndFeel (&look);

    waveLabel.setText ("Waveform", juce::dontSendNotification);
    waveLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (waveLabel);

    // The menu's items must be added before the attachment connects it.
    waveMenu.addItemList ({ "Sine", "Saw", "Square", "Triangle" }, 1);
    waveMenu.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (waveMenu);
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        pluginProcessor.parameters, "wave", waveMenu);

    setUpKnob (cutoff,    "cutoff",    "Cutoff");
    setUpKnob (resonance, "resonance", "Resonance");
    setUpKnob (attack,    "attack",    "Attack");
    setUpKnob (release,   "release",   "Release");
    setUpKnob (volume,    "volume",    "Volume");

    // Resizable by dragging the corner, keeping the same shape.
    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 3, baseHeight * 3);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setSize (baseWidth, baseHeight);
    startTimerHz (10);
}

StarterSynthEditor::~StarterSynthEditor()
{
    setLookAndFeel (nullptr);
}

void StarterSynthEditor::setUpKnob (Knob& knob, const juce::String& parameterID, const juce::String& name)
{
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (knob.label);
    addAndMakeVisible (knob.slider);

    knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        pluginProcessor.parameters, parameterID, knob.slider);
}

void StarterSynthEditor::paint (juce::Graphics& g)
{
    const float scale = (float) getWidth() / baseWidth;

    g.fillAll (Palette::background);

    g.setColour (Palette::text);
    g.setFont (juce::FontOptions (22.0f * scale, juce::Font::bold));
    g.drawText (JucePlugin_Name, getLocalBounds().removeFromTop (juce::roundToInt (48 * scale)).reduced (juce::roundToInt (20 * scale), 0),
                juce::Justification::centredLeft);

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

void StarterSynthEditor::resized()
{
    const float scale = (float) getWidth() / baseWidth;
    look.scale = scale;

    auto area = getLocalBounds().withTrimmedTop (juce::roundToInt (48 * scale)).reduced (juce::roundToInt (24 * scale));
    const int columnWidth = area.getWidth() / 6;
    const auto labelFont = juce::FontOptions (15.0f * scale, juce::Font::bold);

    // First column: the waveform menu, centred vertically.
    auto waveColumn = area.removeFromLeft (columnWidth).reduced (juce::roundToInt (6 * scale), 0);
    waveLabel.setFont (labelFont);
    waveLabel.setBounds (waveColumn.removeFromTop (juce::roundToInt (22 * scale)));
    waveMenu.setBounds (waveColumn.withSizeKeepingCentre (waveColumn.getWidth(), juce::roundToInt (28 * scale)));

    Knob* knobs[] = { &cutoff, &resonance, &attack, &release, &volume };
    for (auto* knob : knobs)
    {
        auto column = area.removeFromLeft (columnWidth).reduced (juce::roundToInt (6 * scale), 0);
        knob->label.setFont (labelFont);
        knob->label.setBounds (column.removeFromTop (juce::roundToInt (22 * scale)));
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                                      column.getWidth(), juce::roundToInt (22 * scale));
        knob->slider.setBounds (column);
    }
}

void StarterSynthEditor::timerCallback()
{
    const auto state = pluginProcessor.getSafetyState();
    if (state != shownSafetyState)
    {
        shownSafetyState = state;
        repaint();
    }
}
