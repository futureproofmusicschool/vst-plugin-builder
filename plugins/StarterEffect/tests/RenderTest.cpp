// RenderTest.cpp
//
// Loads the whole plugin (as a DAW would, but without one), renders loud
// audio through it at extreme knob settings, and checks the output:
//   - is not silent
//   - has no NaN or infinite samples
//   - never goes above -1 dBFS
// at 44.1, 48, 96 and 192 kHz, in mono and stereo. It also checks that
// saved settings load back correctly.

#include "PluginProcessor.h"
#include "../../../shared/OutputSafety.h"
#include "../../../shared/MiniTest.h"

#include <cmath>

namespace
{
    void setParameter (StarterEffectProcessor& p, const char* id, float normalisedValue)
    {
        p.parameters.getParameter (id)->setValueNotifyingHost (normalisedValue);
    }

    void render (StarterEffectProcessor& p, double sampleRate, int channels)
    {
        const auto layout = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        juce::AudioProcessor::BusesLayout buses;
        buses.inputBuses.add (layout);
        buses.outputBuses.add (layout);
        CHECK (p.setBusesLayout (buses), "plugin accepts mono and stereo");

        const int blockSize = 512;
        p.prepareToPlay (sampleRate, blockSize);

        juce::AudioBuffer<float> buffer (channels, blockSize);
        juce::MidiBuffer midi;
        juce::Random random (1);

        float outputPeak = 0.0f;
        double energy = 0.0;
        bool finite = true;
        const int blocks = (int) (sampleRate * 2.0) / blockSize;

        for (int b = 0; b < blocks; ++b)
        {
            // Very hot input: a +6 dBFS sine plus noise.
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < blockSize; ++i)
                {
                    const double t = (double) (b * blockSize + i) / sampleRate;
                    buffer.setSample (c, i, (float) (2.0 * std::sin (2.0 * juce::MathConstants<double>::pi * 110.0 * t))
                                                + random.nextFloat() - 0.5f);
                }

            // One block contains a NaN, as if a bug upstream produced one.
            if (b == 10)
                buffer.setSample (0, 3, std::numeric_limits<float>::quiet_NaN());

            p.processBlock (buffer, midi);

            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < blockSize; ++i)
                {
                    const float v = buffer.getSample (c, i);
                    finite = finite && std::isfinite (v);
                    outputPeak = std::max (outputPeak, std::abs (v));
                    energy += (double) v * v;
                }
        }

        p.releaseResources();

        const double rms = std::sqrt (energy / ((double) blocks * blockSize * channels));
        std::printf ("  %6.0f Hz, %d ch: peak %.2f dBFS, rms %.2f dBFS\n", sampleRate, channels,
                     20.0 * std::log10 (std::max (outputPeak, 1e-9f)), 20.0 * std::log10 (std::max (rms, 1e-9)));

        CHECK (finite, "no NaN or infinity in the output");
        CHECK (outputPeak <= OutputSafety::ceiling, "output never above -1 dBFS");
        CHECK (rms > 0.01, "output is not silent");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;

    struct Setting { const char* name; float drive, tone, mix; };
    const Setting settings[] = {
        { "everything up",        1.0f, 1.0f, 1.0f },
        { "full drive, dark",     1.0f, 0.0f, 1.0f },
        { "no drive, all dry",    0.0f, 0.0f, 0.0f },
    };

    for (const auto& s : settings)
    {
        std::printf ("%s\n", s.name);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int channels : { 1, 2 })
            {
                StarterEffectProcessor p;
                setParameter (p, "drive", s.drive);
                setParameter (p, "tone",  s.tone);
                setParameter (p, "mix",   s.mix);
                render (p, sr, channels);
            }
    }

    // Saving and loading settings.
    {
        StarterEffectProcessor original;
        setParameter (original, "drive", 0.8f);
        setParameter (original, "tone",  0.2f);
        setParameter (original, "mix",   0.4f);
        juce::MemoryBlock saved;
        original.getStateInformation (saved);

        StarterEffectProcessor restored;
        restored.setStateInformation (saved.getData(), (int) saved.getSize());
        for (auto* id : { "drive", "tone", "mix" })
            CHECK (std::abs (restored.parameters.getParameter (id)->getValue()
                             - original.parameters.getParameter (id)->getValue()) < 1e-6f,
                   "saved settings load back");
    }

    return MiniTest::finish();
}
