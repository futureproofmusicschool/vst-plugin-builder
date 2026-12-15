// PluginProcessor.cpp

#include "PluginProcessor.h"
#include "PluginEditor.h"

StarterEffectProcessor::StarterEffectProcessor()
    : SafeAudioProcessor (BusesProperties()
                              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                          Kind::effect),
      // "StarterEffect" names the saved-settings data. Keep it as it is, even
      // in a renamed copy: changing it makes saved projects lose their settings.
      parameters (*this, nullptr, "StarterEffect", createParameterLayout())
{
    driveParam = parameters.getRawParameterValue ("drive");
    toneParam  = parameters.getRawParameterValue ("tone");
    mixParam   = parameters.getRawParameterValue ("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout StarterEffectProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Attributes = juce::AudioParameterFloatAttributes;

    auto percent = Attributes().withStringFromValueFunction ([] (float v, int)
                                                             { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                               .withValueFromStringFunction ([] (const juce::String& s)
                                                             { return s.getFloatValue() / 100.0f; });

    auto decibels = Attributes().withStringFromValueFunction ([] (float v, int)
                                                              { return juce::String (v, 1) + " dB"; })
                                .withValueFromStringFunction ([] (const juce::String& s)
                                                              { return s.getFloatValue(); });

    return {
        std::make_unique<Float> (juce::ParameterID { "drive", 1 }, "Drive",
                                 juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f, decibels),
        std::make_unique<Float> (juce::ParameterID { "tone", 1 }, "Tone",
                                 juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.75f, percent),
        std::make_unique<Float> (juce::ParameterID { "mix", 1 }, "Mix",
                                 juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f, percent),
    };
}

void StarterEffectProcessor::prepareAudio (double sampleRate, int)
{
    // Runs before audio starts. Set the current knob positions first so the
    // sound starts where the knobs are, with no glide.
    saturator.setDriveDb (driveParam->load());
    saturator.setTone (toneParam->load());
    saturator.setMix (mixParam->load());
    saturator.prepare (sampleRate);
}

bool StarterEffectProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Mono in to mono out, or stereo in to stereo out.
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void StarterEffectProcessor::resetAudio()
{
    // Called after a safety fault and when the host resets the plugin.
    saturator.reset();
}

void StarterEffectProcessor::processAudio (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // The real-time part. Rules here: no memory allocation, no locks, no
    // files. Breaking them causes clicks and dropouts. The safety stage runs
    // automatically after this function.

    // Silence any output channels that have no matching input.
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    saturator.setDriveDb (driveParam->load());
    saturator.setTone (toneParam->load());
    saturator.setMix (mixParam->load());
    saturator.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples());
}

juce::AudioProcessorEditor* StarterEffectProcessor::createEditor()
{
    return new StarterEffectEditor (*this);
}

void StarterEffectProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // The DAW calls this when it saves a project. We store every knob as XML.
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void StarterEffectProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // The DAW calls this when it opens a project.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

// JUCE calls this to create the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StarterEffectProcessor();
}
