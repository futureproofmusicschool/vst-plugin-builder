// RenderTest.cpp
//
// Loads the whole plugin (as a DAW would, but without one) and plays a big
// chord through it offline, with more notes than voices so voice stealing
// happens too. For every knob the plugin has (read from the plugin itself, so
// knobs you add are covered too) it tries all knobs at minimum, all at
// maximum, the defaults, and several random settings, at 44.1 and 192 kHz,
// in mono and stereo. Each render must:
//   - contain no NaN or infinite samples,
//   - not be silent,
//   - never go above -1 dBFS,
//   - never trip the safety stage (sane settings must never look like a fault).
// It also checks that NaN knob values from a host are harmless, that typed
// values parse, that a default chord has headroom, and
// that saved settings load back.

#include "PluginProcessor.h"
#include "../../../shared/MiniTest.h"

#include <cmath>
#include <limits>
#include <vector>

namespace
{
    struct Result { float peak = 0.0f; double rms = 0.0; bool finite = true; };

    void prepare (StarterSynthProcessor& p, double sampleRate, int channels)
    {
        juce::AudioProcessor::BusesLayout buses;
        buses.outputBuses.add (channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
        CHECK (p.setBusesLayout (buses), "plugin accepts mono and stereo");
        p.prepareToPlay (sampleRate, 512);
    }

    // A 12-note chord at full velocity, held for 1 s, then released.
    Result render (StarterSynthProcessor& p, double sampleRate, int channels, double seconds,
                   std::function<void (int block)> beforeBlock = {})
    {
        juce::AudioBuffer<float> buffer (channels, 512);
        Result r;
        double energy = 0.0;
        const int blocks = (int) (sampleRate * seconds) / 512;
        const int releaseBlock = (int) sampleRate / 512;

        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                for (int n = 0; n < 12; ++n)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 36 + n * 5, (juce::uint8) 127), n * 7);
            if (b == releaseBlock)
                for (int n = 0; n < 12; ++n)
                    midi.addEvent (juce::MidiMessage::noteOff (1, 36 + n * 5), 0);

            // Garbage left in the buffer by a host must never leak out.
            buffer.setSample (0, 0, std::numeric_limits<float>::quiet_NaN());

            if (beforeBlock)
                beforeBlock (b);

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

    double dB (double x) { return 20.0 * std::log10 (std::max (x, 1e-12)); }
}

static void testParameterSweep()
{
    StarterSynthProcessor probe;
    const auto numParams = (size_t) probe.getParameters().size();

    struct Setting { std::string name; std::vector<float> values; };
    std::vector<Setting> settings;
    settings.push_back ({ "all knobs at minimum", std::vector<float> (numParams, 0.0f) });
    settings.push_back ({ "all knobs at maximum", std::vector<float> (numParams, 1.0f) });
    std::vector<float> defaults;
    for (auto* param : probe.getParameters())
        defaults.push_back (param->getDefaultValue());
    settings.push_back ({ "defaults", defaults });
    // The loudest corners: every waveform, fastest attack, full resonance and
    // volume, filter at several points.
    for (float wave : { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f })
        for (float cutoff : { 0.3f, 0.6f, 1.0f })
        {
            std::vector<float> values (numParams, 0.0f);
            auto params = probe.getParameters();
            for (size_t i = 0; i < numParams; ++i)
            {
                const auto id = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[(int) i])->paramID;
                values[i] = id == "wave" ? wave : id == "cutoff" ? cutoff : id == "attack" ? 0.0f
                          : id == "release" ? 0.3f : 1.0f;
            }
            settings.push_back ({ "loud corner w" + std::to_string ((int) (wave * 3 + 0.5f)) + " c" + std::to_string ((int) (cutoff * 10 + 0.5f)), values });
        }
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
            {
                StarterSynthProcessor p;
                auto params = p.getParameters();
                for (int i = 0; i < params.size(); ++i)
                    params[i]->setValueNotifyingHost (s.values[(size_t) i]);
                prepare (p, sr, channels);
                const auto r = render (p, sr, channels, 2.0);
                std::printf ("  %-22s %6.0f Hz %d ch: peak %+7.2f dBFS, rms %+7.2f dBFS, safety trips %d\n",
                             s.name.c_str(), sr, channels, dB (r.peak), dB (r.rms), p.getSafetyTrips());
                CHECK (r.finite, "no NaN or infinity in the output");
                CHECK (r.rms > 1e-6, "output is not silent");
                CHECK (r.peak <= OutputSafety::minusOneDbfs, "output never above -1 dBFS");
                CHECK (p.getSafetyTrips() == 0, "sane settings never trip the safety stage");
            }
}

