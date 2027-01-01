// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// M303 – freie TB-303-Emulation, siehe LICENSE (GNU GPL v3)

#pragma once

#include <juce_core/juce_core.h>

//==============================================================================
// Gemeinsame Definition für die Delay-Zeit: Freier ms-Bereich oder
// Tempo-synchrone Notenwerte (1 Beat = 1 Viertelnote).
//==============================================================================
namespace DelaySync
{
struct Division
{
    const char* name;
    float beats; // in Viertelnoten
};

inline constexpr Division divisions[] = {
    { "1/32",  0.125f      },
    { "1/16T", 1.0f / 6.0f },
    { "1/16",  0.25f       },
    { "1/8T",  1.0f / 3.0f },
    { "1/8",   0.5f        },
    { "1/4T",  2.0f / 3.0f },
    { "1/8D",  0.75f       },
    { "1/4",   1.0f        },
    { "1/4D",  1.5f        },
    { "1/2",   2.0f        },
    { "1/1",   4.0f        }
};
inline constexpr int numDivisions = static_cast<int> (sizeof (divisions) / sizeof (divisions[0]));

inline juce::NormalisableRange<float> timeRange()
{
    return juce::NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.4f);
}

inline int indexForNormalised (float norm) noexcept
{
    return juce::jlimit (0, numDivisions - 1,
                         juce::roundToInt (juce::jlimit (0.0f, 1.0f, norm) * (numDivisions - 1)));
}

inline float timeMsForDivision (int index, float bpm) noexcept
{
    const float beats = divisions[juce::jlimit (0, numDivisions - 1, index)].beats;
    // 1/1 bei 40 BPM = 6000 ms: im Sync-Modus darf die Verzögerung länger
    // sein als der freie ms-Bereich (20..1000 ms), sonst driftet das Echo.
    return juce::jlimit (20.0f, 6000.0f, beats * 60000.0f / juce::jlimit (20.0f, 300.0f, bpm));
}
} // namespace DelaySync
