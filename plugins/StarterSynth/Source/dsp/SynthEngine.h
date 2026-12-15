// SynthEngine.h
//
// The sound of StarterSynth: a simple polyphonic synth with 8 voices.
//
// Each voice:  oscillator -> low-pass filter -> volume envelope
// All voices are added together, then the master volume is applied.
//
// Click-free by design:
//   - Notes fade in over at least 1 ms (Attack) and fade out (Release).
//   - When all 8 voices are busy and a new note arrives, the oldest voice
//     fades out over 5 ms before it starts the new note, instead of being cut.
//   - Knob changes glide over about 20 ms.
//
// Plain C++ with no JUCE dependency, so the unit tests can run it directly.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

class SynthEngine
{
public:
    static constexpr int numVoices = 8;

    enum class Wave { sine = 0, saw, square, triangle };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        smoothingCoeff = (float) std::exp (-1.0 / (0.02 * sampleRate));
        stealFadeStep = (float) (1.0 / (0.005 * sampleRate));
        reset();
    }

    // Silences every voice immediately and clears all memory.
    void reset()
    {
        for (auto& v : voices)
            v = Voice {};
        cutoffLog2.current = cutoffLog2.target;
        resonance.current  = resonance.target;
        volume.current     = volume.target;
    }

    void setWave (Wave w)               { wave = w; }
    void setCutoffHz (float hz)         { cutoffLog2.target = std::log2 (std::clamp (hz, 20.0f, 20000.0f)); }
    void setResonance (float zeroToOne) { resonance.target = std::clamp (zeroToOne, 0.0f, 1.0f); }
    void setAttackSeconds (float s)     { attackSeconds = std::clamp (s, 0.001f, 10.0f); }
    void setReleaseSeconds (float s)    { releaseSeconds = std::clamp (s, 0.005f, 20.0f); }
    void setVolumeDb (float db)         { volume.target = std::pow (10.0f, std::clamp (db, -60.0f, 0.0f) / 20.0f); }

    void noteOn (int note, float velocity)
    {
        ++noteCounter;

        // A free voice if there is one.
        for (auto& v : voices)
            if (v.stage == Stage::idle)
            {
                v.start (note, velocity, noteCounter);
                return;
            }

        // Otherwise steal: prefer the quietest voice that is already fading
        // out, then the oldest held note.
        Voice* victim = nullptr;
        for (auto& v : voices)
            if (v.stage == Stage::release && (victim == nullptr || v.level < victim->level))
                victim = &v;

        if (victim == nullptr)
            for (auto& v : voices)
                if (victim == nullptr || v.age < victim->age)
                    victim = &v;

        victim->stage = Stage::stealing;
        victim->pendingNote = note;
        victim->pendingVelocity = velocity;
        victim->age = noteCounter;
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
        {
            if (v.stage == Stage::attack || v.stage == Stage::sustain)
                if (v.note == note)
                    v.stage = Stage::release;

            // A note released before its stolen voice was ready: just let
            // the old sound finish fading out.
            if (v.stage == Stage::stealing && v.pendingNote == note)
                v.pendingNote = -1;
        }
    }

    void allNotesOff()
    {
        for (auto& v : voices)
        {
            if (v.stage == Stage::attack || v.stage == Stage::sustain)
                v.stage = Stage::release;
            if (v.stage == Stage::stealing)
                v.pendingNote = -1;
        }
    }

    int activeVoiceCount() const
    {
        return (int) std::count_if (voices.begin(), voices.end(),
                                    [] (const Voice& v) { return v.stage != Stage::idle; });
    }

    // Writes numSamples samples, starting at startSample, into every channel.
    void render (float* const* channels, int numChannels, int startSample, int numSamples)
    {
        const float attackStep  = (float) (1.0 / (attackSeconds * sampleRate));
        const float releaseStep = (float) (1.0 / (releaseSeconds * sampleRate));

        for (int i = startSample; i < startSample + numSamples; ++i)
        {
            cutoffLog2.step (smoothingCoeff);
            resonance.step (smoothingCoeff);
            volume.step (smoothingCoeff);

            // Filter settings, shared by all voices (a "TPT state variable"
            // low-pass, which stays stable at any setting).
            const double cutoff = std::min ((double) std::exp2 (cutoffLog2.current), 0.45 * sampleRate);
            const float g = (float) std::tan (pi * cutoff / sampleRate);
            const float k = 2.0f - 1.9f * resonance.current;   // lower k = more resonance
            const float a1 = 1.0f / (1.0f + g * (g + k));

            float sum = 0.0f;

            for (auto& v : voices)
            {
                if (v.stage == Stage::idle)
                    continue;

                // Envelope
                switch (v.stage)
                {
                    case Stage::attack:
                        v.level += attackStep;
                        if (v.level >= 1.0f) { v.level = 1.0f; v.stage = Stage::sustain; }
                        break;
                    case Stage::release:
                        v.level -= releaseStep;
                        if (v.level <= 0.0f) { v.stop(); continue; }
                        break;
                    case Stage::stealing:
                        v.level -= stealFadeStep;
                        if (v.level <= 0.0f)
                        {
                            if (v.pendingNote >= 0)
                                v.start (v.pendingNote, v.pendingVelocity, v.age);
                            else
                                v.stop();
                            continue;
                        }
                        break;
                    case Stage::sustain:
                    case Stage::idle:
                        break;
                }

                // Oscillator
                const float dt = (float) std::min (0.49, v.frequency / sampleRate);
                const float osc = oscillator (v.phase, dt);
                v.phase += dt;
                if (v.phase >= 1.0f)
                    v.phase -= 1.0f;

                // Filter (low-pass output). v2 is the filtered sample;
                // ic1 and ic2 are the filter's memory between samples.
                const float v3 = osc - v.ic2;
                const float v1 = a1 * v.ic1 + g * a1 * v3;
                const float v2 = v.ic2 + g * v1;
                v.ic1 = 2.0f * v1 - v.ic1;
                v.ic2 = 2.0f * v2 - v.ic2;

                sum += v2 * v.level * v.velocity * voiceGain;
            }

            sum *= volume.current;

            for (int c = 0; c < numChannels; ++c)
                channels[c][i] = sum;
        }
    }

