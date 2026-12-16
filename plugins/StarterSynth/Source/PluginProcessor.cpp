// PluginProcessor.cpp

#include "PluginProcessor.h"
#include "PluginEditor.h"

StarterSynthProcessor::StarterSynthProcessor()
    : SafeAudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                          Kind::instrument),
      // "StarterSynth" names the saved-settings data. Keep it as it is, even
      // in a renamed copy: changing it makes saved projects lose their settings.
      parameters (*this, nullptr, "StarterSynth", createParameterLayout())
{
    waveParam      = parameters.getRawParameterValue ("wave");
    cutoffParam    = parameters.getRawParameterValue ("cutoff");
    resonanceParam = parameters.getRawParameterValue ("resonance");
    attackParam    = parameters.getRawParameterValue ("attack");
    releaseParam   = parameters.getRawParameterValue ("release");
    volumeParam    = parameters.getRawParameterValue ("volume");
}

juce::AudioProcessorValueTreeState::ParameterLayout StarterSynthProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Attributes = juce::AudioParameterFloatAttributes;

    // A range whose middle sits at `centre`, so the knob spends more of its
    // travel on the small values (useful for times and frequencies).
    auto skewed = [] (float min, float max, float centre)
    {
        juce::NormalisableRange<float> range (min, max);
        range.setSkewForCentre (centre);
        return range;
    };

    // Each readout turns the value into text, and turns typed text back into
    // a value, so typing "2 kHz" or "250 ms" into a readout works.
    auto hertz = Attributes().withStringFromValueFunction ([] (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    })
    .withValueFromStringFunction ([] (const juce::String& s)
    {
        const bool kilo = s.containsIgnoreCase ("k");
        return s.getFloatValue() * (kilo ? 1000.0f : 1.0f);
    });

    auto seconds = Attributes().withStringFromValueFunction ([] (float v, int)
    {
        return v >= 1.0f ? juce::String (v, 2) + " s" : juce::String (juce::roundToInt (v * 1000.0f)) + " ms";
    })
    .withValueFromStringFunction ([] (const juce::String& s)
    {
        const bool milli = s.containsIgnoreCase ("ms");
        return s.getFloatValue() * (milli ? 0.001f : 1.0f);
    });

    auto percent = Attributes().withStringFromValueFunction ([] (float v, int)
                                                             { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                               .withValueFromStringFunction ([] (const juce::String& s)
                                                             { return s.getFloatValue() / 100.0f; });

    auto decibels = Attributes().withStringFromValueFunction ([] (float v, int)
                                                              { return juce::String (v, 1) + " dB"; })
                                .withValueFromStringFunction ([] (const juce::String& s)
                                                              { return s.getFloatValue(); });

    return {
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "wave", 1 }, "Waveform",
                                                      juce::StringArray { "Sine", "Saw", "Square", "Triangle" }, 1),
        std::make_unique<Float> (juce::ParameterID { "cutoff", 1 }, "Cutoff",
                                 skewed (20.0f, 20000.0f, 1000.0f), 4000.0f, hertz),
        std::make_unique<Float> (juce::ParameterID { "resonance", 1 }, "Resonance",
                                 juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.2f, percent),
        std::make_unique<Float> (juce::ParameterID { "attack", 1 }, "Attack",
                                 skewed (0.001f, 5.0f, 0.2f), 0.01f, seconds),
        std::make_unique<Float> (juce::ParameterID { "release", 1 }, "Release",
                                 skewed (0.005f, 10.0f, 0.5f), 0.3f, seconds),
        std::make_unique<Float> (juce::ParameterID { "volume", 1 }, "Volume",
                                 juce::NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -6.0f, decibels),
    };
}

void StarterSynthProcessor::updateEngineSettings()
{
    if (const float w = waveParam->load(); std::isfinite (w))
        engine.setWave ((SynthEngine::Wave) juce::jlimit (0, 3, juce::roundToInt (w)));
    engine.setCutoffHz (cutoffParam->load());
    engine.setResonance (resonanceParam->load());
    engine.setAttackSeconds (attackParam->load());
    engine.setReleaseSeconds (releaseParam->load());
    engine.setVolumeDb (volumeParam->load());
}

void StarterSynthProcessor::prepareAudio (double sampleRate, int)
{
    updateEngineSettings();
    engine.prepare (sampleRate);
}

bool StarterSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void StarterSynthProcessor::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
        engine.noteOn (message.getNoteNumber(), message.getFloatVelocity());
    else if (message.isNoteOff())
        engine.noteOff (message.getNoteNumber());
    else if (message.isAllSoundOff())
        engine.allSoundOff();          // stop everything within 5 ms
    else if (message.isAllNotesOff())
        engine.allNotesOff();          // release every note normally
    else if (message.isSustainPedalOn())
        engine.setSustainPedal (true);
    else if (message.isSustainPedalOff())
        engine.setSustainPedal (false);
    else if (message.isPitchWheel())
        engine.setPitchBend ((message.getPitchWheelValue() - 8192) / 8192.0f);
}

void StarterSynthProcessor::resetAudio()
{
    // Called after a safety fault and when the host resets the plugin.
    engine.reset();
}

void StarterSynthProcessor::processAudio (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // The real-time part. Rules here: no memory allocation, no locks, no
    // files. Breaking them causes clicks and dropouts. The safety stage runs
    // automatically after this function.

    updateEngineSettings();

    // Play the audio up to each MIDI event, then apply the event, so notes
    // start exactly where they are in the DAW, not at the start of the block.
    auto* const* channels = buffer.getArrayOfWritePointers();
    const int numChannels = buffer.getNumChannels();
    int position = 0;

    for (const auto event : midi)
    {
        const int eventPosition = juce::jlimit (0, buffer.getNumSamples(), event.samplePosition);
        engine.render (channels, numChannels, position, eventPosition - position);
        position = eventPosition;
        handleMidi (event.getMessage());
    }
    engine.render (channels, numChannels, position, buffer.getNumSamples() - position);
}

juce::AudioProcessorEditor* StarterSynthProcessor::createEditor()
{
    return new StarterSynthEditor (*this);
}

void StarterSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void StarterSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

// JUCE calls this to create the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StarterSynthProcessor();
}
