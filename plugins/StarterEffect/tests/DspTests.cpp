// DspTests.cpp
//
// Checks the saturation code on its own, without JUCE or a DAW.

#include "dsp/TapeSaturator.h"
#include "../../../shared/MiniTest.h"

#include <cmath>
#include <vector>

namespace
{
    constexpr double pi = 3.14159265358979323846;
    const double sampleRates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };

    std::vector<float> sine (double sampleRate, double frequency, float amplitude, int length)
    {
        std::vector<float> out ((size_t) length);
        for (int i = 0; i < length; ++i)
            out[(size_t) i] = amplitude * (float) std::sin (2.0 * pi * frequency * i / sampleRate);
        return out;
    }

    float peak (const std::vector<float>& x, size_t from = 0)
    {
        float p = 0.0f;
        for (size_t i = from; i < x.size(); ++i)
            p = std::max (p, std::abs (x[i]));
        return p;
    }

    void run (TapeSaturator& s, std::vector<float>& mono)
    {
        float* channels[] = { mono.data() };
        s.process (channels, 1, (int) mono.size());
    }
}

static void testSilenceStaysSilent()
{
    for (double sr : sampleRates)
    {
        TapeSaturator s;
        s.setDriveDb (24.0f);
        s.prepare (sr);
        std::vector<float> x (4096, 0.0f);
        run (s, x);
        CHECK (peak (x) < 1e-6f, "silence in gives silence out");
    }
}

static void testMixZeroIsDry()
{
    TapeSaturator s;
    s.setDriveDb (24.0f);
    s.setMix (0.0f);
    s.prepare (48000.0);
    auto x = sine (48000.0, 440.0, 0.5f, 2048);
    const auto dry = x;
    run (s, x);
    CHECK (x == dry, "mix at 0 % passes the input through unchanged");
}

static void testLevelCompensation()
{
    // A -12 dBFS sine should come out near the same peak at any drive.
    for (double sr : sampleRates)
    {
        for (float drive : { 0.0f, 12.0f, 24.0f })
        {
            TapeSaturator s;
            s.setDriveDb (drive);
            s.setTone (1.0f);
            s.prepare (sr);
            auto x = sine (sr, 200.0, 0.25f, (int) sr / 2);
            run (s, x);
            const float outDb = 20.0f * std::log10 (peak (x, x.size() / 2) / 0.25f);
            CHECK (std::abs (outDb) < 3.0f, "output level stays within 3 dB as drive changes");
        }
    }
}

static void testStableAtExtremes()
{
    for (double sr : sampleRates)
    {
        for (int channels : { 1, 2 })
        {
            TapeSaturator s;
            s.setDriveDb (24.0f);
            s.setTone (0.0f);
            s.prepare (sr);

            std::vector<std::vector<float>> buffers ((size_t) channels, sine (sr, 5000.0, 4.0f, 8192));
            std::vector<float*> pointers;
            for (auto& b : buffers) pointers.push_back (b.data());
            s.process (pointers.data(), channels, 8192);

            for (auto& b : buffers)
            {
                bool finite = true;
                for (float v : b) finite = finite && std::isfinite (v);
                CHECK (finite, "no NaN or infinity at extreme settings");
                CHECK (peak (b) < 2.0f, "output stays bounded at extreme settings");
                CHECK (peak (b) > 0.01f, "output is not silent at extreme settings");
            }
        }
    }
}

static void testDriveChangeIsSmooth()
{
    // Jumping the Drive knob from 0 to 24 dB mid-note must glide, not jump.
    const double sr = 44100.0;
    TapeSaturator s;
    s.setDriveDb (0.0f);
    s.setTone (1.0f);
    s.prepare (sr);

    auto x = sine (sr, 100.0, 0.25f, 8192);
    float* channels[] = { x.data() };
    s.process (channels, 1, 4096);
    s.setDriveDb (24.0f);
    float* second[] = { x.data() + 4096 };
    s.process (second, 1, 4096);

    float largestStep = 0.0f;
    for (size_t i = 1; i < x.size(); ++i)
        largestStep = std::max (largestStep, std::abs (x[i] - x[i - 1]));
    CHECK (largestStep < 0.02f, "no click when Drive jumps");
}

int main()
{
    testSilenceStaysSilent();
    testMixZeroIsDry();
    testLevelCompensation();
    testStableAtExtremes();
    testDriveChangeIsSmooth();
    return MiniTest::finish();
}
