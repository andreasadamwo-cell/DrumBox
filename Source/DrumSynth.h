// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cstdint>

//==============================================================================
// Acht rein synthetisch erzeugte Drum-Sounds (keine Samples):
//   0 Bass Drum · 1 Snare · 2 Closed Hi-Hat · 3 Open Hi-Hat
//   4 Handclap  · 5 Rimshot · 6 Maracas · 7 Shaker
// Jeder Sound besitzt eine eigene 4-stimmige Voice-Pool für Überlagerungen.
//==============================================================================
class DrumSynth
{
public:
    static constexpr int numSounds = 8;
    static constexpr int voicesPerSound = 4;

    // Ableton-Live-Konvention: C3 = MIDI 60 (Middle C).
    // Eine Oktave auf den weißen Tasten: C3 D3 E3 F3 G3 A3 B3 C4
    static constexpr int midiNotes[numSounds] = { 60, 62, 64, 65, 67, 69, 71, 72 };

    // Alte Projekte nutzten eine Oktave tiefer (C2=48 ... C3=60). Diese
    // Zuordnung bleibt als Fallback erhalten, damit bestehende Clips
    // weiterhin funktionieren. Bei Kollisionen gewinnt die neue Zuordnung.
    static constexpr int legacyMidiNotes[numSounds] = { 48, 50, 52, 53, 55, 57, 59, 60 };
    static const char* const soundNames[numSounds];
    static const char* const shortNames[numSounds];

    DrumSynth() = default;

    struct VoiceParams
    {
        float tune  = 0.0f;   // Halbtöne (-12 .. +12)
        float tone  = 50.0f;  // Klangfarbe (0 .. 100 %)
        float decay = 0.3f;   // Abklingzeit in Sekunden
        float level = 0.8f;   // Lautstärke (0 .. 100 %)
        float pan   = 50.0f;  // Stereoposition (0 % = L, 50 % = Mitte, 100 % = R)
    };

    void prepare (double newSampleRate) noexcept;
    void setVoiceParams (int sound, const VoiceParams& params) noexcept;
    void trigger (int sound, float velocity = 1.0f) noexcept;
    // soundMask: Bit i = Sound i rendern (0xFF = alle); applyLimiter = false für
    // getrennte Bassdrum-/Rest-Signalzuführung zum Kick-Bassboost.
    // triggerSample >= 0 triggert den durch soundMask markierten Sound exakt
    // an diesem Sample innerhalb des Blocks (MIDI-samplePosition).
    void process (juce::AudioBuffer<float>& buffer,
                  std::uint8_t soundMask = 0xFF,
                  bool applyLimiter = true,
                  int triggerSample = -1,
                  float triggerVelocity = 1.0f) noexcept;

    // 0..1 für die Pad-LEDs (auch bei MIDI-Trigger)
    float getVoiceActivity (int sound) const noexcept;
    float getMeterLevel() const noexcept { return meterLevel; }

private:
    struct SVF
    {
        float g = 0.0f, k = 1.0f, h = 1.0f;
        float ic1eq = 0.0f, ic2eq = 0.0f;

        void reset() noexcept { ic1eq = 0.0f; ic2eq = 0.0f; }
        void setCutoff (float cutoffHz, float damping, float sampleRate) noexcept;
        void process (float x, float& low, float& band, float& high) noexcept;
    };

    struct Voice
    {
        bool active = false;
        float age = 0.0f;
        float velocity = 1.0f;
        float activity = 0.0f;
        std::array<float, 6> phases {};
        std::uint32_t noiseState = 0x6D2B79F5u;
        SVF filter1, filter2;
        VoiceParams params {};
    };

    float renderSample (Voice& voice, int sound, float sampleRate) noexcept;
    float whiteNoise (Voice& voice) noexcept;
    static float ampEnvelope (float age, float decay, float attack) noexcept;

    std::array<std::array<Voice, voicesPerSound>, numSounds> voices {};
    std::array<VoiceParams, numSounds> params {};
    float sampleRate = 48000.0f;
    float meterLevel = 0.0f;
    std::uint32_t noiseSeed = 0x9E3779B9u;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumSynth)
};
