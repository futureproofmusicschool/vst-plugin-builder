// OutputSafetyTests.cpp
//
// Unit tests for the shared safety stage. Every starter-based plugin runs
// these as part of its own ctest run.

#include "OutputSafety.h"
#include "MiniTest.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace
{
    constexpr double sr = 48000.0;
    const float ceiling = OutputSafety::minusOneDbfs;
    const float threshold = OutputSafety::plusTwelveDbfs;

    // Runs a mono signal through the stage in 256-sample blocks.
    int run (OutputSafety& s, std::vector<float>& x, float faultThreshold, float ceil)
    {
        int faultBlocks = 0;
        for (size_t start = 0; start < x.size(); start += 256)
        {
            float* ch[] = { x.data() + start };
            const int n = (int) std::min<size_t> (256, x.size() - start);
            faultBlocks += s.process (ch, 1, n, faultThreshold, ceil) ? 1 : 0;
        }
        return faultBlocks;
    }

    bool allZero (const std::vector<float>& x, size_t from, size_t to)
    {
        for (size_t i = from; i < to; ++i)
            if (x[i] != 0.0f) return false;
        return true;
    }
}

static void testCleanAudioIsUntouched()
{
    OutputSafety s;
    s.prepare (sr);
    std::vector<float> x { 0.5f, -0.5f, 0.89f, -0.89f, 0.0f, 0.001f };
    const auto original = x;
    CHECK (run (s, x, threshold, ceiling) == 0, "clean audio is not a fault");
    CHECK (x == original, "audio under -1 dBFS passes through exactly");

    // Effects have no ceiling: a clean +6 dBFS signal passes unchanged.
    std::vector<float> hot { 2.0f, -2.0f, 1.5f };
    const auto hotOriginal = hot;
    CHECK (run (s, hot, 8.0f, OutputSafety::noCeiling) == 0, "hot input under the effect threshold is not a fault");
    CHECK (hot == hotOriginal, "with no ceiling, hot audio passes through exactly");
}

static void testCeiling()
{
    OutputSafety s;
    s.prepare (sr);
    std::vector<float> x { 2.0f, -3.0f, 0.95f };
    CHECK (run (s, x, threshold, ceiling) == 0, "loud but sane audio is not a fault");
    CHECK (x[0] == ceiling && x[1] == -ceiling && x[2] == ceiling, "instrument output is held at -1 dBFS");
    CHECK (std::abs (20.0f * std::log10 (ceiling) + 1.0f) < 1e-4f, "ceiling is -1 dBFS");
}

static void testNanMutesHoldsAndFadesBack()
{
    OutputSafety s;
    s.prepare (sr);
    const size_t n = (size_t) sr;   // one second of a steady 0.5 signal
    std::vector<float> x (n, 0.5f);
    x[1000] = std::numeric_limits<float>::quiet_NaN();
    CHECK (run (s, x, threshold, ceiling) == 1, "a NaN is reported as a fault");

    const size_t hold = (size_t) (0.5 * sr), fade = (size_t) (0.05 * sr);
    CHECK (x[999] == 0.5f, "audio before the fault is untouched");
    CHECK (allZero (x, 1000, 1000 + hold), "output is silent for 0.5 s after the fault");
    CHECK (x[1000 + hold + fade / 2] > 0.1f && x[1000 + hold + fade / 2] < 0.4f, "output fades back in");
    CHECK (x[1000 + hold + fade + 10] == 0.5f, "after the fade, audio is back to normal");
    CHECK (s.getState() == OutputSafety::State::ok, "state is ok again");
}

static void testRunawayIsStopped()
{
    // A signal growing by 0.1 % per sample: a typical unstable filter.
    for (bool instrument : { true, false })
    {
        OutputSafety s;
        s.prepare (sr);
        std::vector<float> x (48000);
        for (size_t i = 0; i < x.size(); ++i)
            x[i] = 0.01f * std::pow (1.001f, (float) i) * (i % 2 ? 1.0f : -1.0f);

        const float faultAt = instrument ? threshold : 4.0f;   // effect with quiet input
        run (s, x, faultAt, instrument ? ceiling : OutputSafety::noCeiling);

        size_t loud = 0, firstSilent = 0;
        float escapedPeak = 0.0f;
        for (size_t i = 0; i < x.size(); ++i)
        {
            if (std::abs (x[i]) >= ceiling) ++loud;
            escapedPeak = std::max (escapedPeak, std::abs (x[i]));
        }
        for (size_t i = 0; i < x.size(); ++i)
            if (allZero (x, i, std::min (x.size(), i + 100))) { firstSilent = i; break; }

        std::printf ("  runaway (%s): %zu samples (%.1f ms) at or above -1 dBFS got out, "
                     "peak %.1f dBFS, muted from sample %zu\n",
                     instrument ? "instrument" : "effect", loud, 1000.0 * loud / sr,
                     20.0 * std::log10 (escapedPeak), firstSilent);

        CHECK (escapedPeak <= faultAt, "nothing above the fault threshold gets out");
        CHECK (allZero (x, firstSilent, x.size()), "a runaway that keeps growing stays muted");
        CHECK (1000.0 * loud / sr < 40.0, "less than 40 ms of loud audio gets out before the mute");
    }
}

static void testRepeatedFaultsLatch()
{
    OutputSafety s;
    s.prepare (sr);
    // A fault every 0.8 s: the third one inside 5 s latches the mute.
    std::vector<float> x ((size_t) (10 * sr), 0.5f);
    for (double t : { 0.1, 0.9, 1.7 })
        x[(size_t) (t * sr)] = 100.0f;
    run (s, x, threshold, ceiling);
    CHECK (s.getState() == OutputSafety::State::latched, "three faults within 5 s latch the mute");
    CHECK (allZero (x, (size_t) (1.7 * sr), x.size()), "latched output stays silent");

    s.reset();
    std::vector<float> after (1000, 0.5f);
    run (s, after, threshold, ceiling);
    CHECK (after.back() == 0.5f && s.getState() == OutputSafety::State::ok, "reset clears the latched mute");

    // Two faults far apart do not latch.
    OutputSafety spaced;
    spaced.prepare (sr);
    std::vector<float> y ((size_t) (14 * sr), 0.5f);
    for (double t : { 0.1, 6.0, 12.0 })
        y[(size_t) (t * sr)] = 100.0f;
    run (spaced, y, threshold, ceiling);
    CHECK (spaced.getState() == OutputSafety::State::ok, "faults more than 5 s apart don't latch");
    CHECK (spaced.getTotalTrips() == 3, "each separate fault is counted once");
}

int main()
{
    testCleanAudioIsUntouched();
    testCeiling();
    testNanMutesHoldsAndFadesBack();
    testRunawayIsStopped();
    testRepeatedFaultsLatch();
    return MiniTest::finish();
}