static void testNanFromHostIsHarmless()
{
    // A NaN value arriving for a knob (a broken host, or a maths bug in code
    // that sets parameters) for one block must not break the sound: the
    // sound code ignores it, nothing trips, and the synth keeps playing.
    // (render() also leaves a NaN in the buffer before every block, which
    // must never leak out.)
    StarterSynthProcessor p;
    prepare (p, 48000.0, 2);
    std::vector<std::atomic<float>*> raw;
    for (auto* id : { "wave", "cutoff", "resonance", "attack", "release", "volume" })
        raw.push_back (p.parameters.getRawParameterValue (id));
    std::vector<float> good;
    for (auto* r : raw) good.push_back (r->load());

    const auto r = render (p, 48000.0, 2, 1.0, [&] (int block)
    {
        if (block == 10) for (auto* v : raw) v->store (std::numeric_limits<float>::quiet_NaN());
        if (block == 11) for (size_t i = 0; i < raw.size(); ++i) raw[i]->store (good[i]);
    });
    CHECK (r.finite, "NaN knob values never reach the output");
    CHECK (p.getSafetyTrips() == 0, "and don't even trip the safety stage");

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    p.processBlock (buffer, midi);
    float later = 0.0f;
    for (int b = 0; b < 20; ++b)
    {
        juce::MidiBuffer none;
        p.processBlock (buffer, none);
        later = std::max (later, buffer.getMagnitude (0, 512));
    }
    CHECK (later > 0.01f, "the synth keeps playing");
}

// A deliberately broken synth: the same plugin, but its sound code writes a
// NaN into one block. This drives a real fault through the instrument's
// safety path: mute, DSP reset, silence, fade back, and notes play again.
class BrokenOnceSynth : public StarterSynthProcessor
{
public:
    int breakAtBlock = -1, block = 0;
protected:
    void processAudio (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        StarterSynthProcessor::processAudio (buffer, midi);
        if (block++ == breakAtBlock)
            buffer.setSample (0, 100, std::numeric_limits<float>::quiet_NaN());
    }
};

static void testFaultIsMutedAndSynthRecovers()
{
    BrokenOnceSynth p;
    p.breakAtBlock = 10;
    p.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    bool finite = true, silentDuringHold = true;
    float afterRecovery = 0.0f;
    const int holdBlocks = (int) (0.45 * 48000.0 / 512);
    for (int b = 0; b < 200; ++b)
    {
        juce::MidiBuffer midi;
        // A held chord, and after the mute a fresh note.
        if (b == 0)
            for (int note : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
        if (b == 100)
            midi.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100), 0);
        p.processBlock (buffer, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                finite = finite && std::isfinite (buffer.getSample (c, i));
        if (b > 10 && b <= 10 + holdBlocks && buffer.getMagnitude (0, 512) != 0.0f)
            silentDuringHold = false;
        if (b > 105)
            afterRecovery = std::max (afterRecovery, buffer.getMagnitude (0, 512));
    }
    CHECK (finite, "the NaN never reaches the output");
    CHECK (p.getSafetyTrips() == 1, "the fault trips the safety stage once");
    CHECK (silentDuringHold, "the output is silent while the safety stage holds");
    CHECK (p.getSafetyState() == OutputSafety::State::ok, "the safety stage is back to normal");
    CHECK (afterRecovery > 0.01f, "a new note plays after the mute");
}

