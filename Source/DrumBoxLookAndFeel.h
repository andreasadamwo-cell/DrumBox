// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// TEROTEKRA-Optik wie bei der M303: gebürstetes dunkles Metall, Amber-Akzente,
// Schatten und Lauflicht-LEDs – jedoch mittelgroße Regler.
//==============================================================================
class DrumBoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static juce::Colour amber()    { return juce::Colour (0xffFF8C3B); }
    static juce::Colour amberDim() { return juce::Colour (0xffB95D22); }
    static juce::Colour cream()    { return juce::Colour (0xffEAEAEA); }
    static juce::Colour panel()    { return juce::Colour (0xff23252A); }
    static juce::Colour backdrop() { return juce::Colour (0xff18191C); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const float cx = static_cast<float> (x) + width  * 0.5f;
        const float cy = static_cast<float> (y) + height * 0.5f;
        const float r  = juce::jmin (static_cast<float> (width), static_cast<float> (height)) * 0.34f;
        // Alle Maße proportional zu r -> derselbe Look für mittelgroße Regler
        // und den kleinen Pan-Regler (30 % Größe).
        const float pad = juce::jmax (2.0f, r * 0.22f);
        const float startAngle = rotaryStartAngle;
        const float endAngle   = juce::jmax (startAngle + 0.01f, rotaryEndAngle);
        const float pos        = juce::jlimit (0.0f, 1.0f, sliderPos);
        const float angle      = startAngle + pos * (endAngle - startAngle);
        const float thickness  = juce::jmax (1.2f, r * 0.11f);
        const float arcR       = r + pad;
        // Pan-Regler: bipolarer Bogen, der bei <C> (12 Uhr) beginnt
        const bool bipolar  = slider.getComponentID() == "pan";
        const float midAngle = (startAngle + endAngle) * 0.5f;

        // Schlagschatten
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r + r * 0.05f, cy - r + r * 0.17f, r * 2.0f, r * 2.0f);

        // Inaktiver Bogen
        juce::Path full;
        full.addArc (cx - arcR, cy - arcR, arcR * 2.0f, arcR * 2.0f,
                     startAngle, endAngle, true);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.strokePath (full, juce::PathStrokeType (thickness + juce::jmax (1.2f, r * 0.14f)));
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.strokePath (full, juce::PathStrokeType (thickness * 0.55f));

        // Value-Bogen mit Amber-Glow (beim Pan ab <C> statt ganz links)
        const float arcStart = bipolar ? juce::jmin (midAngle, angle) : startAngle;
        const float arcEnd   = bipolar ? juce::jmax (midAngle, angle) : angle;
        if (arcEnd - arcStart > 0.01f)
        {
            juce::Path arc;
            arc.addArc (cx - arcR, cy - arcR, arcR * 2.0f, arcR * 2.0f,
                        arcStart, arcEnd, true);
            g.setColour (amber().withAlpha (0.22f));
            g.strokePath (arc, juce::PathStrokeType (thickness * 2.3f));
            g.setColour (amber().withAlpha (0.45f));
            g.strokePath (arc, juce::PathStrokeType (thickness * 1.5f));
            g.setColour (amber());
            g.strokePath (arc, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        }

        // Raster-Markierungen
        for (int i = 0; i <= 8; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (i / 8.0f);
            const auto p1 = juce::Point<float> (cx, cy)
                                .getPointOnCircumference (arcR + juce::jmax (1.0f, r * 0.10f), a);
            const auto p2 = juce::Point<float> (cx, cy)
                                .getPointOnCircumference (arcR + juce::jmax (1.5f, r * 0.28f), a);
            g.setColour (juce::Colours::white.withAlpha (i % 4 == 0 ? 0.30f : 0.14f));
            g.drawLine (juce::Line<float> (p1, p2), juce::jmax (0.7f, thickness * 0.5f));
        }

        // <C>-Markierung bei 12 Uhr für den Pan-Regler
        if (bipolar)
        {
            const auto c1 = juce::Point<float> (cx, cy).getPointOnCircumference (arcR + 1.0f, midAngle);
            const auto c2 = juce::Point<float> (cx, cy).getPointOnCircumference (arcR + juce::jmax (3.0f, r * 0.38f), midAngle);
            g.setColour (cream().withAlpha (0.70f));
            g.drawLine (juce::Line<float> (c1, c2), juce::jmax (1.2f, thickness));
        }

        // 3D-Knobkörper
        juce::ColourGradient body (juce::Colour (0xff45484F), cx - r * 0.45f, cy - r * 0.55f,
                                   juce::Colour (0xff131418), cx + r * 0.55f, cy + r * 0.65f, true);
        g.setGradientFill (body);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, juce::jmax (0.8f, r * 0.08f));
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        const float inset = juce::jmax (0.8f, r * 0.08f);
        g.drawEllipse (cx - r + inset, cy - r + inset, r * 2.0f - inset * 2.0f,
                       r * 2.0f - inset * 2.0f, juce::jmax (0.6f, r * 0.055f));

        // Positions-Kerbe
        const auto notchInner = juce::Point<float> (cx, cy).getPointOnCircumference (r * 0.30f, angle);
        const auto notchOuter = juce::Point<float> (cx, cy).getPointOnCircumference (r * 0.84f, angle);
        g.setColour (amber().withAlpha (0.35f));
        g.drawLine (juce::Line<float> (notchInner, notchOuter), thickness + juce::jmax (1.2f, r * 0.16f));
        g.setColour (cream());
        g.drawLine (juce::Line<float> (notchInner, notchOuter), juce::jmax (1.0f, thickness * 0.7f));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool isOver, bool isDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = button.getToggleState();
        const float radius = 5.0f;

        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillRoundedRectangle (b.translated (0.0f, 2.0f), radius);

        juce::ColourGradient bg (on ? juce::Colour (0xff3A2417) : juce::Colour (0xff1A1C21),
                                 b.getX(), b.getY(),
                                 on ? juce::Colour (0xff241610) : juce::Colour (0xff101115),
                                 b.getX(), b.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (b, radius);

        if (on)
        {
            juce::DropShadow glow (amber().withAlpha (isDown ? 0.95f : 0.65f), 9, { 0, 0 });
            glow.drawForRectangle (g, button.getLocalBounds().reduced (1));
            g.setColour (amber().withAlpha (0.95f));
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (isOver ? 0.24f : 0.10f));
        }
        g.drawRoundedRectangle (b, radius, 1.3f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool, bool) override
    {
        const float fontSize = button.getWidth() < 45 ? 8.0f
                             : button.getWidth() < 80 ? 8.5f : 10.0f;
        g.setFont (juce::Font (fontSize, juce::Font::bold));
        g.setColour (button.getToggleState() ? amber() : cream().withAlpha (0.78f));
        g.drawFittedText (button.getButtonText().toUpperCase(),
                          button.getLocalBounds(), juce::Justification::centred, 1);
    }
};
