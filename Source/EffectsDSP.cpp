// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "EffectsDSP.h"
#include "DelaySync.h"

#include <algorithm>
#include <cmath>

namespace
{
inline float coeffForHz (double sampleRate, double freqHz) noexcept
{
    return static_cast<float> (1.0 - std::exp (-juce::MathConstants<double>::twoPi * freqHz / sampleRate));
}

// Drei echte Sättigungskennlinien wie bei der M303 (alle DC-frei bei x = 0)
inline float saturateDiode (float x) noexcept
{
    constexpr float bias = 0.04f;
    const float a = std::tanh (x * 2.5f + bias) * 0.85f + std::tanh (x * 6.0f + bias) * 0.15f;
    const float z = std::tanh (bias);
    return (a - z) * 0.70f;
}

inline float saturateTransistor (float x) noexcept
{
    constexpr float bias = 0.12f;
    const float u = x + bias;
    const float pos = u / (1.0f + std::fabs (u) * 0.85f);
    const float neg = u / (1.0f + std::fabs (u) * 1.35f);
    const float zero = bias / (1.0f + bias * 0.85f);
    return ((u >= 0.0f ? pos : neg) - zero) * 1.35f;
}

inline float saturateTube (float x) noexcept
{
    const float bias = 0.05f;
    return (std::tanh (x * 1.15f + bias) - std::tanh (bias)) / 1.15f;
}

// Kurze, dichte Kammverzögerungen wie bei einem Drum-Room / Plate.
// Leichte Stereo-Verstimmung erzeugt Breite ohne Phasenprobleme bei Mono.
constexpr float kCombMs[EffectsDSP::numCombs]        = { 29.7f, 37.1f, 41.1f, 43.7f };
constexpr float kCombStereoMs[EffectsDSP::numCombs]  = {  0.7f, -0.9f,  1.3f, -1.1f };
constexpr float kAllpassMs[EffectsDSP::numAllpasses] = {  5.0f,  1.7f };
} // namespace

//==============================================================================
void EffectsDSP::SVF::set (float cutoffHz, float damping, double sr) noexcept
{
    constexpr float kPi = juce::MathConstants<float>::pi;
    const float clamped = juce::jlimit (20.0f, static_cast<float> (sr * 0.45), cutoffHz);
    k = 1.0f / juce::jmax (0.5f, damping);
    const float maxG = 0.90f * k; // Stabilitätsgrenze der normalisierten TPT-SVF
    g = juce::jmin (std::tan (kPi * clamped / static_cast<float> (sr)), maxG);
    h = 1.0f / (1.0f + k * g + g * g);
}

float EffectsDSP::SVF::process (float x) noexcept
{
    const float high = h * (x - k * ic1eq - ic2eq);
    const float band = g * high + ic1eq;
    ic1eq = g * high + band;
    const float low = g * band + ic2eq;
    ic2eq = g * band + low;
    return band;
}

//==============================================================================
void EffectsDSP::prepare (double newSampleRate, int /*maxBlockSize*/)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    distDcR = static_cast<float> (std::exp (-juce::MathConstants<double>::twoPi * 10.0 / sampleRate));
    hpCoeff = coeffForHz (sampleRate, 180.0);
    // Maximal 2000 ms bei 120 BPM (1/1) bzw. 1000 ms frei -> 2,6 s reichen.
    // Acht Instanzen (eine pro Sound) teilen sich diesen Speicherbedarf.
    delayBufferSize = juce::jmax (1024, static_cast<int> (std::ceil (sampleRate * 2.6)));
    for (auto& buf : delayBuf)
        buf.assign (static_cast<size_t> (delayBufferSize), 0.0f);

    preDelaySize = juce::jmax (64, static_cast<int> (std::ceil (sampleRate * 0.065)));
    combSize     = juce::jmax (128, static_cast<int> (std::ceil (sampleRate * 0.060)));
    apSize       = juce::jmax (32, static_cast<int> (std::ceil (sampleRate * 0.008)));
    for (int ch = 0; ch < 2; ++ch)
    {
        preDelayBuf[ch].assign (static_cast<size_t> (preDelaySize), 0.0f);
        for (int c = 0; c < numCombs; ++c)
            combBuf[ch][c].assign (static_cast<size_t> (combSize), 0.0f);
        for (int a = 0; a < numAllpasses; ++a)
            apBuf[ch][a].assign (static_cast<size_t> (apSize), 0.0f);
    }
    reset();
}

