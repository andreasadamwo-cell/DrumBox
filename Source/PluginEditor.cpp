// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#include "PluginEditor.h"

#include <cmath>
#include <utility>

namespace
{
// Warme Amber-Farben im M303-Farbspektrum – je Pad ein eigener Akzent.
constexpr juce::uint32 kPadAccents[DrumSynth::numSounds] = {
    0xffFF8C3B, // Bass Drum: Amber
    0xffFF6B3D, // Snare: Orange-Rot
    0xffFFB445, // Closed Hat: Gold
    0xffFFD35E, // Open Hat: Hellgold
    0xffFF5F5A, // Handclap: Koralle
    0xffE88C3B, // Rimshot: Kupfer
    0xffF5A65B, // Maracas: Sand-Amber
    0xffFFA35C  // Shaker: Pfirsich
};

const char* const kParamSuffixes[VoiceStrip::numKnobs] = { "Tune", "Tone", "Decay", "Level" };

juce::String formatPan (float pan)
{
    const int steps = juce::roundToInt ((juce::jlimit (0.0f, 100.0f, pan) - 50.0f) / 50.0f * 12.0f);
    if (steps == 0)
        return "<C>";
    return (steps < 0 ? "L" : "R") + juce::String (std::abs (steps));
}

// Die Bassdrum schwingt bei TUNE = 0 mit 52 Hz (~ G#1, MIDI 32). Statt der
// Halbtonzahl zeigen wir den daraus resultierenden Notennamen an.
juce::String bassNoteName (float tune)
{
    constexpr int baseMidi = 32;
    const int note = juce::jlimit (0, 127, baseMidi + juce::roundToInt (tune));
    static constexpr const char* names[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    return juce::String (names[note % 12]) + juce::String (note / 12 - 1);
}

// Reihenfolge entspricht der DSP-Kette: Bassboost -> Distortion -> Delay -> Reverb
enum FxKnob
{
    kBoostAmount = 0, kBoostFreq,
    kDistDrive, kDistTone, kDistMix,
    kDelayTime, kDelayFeedback, kDelayTone, kDelayMix,
    kRevPreDelay, kRevDecay, kRevDamp, kRevMix
};

const char* const kFxIDs[EffectsPage::numKnobs] = {
    "fxBoostAmount", "fxBoostFreq",
    "fxDistDrive", "fxDistTone", "fxDistMix",
    "fxDelayTime", "fxDelayFeedback", "fxDelayTone", "fxDelayMix",
    "fxRevPreDelay", "fxRevDecay", "fxRevDamp", "fxRevMix"
};
const char* const kFxCaptions[EffectsPage::numKnobs] = {
    "AMOUNT", "FREQ",
    "DRIVE", "TONE", "MIX",
    "TIME", "FEEDBACK", "TONE", "MIX",
    "PRE DELAY", "DECAY", "DAMP", "MIX"
};

void styleButtonColours (juce::TextButton& b)
{
    b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    b.setColour (juce::TextButton::buttonOnColourId, DrumBoxLookAndFeel::amber().withAlpha (0.25f));
    b.setColour (juce::TextButton::textColourOffId, DrumBoxLookAndFeel::cream().withAlpha (0.60f));
    b.setColour (juce::TextButton::textColourOnId, DrumBoxLookAndFeel::amber());
}

void styleChoiceButton (juce::TextButton& b)
{
    b.setClickingTogglesState (true);
    styleButtonColours (b);
}

void styleActionButton (juce::TextButton& b)
{
    b.setClickingTogglesState (false); // momentaner Druck, kein Umschalter
    styleButtonColours (b);
}

void initSmallLabel (juce::Label& l, const char* text, juce::Colour colour, float size)
{
    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::Font (size, juce::Font::bold));
    l.setColour (juce::Label::textColourId, colour);
}
} // namespace

const char* const VoiceStrip::knobCaptions[numKnobs] = { "TUNE", "TONE", "DECAY", "LEVEL" };

//==============================================================================
// DrumPad
//==============================================================================
DrumPad::DrumPad (int soundIndex, juce::Colour accentColour,
                  std::function<void (int, float)> onTrigger)
    : index (soundIndex), accent (accentColour), trigger (std::move (onTrigger))
{
    setOpaque (true);
}

void DrumPad::setActivity (float newActivity) noexcept
{
    const float clamped = juce::jlimit (0.0f, 1.0f, newActivity);
    if (std::abs (clamped - activity) > 0.01f || (clamped == 0.0f) != (activity == 0.0f))
    {
        activity = clamped;
        repaint();
    }
}

void DrumPad::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    const bool down = isMouseButtonDown();
    const float lit = juce::jmax (activity, down ? 0.7f : 0.0f);

    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.fillRoundedRectangle (b.translated (0.0f, 3.0f), 8.0f);

    juce::ColourGradient bg (juce::Colour (0xff2E3138), b.getX(), b.getY(),
                             juce::Colour (0xff141519), b.getX(), b.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (b, 8.0f);

    if (lit > 0.01f)
    {
        g.setColour (accent.withAlpha (0.12f * lit));
        g.fillRoundedRectangle (b, 8.0f);

        juce::DropShadow glow (accent.withAlpha (0.65f * lit), 14, { 0, 0 });
        juce::Path rounded;
        rounded.addRoundedRectangle (b, 8.0f);
        glow.drawForPath (g, rounded);
    }

    // Rahmen: im Ruhezustand neutral, bei Trigger farbig
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.10f));
    g.drawRoundedRectangle (b, 8.0f, 1.6f);
    if (lit > 0.01f)
    {
        g.setColour (accent.withAlpha (0.95f * lit));
        g.drawRoundedRectangle (b, 8.0f, 1.6f);
    }

    // Leuchtstreifen oben: im Ruhezustand dunkel, bei Trigger farbig
    const auto stripe = juce::Rectangle<float> (b.getX() + 8.0f, b.getY() + 4.0f,
                                                b.getWidth() - 16.0f, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRoundedRectangle (stripe, 1.5f);
    if (lit > 0.01f)
    {
        g.setColour (accent.withAlpha (0.95f * lit));
        g.fillRoundedRectangle (stripe, 1.5f);
    }

    // Nummer links
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.45f));
    g.setFont (juce::Font (8.5f, juce::Font::bold));
    g.drawText (juce::String (index + 1), 8, 8, 18, 14, juce::Justification::left, false);

    // Sound-Name zentriert
    g.setColour (lit > 0.05f
                     ? accent
                     : DrumBoxLookAndFeel::cream().withAlpha (0.85f));
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawFittedText (DrumSynth::shortNames[index],
                      getLocalBounds().reduced (24, 8),
                      juce::Justification::centred, 1);
}

