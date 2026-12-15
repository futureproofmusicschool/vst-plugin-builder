// RenderTest.cpp
//
// Loads the whole plugin (as a DAW would, but without one) and renders audio
// through it offline. For every knob the plugin has (read from the plugin
// itself, so knobs you add are covered too) it tries all knobs at minimum,
// all at maximum, the defaults, and several random settings, at 44.1 and
// 192 kHz, in mono and stereo, with normal and very hot (+6 dBFS) input.
// Each render must:
//   - contain no NaN or infinite samples,
//   - not be silent,
//   - never trip the safety stage (sane input must never look like a fault).
// It also checks that Mix at 0 % passes a +6 dBFS signal through unchanged,
// that a NaN fed in is muted and the sound comes back, and that saved
// settings load back.

#include "PluginProcessor.h"
#include "../../../shared/MiniTest.h"

#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace
{
    struct Result { float peak = 0.0f; double rms = 0.0; bool finite = true; };

    void setAll (StarterEffectProcessor& p, const std::vector<float>& normalisedValues)
    {
        auto params = p.getParameters();
        for (int i = 0; i < params.size(); ++i)
            params[i]->setValueNotifyingHost (normalisedValues[(size_t) i]);
    }

    void prepare (StarterEffectProcessor& p, double sampleRate, int channels)
    {
        const auto layout = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        juce::AudioProcessor::BusesLayout buses;
        buses.inputBuses.add (layout);
        buses.outputBuses.add (layout);
        CHECK (p.setBusesLayout (buses), "plugin accepts mono and stereo");
        p.prepareToPlay (sampleRate, 512);
    }

    // amplitude 0.5 is a normal level; 2.0 is +6 dBFS.
    Result render (StarterEffectProcessor& p, double sampleRate, int channels, float amplitude,
                   double seconds, int nanAtBlock = -1)
    {
        juce::AudioBuffer<float> buffer (channels, 512);
        juce::MidiBuffer midi;
        juce::Random random (1);
        Result r;
        double energy = 0.0;
        const int blocks = (int) (sampleRate * seconds) / 512;

        for (int b = 0; b < blocks; ++b)
        {
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (double) (b * 512 + i) / sampleRate;
                    buffer.setSample (c, i, amplitude * (0.8f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 110.0 * t)
                                                         + 0.2f * (random.nextFloat() * 2.0f - 1.0f)));
                }
            if (b == nanAtBlock)
                buffer.setSample (0, 3, std::numeric_limits<float>::quiet_NaN());

            p.processBlock (buffer, midi);

            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < 512; ++i)
                {
                    const float v = buffer.getSample (c, i);
                    r.finite = r.finite && std::isfinite (v);
                    r.peak = std::max (r.peak, std::abs (v));
                    energy += (double) v * v;
                }
        }
        r.rms = std::sqrt (energy / ((double) blocks * 512 * channels));
        return r;
    }

    double dB (double x) { return 20.0 * std::log10 (std::max (x, 1e-9)); }
}

static void testParameterSweep()
{
    StarterEffectProcessor probe;
    const auto numParams = (size_t) probe.getParameters().size();

    struct Setting { std::string name; std::vector<float> values; };
    std::vector<Setting> settings;
    settings.push_back ({ "all knobs at minimum", std::vector<float> (numParams, 0.0f) });
    settings.push_back ({ "all knobs at maximum", std::vector<float> (numParams, 1.0f) });
    std::vector<float> defaults;
    for (auto* param : probe.getParameters())
        defaults.push_back (param->getDefaultValue());
    settings.push_back ({ "defaults", defaults });
    juce::Random random (2026);
    for (int k = 0; k < 5; ++k)
    {
        std::vector<float> values;
        for (size_t i = 0; i < numParams; ++i)
            values.push_back (random.nextFloat());
        settings.push_back ({ "random setting " + std::to_string (k + 1), values });
    }

    for (const auto& s : settings)
        for (double sr : { 44100.0, 192000.0 })
            for (int channels : { 1, 2 })
                for (float amplitude : { 0.5f, 2.0f })
                {
                    StarterEffectProcessor p;
                    setAll (p, s.values);
                    prepare (p, sr, channels);
                    const auto r = render (p, sr, channels, amplitude, 1.0);
                    std::printf ("  %-22s %6.0f Hz %d ch, input %+5.1f dBFS: peak %+6.2f dBFS, rms %+6.2f dBFS, safety trips %d\n",
                                 s.name.c_str(), sr, channels, dB (amplitude), dB (r.peak), dB (r.rms), p.getSafetyTrips());
                    CHECK (r.finite, "no NaN or infinity in the output");
                    CHECK (r.rms > 1e-4, "output is not silent");
                    CHECK (p.getSafetyTrips() == 0, "sane input never trips the safety stage");
                }
}

static void testMixZeroPassesHotSignalUnchanged()
{
    StarterEffectProcessor p;
    p.parameters.getParameter ("mix")->setValueNotifyingHost (0.0f);
    p.parameters.getParameter ("drive")->setValueNotifyingHost (1.0f);
    prepare (p, 48000.0, 2);

    juce::AudioBuffer<float> buffer (2, 512), original (2, 512);
    juce::MidiBuffer midi;
    bool identical = true;
    for (int b = 0; b < 100; ++b)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                buffer.setSample (c, i, 2.0f * (float) std::sin (0.01 * (b * 512 + i) + c));
        original.makeCopyOf (buffer);
        p.processBlock (buffer, midi);
        for (int c = 0; c < 2; ++c)
            identical = identical && std::memcmp (buffer.getReadPointer (c), original.getReadPointer (c),
                                                  512 * sizeof (float)) == 0;   // bit for bit
    }
    CHECK (identical, "Mix at 0 % passes a +6 dBFS signal through unchanged");
    CHECK (p.getSafetyTrips() == 0, "and the safety stage stays quiet");
}

static void testNanIsMutedAndSoundReturns()
{
    StarterEffectProcessor p;
    prepare (p, 48000.0, 2);
    // NaN in block 10; render 2 s in total.
    const auto r = render (p, 48000.0, 2, 0.5f, 2.0, 10);
    CHECK (r.finite, "a NaN in the input never reaches the output");
    CHECK (p.getSafetyTrips() == 1, "the NaN trips the safety stage once");
    CHECK (p.getSafetyState() == OutputSafety::State::ok, "and the sound has come back by the end");
    CHECK (r.rms > 0.01, "sound comes back after the mute");
}

static void testStateRoundTrip()
{
    StarterEffectProcessor original;
    juce::Random random (7);
    for (auto* param : original.getParameters())
        param->setValueNotifyingHost (random.nextFloat());
    juce::MemoryBlock saved;
    original.getStateInformation (saved);

    StarterEffectProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    auto a = original.getParameters(), b = restored.getParameters();
    for (int i = 0; i < a.size(); ++i)
        CHECK (std::abs (a[i]->getValue() - b[i]->getValue()) < 1e-6f, "saved settings load back");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    testParameterSweep();
    testMixZeroPassesHotSignalUnchanged();
    testNanIsMutedAndSoundReturns();
    testStateRoundTrip();
    return MiniTest::finish();
}