void EffectsDSP::reset() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        boostSvf[ch].ic1eq = boostSvf[ch].ic2eq = 0.0f;
        distLp[ch] = 0.0f;
        distDcState[ch] = distDcOut[ch] = 0.0f;
        std::fill (delayBuf[ch].begin(), delayBuf[ch].end(), 0.0f);
        delayWrite[ch] = 0;
        delayLp[ch] = 0.0f;

        hpLp[ch] = 0.0f;
        preDelayWrite[ch] = 0;
        std::fill (preDelayBuf[ch].begin(), preDelayBuf[ch].end(), 0.0f);
        for (int c = 0; c < numCombs; ++c)
        {
            combWrite[ch][c] = 0;
            combLp[ch][c] = 0.0f;
            std::fill (combBuf[ch][c].begin(), combBuf[ch][c].end(), 0.0f);
        }
        for (int a = 0; a < numAllpasses; ++a)
        {
            apWrite[ch][a] = 0;
            std::fill (apBuf[ch][a].begin(), apBuf[ch][a].end(), 0.0f);
        }
    }
}

void EffectsDSP::setParameters (const Params& p) noexcept
{
    params = p;
    distLpCoeff = coeffForHz (sampleRate, juce::jlimit (200.0f, 16000.0f, params.distTone));

    const float delayMs = params.delaySync
                            ? DelaySync::timeMsForDivision (params.delayDivision, params.bpm)
                            : juce::jlimit (20.0f, 6000.0f, params.delayTime);
    delayLength = juce::jlimit (1, delayBufferSize - 1,
                               juce::roundToInt (sampleRate * static_cast<double> (delayMs) / 1000.0));
    delayFb     = juce::jlimit (0.0f, 0.95f, params.delayFeedback / 100.0f);
    delayLpCoeff = coeffForHz (sampleRate, juce::jlimit (300.0f, 16000.0f, params.delayTone));

    // Reverb: RT60 je Kammer ueber die Rueckkopplung einstellen, Daempfung
    // haelt Hi-Hats und Cymbals aus dem Hall (typisch fuer Drum-Busse).
    const float decaySec = juce::jlimit (0.10f, 1.50f, params.revDecay);
    dampCoeff = coeffForHz (sampleRate, juce::jlimit (500.0f, 14000.0f, params.revDamp));
    preDelayLength = juce::jlimit (1, preDelaySize - 1,
                                  juce::roundToInt (sampleRate * static_cast<double> (
                                      juce::jlimit (0.0f, 60.0f, params.revPreDelay)) / 1000.0));
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int c = 0; c < numCombs; ++c)
        {
            const float ms = kCombMs[c] + (ch == 1 ? kCombStereoMs[c] : 0.0f);
            const int len = juce::jlimit (1, combSize - 1,
                                         juce::roundToInt (sampleRate * static_cast<double> (ms) / 1000.0));
            combLength[ch][c] = len;
            const double delaySec = static_cast<double> (len) / sampleRate;
            combFb[ch][c] = static_cast<float> (juce::jlimit (
                0.0, 0.90, std::pow (10.0, -3.0 * delaySec / static_cast<double> (decaySec))));
        }
    }
    for (int a = 0; a < numAllpasses; ++a)
        apLength[a] = juce::jlimit (1, apSize - 1,
                                   juce::roundToInt (sampleRate * static_cast<double> (kAllpassMs[a]) / 1000.0));
}

//==============================================================================
void EffectsDSP::processKick (juce::AudioBuffer<float>& buffer) noexcept
{
    const float amount = juce::jlimit (0.0f, 100.0f, params.boostAmount) / 100.0f;
    if (amount <= 0.0001f)
        return;

    const float freq = juce::jlimit (30.0f, 140.0f, params.boostFreq);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        boostSvf[ch].set (freq, 0.90f, sampleRate);
        float* d = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float x = d[i];
            // Resonanter Bass-Anteil rund um boostFreq -> mehr Druck/Body,
            // plus leichte Sättigung für Obertöne bei hohem Amount.
            const float band = boostSvf[ch].process (x);
            float boosted = x + band * (1.65f * amount);
            boosted = std::tanh (boosted * (1.0f + 0.35f * amount)) / (1.0f + 0.35f * amount);
            d[i] = x + amount * (boosted - x);
        }
    }
}