void DrumPad::mouseDown (const juce::MouseEvent& e)
{
    const float vel = 0.55f + 0.45f * (1.0f - static_cast<float> (e.y) / static_cast<float> (getHeight()));
    if (trigger)
        trigger (index, vel);
}

//==============================================================================
// VoiceStrip
//==============================================================================
VoiceStrip::VoiceStrip (DrumBoxAudioProcessor& p, int soundIndex, DrumBoxLookAndFeel& /*lf*/)
    : proc (p),
      sound (soundIndex),
      pad (soundIndex, juce::Colour (kPadAccents[soundIndex]),
           [&p] (int s, float v) { p.triggerSound (s, v); })
{
    addAndMakeVisible (pad);

    for (int i = 0; i < numKnobs; ++i)
    {
        auto& s = sliders[static_cast<size_t> (i)];
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (3.6651914f, 8.9011792f, true); // 7 Uhr → 5 Uhr, Mitte 12 Uhr

        const auto paramID = DrumBoxAudioProcessor::paramId (sound, kParamSuffixes[i]);
        if (auto* param = proc.apvts.getParameter (paramID))
            s.setDoubleClickReturnValue (true, param->getDefaultValue());

        addAndMakeVisible (s);
        attachments[static_cast<size_t> (i)] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                proc.apvts, paramID, s);

        initSmallLabel (captions[static_cast<size_t> (i)], knobCaptions[i],
                        DrumBoxLookAndFeel::cream().withAlpha (0.48f), 8.5f);
        initSmallLabel (values[static_cast<size_t> (i)], "",
                        DrumBoxLookAndFeel::amber(), 9.0f);
        addAndMakeVisible (captions[static_cast<size_t> (i)]);
        addAndMakeVisible (values[static_cast<size_t> (i)]);

        s.onValueChange = [this, i]
        {
            const float value = static_cast<float> (sliders[static_cast<size_t> (i)].getValue());
            values[static_cast<size_t> (i)].setText (
                (sound == 0 && i == 0) ? bassNoteName (value) : formatValue (i, value),
                juce::dontSendNotification);
        };
        s.onValueChange();
    }

    // Bassdrum bleibt centered, alle anderen Sounds bekommen einen kleinen Pan-Regler
    if (sound > 0)
    {
        panSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        panSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        panSlider.setRotaryParameters (3.6651914f, 8.9011792f, true);
        panSlider.setComponentID ("pan"); // bipolarer Bogen ab <C>
        panSlider.setDoubleClickReturnValue (true, 50.0f);
        addAndMakeVisible (panSlider);
        panAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            proc.apvts, DrumBoxAudioProcessor::paramId (sound, "Pan"), panSlider);

        initSmallLabel (panCaption, "PAN", DrumBoxLookAndFeel::cream().withAlpha (0.48f), 7.5f);
        initSmallLabel (panValue, "", DrumBoxLookAndFeel::amber(), 8.0f);
        addAndMakeVisible (panCaption);
        addAndMakeVisible (panValue);

        panSlider.onValueChange = [this]
        {
            panValue.setText (formatPan (static_cast<float> (panSlider.getValue())),
                              juce::dontSendNotification);
        };
        panSlider.onValueChange();
    }

    // Effekt-Schalter: Bassdrum B(boost)/D(dist)/R(reverb),
    // alle anderen D(dist)/D(delay)/R(reverb).
    const char* const letters = sound == 0 ? "BDR" : "DDR";
    const char* const suffixes[3][3] = {
        { "Boost", "Dist",  "Reverb" }, // Bassdrum
        { "Dist",  "Delay", "Reverb" }  // alle anderen
    };
    const char* const tips[2][3] = {
        { "Bassboost (nur Bassdrum)", "Distortion", "Reverb (Drum-Hall)" },
        { "Distortion", "Delay", "Reverb (Drum-Hall)" }
    };
    const int row = sound == 0 ? 0 : 1;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = fxButtons[i];
        b.setButtonText (juce::String::charToString (letters[i]));
        styleChoiceButton (b);
        b.setTooltip (tips[row][i]);
        addAndMakeVisible (b);
        fxAttachments[static_cast<size_t> (i)] =
            std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                proc.apvts,
                DrumBoxAudioProcessor::fxSwitchId (sound, suffixes[row][i]),
                b);
    }
}

juce::String VoiceStrip::formatValue (int knob, float value)
{
    switch (knob)
    {
        case 0: return (value >= 0.0f ? "+" : "") + juce::String (value, 1) + " st";
        case 1: return juce::String (juce::roundToInt (value)) + " %";
        case 2:
            if (value < 1.0f)
                return juce::String (juce::roundToInt (value * 1000.0f)) + " ms";
            return juce::String (value, 2) + " s";
        case 3: return juce::String (juce::roundToInt (value)) + " %";
        default: return {};
    }
}

