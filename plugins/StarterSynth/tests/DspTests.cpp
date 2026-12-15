// DspTests.cpp
//
// Checks the synth engine on its own, without JUCE or a DAW.

#include "dsp/SynthEngine.h"
#include "../../../shared/MiniTest.h"

#include <cmath>
#include <vector>

namespace
{
    const double sampleRates[] = { 44100.0, 48000.0, 96000.0, 192000.0 };

    std::vector<float> render (SynthEngine& e, int numSamples)
    {
        std::vector<float> out ((size_t) numSamples);
        float* channels[] = { out.data() };
        e.render (channels, 1, 0, numSamples);
        return out;
    }

    // Largest jump between two neighbouring samples. A click is a big jump.
    float largestStep (const std::vector<float>& x)
    {
        float step = 0.0f;
        for (size_t i = 1; i < x.size(); ++i)
            step = std::max (step, std::abs (x[i] - x[i - 1]));
        return step;
    }

    float peak (const std::vector<float>& x)
    {
        float p = 0.0f;
        for (float v : x) p = std::max (p, std::abs (v));
        return p;
    }

    // Joins pieces of output, so a click right at the join is measured too.
    std::vector<float> join (std::initializer_list<std::vector<float>> parts)
    {
        std::vector<float> all { 0.0f };   // silence before the first note
        for (auto& p : parts) all.insert (all.end(), p.begin(), p.end());
        return all;
    }

    // Low triangle-wave notes: the wave moves slowly between samples, but it
    // starts at full height, so a note that started or stopped without a
    // fade would make a big jump. Any click stands out clearly.
    SynthEngine makeClickTestSynth (double sr)
    {
        SynthEngine e;
        e.setWave (SynthEngine::Wave::triangle);
        e.setCutoffHz (20000.0f);
        e.setResonance (0.0f);
        e.setAttackSeconds (0.001f);   // the shortest attack
        e.setReleaseSeconds (0.005f);  // the shortest release
        e.setVolumeDb (0.0f);
        e.prepare (sr);
        return e;
    }
}

static void testSilentWithNoNotes()
{
    SynthEngine e;
    e.prepare (48000.0);
    CHECK (peak (render (e, 4096)) == 0.0f, "no notes, no sound");
}

static void testEightVoices()
{
    SynthEngine e;
    e.prepare (48000.0);
    for (int n = 0; n < 8; ++n)
        e.noteOn (48 + n * 2, 1.0f);
    render (e, 256);
    CHECK (e.activeVoiceCount() == 8, "eight notes play at once");
    CHECK (SynthEngine::numVoices >= 8, "at least eight voices");
}

static void testNoClickOnStartAndStop()
{
    for (double sr : sampleRates)
    {
        auto e = makeClickTestSynth (sr);
        e.noteOn (36, 1.0f);   // C1, about 65 Hz
        auto start = render (e, (int) (sr * 0.1));
        e.noteOff (36);
        auto stop = render (e, (int) (sr * 0.1));

        CHECK (peak (start) > 0.1f, "the note is audible");
        CHECK (largestStep (join ({ start })) < 0.01f, "no click when a note starts");
        CHECK (largestStep (join ({ start, stop })) < 0.01f, "no click when a note stops");
        CHECK (e.activeVoiceCount() == 0, "the voice is free after its release");
        CHECK (peak (render (e, 256)) == 0.0f, "silence after the release ends");
    }
}

static void testNoClickWhenStealing()
{
    for (double sr : sampleRates)
    {
        auto e = makeClickTestSynth (sr);
        e.setReleaseSeconds (10.0f);

        // Hold 8 low notes, then play a 9th: one voice must be stolen.
        for (int n = 0; n < 8; ++n)
            e.noteOn (24 + n, 1.0f);
        auto held = render (e, (int) (sr * 0.05));
        e.noteOn (40, 1.0f);
        auto stolen = render (e, (int) (sr * 0.05));

        CHECK (e.activeVoiceCount() == 8, "still eight voices after stealing");
        // Measure from the end of the held chord (its 1 ms attack at the very
        // start is a deliberate fast fade-in, not the thing tested here).
        std::vector<float> aroundSteal (held.end() - 2, held.end());
        aroundSteal.insert (aroundSteal.end(), stolen.begin(), stolen.end());
        CHECK (largestStep (aroundSteal) < 0.02f, "no click when a voice is stolen");
    }
}

static void testStableAtExtremes()
{
    for (double sr : sampleRates)
        for (auto wave : { SynthEngine::Wave::sine, SynthEngine::Wave::saw, SynthEngine::Wave::square, SynthEngine::Wave::triangle })
        {
            SynthEngine e;
            e.setWave (wave);
            e.setCutoffHz (20000.0f);
            e.setResonance (1.0f);
            e.setVolumeDb (0.0f);
            e.prepare (sr);
            for (int n = 0; n < 8; ++n)
                e.noteOn (100 + n * 3, 1.0f);   // very high notes
            auto out = render (e, (int) sr);

            bool finite = true;
            for (float v : out) finite = finite && std::isfinite (v);
            CHECK (finite, "no NaN or infinity at extreme settings");
            CHECK (peak (out) < 20.0f, "output stays bounded at extreme settings");
            CHECK (peak (out) > 0.01f, "output is not silent at extreme settings");
        }
}

static void testCutoffMakesItDarker()
{
    // A saw through a closed filter should be much quieter than through an open one.
    auto loudness = [] (float cutoff)
    {
        SynthEngine e;
        e.setWave (SynthEngine::Wave::saw);
        e.setCutoffHz (cutoff);
        e.setResonance (0.0f);
        e.prepare (48000.0);
        e.noteOn (69, 1.0f);
        auto out = render (e, 48000);
        double energy = 0.0;
        for (size_t i = out.size() / 2; i < out.size(); ++i) energy += out[i] * out[i];
        return energy;
    };
    CHECK (loudness (100.0f) < loudness (20000.0f) * 0.1, "closing the filter removes most of the sound");
}

int main()
{
    testSilentWithNoNotes();
    testEightVoices();
    testNoClickOnStartAndStop();
    testNoClickWhenStealing();
    testStableAtExtremes();
    testCutoffMakesItDarker();
    return MiniTest::finish();
}
