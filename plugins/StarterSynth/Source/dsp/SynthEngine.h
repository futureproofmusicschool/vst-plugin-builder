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
//   - "All sound off" fades every voice out over 5 ms.
//   - Knob changes and pitch bend glide over about 20 ms.
//
// Also handled: the sustain pedal, and pitch bend of up to 2 semitones.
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
        bendSemitones.current = bendSemitones.target;
        sustainPedal = false;
    }

    // Each setter ignores a value that isn't a real number (NaN or infinity),
    // so a bad value from a host can't break the sound.
    void setWave (Wave w)               { wave = w; }
    void setCutoffHz (float hz)         { if (std::isfinite (hz)) cutoffLog2.target = std::log2 (std::clamp (hz, 20.0f, 20000.0f)); }
    void setResonance (float zeroToOne) { if (std::isfinite (zeroToOne)) resonance.target = std::clamp (zeroToOne, 0.0f, 1.0f); }
    void setAttackSeconds (float s)     { if (std::isfinite (s)) attackSeconds = std::clamp (s, 0.001f, 10.0f); }
    void setReleaseSeconds (float s)    { if (std::isfinite (s)) releaseSeconds = std::clamp (s, 0.005f, 20.0f); }
    void setVolumeDb (float db)         { if (std::isfinite (db)) volume.target = std::pow (10.0f, std::clamp (db, -60.0f, 0.0f) / 20.0f); }
    // Pitch bend from -1 (down 2 semitones) to +1 (up 2 semitones).
    void setPitchBend (float minusOneToOne) { if (std::isfinite (minusOneToOne)) bendSemitones.target = 2.0f * std::clamp (minusOneToOne, -1.0f, 1.0f); }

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
        // out, then the oldest held note. Only if every voice is already
        // being stolen (many notes at once) does a waiting note give way: the
        // oldest waiting note, which has not made a sound yet, is replaced by
        // this newer one. The newest notes always win.
        Voice* victim = nullptr;
        for (auto& v : voices)
            if (v.stage == Stage::release && (victim == nullptr || v.level < victim->level))
                victim = &v;

        if (victim == nullptr)
            for (auto& v : voices)
                if (v.stage != Stage::stealing && (victim == nullptr || v.age < victim->age))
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
                {
                    // With the sustain pedal down, the note keeps sounding
                    // until the pedal comes up.
                    if (sustainPedal)
                        v.heldByPedal = true;
                    else
                        v.stage = Stage::release;
                }

            // A note released before its stolen voice was ready: just let
            // the old sound finish fading out.
            if (v.stage == Stage::stealing && v.pendingNote == note)
                v.pendingNote = -1;
        }
    }

    void allNotesOff()
    {
        sustainPedal = false;
        for (auto& v : voices)
        {
            if (v.stage == Stage::attack || v.stage == Stage::sustain)
                v.stage = Stage::release;
            if (v.stage == Stage::stealing)
                v.pendingNote = -1;
        }
    }

    // Stops every sound within 5 ms (MIDI "all sound off", the panic button).
    void allSoundOff()
    {
        sustainPedal = false;
        for (auto& v : voices)
            if (v.stage != Stage::idle)
            {
                v.stage = Stage::stealing;
                v.pendingNote = -1;
            }
    }

    void setSustainPedal (bool down)
    {
        sustainPedal = down;
        if (! down)
            for (auto& v : voices)
                if (v.heldByPedal)
                {
                    v.heldByPedal = false;
                    if (v.stage == Stage::attack || v.stage == Stage::sustain)
                        v.stage = Stage::release;
                }
    }

    bool isNoteSounding (int note) const
    {
        return std::any_of (voices.begin(), voices.end(), [note] (const Voice& v)
        {
            return (v.stage == Stage::attack || v.stage == Stage::sustain || v.stage == Stage::release) && v.note == note;
        });
    }

    bool isNoteWaiting (int note) const
    {
        return std::any_of (voices.begin(), voices.end(), [note] (const Voice& v)
        {
            return v.stage == Stage::stealing && v.pendingNote == note;
        });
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
            bendSemitones.step (smoothingCoeff);
            const double bendRatio = std::exp2 (bendSemitones.current / 12.0);

            // Filter settings, shared by all voices (a "TPT state variable"
            // low-pass, which stays stable at any setting).
            const double cutoff = std::min ((double) std::exp2 (cutoffLog2.current), 0.45 * sampleRate);
            const float g = (float) std::tan (pi * cutoff / sampleRate);
            const float k = 2.0f - 1.9f * resonance.current;   // lower k = more resonance
            const float a1 = 1.0f / (1.0f + g * (g + k));
            // Resonance makes the filter much louder right at the cutoff
            // (up to 20 dB). Turning the input down as resonance goes up
            // keeps that peak in check, at the cost of some low end at high
            // resonance, like many classic synths.
            const float resonanceCompensation = std::sqrt (0.5f * k);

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
                const float dt = (float) std::min (0.49, v.frequency * bendRatio / sampleRate);
                const float osc = oscillator (v.phase, dt);
                v.phase += dt;
                if (v.phase >= 1.0f)
                    v.phase -= 1.0f;

                // Filter (low-pass output). v2 is the filtered sample;
                // ic1 and ic2 are the filter's memory between samples.
                const float v3 = osc * resonanceCompensation - v.ic2;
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
        bool heldByPedal = false;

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
            heldByPedal = false;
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
    Smoothed bendSemitones { 0.0f, 0.0f };
    bool sustainPedal = false;
    std::array<Voice, numVoices> voices {};
    std::uint64_t noteCounter = 0;
};