void VoiceStrip::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff1E2025).withAlpha (0.75f));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (b, 6.0f, 1.0f);
    g.setColour (juce::Colour (kPadAccents[sound]).withAlpha (0.35f));
    g.drawHorizontalLine (3.0f, 10.0f, static_cast<float> (getWidth() - 10));
}

void VoiceStrip::resized()
{
    // Pad: 15 px Abstand zur oberen Trennlinie (66 + 7 - 58 = 15),
    // Höhe ein Drittel (94 -> 31 px); Reglergruppe weiter nach oben.
    pad.setBounds (8, 7, 96, 31);

    for (int i = 0; i < numKnobs; ++i)
    {
        const int y = 46 + i * 62;
        sliders[static_cast<size_t> (i)].setBounds (6, y, 52, 52);
        captions[static_cast<size_t> (i)].setBounds (60, y + 10, 48, 14);
        values[static_cast<size_t> (i)].setBounds (60, y + 26, 48, 14);
    }

    if (sound > 0)
    {
        // 30 % der 52-px-Regler, zentriert unter dem LEVEL-Regler
        panSlider.setBounds (32 - panKnobSize / 2, 300, panKnobSize, panKnobSize);
        panCaption.setBounds (60, 292, 48, 12);
        panValue.setBounds (60, 304, 48, 12);
    }

    // Drei quadratische Schalter in einer Reihe, auf allen Streifen gleich
    // platziert; Block endet bei 348 -> Streifen-Unterkante 15 px darunter (363).
    const int xs[3] = { 10, 44, 78 };
    for (int i = 0; i < 3; ++i)
        fxButtons[i].setBounds (xs[i], 324, 24, 24);
}

//==============================================================================
// OutputMeter
//==============================================================================
void OutputMeter::setLevel (float newLevel) noexcept
{
    const float clamped = juce::jlimit (0.0f, 1.0f, newLevel);
    if (std::abs (clamped - level) > 0.01f)
    {
        level = clamped;
        repaint();
    }
}

void OutputMeter::paint (juce::Graphics& g)
{
    const float segH = static_cast<float> (getHeight()) / static_cast<float> (numSegments);
    const int lit = juce::roundToInt (level * static_cast<float> (numSegments));
    for (int i = 0; i < numSegments; ++i)
    {
        const float y = static_cast<float> (getHeight()) - (i + 1) * segH;
        const bool on = i < lit;
        const auto colour = (i >= numSegments - 2)
                                ? DrumBoxLookAndFeel::amber()
                                : DrumBoxLookAndFeel::amber().withAlpha (0.75f);
        g.setColour (on ? colour : DrumBoxLookAndFeel::cream().withAlpha (0.08f));
        g.fillRoundedRectangle (2.0f, y + 1.0f, static_cast<float> (getWidth()) - 4.0f,
                                segH - 2.0f, 1.5f);
    }
}

//==============================================================================
// CompEnableLed
//==============================================================================
CompEnableLed::CompEnableLed (std::function<void (bool)> changed)
    : onChanged (std::move (changed))
{
}

void CompEnableLed::setState (bool shouldBeOn) noexcept
{
    if (on != shouldBeOn)
    {
        on = shouldBeOn;
        repaint();
    }
}

void CompEnableLed::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.30f;
    const auto amber = DrumBoxLookAndFeel::amber();

    if (on)
    {
        g.setColour (amber.withAlpha (0.25f));
        g.fillEllipse (cx - r * 1.9f, cy - r * 1.9f, r * 3.8f, r * 3.8f);
        g.setColour (amber);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.35f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.70f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
    }
}

void CompEnableLed::mouseDown (const juce::MouseEvent&)
{
    on = !on;
    repaint();
    if (onChanged)
        onChanged (on);
}

//==============================================================================
// CompSection
//==============================================================================
namespace
{
const char* const kCompIDs[CompSection::numKnobs] = {
    "compThreshold", "compRatio", "compAttack", "compRelease", "compMakeup"
};
const char* const kCompCaptions[CompSection::numKnobs] = {
    "THRESH", "RATIO", "ATTACK", "RELEASE", "MAKEUP"
};
} // namespace

CompSection::CompSection (DrumBoxAudioProcessor& p) : proc (p), enableLed ([this] (bool on)
{
    proc.apvts.getParameter ("compEnabled")->setValueNotifyingHost (on ? 1.0f : 0.0f);
})
{
    for (int i = 0; i < numKnobs; ++i)
    {
        auto& s = sliders[static_cast<size_t> (i)];
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (3.6651914f, 8.9011792f, true);
        if (auto* param = proc.apvts.getParameter (kCompIDs[i]))
            s.setDoubleClickReturnValue (true, param->getDefaultValue());
        addAndMakeVisible (s);
        attachments[static_cast<size_t> (i)] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                proc.apvts, kCompIDs[i], s);

        initSmallLabel (captions[static_cast<size_t> (i)], kCompCaptions[i],
                        DrumBoxLookAndFeel::cream().withAlpha (0.48f), 7.5f);
        initSmallLabel (values[static_cast<size_t> (i)], "",
                        DrumBoxLookAndFeel::amber(), 8.0f);
        addAndMakeVisible (captions[static_cast<size_t> (i)]);
        addAndMakeVisible (values[static_cast<size_t> (i)]);

        s.onValueChange = [this, i]
        {
            values[static_cast<size_t> (i)].setText (
                formatValue (i, static_cast<float> (sliders[static_cast<size_t> (i)].getValue())),
                juce::dontSendNotification);
        };
        s.onValueChange();
    }

    enableLed.setDescription ("Kompressor ein/aus");
    addAndMakeVisible (enableLed);
}

