// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "DrumKits.h"

#include <cstdint>

namespace
{
struct KitVoice
{
    float tune;   // Halbtöne
    float tone;   // 0..100 %
    float decay;  // Sekunden (wird auf den soundeigenen Bereich begrenzt)
    float level;  // 0..100 %
    float pan;    // 0..100 % (nur für Sounds 1..7)
};

struct KitFx
{
    float boostAmount, boostFreq;
    float distDrive, distTone, distMix;
    int   distType;        // 0 Diode, 1 Transistor, 2 Röhre
    bool  delaySync;
    float delayTime;
    int   delayDivision;   // Index in DelaySync::divisions
    float delayFeedback, delayTone, delayMix;
    float revPreDelay, revDecay, revDamp, revMix;
    std::uint8_t boostMask, distMask, delayMask, reverbMask;
};

struct Kit
{
    KitVoice voices[DrumSynth::numSounds];
    KitFx fx;
};

// Bit i = Sound i. Sound 0 ist die Bassdrum.
constexpr Kit kits[DrumKits::numKits] = {
    // ---------------------------------------------------------------- 909
    { { {  0.0f, 62.0f, 0.45f, 90.0f, 50.0f },  // Kick
        {  2.0f, 70.0f, 0.22f, 78.0f, 50.0f },  // Snare
        {  4.0f, 82.0f, 0.045f, 55.0f, 54.0f }, // Closed Hat
        {  4.0f, 78.0f, 0.42f, 50.0f, 46.0f },  // Open Hat
        {  0.0f, 65.0f, 0.28f, 70.0f, 50.0f },  // Clap
        {  3.0f, 72.0f, 0.045f, 60.0f, 48.0f }, // Rim
        {  2.0f, 60.0f, 0.09f, 45.0f, 58.0f },  // Maracas
        {  3.0f, 66.0f, 0.12f, 48.0f, 42.0f } },// Shaker
      {  0.0f, 55.0f,   6.0f, 6000.0f, 0.0f, 1, false, 250.0f, 5,
        35.0f, 5000.0f, 0.0f, 12.0f, 0.35f, 4500.0f, 8.0f,
        0x00, 0x00, 0x00, 0xFE } },

    // ---------------------------------------------------------------- 808
    { { { -7.0f, 28.0f, 0.95f, 92.0f, 50.0f },
        { -5.0f, 42.0f, 0.38f, 70.0f, 50.0f },
        { -3.0f, 55.0f, 0.08f, 45.0f, 54.0f },
        { -3.0f, 52.0f, 0.75f, 42.0f, 46.0f },
        { -4.0f, 45.0f, 0.45f, 72.0f, 50.0f },
        { -2.0f, 50.0f, 0.07f, 55.0f, 48.0f },
        { -2.0f, 45.0f, 0.14f, 40.0f, 58.0f },
        { -2.0f, 48.0f, 0.20f, 42.0f, 42.0f } },
      { 55.0f, 45.0f,   4.0f, 4500.0f, 0.0f, 2, false, 250.0f, 5,
        30.0f, 4000.0f, 0.0f, 14.0f, 0.40f, 3800.0f, 6.0f,
        0x01, 0x00, 0x00, 0x7E } },

    // ---------------------------------------------------------------- 707
    { { {  2.0f, 55.0f, 0.32f, 85.0f, 50.0f },
        {  4.0f, 75.0f, 0.16f, 75.0f, 50.0f },
        {  6.0f, 88.0f, 0.035f, 58.0f, 54.0f },
        {  6.0f, 85.0f, 0.28f, 52.0f, 46.0f },
        {  3.0f, 72.0f, 0.18f, 68.0f, 50.0f },
        {  5.0f, 78.0f, 0.035f, 62.0f, 48.0f },
        {  4.0f, 68.0f, 0.07f, 48.0f, 58.0f },
        {  5.0f, 72.0f, 0.09f, 50.0f, 42.0f } },
      {  0.0f, 55.0f,   5.0f, 8000.0f, 0.0f, 1, false, 250.0f, 5,
        30.0f, 6000.0f, 0.0f,  8.0f, 0.25f, 5500.0f, 5.0f,
        0x00, 0x00, 0x00, 0x7E } },

    // ---------------------------------------------------------------- 606
    { { { -3.0f, 38.0f, 0.28f, 82.0f, 50.0f },
        { -2.0f, 55.0f, 0.14f, 68.0f, 50.0f },
        {  2.0f, 70.0f, 0.05f, 50.0f, 54.0f },
        {  2.0f, 68.0f, 0.35f, 46.0f, 46.0f },
        { -1.0f, 58.0f, 0.20f, 62.0f, 50.0f },
        {  1.0f, 65.0f, 0.04f, 55.0f, 48.0f },
        {  0.0f, 52.0f, 0.10f, 44.0f, 58.0f },
        {  1.0f, 58.0f, 0.14f, 46.0f, 42.0f } },
      {  0.0f, 55.0f,   3.0f, 5000.0f, 0.0f, 2, false, 250.0f, 5,
        25.0f, 4500.0f, 0.0f,  6.0f, 0.22f, 5000.0f, 4.0f,
        0x00, 0x00, 0x00, 0x7E } },

    // ------------------------------------------------------------- TECHNO
    { { { -2.0f, 45.0f, 0.35f, 95.0f, 50.0f },
        {  1.0f, 72.0f, 0.16f, 72.0f, 50.0f },
        {  5.0f, 88.0f, 0.04f, 62.0f, 54.0f },
        {  5.0f, 84.0f, 0.30f, 54.0f, 46.0f },
        {  0.0f, 70.0f, 0.22f, 74.0f, 50.0f },
        {  2.0f, 75.0f, 0.04f, 58.0f, 48.0f },
        {  2.0f, 65.0f, 0.08f, 46.0f, 58.0f },
        {  3.0f, 70.0f, 0.11f, 50.0f, 42.0f } },
      { 70.0f, 50.0f,  12.0f, 7000.0f, 25.0f, 0, false, 125.0f, 5,
        25.0f, 6000.0f, 18.0f,  8.0f, 0.28f, 5000.0f, 8.0f,
        0x01, 0xFE, 0x7E, 0x7E } },

    // --------------------------------------------------------------- ACID
    { { { -4.0f, 35.0f, 0.28f, 88.0f, 50.0f },
        { -2.0f, 80.0f, 0.12f, 65.0f, 50.0f },
        {  7.0f, 92.0f, 0.03f, 55.0f, 54.0f },
        {  7.0f, 90.0f, 0.22f, 48.0f, 46.0f },
        { -1.0f, 82.0f, 0.14f, 62.0f, 50.0f },
        {  4.0f, 85.0f, 0.025f, 58.0f, 48.0f },
        {  5.0f, 75.0f, 0.05f, 42.0f, 58.0f },
        {  6.0f, 80.0f, 0.07f, 45.0f, 42.0f } },
      { 20.0f, 48.0f,  15.0f, 9000.0f, 30.0f, 0, true, 250.0f, 1,
        45.0f, 8000.0f, 25.0f, 10.0f, 0.32f, 6000.0f, 12.0f,
        0x00, 0xFE, 0xFE, 0x7E } },

    // --------------------------------------------------------------- RAVE
    { { { -1.0f, 50.0f, 0.55f, 95.0f, 50.0f },
        {  2.0f, 78.0f, 0.30f, 80.0f, 50.0f },
        {  6.0f, 90.0f, 0.06f, 60.0f, 54.0f },
        {  6.0f, 88.0f, 0.55f, 56.0f, 46.0f },
        {  1.0f, 75.0f, 0.40f, 78.0f, 50.0f },
        {  3.0f, 80.0f, 0.05f, 60.0f, 48.0f },
        {  3.0f, 70.0f, 0.12f, 48.0f, 58.0f },
        {  4.0f, 76.0f, 0.18f, 52.0f, 42.0f } },
      { 60.0f, 52.0f,   9.0f, 7000.0f, 12.0f, 2, true, 250.0f, 4,
        40.0f, 6500.0f, 30.0f, 14.0f, 0.90f, 6000.0f, 28.0f,
        0x01, 0x7E, 0xFE, 0xFF } }
};

void setFloat (DrumBoxAudioProcessor& proc, const juce::String& id, float value)
{
    if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id)))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void setBool (DrumBoxAudioProcessor& proc, const juce::String& id, bool on)
{
    if (auto* param = proc.apvts.getParameter (id))
        param->setValueNotifyingHost (on ? 1.0f : 0.0f);
}
} // namespace