private:
    static constexpr double pi = 3.14159265358979323846;
    static constexpr float voiceGain = 0.125f;  // headroom so 8 voices at default volume stay under -1 dBFS

    enum class Stage { idle, attack, sustain, release, stealing };

    struct Voice
    {
        Stage stage = Stage::idle;
        int note = -1, pendingNote = -1;
        float velocity = 0.0f, pendingVelocity = 0.0f;
        float level = 0.0f, phase = 0.0f;
        double frequency = 440.0;
        float ic1 = 0.0f, ic2 = 0.0f;   // filter memory
        std::uint64_t age = 0;

        void start (int newNote, float newVelocity, std::uint64_t newAge)
        {
            stage = Stage::attack;
            note = newNote;
            pendingNote = -1;
            velocity = newVelocity;
            level = 0.0f;
            phase = 0.0f;
            frequency = 440.0 * std::pow (2.0, (newNote - 69) / 12.0);
            ic1 = ic2 = 0.0f;
            age = newAge;
        }

        void stop() { *this = Voice {}; }
    };

    struct Smoothed
    {
        float current = 0.0f, target = 0.0f;
        void step (float coeff) { current = target + coeff * (current - target); }
    };

    // Band-limited corrections ("PolyBLEP") that smooth the sharp edges of
    // saw and square waves, so high notes don't sound harsh and metallic.
    static float polyBlep (float t, float dt)
    {
        if (t < dt)        { t /= dt;          return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    float oscillator (float t, float dt) const
    {
        switch (wave)
        {
            case Wave::sine:     return (float) std::sin (2.0 * pi * t);
            case Wave::saw:      return 2.0f * t - 1.0f - polyBlep (t, dt);
            case Wave::square:
            {
                float s = t < 0.5f ? 1.0f : -1.0f;
                s += polyBlep (t, dt);
                s -= polyBlep (std::fmod (t + 0.5f, 1.0f), dt);
                return s;
            }
            case Wave::triangle: return 4.0f * std::abs (t - 0.5f) - 1.0f;
        }
        return 0.0f;
    }

    double sampleRate = 44100.0;
    float smoothingCoeff = 0.0f, stealFadeStep = 0.0f;
    float attackSeconds = 0.01f, releaseSeconds = 0.3f;
    Wave wave = Wave::saw;
    Smoothed cutoffLog2 { 12.0f, 12.0f }, resonance { 0.2f, 0.2f }, volume { 0.5f, 0.5f };
    std::array<Voice, numVoices> voices {};
    std::uint64_t noteCounter = 0;
};
