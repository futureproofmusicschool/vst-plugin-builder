// OutputSafetyTests.cpp
//
// Unit tests for the shared safety stage. Every starter-based plugin runs
// these as part of its own ctest run.

#include "OutputSafety.h"
#include "MiniTest.h"

#include <cmath>
#include <limits>
#include <vector>

static void testSafetyStage()
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    std::vector<float> x { 0.5f, -0.5f, nan, inf, -inf, 2.0f, -3.0f, 0.89f, -0.89f, 0.0f };
    const bool found = OutputSafety::process (x.data(), (int) x.size());

    CHECK (found, "safety stage reports NaN or infinity");
    CHECK (x[0] == 0.5f && x[1] == -0.5f, "safety stage leaves quiet samples untouched");
    CHECK (x[2] == 0.0f && x[3] == 0.0f && x[4] == 0.0f, "NaN and infinity become silence");
    CHECK (x[5] == OutputSafety::ceiling && x[6] == -OutputSafety::ceiling, "loud samples are held at -1 dBFS");
    CHECK (x[7] == 0.89f && x[8] == -0.89f, "samples just under -1 dBFS pass through exactly");

    std::vector<float> clean { 0.1f, 0.2f };
    CHECK (! OutputSafety::process (clean.data(), 2), "clean audio is not reported as bad");
    CHECK (std::abs (20.0f * std::log10 (OutputSafety::ceiling) + 1.0f) < 1e-4f, "ceiling is -1 dBFS");
}

int main()
{
    testSafetyStage();
    return MiniTest::finish();
}
