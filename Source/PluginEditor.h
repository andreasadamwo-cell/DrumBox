// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include "PluginProcessor.h"
#include "DrumBoxLookAndFeel.h"
#include "DelaySync.h"
#include "DrumKits.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>
#include <memory>

//==============================================================================
// Großes Trigger-Pad mit Amber-LED und Anschlag-Glow (M303-Optik).
//==============================================================================
class DrumPad : public juce::Component
{
public:
    DrumPad (int soundIndex, juce::Colour accent, std::function<void (int, float)> onTrigger);

    void setActivity (float newActivity) noexcept;
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    int index;
    juce::Colour accent;
    std::function<void (int, float)> trigger;
    float activity = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumPad)
};

//==============================================================================
// Ein Kanalstreifen: Pad + 4 mittelgroße Regler (TUNE / TONE / DECAY / LEVEL).
//==============================================================================
class VoiceStrip : public juce::Component
{
public:
    static constexpr int numKnobs = 4;
    static constexpr int panKnobSize = 16; // 30 % der mittelgroßen Regler (52 px)
    static const char* const knobCaptions[numKnobs];

    VoiceStrip (DrumBoxAudioProcessor& p, int soundIndex, DrumBoxLookAndFeel& lf);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void setActivity (float newActivity) noexcept { pad.setActivity (newActivity); }

private:
    static juce::String formatValue (int knob, float value);

    DrumBoxAudioProcessor& proc;
    int sound;
    DrumPad pad;
    std::array<juce::Slider, numKnobs> sliders;
    std::array<juce::Label, numKnobs> captions;
    std::array<juce::Label, numKnobs> values;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, numKnobs> attachments;

    // Kleiner Pan-Regler unter der LEVEL-Anzeige (ausser bei der Bassdrum)
    juce::Slider panSlider;
    juce::Label  panCaption, panValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachment;

    // Drei quadratische Effekt-Schalter nebeneinander:
    // Bassdrum B/D/R, alle anderen D/D/R
    juce::TextButton fxButtons[3];
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3>
        fxAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceStrip)
};

//==============================================================================
// Schmales vertikales Output-Level-Meter im Footer.
//==============================================================================
class OutputMeter : public juce::Component
{
public:
    OutputMeter() = default;

    void setLevel (float newLevel) noexcept;
    void paint (juce::Graphics& g) override;

private:
    static constexpr int numSegments = 12;
    float level = 0.0f;
};

//==============================================================================
// M303-artiger On/Off-LED-Schalter für den globalen Kompressor.
//==============================================================================
class CompEnableLed : public juce::Component
{
public:
    explicit CompEnableLed (std::function<void (bool)> changed);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    void setState (bool shouldBeOn) noexcept;

private:
    std::function<void (bool)> onChanged;
    bool on = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompEnableLed)
};

//==============================================================================
// Globaler Kompressor unten rechts auf der Pads-Seite.
//==============================================================================
class CompSection : public juce::Component
{
public:
    static constexpr int knobSize = 39; // 75 % der 52-px-Standardregler
    static constexpr int numKnobs = 5;

    explicit CompSection (DrumBoxAudioProcessor& p);

    void paint (juce::Graphics&) override;
    void resized() override;

    void updateFromProcessor();

private:
    static void drawMeterRow (juce::Graphics& g, const juce::Rectangle<float>& r,
                              const char* label, float levelNorm, float thresholdNorm,
                              bool isGr, const juce::String& readout);
    static juce::String formatValue (int knob, float value);

    DrumBoxAudioProcessor& proc;
    std::array<juce::Slider, numKnobs> sliders;
    std::array<juce::Label, numKnobs> captions, values;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, numKnobs>
        attachments;
    CompEnableLed enableLed;

    float lastInDb = -60.0f, lastGrDb = 0.0f, lastOutDb = -60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompSection)
};

//==============================================================================
// Kleiner LED-Button für ein Fabrik-Kit: Leuchtpunkt + Beschriftung.
//==============================================================================
class KitLedButton : public juce::Component
{
public:
    KitLedButton (int index, const juce::String& label, std::function<void (int)> onClick);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    void setActive (bool shouldBeActive) noexcept;

private:
    int index;
    juce::String label;
    std::function<void (int)> onClick;
    bool active = false, over = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KitLedButton)
};