juce::String CompSection::formatValue (int knob, float value)
{
    switch (knob)
    {
        case 0: return juce::String (value, 1) + " dB";
        case 1: return juce::String (value, 1) + ":1";
        case 2: return juce::String (juce::roundToInt (value)) + " ms";
        case 3: return juce::String (juce::roundToInt (value)) + " ms";
        default: return juce::String (value, 1) + " dB";
    }
}

void CompSection::drawMeterRow (juce::Graphics& g, const juce::Rectangle<float>& r,
                                const char* label, float levelNorm, float thresholdNorm,
                                bool isGr, const juce::String& readout)
{
    constexpr int numSegments = 18;
    const float labelW = 20.0f, valueW = 32.0f;
    const auto segArea = juce::Rectangle<float> (
        r.getX() + labelW, r.getY() + 1.0f,
        r.getWidth() - labelW - valueW - 2.0f, r.getHeight() - 2.0f);
    const float gap = 2.0f;
    const float segW = (segArea.getWidth() - gap * (numSegments - 1)) / numSegments;

    g.setFont (juce::Font (7.5f, juce::Font::bold));
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.55f));
    g.drawFittedText (label, juce::roundToInt (r.getX()), juce::roundToInt (r.getY()),
                      static_cast<int> (labelW), static_cast<int> (r.getHeight()),
                      juce::Justification::centredLeft, 1);

    const int lit = juce::jlimit (0, numSegments, juce::roundToInt (levelNorm * numSegments));
    const int thrSeg = juce::jlimit (0, numSegments, juce::roundToInt (thresholdNorm * numSegments));
    for (int i = 0; i < numSegments; ++i)
    {
        const auto seg = juce::Rectangle<float> (segArea.getX() + i * (segW + gap),
                                                 segArea.getY(), segW, segArea.getHeight());
        if (i < lit)
        {
            const bool hot = (!isGr && i >= thrSeg) || (isGr && i >= numSegments - 3);
            g.setColour (hot ? juce::Colour (0xffFF5A28) : DrumBoxLookAndFeel::amber());
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (0.09f));
        }
        g.fillRoundedRectangle (seg, 1.0f);
    }

    if (!isGr && thresholdNorm > 0.0f && thresholdNorm < 1.0f)
    {
        const float tx = segArea.getX() + thresholdNorm * segArea.getWidth();
        g.setColour (DrumBoxLookAndFeel::cream());
        g.drawLine (tx, r.getY() - 1.0f, tx, r.getBottom() + 1.0f, 1.2f);
    }

    g.setFont (juce::Font (7.5f, juce::Font::bold));
    g.setColour (DrumBoxLookAndFeel::amber().withAlpha (0.85f));
    g.drawFittedText (readout, juce::roundToInt (r.getRight() - valueW),
                      juce::roundToInt (r.getY()), static_cast<int> (valueW),
                      static_cast<int> (r.getHeight()), juce::Justification::centredRight, 1);
}

void CompSection::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 5.0f);
    g.setColour (juce::Colour (0xff1E2025));
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (b, 5.0f, 1.0f);

    g.setColour (DrumBoxLookAndFeel::amber());
    g.setFont (juce::Font (8.5f, juce::Font::bold));
    g.drawText ("COMPRESSOR", 8, 1, 120, 11, juce::Justification::left, false);

    // Trennlinie zwischen Reglern und VU-Meter
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (286.0f, 10.0f, 286.0f, static_cast<float> (getHeight()) - 6.0f, 1.0f);

    const auto normDb = [] (float db) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    };
    const float thresholdDb = juce::jlimit (-24.0f, 0.0f,
        proc.apvts.getRawParameterValue ("compThreshold")->load());

    const auto meterArea = juce::Rectangle<float> (292.0f, 12.0f, 198.0f, 50.0f);
    const float rowH = (meterArea.getHeight() - 4.0f) / 3.0f;
    drawMeterRow (g, { meterArea.getX(), meterArea.getY(), meterArea.getWidth(), rowH },
                  "IN", normDb (lastInDb), normDb (thresholdDb), false,
                  juce::String (lastInDb, 1));
    drawMeterRow (g, { meterArea.getX(), meterArea.getY() + rowH + 2.0f,
                       meterArea.getWidth(), rowH },
                  "GR", juce::jlimit (0.0f, 1.0f, lastGrDb / 24.0f), 1.0f, true,
                  juce::String (-lastGrDb, 1));
    drawMeterRow (g, { meterArea.getX(), meterArea.getY() + (rowH + 2.0f) * 2.0f,
                       meterArea.getWidth(), rowH },
                  "OUT", normDb (lastOutDb), normDb (thresholdDb), false,
                  juce::String (lastOutDb, 1));

    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.42f));
    g.setFont (juce::Font (7.0f, juce::Font::bold));
    g.drawText ("ON", 494, 45, 18, 10, juce::Justification::centred, false);
}

void CompSection::resized()
{
    for (int i = 0; i < numKnobs; ++i)
    {
        const int x = 8 + i * 54;
        sliders[static_cast<size_t> (i)].setBounds (x, 16, knobSize, knobSize);
        captions[static_cast<size_t> (i)].setBounds (x - 8, 56, 55, 8);
        values[static_cast<size_t> (i)].setBounds (x - 8, 62, 55, 8);
    }
    enableLed.setBounds (494, 24, 18, 18);
}

