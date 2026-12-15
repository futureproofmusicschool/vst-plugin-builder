// OutputSafety.h
//
// The last thing every starter plugin does to its audio before handing it
// back to the DAW. It protects ears and speakers while a plugin is being
// changed by trial and error:
//
//   1. Any sample that is NaN or infinite (the result of a maths bug, for
//      example a filter that blew up) becomes silence (0.0).
//   2. No sample is ever louder than -1 dBFS. Anything above is clamped to
//      exactly -1 dBFS. Anything at or below -1 dBFS passes through untouched,
//      bit for bit, so a well behaved plugin never hears this stage.
//
// It is a safety net, not a sound. Clamping is harsh on purpose: if you can
// hear it, the plugin is too loud and the gain should be fixed upstream.
//
// Plain C++ with no JUCE dependency, so it can be unit tested on its own.
// Keep this file shared: every plugin made from a starter includes it.

#pragma once

#include <cmath>

namespace OutputSafety
{
    // -1 dBFS as a linear gain: 10^(-1/20).
    constexpr float ceiling = 0.89125093813374556f;

    // Cleans one channel in place. Returns true if it had to replace any
    // NaN or infinite samples, so the caller can reset its DSP state.
    inline bool process (float* samples, int numSamples) noexcept
    {
        bool foundNonFinite = false;

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = samples[i];

            if (! std::isfinite (x))
            {
                samples[i] = 0.0f;
                foundNonFinite = true;
            }
            else if (x > ceiling)
            {
                samples[i] = ceiling;
            }
            else if (x < -ceiling)
            {
                samples[i] = -ceiling;
            }
        }

        return foundNonFinite;
    }
}
