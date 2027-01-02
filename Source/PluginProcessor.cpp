// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DelaySync.h"

#include <algorithm>
#include <cmath>

namespace
{
struct DecaySpec
{
    float min;
    float max;
    float defaultValue;
};

constexpr DecaySpec kDecaySpecs[DrumSynth::numSounds] = {
    { 0.05f, 1.50f, 0.35f }, // Bass Drum
    { 0.04f, 1.00f, 0.20f }, // Snare
    { 0.015f, 0.30f, 0.055f }, // Closed Hi-Hat
    { 0.10f, 1.50f, 0.40f }, // Open Hi-Hat
    { 0.04f, 0.80f, 0.22f }, // Handclap
    { 0.01f, 0.30f, 0.055f }, // Rimshot
    { 0.02f, 0.50f, 0.10f }, // Maracas
    { 0.02f, 0.60f, 0.14f }  // Shaker
};
} // namespace

//==============================================================================
juce::String DrumBoxAudioProcessor::paramId (int sound, const char* suffix)
{
    return "s" + juce::String (sound) + suffix;
}

juce::String DrumBoxAudioProcessor::fxSwitchId (int sound, const char* suffix)
{
    return "s" + juce::String (sound) + "Fx" + suffix;
}

int DrumBoxAudioProcessor::midiNoteToSound (int midiNote) noexcept
{
    for (int i = 0; i < DrumSynth::numSounds; ++i)
        if (midiNote == DrumSynth::midiNotes[i])
            return i;

    // Rueckwaertskompatibel: alte Projekte liegen eine Oktave tiefer.
    // MIDI 60 ist in beidenlisten vorhanden – dort gewinnt die neue Kick.
    for (int i = 0; i < DrumSynth::numSounds; ++i)
        if (midiNote == DrumSynth::legacyMidiNotes[i])
            return i;

    return -1;
}

//==============================================================================
DrumBoxAudioProcessor::DrumBoxAudioProcessor()
    : apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (-3.0f));
    syncSynthParams();
    syncEffectParams();
    syncCompParams();
}

DrumBoxAudioProcessor::~DrumBoxAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
DrumBoxAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto addFxSwitch = [&layout] (int s, const char* suffix, const juce::String& label)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { fxSwitchId (s, suffix), 1 }, label, false));
    };

    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        const auto prefix = juce::String (DrumSynth::soundNames[s]) + " ";

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId (s, "Tune"), 1 }, prefix + "Tune",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, "st"));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId (s, "Tone"), 1 }, prefix + "Tone",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, "%"));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId (s, "Decay"), 1 }, prefix + "Decay",
            juce::NormalisableRange<float> (kDecaySpecs[s].min, kDecaySpecs[s].max, 0.001f),
            kDecaySpecs[s].defaultValue, "s"));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { paramId (s, "Level"), 1 }, prefix + "Level",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 82.0f, "%"));

        // Bassdrum bleibt fest in der Mitte, alle anderen Sounds sind panbar
        if (s > 0)
        {
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { paramId (s, "Pan"), 1 }, prefix + "Pan",
                juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, "%"));
        }

        // Drei Effekt-Schalter pro Streifen:
        // Bassdrum: B(boost) / D(dist) / R(reverb)
        // alle anderen: D(dist) / D(delay) / R(reverb)
        addFxSwitch (s, "Dist",   prefix + " FX Dist");
        addFxSwitch (s, "Reverb", prefix + " FX Reverb");
        if (s == 0)
            addFxSwitch (s, "Boost", prefix + " FX Boost");
        else
            addFxSwitch (s, "Delay", prefix + " FX Delay");
    }

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterVolume", 1 }, "Master Volume",
        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -3.0f, "dB"));

    // --- Effektseite: Distortion (wie M303) ----------------------------------
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fxDistType", 1 }, "Dist Type",
        juce::StringArray { "DIODE", "TRANSISTOR", "TUBE" }, 2));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDistDrive", 1 }, "Dist Drive",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f, "dB"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDistTone", 1 }, "Dist Tone",
        juce::NormalisableRange<float> (200.0f, 12000.0f, 1.0f, 0.25f), 6000.0f, "Hz"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDistMix", 1 }, "Dist Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, "%"));

    // --- Effektseite: Delay (wie M303) ---------------------------------------
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "fxDelaySync", 1 }, "Delay Beat Sync", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDelayTime", 1 }, "Delay Time / Beat Div",
        DelaySync::timeRange(), 250.0f, "ms"));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "fxDelayDivision", 1 }, "Delay Division",
        0, DelaySync::numDivisions - 1, 5));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDelayFeedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 95.0f, 0.5f), 35.0f, "%"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDelayTone", 1 }, "Delay Tone",
        juce::NormalisableRange<float> (300.0f, 16000.0f, 1.0f, 0.25f), 5000.0f, "Hz"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxDelayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, "%"));

    // --- Effektseite: Bassboost (nur Bassdrum) -------------------------------
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxBoostAmount", 1 }, "Bass Boost Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, "%"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxBoostFreq", 1 }, "Bass Boost Freq",
        juce::NormalisableRange<float> (30.0f, 140.0f, 0.5f), 55.0f, "Hz"));

    // --- Effektseite: Drum-Reverb (letzter Block in der Kette) ---------------
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxRevPreDelay", 1 }, "Reverb Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 60.0f, 0.5f), 12.0f, "ms"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxRevDecay", 1 }, "Reverb Decay",
        juce::NormalisableRange<float> (0.10f, 1.50f, 0.01f), 0.35f, "s"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxRevDamp", 1 }, "Reverb Damp",
        juce::NormalisableRange<float> (500.0f, 14000.0f, 1.0f, 0.25f), 4500.0f, "Hz"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fxRevMix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f, "%"));

    // --- Globaler Bus-Kompressor ---------------------------------------------
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "compEnabled", 1 }, "Compressor", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compThreshold", 1 }, "Comp Threshold",
        juce::NormalisableRange<float> (-24.0f, 0.0f, 0.5f), -12.0f, "dB"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRatio", 1 }, "Comp Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f), 4.0f, ":1"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compAttack", 1 }, "Comp Attack",
        juce::NormalisableRange<float> (1.0f, 30.0f, 0.5f), 5.0f, "ms"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRelease", 1 }, "Comp Release",
        juce::NormalisableRange<float> (50.0f, 500.0f, 1.0f), 120.0f, "ms"));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compMakeup", 1 }, "Comp Makeup",
        juce::NormalisableRange<float> (0.0f, 12.0f, 0.5f), 0.0f, "dB"));

    return layout;
}

