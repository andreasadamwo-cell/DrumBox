// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

//==============================================================================
// Effektkette: Bassboost (nur Bassdrum) -> Distortion -> Delay -> Reverb.
// Distortion und Delay entsprechen der M303-Implementierung; der Bassboost
// wird ausschliesslich auf das separat gerenderte Bassdrum-Signal angewendet.
// Der Reverb ist auf Drums abgestimmt (Send-Highpass, Pre-Delay, kurze
// gedämpfte Kammern) und läuft als letzter Block im Signalweg.
// Echtzeit-sicher: keine Allokationen in process(), alle Zustände sind Member.
//==============================================================================
class EffectsDSP
{
public:
    static constexpr int numCombs     = 4;
    static constexpr int numAllpasses = 2;

    struct Params
    {
        float distDrive     = 6.0f;   // dB
        float distTone      = 6000.0f;// Hz (Post-Tiefpass)
        float distMix       = 0.0f;   // 0..100 %
        int   distType      = 2;      // 0 = Diode, 1 = Transistor, 2 = Röhre

        float delayTime     = 250.0f; // ms (frei)
        float delayFeedback = 35.0f;  // 0..95 %
        float delayTone     = 5000.0f;// Hz (Dämpfung im Feedback)
        float delayMix      = 0.0f;   // 0..100 %
        bool  delaySync     = false;
        int   delayDivision = 5;      // Index in DelaySync::divisions
        float bpm           = 120.0f;

        float boostAmount   = 0.0f;   // 0..100 % (nur Bassdrum)
        float boostFreq     = 55.0f;  // Hz

        float revPreDelay   = 12.0f;  // ms (Transientenschutz)
        float revDecay      = 0.35f;  // s (RT60, kurz für Drums)
        float revDamp       = 4500.0f;// Hz (Dämpfung im Hall)
        float revMix        = 0.0f;   // 0..100 %
    };

    EffectsDSP() = default;

    void prepare (double newSampleRate, int maxBlockSize);
    void reset() noexcept;
    void setParameters (const Params& p) noexcept;

    // Nur für die Bassdrum (Kanalstreifen 0) aufrufen
    void processKick (juce::AudioBuffer<float>& buffer) noexcept;
    // Pro Sound: die aktivierten Blöcke in Kette Reihenfolge anwenden.
    // Die Defaults erhalten die alte "alles an"-Aufrufweise.
    void process (juce::AudioBuffer<float>& buffer,
                  bool doDist = true, bool doDelay = true, bool doReverb = true) noexcept;

private:
    struct SVF
    {
        float g = 0.0f, k = 1.0f, h = 1.0f;
        float ic1eq = 0.0f, ic2eq = 0.0f;
        void set (float cutoffHz, float damping, double sampleRate) noexcept;
        float process (float x) noexcept; // Bandpass-Ausgabe
    };

    double sampleRate = 44100.0;
    Params params;

    // --- Bassboost (nur Bassdrum) ---
    SVF boostSvf[2];

    // --- Distortion (wie M303) ---
    float distLp[2] = { 0.0f, 0.0f };
    float distLpCoeff = 0.5f;
    float distDcState[2] = { 0.0f, 0.0f };
    float distDcOut[2]   = { 0.0f, 0.0f };
    float distDcR = 0.999f;

    // --- Delay (wie M303; Allokation nur in prepare()) ---
    int   delayBufferSize = 0;
    std::vector<float> delayBuf[2];
    int   delayWrite[2]   = { 0, 0 };
    int   delayLength     = 11025;
    float delayFb         = 0.35f;
    float delayLpCoeff    = 0.5f;
    float delayLp[2]      = { 0.0f, 0.0f };

    // --- Drum-Reverb (Send-HP + Pre-Delay + 4 Kammern + 2 Allpässe) ---
    float hpLp[2]         = { 0.0f, 0.0f };
    float hpCoeff         = 0.98f;

    int   preDelaySize    = 0;
    int   preDelayLength  = 576;
    int   preDelayWrite[2] = { 0, 0 };
    std::vector<float> preDelayBuf[2];

    int   combSize        = 0;
    int   combLength[2][numCombs] = {};
    int   combWrite[2][numCombs]  = {};
    float combLp[2][numCombs]     = {};
    float combFb[2][numCombs]     = {};
    std::vector<float> combBuf[2][numCombs];
    float dampCoeff       = 0.5f;

    int   apSize          = 0;
    int   apLength[numAllpasses] = {};
    int   apWrite[2][numAllpasses] = {};
    std::vector<float> apBuf[2][numAllpasses];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectsDSP)
};
