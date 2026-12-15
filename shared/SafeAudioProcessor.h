// SafeAudioProcessor.h
//
// The base class for every starter-based plugin. It owns the audio callback
// (processBlock) and always runs the safety stage (OutputSafety.h) after the
// plugin's own sound code. A plugin writes its sound code in processAudio(),
// never in processBlock(), which is marked `final` so it can't be replaced
// by accident.
//
//   Your plugin                         This class
//   -----------                         ----------
//   prepareAudio()    <- called by      prepareToPlay()
//   processAudio()    <- called by      processBlock(), then the safety stage
//   resetAudio()      <- called by      reset(), and after a safety fault
//
// Effects and instruments get different safety settings:
//   - Instrument: a fault is any sample above +12 dBFS (or NaN/infinite), and
//     the output is also held at or below -1 dBFS.
//   - Effect: a fault is any sample above 4 x the loudest input sample in the
//     block (at least 4.0, i.e. about +12 dBFS), or NaN/infinite. There is no
//     ceiling, so a clean hot signal passes through unchanged.
//
// Keep this file shared and unedited: every plugin made from a starter uses it.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "OutputSafety.h"

class SafeAudioProcessor : public juce::AudioProcessor
{
public:
    enum class Kind { effect, instrument };

    SafeAudioProcessor (const BusesProperties& buses, Kind kindOfPlugin)
        : AudioProcessor (buses), kind (kindOfPlugin) {}

    void prepareToPlay (double sampleRate, int maximumBlockSize) final
    {
        safety.prepare (sampleRate);
        prepareAudio (sampleRate, maximumBlockSize);
    }

    void reset() final
    {
        safety.reset();
        resetAudio();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) final
    {
        juce::ScopedNoDenormals noDenormals;

        // Effects: remember how loud the input is, so legitimately hot input
        // never counts as a fault.
        float faultThreshold = OutputSafety::plusTwelveDbfs;
        if (kind == Kind::effect)
        {
            float inputPeak = 0.0f;
            for (int c = 0; c < getTotalNumInputChannels(); ++c)
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                    if (const float x = std::abs (buffer.getSample (c, i)); std::isfinite (x))
                        inputPeak = std::max (inputPeak, x);
            faultThreshold = 4.0f * std::max (1.0f, inputPeak);
        }

        processAudio (buffer, midi);

        const float ceiling = kind == Kind::instrument ? OutputSafety::minusOneDbfs
                                                       : OutputSafety::noCeiling;
        if (safety.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(),
                            buffer.getNumSamples(), faultThreshold, ceiling))
            resetAudio();
    }

    // Lets the window show when the output is muted by a fault.
    OutputSafety::State getSafetyState() const noexcept { return safety.getState(); }
    int getSafetyTrips() const noexcept                 { return safety.getTotalTrips(); }

protected:
    virtual void prepareAudio (double sampleRate, int maximumBlockSize) = 0;
    virtual void processAudio (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) = 0;
    virtual void resetAudio() = 0;

private:
    const Kind kind;
    OutputSafety safety;
};