void DrumBoxAudioProcessor::syncEffectParams()
{
    EffectsDSP::Params p;
    p.distDrive  = apvts.getRawParameterValue ("fxDistDrive")->load();
    p.distTone   = apvts.getRawParameterValue ("fxDistTone")->load();
    p.distMix    = apvts.getRawParameterValue ("fxDistMix")->load();
    p.distType   = juce::roundToInt (apvts.getRawParameterValue ("fxDistType")->load());

    p.delaySync     = apvts.getRawParameterValue ("fxDelaySync")->load() > 0.5f;
    p.delayTime     = apvts.getRawParameterValue ("fxDelayTime")->load();
    p.delayDivision = juce::roundToInt (apvts.getRawParameterValue ("fxDelayDivision")->load());
    p.delayFeedback = apvts.getRawParameterValue ("fxDelayFeedback")->load();
    p.delayTone     = apvts.getRawParameterValue ("fxDelayTone")->load();
    p.delayMix      = apvts.getRawParameterValue ("fxDelayMix")->load();
    p.bpm           = 120.0f; // DrumBox hat keinen Sequencer; Sync nutzt 120 BPM als Referenz

    p.boostAmount = apvts.getRawParameterValue ("fxBoostAmount")->load();
    p.boostFreq   = apvts.getRawParameterValue ("fxBoostFreq")->load();

    p.revPreDelay = apvts.getRawParameterValue ("fxRevPreDelay")->load();
    p.revDecay    = apvts.getRawParameterValue ("fxRevDecay")->load();
    p.revDamp     = apvts.getRawParameterValue ("fxRevDamp")->load();
    p.revMix      = apvts.getRawParameterValue ("fxRevMix")->load();

    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        auto& sw = fxSwitches[static_cast<size_t> (s)];
        sw.dist   = apvts.getRawParameterValue (fxSwitchId (s, "Dist"))->load() > 0.5f;
        sw.reverb = apvts.getRawParameterValue (fxSwitchId (s, "Reverb"))->load() > 0.5f;
        sw.boost  = s == 0
                  && apvts.getRawParameterValue (fxSwitchId (s, "Boost"))->load() > 0.5f;
        sw.delay  = s > 0
                  && apvts.getRawParameterValue (fxSwitchId (s, "Delay"))->load() > 0.5f;

        soundFx[static_cast<size_t> (s)].setParameters (p);
    }
}

void DrumBoxAudioProcessor::syncCompParams()
{
    BusCompressor::Params p;
    p.enabled   = apvts.getRawParameterValue ("compEnabled")->load() > 0.5f;
    p.threshold = apvts.getRawParameterValue ("compThreshold")->load();
    p.ratio     = apvts.getRawParameterValue ("compRatio")->load();
    p.attackMs  = apvts.getRawParameterValue ("compAttack")->load();
    p.releaseMs = apvts.getRawParameterValue ("compRelease")->load();
    p.makeupDb  = apvts.getRawParameterValue ("compMakeup")->load();
    compressor.setParameters (p);
}

void DrumBoxAudioProcessor::syncSynthParams()
{
    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        DrumSynth::VoiceParams p;
        p.tune  = apvts.getRawParameterValue (paramId (s, "Tune"))->load();
        p.tone  = apvts.getRawParameterValue (paramId (s, "Tone"))->load();
        p.decay = apvts.getRawParameterValue (paramId (s, "Decay"))->load();
        p.level = apvts.getRawParameterValue (paramId (s, "Level"))->load();
        if (s > 0)
            p.pan = apvts.getRawParameterValue (paramId (s, "Pan"))->load();
        synth.setVoiceParams (s, p);
    }
}

