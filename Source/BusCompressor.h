// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

//==============================================================================
// Globaler Bus-Kompressor (RMS-Detektor, weiche Knee, wie in der M303).
// Läuft nach dem Summieren aller Sounds und vor dem Master-Gain.
// Echtzeit-sicher: keine Allokationen in process().
//==============================================================================
class BusCompressor
{
public:
    struct Params
    {
        float threshold = -12.0f; // dBFS
        float ratio     = 4.0f;   // 1..20
        float attackMs  = 5.0f;   // ms
        float releaseMs = 120.0f; // ms
        float makeupDb  = 0.0f;   // dB
        bool  enabled   = false;
    };

    BusCompressor() = default;

    void prepare (double newSampleRate) noexcept;
    void reset() noexcept;
    void setParameters (const Params& newParams) noexcept;
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // Für das VU-Meter; atomar, damit der UI-Thread lesen kann
    float getInputDb()  const noexcept { return meterInDb.load  (std::memory_order_relaxed); }
    float getGrDb()     const noexcept { return meterGrDb.load  (std::memory_order_relaxed); }
    float getOutputDb() const noexcept { return meterOutDb.load (std::memory_order_relaxed); }

private:
    double sampleRate = 44100.0;
    Params params;

    float rms[2]      = { 0.0f, 0.0f };
    float gr[2]       = { 0.0f, 0.0f };
    float rmsCoeff    = 0.01f;
    float attCoeff    = 0.05f;
    float relCoeff    = 0.001f;
    float makeupGain  = 1.0f;

    float meterInEnv  = 0.0f;
    float meterGrEnv  = 0.0f;
    float meterOutEnv = 0.0f;
    std::atomic<float> meterInDb  { -60.0f };
    std::atomic<float> meterGrDb  { 0.0f };
    std::atomic<float> meterOutDb { -60.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusCompressor)
};
