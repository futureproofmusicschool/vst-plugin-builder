// PluginProcessor.h
//
// The audio side of StarterEffect: its knobs (parameters), saving and loading
// settings, and the audio processing itself.
//
// It derives from SafeAudioProcessor, which runs the safety stage after
// processAudio() on every block. Put sound code in processAudio(), not in
// processBlock().

#pragma once

#include "../../../shared/SafeAudioProcessor.h"
#include "dsp/TapeSaturator.h"

class StarterEffectProcessor : public SafeAudioProcessor
{
public:
    StarterEffectProcessor();

    // The list of knobs. Each has an ID (used to save settings, so don't
    // rename it once people use the plugin), a name, a range and a default.
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                        { return true; }

    const juce::String getName() const override            { return JucePlugin_Name; }
    bool acceptsMidi() const override                      { return false; }
    bool producesMidi() const override                     { return false; }
    double getTailLengthSeconds() const override           { return 0.0; }

    int getNumPrograms() override                          { return 1; }
    int getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                  {}
    const juce::String getProgramName (int) override       { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Holds the current value of every knob, plus undo and automation.
    juce::AudioProcessorValueTreeState parameters;

protected:
    void prepareAudio (double sampleRate, int maximumBlockSize) override;
    void processAudio (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void resetAudio() override;

private:
    TapeSaturator saturator;

    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* toneParam  = nullptr;
    std::atomic<float>* mixParam   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StarterEffectProcessor)
};