//==============================================================================
void DrumBoxAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.prepare (sampleRate);
    for (auto& fx : soundFx)
        fx.prepare (sampleRate, samplesPerBlock);
    compressor.prepare (sampleRate);
    soundBuffer.setSize (2, samplesPerBlock);
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (
        apvts.getRawParameterValue ("masterVolume")->load()));
    meterLevel = 0.0f;
}

double DrumBoxAudioProcessor::getTailLengthSeconds() const
{
    double tail = 0.0;

    const float delayMix = apvts.getRawParameterValue ("fxDelayMix")->load();
    if (delayMix > 0.01f)
    {
        const float fb = apvts.getRawParameterValue ("fxDelayFeedback")->load();
        double delaySec = apvts.getRawParameterValue ("fxDelayTime")->load() / 1000.0;
        if (apvts.getRawParameterValue ("fxDelaySync")->load() > 0.5f)
            delaySec = DelaySync::timeMsForDivision (
                juce::roundToInt (apvts.getRawParameterValue ("fxDelayDivision")->load()), 120.0f) / 1000.0;
        tail = juce::jmax (tail, 0.4 + delaySec * (1.0 + 4.0 * fb / 100.0));
    }

    const float revMix = apvts.getRawParameterValue ("fxRevMix")->load();
    if (revMix > 0.01f)
    {
        // RT60 + Pre-Delay + kleine Reserve
        tail = juce::jmax (tail,
                           0.05 + apvts.getRawParameterValue ("fxRevPreDelay")->load() / 1000.0
                               + apvts.getRawParameterValue ("fxRevDecay")->load());
    }
    return tail;
}

bool DrumBoxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void DrumBoxAudioProcessor::triggerSound (int sound, float velocity) noexcept
{
    synth.trigger (sound, velocity);
}

void DrumBoxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    syncSynthParams();
    syncEffectParams();
    syncCompParams();
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (
        apvts.getRawParameterValue ("masterVolume")->load()));

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // MIDI-Trigger sample-genau im Block platzieren: frueher wurde der Sound
    // sofort getriggert und damit immer am Blockanfang gerendert – je nach
    // DAW-Blockgrenze bis zu eine Blocklaenge zu spaet und mit Jitter.
    int   triggerSample[DrumSynth::numSounds];
    float triggerVel   [DrumSynth::numSounds];
    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        triggerSample[s] = -1;
        triggerVel[s]    = 1.0f;
    }
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            const int sound = midiNoteToSound (msg.getNoteNumber());
            if (sound >= 0)
            {
                triggerSample[sound] = juce::jlimit (0, numSamples - 1, metadata.samplePosition);
                triggerVel[sound]    = static_cast<float> (msg.getVelocity()) / 127.0f;
            }
        }
    }

    // Jeden Sound einzeln rendern und ONLY die aktivierten Effekte anwenden.
    // Each sound owns its own delay/reverb state -> ein Schalter wirkt wirklich
    // nur auf diesen Sound und hinterlaesst keinen Nachhall bei den anderen.
    buffer.clear();
    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        soundBuffer.clear();
        synth.process (soundBuffer, static_cast<std::uint8_t> (1u << s), false,
                       triggerSample[s], triggerVel[s]);

        const auto& sw = fxSwitches[static_cast<size_t> (s)];
        auto& fx = soundFx[static_cast<size_t> (s)];
        if (sw.boost)
            fx.processKick (soundBuffer);
        fx.process (soundBuffer, sw.dist, sw.delay, sw.reverb);

        for (int ch = 0; ch < juce::jmin (numChannels, 2); ++ch)
            buffer.addFrom (ch, 0, soundBuffer, ch, 0, numSamples);
    }
    if (numChannels > 2)
    {
        for (int ch = 2; ch < numChannels; ++ch)
            std::copy (buffer.getReadPointer (0), buffer.getReadPointer (0) + numSamples,
                       buffer.getWritePointer (ch));
    }

    // Gemeinsamer Soft-Limiter ueber alle Sounds
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        for (int n = 0; n < numSamples; ++n)
            out[n] = std::tanh (out[n]);
    }

    // Globaler Bus-Kompressor (nach dem Summen, vor dem Master-Gain)
    compressor.process (buffer);

    float peak = 0.0f;
    for (int n = 0; n < numSamples; ++n)
    {
        const float g = masterGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& smp = buffer.getWritePointer (ch)[n];
            smp *= g;
            peak = juce::jmax (peak, std::abs (smp));
        }
    }

    meterLevel = juce::jmax (meterLevel * 0.92f, peak);
}

//==============================================================================
juce::AudioProcessorEditor* DrumBoxAudioProcessor::createEditor()
{
    return new DrumBoxAudioProcessorEditor (*this);
}

void DrumBoxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml());
    if (xml != nullptr)
        copyXmlToBinary (*xml, destData);
}

void DrumBoxAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
    syncSynthParams();
    syncEffectParams();
    syncCompParams();
}

//==============================================================================
// Nach JUCE-Vorgabe im dynamical library-Einstiegspunkt erzeugen
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumBoxAudioProcessor();
}
