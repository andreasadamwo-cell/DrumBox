// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DrumSynth.h"
#include "EffectsDSP.h"
#include "BusCompressor.h"
#include <array>

//==============================================================================
class DrumBoxAudioProcessor : public juce::AudioProcessor
{
public:
    DrumBoxAudioProcessor();
    ~DrumBoxAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Vom Editor gelesen / bearbeitet
    juce::AudioProcessorValueTreeState apvts;
    DrumSynth synth;
    EffectsDSP effects;

    void triggerSound (int sound, float velocity = 1.0f) noexcept;
    float getMeterLevel() const noexcept { return meterLevel; }
    bool isStandaloneMode() const noexcept { return wrapperType == wrapperType_Standalone; }

    BusCompressor& getCompressor() noexcept { return compressor; }

    static juce::String paramId (int sound, const char* suffix);
    static juce::String fxSwitchId (int sound, const char* suffix);
    static int midiNoteToSound (int midiNote) noexcept;

private:
    struct SoundFx
    {
        bool boost  = false; // nur bei der Bassdrum (B)
        bool dist   = false; // D
        bool delay  = false; // D (nur bei den anderen Sounds)
        bool reverb = false; // R
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void syncSynthParams();
    void syncEffectParams();
    void syncCompParams();

    BusCompressor compressor;

    // Ein eigener Effekt-Satz pro Sound: nur so schaltet B/D/R tatsaechlich
    // genau diesen Sound (inkl. getrenntem Delay- und Reverb-Nachhall).
    std::array<EffectsDSP, DrumSynth::numSounds> soundFx;
    std::array<SoundFx, DrumSynth::numSounds> fxSwitches;
    juce::AudioBuffer<float> soundBuffer;
    float meterLevel = 0.0f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumBoxAudioProcessor)
};