static void testStackedResonantNotesDontTrip()
{
    // The loudest sane case: eight copies of one note, all starting on the
    // same sample (so they add up exactly), sustain pedal down, the filter
    // cutoff right on the note, full resonance and volume.
    for (float wave : { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f })
    {
        StarterSynthProcessor p;
        auto set = [&p] (const char* id, float plain)
        {
            auto* param = p.parameters.getParameter (id);
            param->setValueNotifyingHost (param->convertTo0to1 (plain));
        };
        p.parameters.getParameter ("wave")->setValueNotifyingHost (wave);
        set ("cutoff", 220.0f);   // A3
        set ("resonance", 1.0f);
        set ("volume", 0.0f);
        set ("attack", 0.001f);
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        float peakBeforeCeiling = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
            {
                midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
                for (int copy = 0; copy < 8; ++copy)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 127), 0);
            }
            p.processBlock (buffer, midi);
            peakBeforeCeiling = std::max (peakBeforeCeiling, buffer.getMagnitude (0, 512));
        }
        std::printf ("  8 stacked notes at the resonant peak, wave %.2f: trips %d\n", wave, p.getSafetyTrips());
        CHECK (p.getSafetyTrips() == 0, "eight stacked notes at full resonance don't trip the safety stage");
    }

    // The same note pressed eight times in a row with the pedal down.
    StarterSynthProcessor p;
    p.parameters.getParameter ("resonance")->setValueNotifyingHost (1.0f);
    p.parameters.getParameter ("volume")->setValueNotifyingHost (1.0f);
    auto* cutoff = p.parameters.getParameter ("cutoff");
    cutoff->setValueNotifyingHost (cutoff->convertTo0to1 (220.0f));
    p.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    for (int b = 0; b < 200; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        if (b < 80 && b % 10 == 0)
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 127), 1);
            midi.addEvent (juce::MidiMessage::noteOff (1, 57), 300);
        }
        p.processBlock (buffer, midi);
    }
    CHECK (p.getSafetyTrips() == 0, "one note pressed eight times with the pedal down doesn't trip");
}

static void testTypedValues()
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

static void testDefaultChordHeadroom()
{
    // At the default settings, a big chord must stay under the ceiling on its
    // own: the ceiling is a net, not part of the sound.
    for (float wave : { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f })
    {
        StarterSynthProcessor p;
        p.parameters.getParameter ("wave")->setValueNotifyingHost (wave);
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        float peak = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                for (int note : { 36, 43, 48, 52, 55, 60, 64, 67 })   // a wide C major chord
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 127), 0);
            p.processBlock (buffer, midi);
            peak = std::max (peak, buffer.getMagnitude (0, 512));
        }
        std::printf ("  defaults, 8-note chord, wave %.2f: peak %.2f dBFS\n", wave, dB (peak));
        CHECK (peak < OutputSafety::minusOneDbfs, "an 8-note chord at default settings stays under -1 dBFS");
    }
}

static void testStateRoundTrip()
{
    StarterSynthProcessor original;
    juce::Random random (7);
    for (auto* param : original.getParameters())
        param->setValueNotifyingHost (random.nextFloat());
    juce::MemoryBlock saved;
    original.getStateInformation (saved);

    StarterSynthProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    auto a = original.getParameters(), b = restored.getParameters();
    for (int i = 0; i < a.size(); ++i)
        CHECK (std::abs (a[i]->getValue() - b[i]->getValue()) < 1e-6f, "saved settings load back");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    testParameterSweep();
    testNanFromHostIsHarmless();
    testFaultIsMutedAndSynthRecovers();
    testStackedResonantNotesDontTrip();
    testTypedValues();
    testDefaultChordHeadroom();
    testStateRoundTrip();
    return MiniTest::finish();
}