void CompSection::updateFromProcessor()
{
    const auto& comp = proc.getCompressor();
    const float inDb = comp.getInputDb(), grDb = comp.getGrDb(), outDb = comp.getOutputDb();
    if (std::abs (inDb - lastInDb) > 0.12f || std::abs (grDb - lastGrDb) > 0.12f
        || std::abs (outDb - lastOutDb) > 0.12f)
    {
        lastInDb = inDb;
        lastGrDb = grDb;
        lastOutDb = outDb;
        repaint();
    }
    enableLed.setState (proc.apvts.getRawParameterValue ("compEnabled")->load() > 0.5f);
}

//==============================================================================
// KitLedButton
//==============================================================================
KitLedButton::KitLedButton (int buttonIndex, const juce::String& buttonLabel,
                            std::function<void (int)> action)
    : index (buttonIndex), label (buttonLabel), onClick (std::move (action))
{
}

void KitLedButton::setActive (bool shouldBeActive) noexcept
{
    if (active != shouldBeActive)
    {
        active = shouldBeActive;
        repaint();
    }
}

void KitLedButton::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto amber = DrumBoxLookAndFeel::amber();

    g.setColour (active ? amber.withAlpha (0.16f)
                        : juce::Colours::white.withAlpha (over ? 0.09f : 0.035f));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (active ? amber.withAlpha (0.85f)
                        : DrumBoxLookAndFeel::cream().withAlpha (over ? 0.28f : 0.14f));
    g.drawRoundedRectangle (b, 4.0f, 1.0f);

    const float cy = b.getCentreY();
    if (active)
    {
        juce::DropShadow glow (amber.withAlpha (0.85f), 8, { 0, 0 });
        juce::Path dot;
        dot.addEllipse (7.0f, cy - 3.5f, 7.0f, 7.0f);
        glow.drawForPath (g, dot);
        g.setColour (amber);
    }
    else
    {
        g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.20f));
    }
    g.fillEllipse (7.0f, cy - 3.5f, 7.0f, 7.0f);

    g.setFont (juce::Font (9.0f, juce::Font::bold));
    g.setColour (active ? amber : DrumBoxLookAndFeel::cream().withAlpha (over ? 0.85f : 0.58f));
    g.drawFittedText (label, getLocalBounds().withLeft (18),
                      juce::Justification::centred, 1);
}

void KitLedButton::mouseDown (const juce::MouseEvent&)
{
    if (onClick)
        onClick (index);
}

void KitLedButton::mouseEnter (const juce::MouseEvent&)
{
    over = true;
    repaint();
}

void KitLedButton::mouseExit (const juce::MouseEvent&)
{
    over = false;
    repaint();
}

//==============================================================================
// DrumBoxPresetManager
//==============================================================================
void DrumBoxPresetManager::save()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "DrumBox-Preset speichern", juce::File(), "*.drumbox", true, false, nullptr);

    fileChooser->launchAsync (
        juce::FileBrowserComponent::saveMode
            | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& chooser)
        {
            auto file = chooser.getResult();
            if (file == juce::File())
                return;
            file = file.withFileExtension (".drumbox");
            if (auto xml = proc.apvts.copyState().createXml())
                xml->writeTo (file);
        });
}

void DrumBoxPresetManager::load()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "DrumBox-Preset laden", juce::File(), "*.drumbox", true, false, nullptr);

    fileChooser->launchAsync (
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();
            if (file == juce::File())
                return;
            juce::XmlDocument doc (file);
            if (auto xml = std::unique_ptr<juce::XmlElement> (doc.getDocumentElement()))
                if (xml->hasTagName (proc.apvts.state.getType()))
                    proc.apvts.replaceState (juce::ValueTree::fromXml (*xml));
        });
}

//==============================================================================
// DrumBoxMenuBarModel
//==============================================================================
juce::StringArray DrumBoxMenuBarModel::getMenuBarNames()
{
    return { "Datei" };
}

juce::PopupMenu DrumBoxMenuBarModel::getMenuForIndex (int, const juce::String&)
{
    juce::PopupMenu menu;
    menu.addItem (savePreset, "Speicher...");
    menu.addItem (loadPreset, "Laden...");
    return menu;
}

void DrumBoxMenuBarModel::menuItemSelected (int menuItemID, int)
{
    if (menuItemID == savePreset)
        presets.save();
    else if (menuItemID == loadPreset)
        presets.load();
}

