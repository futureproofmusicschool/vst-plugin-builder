// RenderTest.cpp
//
// Loads the whole plugin (as a DAW would, but without one), plays a big
// chord through it at extreme knob settings, and checks the output:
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
    void setParameter (StarterSynthProcessor& p, const char* id, float normalisedValue)
    {
        p.parameters.getParameter (id)->setValueNotifyingHost (normalisedValue);
    }

    void render (StarterSynthProcessor& p, double sampleRate, int channels)
    {
        juce::AudioProcessor::BusesLayout buses;
        buses.outputBuses.add (channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
        CHECK (p.setBusesLayout (buses), "plugin accepts mono and stereo");

        const int blockSize = 512;
        p.prepareToPlay (sampleRate, blockSize);

        juce::AudioBuffer<float> buffer (channels, blockSize);
        float outputPeak = 0.0f;
        double energy = 0.0;
        bool finite = true;
        const int blocks = (int) (sampleRate * 2.0) / blockSize;

        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;

            // Block 0: a 12-note chord at full velocity, more notes than
            // voices, so voice stealing happens too. After 1 second: let go.
            if (b == 0)
                for (int n = 0; n < 12; ++n)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 36 + n * 5, (juce::uint8) 127), n * 7);
            if (b == blocks / 2)
                for (int n = 0; n < 12; ++n)
                    midi.addEvent (juce::MidiMessage::noteOff (1, 36 + n * 5), 0);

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
        CHECK (rms > 0.001, "output is not silent");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;

    // Normalised knob positions (0 = fully left, 1 = fully right).
    struct Setting { const char* name; float wave, cutoff, resonance, attack, release, volume; };
    const Setting settings[] = {
        { "square, filter open, full resonance, full volume", 2.0f / 3.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f },
        { "saw, filter low, full resonance, full volume",     1.0f / 3.0f, 0.2f, 1.0f, 0.0f, 1.0f, 1.0f },
        { "sine, slowest attack, longest release",            0.0f,        0.5f, 0.0f, 1.0f, 1.0f, 1.0f },
    };

    for (const auto& s : settings)
    {
        std::printf ("%s\n", s.name);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int channels : { 1, 2 })
            {
                StarterSynthProcessor p;
                setParameter (p, "wave",      s.wave);
                setParameter (p, "cutoff",    s.cutoff);
                setParameter (p, "resonance", s.resonance);
                setParameter (p, "attack",    s.attack);
                setParameter (p, "release",   s.release);
                setParameter (p, "volume",    s.volume);
                render (p, sr, channels);
            }
    }

    // Typing into a value readout: text turns back into the right value.
    {
        StarterSynthProcessor p;
        auto valueFor = [&p] (const char* id, const char* text)
        {
            auto* param = p.parameters.getParameter (id);
            return param->convertFrom0to1 (param->getValueForText (text));
        };
        CHECK (std::abs (valueFor ("cutoff", "2 kHz") - 2000.0f) < 1.0f, "typing 2 kHz sets 2000 Hz");
        CHECK (std::abs (valueFor ("cutoff", "500 Hz") - 500.0f) < 1.0f, "typing 500 Hz sets 500 Hz");
        CHECK (std::abs (valueFor ("attack", "250 ms") - 0.25f) < 0.001f, "typing 250 ms sets 0.25 s");
        CHECK (std::abs (valueFor ("release", "2 s") - 2.0f) < 0.001f, "typing 2 s sets 2 s");
        CHECK (std::abs (valueFor ("volume", "-12.0 dB") + 12.0f) < 0.01f, "typing -12 dB sets -12 dB");
        CHECK (p.parameters.getParameter ("volume")->getLabel().isEmpty(), "no separate unit label, so hosts don't show dB twice");
    }

    // At the default settings, a big chord must stay under the safety
    // ceiling on its own: the safety stage is a net, not part of the sound.
    for (float wave : { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f })
    {
        StarterSynthProcessor p;
        setParameter (p, "wave", wave);
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        float defaultPeak = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                for (int note : { 36, 43, 48, 52, 55, 60, 64, 67 })   // a wide C major chord
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 127), 0);
            p.processBlock (buffer, midi);
            defaultPeak = std::max (defaultPeak, buffer.getMagnitude (0, 512));
        }
        std::printf ("defaults, 8-note chord, wave %.2f: peak %.2f dBFS\n", wave, 20.0 * std::log10 (defaultPeak));
        CHECK (defaultPeak < OutputSafety::ceiling, "an 8-note chord at default settings stays under -1 dBFS");
    }

    {
        StarterSynthProcessor original;
        setParameter (original, "wave",   1.0f);
        setParameter (original, "cutoff", 0.3f);
        setParameter (original, "attack", 0.7f);
        juce::MemoryBlock saved;
        original.getStateInformation (saved);

        StarterSynthProcessor restored;
        restored.setStateInformation (saved.getData(), (int) saved.getSize());
        for (auto* id : { "wave", "cutoff", "resonance", "attack", "release", "volume" })
            CHECK (std::abs (restored.parameters.getParameter (id)->getValue()
                             - original.parameters.getParameter (id)->getValue()) < 1e-6f,
                   "saved settings load back");
    }

    return MiniTest::finish();
}