//==============================================================================
// Preset speichern/laden – gemeinsam vom macOS-Menü und den S/L-Buttons
// im Footer genutzt (auch in VST3/AU verfügbar).
//==============================================================================
class DrumBoxPresetManager
{
public:
    explicit DrumBoxPresetManager (DrumBoxAudioProcessor& p) : proc (p) {}

    void save();
    void load();

private:
    DrumBoxAudioProcessor& proc;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumBoxPresetManager)
};

//==============================================================================
// macOS-Hauptmenü der Standalone-App: "Datei" mit Laden/Speicher.
// JUCE erzeugt den App-Menüpunkt ("DrumBox") selbst; dieses Modell ergänzt
// einen weiteren Menüpunkt direkt danach.
//==============================================================================
class DrumBoxMenuBarModel : public juce::MenuBarModel
{
public:
    enum MenuItem { savePreset = 1, loadPreset = 2 };

    explicit DrumBoxMenuBarModel (DrumBoxAudioProcessor& p) : presets (p) {}

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int topLevelMenuIndex,
                                     const juce::String& menuName) override;
    void menuItemSelected (int menuItemID, int topLevelMenuIndex) override;

private:
    DrumBoxPresetManager presets;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumBoxMenuBarModel)
};

//==============================================================================
// TEROTEKRA-Chrome-Page: gebürstetes Metall, Header, Schrauben, Footer.
//==============================================================================
class DrumBoxPage : public juce::Component
{
public:
    DrumBoxPage() { setOpaque (true); }
    void paint (juce::Graphics& g) override;

    static constexpr int headerH = 58;
    static constexpr int footerY = 500;

private:
    static void drawScrew (juce::Graphics& g, float cx, float cy);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumBoxPage)
};

//==============================================================================
// Zweite Seite in Signal-Reihenfolge:
// Bassboost (nur Kick) -> Distortion (wie M303) -> Delay (wie M303) -> Drum-Reverb.
//==============================================================================
class EffectsPage : public juce::Component
{
public:
    static constexpr int numKnobs = 13; // 2 Boost + 3 Dist + 4 Delay + 4 Reverb
    explicit EffectsPage (DrumBoxAudioProcessor& p);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    static void drawPanel (juce::Graphics& g, const juce::Rectangle<float>& r, const char* title);
    static juce::String formatValue (int idx, float value);

    DrumBoxAudioProcessor& proc;
    std::array<juce::Slider, numKnobs> sliders;
    std::array<juce::Label, numKnobs> captions, values;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, numKnobs> attachments;

    juce::TextButton distTypeButtons[3];
    juce::TextButton delaySyncButton;
    juce::TextButton divButtons[DelaySync::numDivisions];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delaySyncAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectsPage)
};

//==============================================================================
class DrumBoxAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    static constexpr int width  = 1000;
    static constexpr int height = 560;

    explicit DrumBoxAudioProcessorEditor (DrumBoxAudioProcessor& p);
    ~DrumBoxAudioProcessorEditor() override;

    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void setPage (bool showFx);
    void setActiveKit (int index);

    DrumBoxAudioProcessor& processorRef;
    DrumBoxLookAndFeel lookAndFeel;
    DrumBoxPresetManager presetManager;
#if JUCE_MAC
    DrumBoxMenuBarModel menuModel;
#endif
    DrumBoxPage page;

    std::array<std::unique_ptr<VoiceStrip>, DrumSynth::numSounds> strips;
    EffectsPage fxPage;
    juce::TextButton pagePadsButton, pageFxButton;
    std::array<std::unique_ptr<KitLedButton>, DrumKits::numKits> kitButtons;
    int activeKit = -1;

    std::unique_ptr<CompSection> compSection;
    juce::TextButton saveButton, loadButton; // S / L im Footer
    juce::Slider masterSlider;
    juce::Label  masterCaption, masterValue;
    OutputMeter outputMeter;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumBoxAudioProcessorEditor)
};
