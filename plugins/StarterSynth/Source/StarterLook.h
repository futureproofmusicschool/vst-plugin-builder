// StarterLook.h
//
// How this plugin looks: colours, fonts and the knob drawing.
// Change the colours below to restyle the whole window.
// This file belongs to this plugin only, so changing it never affects
// another plugin.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Palette
{
    const juce::Colour background { 0xff15171c };   // window
    const juce::Colour panel      { 0xff1f2229 };   // area behind the knobs
    const juce::Colour track      { 0xff343944 };   // unlit part of a knob ring (blue here, orange in StarterEffect)
    const juce::Colour accent     { 0xff4fc3f7 };   // lit part of a knob ring (blue here, orange in StarterEffect)
    const juce::Colour text       { 0xffe8e8ec };   // labels
    const juce::Colour dimText    { 0xff9aa0ab };   // value readouts
}

class StarterLook : public juce::LookAndFeel_V4
{
public:
    StarterLook()
    {
        setColour (juce::Slider::textBoxTextColourId,       Palette::dimText);
        setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId,               Palette::text);
        setColour (juce::ComboBox::backgroundColourId,      Palette::track);
        setColour (juce::ComboBox::textColourId,            Palette::text);
        setColour (juce::ComboBox::outlineColourId,         juce::Colours::transparentBlack);
        setColour (juce::ComboBox::arrowColourId,           Palette::accent);
        setColour (juce::PopupMenu::backgroundColourId,     Palette::panel);
        setColour (juce::PopupMenu::textColourId,           Palette::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::accent);
    }

    // The editor sets this when the window is resized, so text grows with it.
    float scale = 1.0f;

    // Font for the value readout under each knob.
    juce::Font getLabelFont (juce::Label& label) override
    {
        if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
            return juce::FontOptions (14.0f * scale);
        return label.getFont();
    }

    // Draws a knob: a dark circle, a grey ring, and a coloured ring that
    // grows as the value goes up.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        auto bounds   = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        auto size     = juce::jmin (bounds.getWidth(), bounds.getHeight());
        auto area     = bounds.withSizeKeepingCentre (size, size);
        auto ringWidth = juce::jmax (3.0f, size * 0.08f);
        auto radius   = (size - ringWidth) * 0.5f;
        auto centre   = area.getCentre();
        auto angle    = startAngle + position * (endAngle - startAngle);

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (Palette::track);
        g.strokePath (track, juce::PathStrokeType (ringWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path lit;
        lit.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (Palette::accent);
        g.strokePath (lit, juce::PathStrokeType (ringWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        auto knobRadius = radius - ringWidth * 1.5f;
        g.setColour (Palette::panel.brighter (0.15f));
        g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

        // Pointer line showing where the knob is set.
        auto pointer = juce::Line<float> (centre.getPointOnCircumference (knobRadius * 0.35f, angle),
                                          centre.getPointOnCircumference (knobRadius * 0.9f, angle));
        g.setColour (Palette::text);
        g.drawLine (pointer, juce::jmax (2.0f, size * 0.03f));
    }
};