//==============================================================================
void DrumKits::apply (DrumBoxAudioProcessor& proc, int kitIndex)
{
    const auto& kit = kits[juce::jlimit (0, numKits - 1, kitIndex)];

    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        const auto& v = kit.voices[static_cast<size_t> (s)];
        setFloat (proc, DrumBoxAudioProcessor::paramId (s, "Tune"),  v.tune);
        setFloat (proc, DrumBoxAudioProcessor::paramId (s, "Tone"),  v.tone);
        setFloat (proc, DrumBoxAudioProcessor::paramId (s, "Decay"), v.decay);
        setFloat (proc, DrumBoxAudioProcessor::paramId (s, "Level"), v.level);
        if (s > 0)
            setFloat (proc, DrumBoxAudioProcessor::paramId (s, "Pan"), v.pan);

        const auto enabled = [s] (std::uint8_t mask) { return (mask & (1u << s)) != 0; };
        if (s == 0)
            setBool (proc, DrumBoxAudioProcessor::fxSwitchId (s, "Boost"), enabled (kit.fx.boostMask));
        setBool (proc, DrumBoxAudioProcessor::fxSwitchId (s, "Dist"),   enabled (kit.fx.distMask));
        if (s > 0)
            setBool (proc, DrumBoxAudioProcessor::fxSwitchId (s, "Delay"), enabled (kit.fx.delayMask));
        setBool (proc, DrumBoxAudioProcessor::fxSwitchId (s, "Reverb"), enabled (kit.fx.reverbMask));
    }

    const auto& fx = kit.fx;
    setFloat (proc, "fxBoostAmount", fx.boostAmount);
    setFloat (proc, "fxBoostFreq",   fx.boostFreq);
    setFloat (proc, "fxDistDrive",   fx.distDrive);
    setFloat (proc, "fxDistTone",    fx.distTone);
    setFloat (proc, "fxDistMix",     fx.distMix);
    setFloat (proc, "fxDistType",    static_cast<float> (fx.distType));
    setBool  (proc, "fxDelaySync",   fx.delaySync);
    setFloat (proc, "fxDelayTime",   fx.delayTime);
    setFloat (proc, "fxDelayDivision", static_cast<float> (fx.delayDivision));
    setFloat (proc, "fxDelayFeedback", fx.delayFeedback);
    setFloat (proc, "fxDelayTone",   fx.delayTone);
    setFloat (proc, "fxDelayMix",    fx.delayMix);
    setFloat (proc, "fxRevPreDelay", fx.revPreDelay);
    setFloat (proc, "fxRevDecay",    fx.revDecay);
    setFloat (proc, "fxRevDamp",     fx.revDamp);
    setFloat (proc, "fxRevMix",      fx.revMix);
}
