// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "BusCompressor.h"

#include <algorithm>
#include <cmath>

namespace
{
inline float coeffForMs (double sampleRate, float ms) noexcept
{
    const double seconds = juce::jmax (0.1, static_cast<double> (ms)) / 1000.0;
    return static_cast<float> (1.0 - std::exp (-1.0 / (seconds * sampleRate)));
}
} // namespace

//==============================================================================
void BusCompressor::prepare (double newSampleRate) noexcept
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    reset();
}

void BusCompressor::reset() noexcept
{
    rms[0] = rms[1] = 0.0f;
    gr[0] = gr[1] = 0.0f;
    meterInEnv = meterGrEnv = meterOutEnv = 0.0f;
    meterInDb.store (-60.0f, std::memory_order_relaxed);
    meterGrDb.store (0.0f, std::memory_order_relaxed);
    meterOutDb.store (-60.0f, std::memory_order_relaxed);
}

void BusCompressor::setParameters (const Params& newParams) noexcept
{
    params = newParams;
    rmsCoeff   = coeffForMs (sampleRate, 20.0f);
    attCoeff   = coeffForMs (sampleRate, params.attackMs);
    relCoeff   = coeffForMs (sampleRate, params.releaseMs);
    makeupGain = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 12.0f, params.makeupDb));
}

//==============================================================================
void BusCompressor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const int chans = juce::jmin (buffer.getNumChannels(), 2);
    const float threshold = juce::jlimit (-24.0f, 0.0f, params.threshold);
    const float ratio = juce::jlimit (1.0f, 20.0f, params.ratio);
    const float meterCoeff = rmsCoeff;

    for (int ch = 0; ch < chans; ++ch)
    {
        float* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float in = d[i];

            // RMS-Detektor mit 3 dB weicher Knee (wie M303)
            rms[ch] += rmsCoeff * (in * in - rms[ch]);
            const float levelDb = juce::Decibels::gainToDecibels (
                std::sqrt (juce::jmax (0.0f, rms[ch])) + 1.0e-7f);
            const float over = juce::jmax (0.0f, levelDb - threshold);
            const float softOver = over < 3.0f ? (over * over) / 6.0f : (over - 1.5f);
            const float targetGr = softOver * (1.0f - 1.0f / ratio);
            const float coeff = targetGr > gr[ch] ? attCoeff : relCoeff;
            gr[ch] += coeff * (targetGr - gr[ch]);

            const float gain = juce::Decibels::decibelsToGain (-gr[ch]) * makeupGain;
            const float out = params.enabled ? in * gain : in;
            d[i] = out;

            // VU-Meter-Ballistik
            const float shownGr = params.enabled ? gr[ch] : 0.0f;
            meterInEnv  += meterCoeff * (in * in  - meterInEnv);
            meterOutEnv += meterCoeff * (out * out - meterOutEnv);
            meterGrEnv  += (shownGr > meterGrEnv ? attCoeff : relCoeff) * (shownGr - meterGrEnv);
        }
    }

    const auto toDb = [] (float env) noexcept
    {
        return juce::Decibels::gainToDecibels (std::sqrt (juce::jmax (0.0f, env)) + 1.0e-7f);
    };
    meterInDb.store  (toDb (meterInEnv), std::memory_order_relaxed);
    meterOutDb.store (toDb (meterOutEnv), std::memory_order_relaxed);
    meterGrDb.store  (meterGrEnv, std::memory_order_relaxed);
}
