// OutputSafety.h
//
// The safety stage at the end of every starter-based plugin. It protects ears
// and speakers while a plugin is being changed by trial and error.
//
// It watches every output sample for a FAULT:
//   - a NaN or infinite value (the result of a maths bug), or
//   - a value above the fault threshold (a runaway that grows without limit).
//
// On a fault it:
//   1. mutes the output at once, from that sample on,
//   2. tells the plugin to reset its sound code (process() returns true),
//   3. holds silence for 0.5 s, then fades back in over 50 ms.
// If faults keep happening (3 within 5 seconds), it stays muted until the
// plugin is reset or reloaded (reset() is called), so a broken plugin can't
// keep blasting.
//
// Optionally it also holds every sample at or below a ceiling (instruments
// use -1 dBFS). Below the ceiling, and with no fault, audio passes through
// bit for bit. Effects use no ceiling, so a clean hot signal passes unchanged.
//
// Plain C++ with no JUCE dependency, so it can be unit tested on its own.
// Keep this file shared: every plugin made from a starter uses it, through
// shared/SafeAudioProcessor.h.

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

class OutputSafety
{
public:
    // -1 dBFS as a linear gain: 10^(-1/20).
    static constexpr float minusOneDbfs = 0.89125093813374556f;
    // +12 dBFS as a linear gain: 10^(12/20).
    static constexpr float plusTwelveDbfs = 3.98107170553497251f;
    static constexpr float noCeiling = std::numeric_limits<float>::infinity();

    enum class State { ok, muted, latched };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        reset();
    }

    // Clears everything, including a latched mute. Called when the plugin is
    // prepared, reset by the host, or reloaded.
    void reset()
    {
        holdRemaining = 0;
        gain = 1.0f;
        samplesSeen = 0;
        recentTrips.fill (neverTripped);
        latched = false;
        totalTrips = 0;
        state.store (State::ok);
    }

    // Processes audio in place. faultThreshold is the level above which a
    // sample counts as a runaway; ceiling is the highest level let out
    // (use noCeiling for none). Returns true if a fault happened in this
    // block, which means the caller should reset its sound code.
    bool process (float* const* channels, int numChannels, int numSamples,
                  float faultThreshold, float ceiling)
    {
        bool faultInBlock = false;
        const int holdSamples = (int) (0.5 * sampleRate);
        const float fadeStep = (float) (1.0 / (0.05 * sampleRate));

        for (int i = 0; i < numSamples; ++i)
        {
            ++samplesSeen;

            bool fault = false;
            for (int c = 0; c < numChannels; ++c)
            {
                const float x = channels[c][i];
                if (! std::isfinite (x) || std::abs (x) > faultThreshold)
                    fault = true;
            }

            if (fault)
            {
                faultInBlock = true;
                recordTrip();
                holdRemaining = holdSamples;
                gain = 0.0f;
            }
            else if (latched)
            {
                gain = 0.0f;
            }
            else if (holdRemaining > 0)
            {
                --holdRemaining;
                gain = 0.0f;
            }
            else if (gain < 1.0f)
            {
                gain = std::min (1.0f, gain + fadeStep);
            }

            for (int c = 0; c < numChannels; ++c)
            {
                float& x = channels[c][i];

                if (gain == 0.0f)
                    x = 0.0f;   // also replaces NaN and infinity
                else if (gain < 1.0f)
                    x *= gain;

                if (x > ceiling)
                    x = ceiling;
                else if (x < -ceiling)
                    x = -ceiling;
            }
        }

        state.store (latched ? State::latched : (gain < 1.0f ? State::muted : State::ok));
        return faultInBlock;
    }

    // For the window: is the output currently muted by a fault?
    State getState() const noexcept   { return state.load(); }
    int getTotalTrips() const noexcept { return totalTrips; }

private:
    static constexpr std::int64_t neverTripped = std::numeric_limits<std::int64_t>::min() / 2;

    void recordTrip()
    {
        // A fault that lasts several samples, or repeats while the output is
        // already being held silent, counts as one trip.
        if (holdRemaining > 0)
            return;

        ++totalTrips;

        recentTrips[0] = recentTrips[1];
        recentTrips[1] = recentTrips[2];
        recentTrips[2] = samplesSeen;

        if (recentTrips[2] - recentTrips[0] <= (std::int64_t) (5.0 * sampleRate))
            latched = true;
    }

    double sampleRate = 44100.0;
    int holdRemaining = 0;
    float gain = 1.0f;
    std::int64_t samplesSeen = 0;
    std::array<std::int64_t, 3> recentTrips {};
    bool latched = false;
    int totalTrips = 0;
    std::atomic<State> state { State::ok };
};
