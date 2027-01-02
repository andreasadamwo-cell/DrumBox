// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "DrumSynth.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kPi     = juce::MathConstants<float>::pi;
constexpr float kTwoPi  = juce::MathConstants<float>::twoPi;
constexpr float kMinAmp = 0.0005f;

constexpr std::array<float, 6> kHatFreqs    = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
constexpr std::array<float, 4> kMaracaFreqs = { 700.0f, 950.0f, 1200.0f, 1500.0f };

inline float square (float phase) noexcept
{
    return phase < 0.5f ? 1.0f : -1.0f;
}

inline float sine (float phase) noexcept
{
    return std::sin (kTwoPi * phase);
}
} // namespace

const char* const DrumSynth::soundNames[numSounds] = {
    "BASS DRUM", "SNARE", "CLOSED HAT", "OPEN HAT",
    "HANDCLAP", "RIMSHOT", "MARACAS", "SHAKER"
};

const char* const DrumSynth::shortNames[numSounds] = {
    "KICK", "SNARE", "CHH", "OHH", "CLAP", "RIM", "MARA", "SHAK"
};

//==============================================================================
void DrumSynth::SVF::setCutoff (float cutoffHz, float damping, float sr) noexcept
{
    const float maxHz = sr * 0.45f;
    const float clamped = juce::jlimit (20.0f, maxHz, cutoffHz);
    k = 1.0f / juce::jmax (0.5f, damping);
    // Die normalisierte TPT-SVF ist nur für g < k stabil; ggf. sanitieren,
    // damit hohe Cutoffs bei Resonanz nie aufschaukeln.
    const float maxG = 0.90f * k;
    g = juce::jmin (std::tan (kPi * clamped / sr), maxG);
    h = 1.0f / (1.0f + k * g + g * g);
}

void DrumSynth::SVF::process (float x, float& low, float& band, float& high) noexcept
{
    // Normalisierte TPT-Zustandsvariablenfilter (Zavalishin / JUCE-Referenz)
    high = h * (x - k * ic1eq - ic2eq);
    band = g * high + ic1eq;
    ic1eq = g * high + band;
    low = g * band + ic2eq;
    ic2eq = g * band + low;
}

//==============================================================================
void DrumSynth::prepare (double newSampleRate) noexcept
{
    sampleRate = static_cast<float> (newSampleRate);
    meterLevel = 0.0f;
    for (auto& pool : voices)
        for (auto& v : pool)
            v.active = false;
}

void DrumSynth::setVoiceParams (int sound, const VoiceParams& newParams) noexcept
{
    if (sound >= 0 && sound < numSounds)
        params[static_cast<size_t> (sound)] = newParams;
}

void DrumSynth::trigger (int sound, float velocity) noexcept
{
    if (sound < 0 || sound >= numSounds)
        return;

    auto& pool = voices[static_cast<size_t> (sound)];
    Voice* free = nullptr;
    for (auto& v : pool)
    {
        if (!v.active)
        {
            free = &v;
            break;
        }
    }
    if (free == nullptr)
    {
        free = &pool[0];
        for (auto& v : pool)
            if (v.age > free->age)
                free = &v;
    }

    free->active = true;
    free->age = 0.0f;
    free->activity = 1.0f;
    free->velocity = juce::jlimit (0.0f, 1.0f, velocity);
    free->phases.fill (0.0f);
    free->filter1.reset();
    free->filter2.reset();
    noiseSeed ^= static_cast<std::uint32_t> (sound + 1) * 0x9E3779B9u;
    free->noiseState = noiseSeed | 1u;
    free->params = params[static_cast<size_t> (sound)];
}

float DrumSynth::whiteNoise (Voice& voice) noexcept
{
    std::uint32_t x = voice.noiseState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    voice.noiseState = x;
    return static_cast<float> (static_cast<std::int32_t> (x)) / 2147483648.0f;
}

float DrumSynth::ampEnvelope (float age, float decay, float attack) noexcept
{
    if (age < attack)
        return age / juce::jmax (1e-5f, attack);
    return std::exp (-(age - attack) * 6.0f / juce::jmax (0.01f, decay));
}