//==============================================================================
void EffectsDSP::process (juce::AudioBuffer<float>& buffer,
                          bool doDist, bool doDelay, bool doReverb) noexcept
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const int chans = juce::jmin (buffer.getNumChannels(), 2);
    const float drive = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 24.0f, params.distDrive));
    const float dMix  = juce::jlimit (0.0f, 1.0f, params.distMix / 100.0f);
    const int   dType = juce::jlimit (0, 2, params.distType);
    const float dlMix = juce::jlimit (0.0f, 1.0f, params.delayMix / 100.0f);
    const float rMix  = juce::jlimit (0.0f, 1.0f, params.revMix / 100.0f);

    for (int ch = 0; ch < chans; ++ch)
    {
        float* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float x = d[i];

            // --- 1. Distortion (wie M303) -------------------------------------
            if (doDist)
            {
                const float dryDist = x;
                const float driven  = dryDist * drive;
                const float sat = (dType == 0) ? saturateDiode (driven)
                                : (dType == 1) ? saturateTransistor (driven)
                                               : saturateTube (driven);
                distLp[ch] += distLpCoeff * (sat - distLp[ch]);
                const float dcY = distLp[ch] - distDcState[ch] + distDcR * distDcOut[ch];
                distDcState[ch] = distLp[ch];
                distDcOut[ch] = dcY;
                x = dryDist + dMix * (dcY - dryDist);
            }

            // --- 2. Delay (LP-gedämpftes Feedback, wie M303) -------------------
            if (doDelay)
            {
                const int w = delayWrite[ch];
                const int readIdx = (w - delayLength + delayBufferSize) % delayBufferSize;
                const float delOut = delayBuf[ch][static_cast<size_t> (readIdx)];
                delayLp[ch] += delayLpCoeff * (delOut - delayLp[ch]);
                delayBuf[ch][static_cast<size_t> (w)] = x + delayLp[ch] * delayFb;
                if (++delayWrite[ch] >= delayBufferSize)
                    delayWrite[ch] = 0;
                x += dlMix * (delOut - x);
            }

            // --- 3. Drum-Reverb (Send-HP -> Pre-Delay -> Kammern -> Allpass) ---
            if (doReverb && rMix > 0.0001f)
            {
                // Send-Highpass (180 Hz): haelt Bassdrum/Bass sauber aus dem Hall
                hpLp[ch] += hpCoeff * (x - hpLp[ch]);
                const float send = x - hpLp[ch];

                const int pw = preDelayWrite[ch];
                int pr = pw - preDelayLength;
                if (pr < 0) pr += preDelaySize;
                preDelayBuf[ch][static_cast<size_t> (pw)] = send;
                const float pred = preDelayBuf[ch][static_cast<size_t> (pr)];
                if (++preDelayWrite[ch] >= preDelaySize)
                    preDelayWrite[ch] = 0;

                float wet = 0.0f;
                for (int c = 0; c < numCombs; ++c)
                {
                    const int cw = combWrite[ch][c];
                    int r = cw - combLength[ch][c];
                    if (r < 0) r += combSize;
                    const float delayed = combBuf[ch][c][static_cast<size_t> (r)];
                    float lp = delayed + dampCoeff * (combLp[ch][c] - delayed);
                    combLp[ch][c] = lp;
                    combBuf[ch][c][static_cast<size_t> (cw)] = pred + lp * combFb[ch][c];
                    if (++combWrite[ch][c] >= combSize)
                        combWrite[ch][c] = 0;
                    wet += delayed;
                }
                wet *= 0.25f; // vier Kammern auf Send-Pegel normieren

                constexpr float allpassG = 0.5f;
                for (int a = 0; a < numAllpasses; ++a)
                {
                    const int aw = apWrite[ch][a];
                    int r = aw - apLength[a];
                    if (r < 0) r += apSize;
                    const float bufOut = apBuf[ch][a][static_cast<size_t> (r)];
                    const float y = -allpassG * wet + bufOut;
                    apBuf[ch][a][static_cast<size_t> (aw)] = wet + allpassG * y;
                    if (++apWrite[ch][a] >= apSize)
                        apWrite[ch][a] = 0;
                    wet = y;
                }

                x += rMix * wet;
            }

            d[i] = x;
        }
    }
}