//==============================================================================
// DrumBoxPage
//==============================================================================
void DrumBoxPage::drawScrew (juce::Graphics& g, float cx, float cy)
{
    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.fillEllipse (cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
    g.setColour (juce::Colour (0xff5A5E66));
    g.fillEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
    g.setColour (juce::Colour (0xff25272C));
    g.drawLine (cx - 1.5f, cy - 1.0f, cx + 1.5f, cy + 1.0f, 1.0f);
}

void DrumBoxPage::paint (juce::Graphics& g)
{
    const int w = getWidth();
    const int h = getHeight();

    juce::ColourGradient bg (juce::Colour (0xff202226), 0.0f, 0.0f,
                             DrumBoxLookAndFeel::backdrop(), 0.0f, static_cast<float> (h), false);
    g.setGradientFill (bg);
    g.fillAll (DrumBoxLookAndFeel::backdrop());

    // Feine horizontale Bürstung
    g.setColour (juce::Colours::white.withAlpha (0.012f));
    for (int y = 0; y < h; y += 3)
        g.drawHorizontalLine (y, 0.0f, static_cast<float> (w));

    // Äusserer Rahmen
    g.setColour (juce::Colour (0xff363940));
    g.drawRect (getLocalBounds(), 1);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRect (getLocalBounds().reduced (1), 1);

    drawScrew (g, 10.0f, 10.0f);
    drawScrew (g, static_cast<float> (w) - 10.0f, 10.0f);
    drawScrew (g, 10.0f, static_cast<float> (h) - 10.0f);
    drawScrew (g, static_cast<float> (w) - 10.0f, static_cast<float> (h) - 10.0f);

    // Header-Titel
    g.setColour (DrumBoxLookAndFeel::amber());
    g.setFont (juce::Font (26.0f, juce::Font::bold));
    g.drawText ("DRUMBOX", 24, 8, 300, 32, juce::Justification::left, false);

    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.45f));
    g.setFont (juce::Font (9.0f, juce::Font::bold));
    g.drawText ("DRUMBOX  //  8 VOICE ANALOG SYNTH  //  MADE BY TEROTEKRA",
                26, 37, 430, 14, juce::Justification::left, false);

    g.setColour (juce::Colour (0xff33363C));
    g.drawHorizontalLine (headerH, 0.0f, static_cast<float> (w));
    g.setColour (DrumBoxLookAndFeel::amber().withAlpha (0.55f));
    g.drawHorizontalLine (headerH + 1, 24.0f, 120.0f);

    g.setColour (juce::Colour (0xff33363C));
    g.drawHorizontalLine (footerY, 0.0f, static_cast<float> (w));
    g.setColour (DrumBoxLookAndFeel::amber().withAlpha (0.35f));
    g.drawHorizontalLine (footerY + 1, 24.0f, 90.0f);

    // Footer-Hinweise
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.42f));
    g.setFont (juce::Font (9.0f, juce::Font::bold));
    g.drawText ("PADS ANKLICKEN ODER TASTEN 1-8   //   MIDI: C3 D3 E3 F3 G3 A3 B3 C4",
                215, footerY + 10, w - 240, 16, juce::Justification::left, false);
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.26f));
    g.setFont (juce::Font (8.5f));
    g.drawText ("DBL-CLICK REGLER: DEFAULT   //   PAD OBERE HÄLFTE: HÄRTERER ANSCHLAG",
                215, footerY + 30, w - 240, 16, juce::Justification::left, false);
}

//==============================================================================
// EffectsPage
//==============================================================================
EffectsPage::EffectsPage (DrumBoxAudioProcessor& p) : proc (p)
{
    for (int i = 0; i < numKnobs; ++i)
    {
        auto& s = sliders[static_cast<size_t> (i)];
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (3.6651914f, 8.9011792f, true);

        const juce::String id = kFxIDs[i];
        if (auto* param = proc.apvts.getParameter (id))
            s.setDoubleClickReturnValue (true, param->getDefaultValue());
        addAndMakeVisible (s);
        attachments[static_cast<size_t> (i)] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s);

        initSmallLabel (captions[static_cast<size_t> (i)], kFxCaptions[i],
                        DrumBoxLookAndFeel::cream().withAlpha (0.48f), 9.0f);
        initSmallLabel (values[static_cast<size_t> (i)], "", DrumBoxLookAndFeel::amber(), 9.0f);
        addAndMakeVisible (captions[static_cast<size_t> (i)]);
        addAndMakeVisible (values[static_cast<size_t> (i)]);

        s.onValueChange = [this, i]
        {
            values[static_cast<size_t> (i)].setText (
                formatValue (i, static_cast<float> (sliders[static_cast<size_t> (i)].getValue())),
                juce::dontSendNotification);
        };
        s.onValueChange();
    }

    const char* const distNames[3] = { "DIODE", "TRANSISTOR", "TUBE" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = distTypeButtons[i];
        b.setButtonText (distNames[i]);
        styleChoiceButton (b);
        b.setRadioGroupId (5010);
        b.onClick = [this, i]
        {
            proc.apvts.getParameter ("fxDistType")->setValueNotifyingHost (i / 2.0f);
        };
        addAndMakeVisible (b);
    }

    delaySyncButton.setButtonText ("SYNC");
    styleChoiceButton (delaySyncButton);
    addAndMakeVisible (delaySyncButton);
    delaySyncAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            proc.apvts, "fxDelaySync", delaySyncButton);
    delaySyncButton.onClick = [this]
    {
        sliders[static_cast<size_t> (kDelayTime)].setEnabled (!delaySyncButton.getToggleState());
    };
    sliders[static_cast<size_t> (kDelayTime)].setEnabled (!delaySyncButton.getToggleState());

    for (int i = 0; i < DelaySync::numDivisions; ++i)
    {
        auto& b = divButtons[i];
        b.setButtonText (DelaySync::divisions[i].name);
        styleChoiceButton (b);
        b.setRadioGroupId (5011);
        b.onClick = [this, i]
        {
            proc.apvts.getParameter ("fxDelayDivision")->setValueNotifyingHost (
                i / static_cast<float> (DelaySync::numDivisions - 1));
        };
        addAndMakeVisible (b);
    }
}

juce::String EffectsPage::formatValue (int idx, float value)
{
    const auto formatHz = [] (float v)
    {
        return v >= 1000.0f
                 ? juce::String (v / 1000.0f, 1) + " kHz"
                 : juce::String (juce::roundToInt (v)) + " Hz";
    };

    switch (idx)
    {
        case kBoostAmount: return juce::String (juce::roundToInt (value)) + " %";
        case kBoostFreq:   return formatHz (value);
        case kDistDrive:   return juce::String (value, 1) + " dB";
        case kDistTone:
        case kDelayTone:
        case kRevDamp:     return formatHz (value);
        case kDelayTime:
        case kRevPreDelay: return juce::String (juce::roundToInt (value)) + " ms";
        case kRevDecay:    return juce::String (value, 2) + " s";
        default:           return juce::String (juce::roundToInt (value)) + " %";
    }
}

