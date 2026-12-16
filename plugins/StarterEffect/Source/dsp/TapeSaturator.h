// TapeSaturator.h
//
// The sound of StarterEffect: a simple tape-style saturation.
//
// Signal flow, per channel:
//
//   input -> drive gain -> soft clip (slightly lopsided, like tape)
//         -> remove DC offset -> tone (low-pass) -> level compensation
//         -> mix with the dry input -> output
//
// Plain C++ with no JUCE dependency, so the unit tests can run it directly.
// The plugin's processBlock just hands it the audio.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

class TapeSaturator
{
public:
    static constexpr int maxChannels = 2;

    // Call before audio starts, and again whenever the sample rate changes.
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;

        // Parameter changes glide over about 20 ms so knob moves never click.
        smoothingCoeff = onePoleCoeff (20.0);

        // DC blocker: a gentle high-pass at 10 Hz. The lopsided clipping adds
        // a small constant offset, which this removes.
        dcCoeff = (float) std::exp (-2.0 * pi * 10.0 / sampleRate);

        reset();
    }

    // Clears all filter memory. Call on prepare and after anything goes wrong.
    void reset()
    {
        state = {};
        driveDb.current = driveDb.target;
        tone.current    = tone.target;
        mix.current     = mix.target;
    }

    // Each setter ignores a value that isn't a real number (NaN or infinity),
    // so a bad value from a host can't break the sound.
    // Drive in decibels: 0 dB is clean-ish, 24 dB is heavily saturated.
    void setDriveDb (float db)        { if (std::isfinite (db)) driveDb.target = std::clamp (db, 0.0f, 24.0f); }
    // Tone from 0 (dark) to 1 (bright).
    void setTone (float zeroToOne)    { if (std::isfinite (zeroToOne)) tone.target = std::clamp (zeroToOne, 0.0f, 1.0f); }
    // Mix from 0 (only the dry input) to 1 (only the saturated sound).
    void setMix (float zeroToOne)     { if (std::isfinite (zeroToOne)) mix.target = std::clamp (zeroToOne, 0.0f, 1.0f); }

    // Processes audio in place. channels[c] points at numSamples samples.
    void process (float* const* channels, int numChannels, int numSamples)
    {
        numChannels = std::min (numChannels, maxChannels);

        for (int i = 0; i < numSamples; ++i)
        {
            // Move each parameter a little toward where the knob is.
            driveDb.step (smoothingCoeff);
            tone.step (smoothingCoeff);
            mix.step (smoothingCoeff);

            const float drive = std::pow (10.0f, driveDb.current / 20.0f);

            // Bias makes the curve lopsided as drive goes up, which adds the
            // even harmonics people associate with tape.
            const float bias = 0.15f * (driveDb.current / 24.0f);
            const float biasOffset = std::tanh (bias);

            // Level compensation: pick a gain so a -12 dBFS sine comes out at
            // the same peak level at any drive. More drive then sounds denser,
            // not just louder.
            constexpr float reference = 0.25f;
            const float compensation = reference / std::tanh (drive * reference);

            // Tone: one-pole low-pass from 1 kHz (dark) up to 20 kHz (open),
            // never above 45% of the sample rate so it stays stable at any rate.
            const double cutoff = std::min (1000.0 * std::pow (20.0, (double) tone.current),
                                            0.45 * sampleRate);
            const float lowpassCoeff = (float) std::exp (-2.0 * pi * cutoff / sampleRate);

            for (int c = 0; c < numChannels; ++c)
            {
                auto& s = state[(size_t) c];
                const float dry = channels[c][i];

                float wet = std::tanh (drive * dry + bias) - biasOffset;

                // DC blocker (high-pass)
                const float dcFree = wet - s.dcInput + dcCoeff * s.dcOutput;
                s.dcInput = wet;
                s.dcOutput = dcFree;

                // Tone (low-pass)
                s.lowpass = dcFree + lowpassCoeff * (s.lowpass - dcFree);

                wet = s.lowpass * compensation;

                channels[c][i] = dry + mix.current * (wet - dry);
            }
        }
    }

private:
    static constexpr double pi = 3.14159265358979323846;

    struct Smoothed
    {
        float current = 0.0f, target = 0.0f;
        void step (float coeff) { current = target + coeff * (current - target); }
    };

    struct ChannelState
    {
        float dcInput = 0.0f, dcOutput = 0.0f, lowpass = 0.0f;
    };

    float onePoleCoeff (double milliseconds) const
    {
        return (float) std::exp (-1.0 / (milliseconds * 0.001 * sampleRate));
    }

    double sampleRate = 44100.0;
    float smoothingCoeff = 0.0f, dcCoeff = 0.0f;
    Smoothed driveDb { 6.0f, 6.0f }, tone { 0.75f, 0.75f }, mix { 1.0f, 1.0f };
    std::array<ChannelState, maxChannels> state {};
};