//==============================================================================
float DrumSynth::renderSample (Voice& v, int sound, float sr) noexcept
{
    const auto& p = v.params;
    const float pitchMul = std::pow (2.0f, p.tune / 12.0f);
    const float tone     = juce::jlimit (0.0f, 100.0f, p.tone) / 100.0f;
    const float level    = juce::jlimit (0.0f, 100.0f, p.level) / 100.0f;
    const float age      = v.age;
    float low = 0.0f, band = 0.0f, high = 0.0f;
    float sample = 0.0f;
    float env = 0.0f;

    switch (sound)
    {
        case 0: // Bass Drum: Sinus mit Pitch-Envelope + Click + Sättigung
        {
            const float baseFreq = 52.0f * pitchMul;
            const float freq = baseFreq + baseFreq * (2.0f + 3.0f * tone)
                                         * std::exp (-age / 0.025f);
            v.phases[0] = std::fmod (v.phases[0] + freq / sr, 1.0f);

            env = ampEnvelope (age, p.decay, 0.0015f);
            const float body = std::tanh (sine (v.phases[0]) * (1.0f + 4.0f * tone)) * env;

            v.filter1.setCutoff (3000.0f * pitchMul, 0.7f, sr);
            v.filter1.process (whiteNoise (v), low, band, high);
            const float click = high * std::exp (-age / 0.003f) * (0.08f + 0.22f * tone);

            sample = (body + click) * 0.95f;
            break;
        }
        case 1: // Snare: zwei Tonal-Oszillatoren + gefiltertes Rauschen
        {
            v.phases[0] = std::fmod (v.phases[0] + 185.0f * pitchMul / sr, 1.0f);
            v.phases[1] = std::fmod (v.phases[1] + 330.0f * pitchMul / sr, 1.0f);
            const float tonal = (sine (v.phases[0]) * 0.6f + sine (v.phases[1]) * 0.4f)
                                * std::exp (-age / (0.035f + 0.12f * (1.0f - tone)));

            v.filter1.setCutoff ((1200.0f + 2800.0f * tone) * pitchMul, 0.8f, sr);
            v.filter1.process (whiteNoise (v), low, band, high);
            env = ampEnvelope (age, p.decay, 0.0008f);
            const float snap = 0.25f + 0.85f * tone;

            sample = (tonal * (1.0f - 0.45f * tone) * 0.55f + band * snap * env) * 0.85f;
            break;
        }
        case 2: // Closed Hi-Hat
        case 3: // Open Hi-Hat
        {
            float sum = 0.0f;
            for (size_t i = 0; i < kHatFreqs.size(); ++i)
            {
                v.phases[i] = std::fmod (v.phases[i] + kHatFreqs[i] * pitchMul / sr, 1.0f);
                sum += square (v.phases[i]);
            }
            sum /= static_cast<float> (kHatFreqs.size());

            v.filter1.setCutoff ((5000.0f + 8500.0f * tone) * pitchMul, 0.7f, sr);
            v.filter1.process (sum, low, band, high);
            v.filter2.setCutoff (15000.0f, 0.7f, sr);
            v.filter2.process (high, low, band, high);

            env = ampEnvelope (age, p.decay, 0.0005f);
            sample = low * env * 0.75f;
            break;
        }
        case 4: // Handclap: Bandpass-Rauschen mit 4 kurzen Bursts + Tail
        {
            v.filter1.setCutoff ((800.0f + 1800.0f * tone) * pitchMul, 1.0f, sr);
            v.filter1.process (whiteNoise (v), low, band, high);

            constexpr float burstTimes[4] = { 0.0f, 0.010f, 0.020f, 0.030f };
            float bursts = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                if (age >= burstTimes[i])
                    bursts += (0.65f + 0.12f * static_cast<float> (i))
                              * std::exp (-(age - burstTimes[i]) / 0.004f);
            }
            env = (age >= 0.030f)
                    ? 0.75f * std::exp (-(age - 0.030f) * 6.0f / juce::jmax (0.01f, p.decay))
                    : 0.0f;

            sample = band * (bursts + env) * 0.95f;
            v.activity = juce::jlimit (0.0f, 1.0f, bursts * 0.6f + env);
            break;
        }
        case 5: // Rimshot: 2 kurze Sinus-Töne + Noise-Click
        {
            v.phases[0] = std::fmod (v.phases[0] + 400.0f * pitchMul / sr, 1.0f);
            v.phases[1] = std::fmod (v.phases[1] + 700.0f * pitchMul / sr, 1.0f);
            const float toneTau = 0.005f + 0.025f * (1.0f - tone);
            const float tonal = (sine (v.phases[0]) * 0.55f + sine (v.phases[1]) * 0.45f)
                                * std::exp (-age / toneTau);

            v.filter1.setCutoff (2500.0f * pitchMul, 0.9f, sr);
            v.filter1.process (whiteNoise (v), low, band, high);
            env = ampEnvelope (age, p.decay, 0.0003f);
            const float click = band * std::exp (-age / 0.002f) * (0.2f + 0.6f * tone);

            sample = (tonal * 0.55f + click) * env * 0.9f;
            break;
        }
        case 6: // Maracas: 4 verstimmte Rechtecke + schnelle LFO-Modulation
        {
            float sum = 0.0f;
            for (size_t i = 0; i < kMaracaFreqs.size(); ++i)
            {
                v.phases[i] = std::fmod (v.phases[i] + kMaracaFreqs[i] * pitchMul / sr, 1.0f);
                sum += square (v.phases[i]);
            }
            sum /= static_cast<float> (kMaracaFreqs.size());

            v.filter1.setCutoff ((3500.0f + 5500.0f * tone) * pitchMul, 0.7f, sr);
            v.filter1.process (sum, low, band, high);

            env = ampEnvelope (age, p.decay, 0.002f);
            const float flutter = 0.65f + 0.35f * std::sin (kTwoPi * (30.0f + 25.0f * tone) * age);
            sample = high * env * flutter * 0.75f;
            break;
        }
        case 7: // Shaker: schmales Bandpass-Rauschen mit leichtem Flutter
        {
            v.filter1.setCutoff ((3000.0f + 7000.0f * tone) * pitchMul, 1.2f, sr);
            v.filter1.process (whiteNoise (v), low, band, high);

            env = ampEnvelope (age, p.decay, 0.004f);
            const float flutter = 0.85f + 0.15f * std::sin (kTwoPi * 45.0f * age);
            sample = band * env * flutter * 1.25f;
            break;
        }
        default:
            break;
    }

    if (sound != 4)
        v.activity = juce::jlimit (0.0f, 1.0f, env);

    return sample * v.velocity * level;
}