void EffectsPage::drawPanel (juce::Graphics& g, const juce::Rectangle<float>& r, const char* title)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 6.0f);
    g.setColour (juce::Colour (0xff1E2025));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    g.setColour (DrumBoxLookAndFeel::amber());
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText (title, static_cast<int> (r.getX() + 14.0f), static_cast<int> (r.getY() + 8.0f),
                static_cast<int> (r.getWidth() - 28.0f), 20,
                juce::Justification::left, false);
    g.setColour (DrumBoxLookAndFeel::amber().withAlpha (0.35f));
    g.drawHorizontalLine (static_cast<int> (r.getY() + 34.0f),
                          r.getX() + 12.0f, r.getRight() - 12.0f);
}

void EffectsPage::paint (juce::Graphics& g)
{
    // Vier Panels in Signal-Reihenfolge (links nach rechts)
    drawPanel (g, {  20.0f, 8.0f, 228.0f, 420.0f }, "BASS BOOST");
    drawPanel (g, { 264.0f, 8.0f, 228.0f, 420.0f }, "DISTORTION");
    drawPanel (g, { 508.0f, 8.0f, 228.0f, 420.0f }, "DELAY");
    drawPanel (g, { 752.0f, 8.0f, 228.0f, 420.0f }, "REVERB");

    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.42f));
    g.setFont (juce::Font (8.5f, juce::Font::bold));
    g.drawText ("WIRKT NUR AUF DIE BASSDRUM", 28, 290, 212, 16,
                juce::Justification::centred, false);
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.26f));
    g.setFont (juce::Font (8.0f));
    g.drawText ("RESONANTER LOW-END-DRUPCK", 28, 308, 212, 14,
                juce::Justification::centred, false);
    g.drawText ("FÜR MEHR PUNCH", 28, 324, 212, 14,
                juce::Justification::centred, false);

    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.42f));
    g.setFont (juce::Font (8.5f, juce::Font::bold));
    g.drawText ("DRUM-HALL / KURZE FAHNE", 760, 348, 212, 16,
                juce::Justification::centred, false);
    g.setColour (DrumBoxLookAndFeel::cream().withAlpha (0.26f));
    g.setFont (juce::Font (8.0f));
    g.drawText ("180 Hz SEND-HP + PRE-DELAY", 760, 366, 212, 14,
                juce::Justification::centred, false);
    g.drawText ("HÄLT DIE KICK SAUBER", 760, 382, 212, 14,
                juce::Justification::centred, false);
}

void EffectsPage::resized()
{
    auto placeKnob = [this] (int i, int x, int y)
    {
        sliders[static_cast<size_t> (i)].setBounds (x + 14, y, 52, 52);
        captions[static_cast<size_t> (i)].setBounds (x + 74, y + 10, 140, 14);
        values[static_cast<size_t> (i)].setBounds (x + 74, y + 26, 140, 14);
    };

    // --- Bass Boost (1) ---
    const int bx = 20;
    placeKnob (kBoostAmount, bx, 56);
    placeKnob (kBoostFreq,   bx, 134);

    // --- Distortion (2) ---
    const int dx = 264;
    placeKnob (kDistDrive, dx, 56);
    placeKnob (kDistTone,  dx, 130);
    placeKnob (kDistMix,   dx, 204);
    for (int i = 0; i < 3; ++i)
        distTypeButtons[i].setBounds (dx + 11 + i * 70, 330, 66, 24);

    // --- Delay (3) ---
    const int lx = 508;
    placeKnob (kDelayTime,     lx, 56);
    placeKnob (kDelayFeedback, lx, 126);
    placeKnob (kDelayTone,     lx, 196);
    placeKnob (kDelayMix,      lx, 266);
    delaySyncButton.setBounds (lx + 14, 334, 78, 22);
    for (int i = 0; i < DelaySync::numDivisions; ++i)
    {
        const int row = i / 6, col = i % 6;
        divButtons[i].setBounds (lx + 7 + col * 36, 362 + row * 26, 34, 22);
    }

    // --- Reverb (4) ---
    const int rx = 752;
    placeKnob (kRevPreDelay, rx, 56);
    placeKnob (kRevDecay,    rx, 126);
    placeKnob (kRevDamp,     rx, 196);
    placeKnob (kRevMix,      rx, 266);
}

//==============================================================================
// DrumBoxAudioProcessorEditor
//==============================================================================
DrumBoxAudioProcessorEditor::DrumBoxAudioProcessorEditor (DrumBoxAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), presetManager (p),
#if JUCE_MAC
      menuModel (p),
#endif
      fxPage (p)
{
    setLookAndFeel (&lookAndFeel);
    setWantsKeyboardFocus (true);

#if JUCE_MAC
    // Nur die Standalone-App darf das macOS-Hauptmenü ersetzen.
    if (processorRef.isStandaloneMode())
        juce::MenuBarModel::setMacMainMenu (&menuModel);
#endif

    addAndMakeVisible (page);

    pagePadsButton.setButtonText ("PADS");
    pageFxButton.setButtonText ("EFFECTS");
    for (auto* b : { &pagePadsButton, &pageFxButton })
    {
        styleChoiceButton (*b);
        b->setRadioGroupId (6001);
        addAndMakeVisible (*b);
    }
    pagePadsButton.onClick = [this] { setPage (false); };
    pageFxButton.onClick   = [this] { setPage (true); };

    for (int i = 0; i < DrumKits::numKits; ++i)
    {
        kitButtons[static_cast<size_t> (i)] = std::make_unique<KitLedButton> (
            i, DrumKits::names[i], [this] (int kit) { setActiveKit (kit); });
        addAndMakeVisible (*kitButtons[static_cast<size_t> (i)]);
    }

    addAndMakeVisible (fxPage);
    fxPage.setVisible (false);

    compSection = std::make_unique<CompSection> (processorRef);
    addAndMakeVisible (*compSection);

    for (int s = 0; s < DrumSynth::numSounds; ++s)
    {
        strips[static_cast<size_t> (s)] =
            std::make_unique<VoiceStrip> (processorRef, s, lookAndFeel);
        addAndMakeVisible (*strips[static_cast<size_t> (s)]);
    }

    // Zwei kleine quadratische Preset-Buttons direkt vor dem VOLUME-Regler
    saveButton.setButtonText ("S");
    loadButton.setButtonText ("L");
    for (auto* b : { &saveButton, &loadButton })
    {
        styleActionButton (*b);
        addAndMakeVisible (*b);
    }
    saveButton.setTooltip ("Preset speichern (.drumbox)");
    loadButton.setTooltip ("Preset laden (.drumbox)");
    saveButton.onClick = [this] { presetManager.save(); };
    loadButton.onClick = [this] { presetManager.load(); };

    masterSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    masterSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterSlider.setRotaryParameters (3.6651914f, 8.9011792f, true);
    masterSlider.setDoubleClickReturnValue (true, -3.0f);
    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "masterVolume", masterSlider);

    initSmallLabel (masterCaption, "VOLUME",
                    DrumBoxLookAndFeel::cream().withAlpha (0.48f), 8.5f);
    addAndMakeVisible (masterCaption);
    initSmallLabel (masterValue, "", DrumBoxLookAndFeel::amber(), 9.0f);
    addAndMakeVisible (masterValue);
    masterSlider.onValueChange = [this]
    {
        masterValue.setText (juce::String (static_cast<float> (masterSlider.getValue()), 1) + " dB",
                             juce::dontSendNotification);
    };
    masterSlider.onValueChange();

    addAndMakeVisible (outputMeter);

    setPage (false);
    setSize (width, height);
    setResizeLimits (width, height, width, height);
    startTimerHz (30);
}

DrumBoxAudioProcessorEditor::~DrumBoxAudioProcessorEditor()
{
#if JUCE_MAC
    if (processorRef.isStandaloneMode())
        juce::MenuBarModel::setMacMainMenu (nullptr);
#endif
    stopTimer();
    setLookAndFeel (nullptr);
}

void DrumBoxAudioProcessorEditor::setActiveKit (int index)
{
    if (index < 0 || index >= DrumKits::numKits)
        return;

    DrumKits::apply (processorRef, index);
    activeKit = index;
    for (int i = 0; i < DrumKits::numKits; ++i)
        kitButtons[static_cast<size_t> (i)]->setActive (i == activeKit);
}

void DrumBoxAudioProcessorEditor::setPage (bool showFx)
{
    pagePadsButton.setToggleState (!showFx, juce::dontSendNotification);
    pageFxButton.setToggleState (showFx, juce::dontSendNotification);
    fxPage.setVisible (showFx);
    compSection->setVisible (!showFx); // Kompressor gehört zur Pads-Seite
    for (auto& strip : strips)
        strip->setVisible (!showFx);
}

void DrumBoxAudioProcessorEditor::resized()
{
    page.setBounds (0, 0, width, height);

    pagePadsButton.setBounds (796, 14, 88, 26);
    pageFxButton.setBounds (890, 14, 88, 26);

    // Kit-LEDs in zwei Reihen: Hardware-Kits oben, Style-Kits darunter
    for (int i = 0; i < DrumKits::numKits; ++i)
    {
        if (i < 4)
            kitButtons[static_cast<size_t> (i)]->setBounds (472 + i * 80, 8, 76, 22);
        else
            kitButtons[static_cast<size_t> (i)]->setBounds (512 + (i - 4) * 80, 32, 76, 22);
    }

    for (int s = 0; s < DrumSynth::numSounds; ++s)
        strips[static_cast<size_t> (s)]->setBounds (38 + s * 116, 66, 112, 363);

    fxPage.setBounds (0, DrumBoxPage::headerH, width,
                      DrumBoxPage::footerY - DrumBoxPage::headerH);

    // Links bündig mit der Kante des Bassdrum-Streifens (x = 38)
    compSection->setBounds (38, 430, 516, 70);

    saveButton.setBounds (8,  DrumBoxPage::footerY + 17, 20, 20);
    loadButton.setBounds (32, DrumBoxPage::footerY + 17, 20, 20);

    masterSlider.setBounds (58, DrumBoxPage::footerY + 3, 50, 50);
    masterCaption.setBounds (110, DrumBoxPage::footerY + 12, 54, 14);
    masterValue.setBounds (110, DrumBoxPage::footerY + 28, 54, 14);
    outputMeter.setBounds (180, DrumBoxPage::footerY + 10, 28, 38);
}

bool DrumBoxAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    const auto c = key.getTextCharacter();
    if (c >= '1' && c <= '8')
    {
        processorRef.triggerSound (static_cast<int> (c - '1'), 1.0f);
        return true;
    }
    return false;
}

void DrumBoxAudioProcessorEditor::timerCallback()
{
    for (int s = 0; s < DrumSynth::numSounds; ++s)
        strips[static_cast<size_t> (s)]->setActivity (processorRef.synth.getVoiceActivity (s));
    outputMeter.setLevel (processorRef.getMeterLevel());
    compSection->updateFromProcessor();
}