//==============================================================================
void DrumSynth::process (juce::AudioBuffer<float>& buffer,
                         std::uint8_t soundMask,
                         bool applyLimiter,
                         int triggerSample,
                         float triggerVelocity) noexcept
{
    const int numSamples = buffer.getNumSamples();

    // Sample-genauer MIDI-Trigger: den Sound erst an der Position im Block
    // aktivieren, an der die Note tatsächlich ankam (nicht am Blockanfang).
    int triggeredSound = -1;
    if (triggerSample >= 0)
    {
        for (int s = 0; s < numSounds; ++s)
            if ((soundMask & (1u << s)) != 0)
            {
                triggeredSound = s;
                break;
            }
    }
    const int numChannels = buffer.getNumChannels();
    auto* left = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : left;
    constexpr float kSqrt2 = 1.41421356f;
    if (soundMask == 0xFF)
        meterLevel *= 0.92f; // Blockweiser Abfall für die LED-Anzeige
    float blockPeak = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        if (n == triggerSample && triggeredSound >= 0)
            trigger (triggeredSound, triggerVelocity);

        float mixL = 0.0f, mixR = 0.0f;
        for (int s = 0; s < numSounds; ++s)
        {
            if ((soundMask & (1u << s)) == 0)
                continue;

            for (auto& v : voices[static_cast<size_t> (s)])
            {
                if (!v.active)
                    continue;

                const float mono = renderSample (v, s, sampleRate);
                // Equal-Power-Pan, auf Mitte = 1.0 normiert (Bassdrum ohne Pan-Regler
                // bleibt damit exakt monozentriert).
                const float pan = juce::jlimit (0.0f, 100.0f, v.params.pan) / 100.0f;
                const float angle = pan * kPi * 0.5f;
                mixL += mono * std::cos (angle) * kSqrt2;
                mixR += mono * std::sin (angle) * kSqrt2;

                v.age += 1.0f / sampleRate;

                if (v.age >= juce::jmax (0.05f, v.params.decay * 2.5f) && v.activity < kMinAmp)
                    v.active = false;
            }
        }

        if (applyLimiter)
        {
            mixL = std::tanh (mixL);
            mixR = std::tanh (mixR);
        }
        left[n] = mixL;
        right[n] = mixR;
        blockPeak = juce::jmax (blockPeak, std::abs (mixL), std::abs (mixR));
    }

    if (soundMask == 0xFF)
        meterLevel = juce::jmax (meterLevel, blockPeak);
}

float DrumSynth::getVoiceActivity (int sound) const noexcept
{
    if (sound < 0 || sound >= numSounds)
        return 0.0f;

    float peak = 0.0f;
    for (const auto& v : voices[static_cast<size_t> (sound)])
        if (v.active)
            peak = juce::jmax (peak, v.activity);
    return peak;
}
