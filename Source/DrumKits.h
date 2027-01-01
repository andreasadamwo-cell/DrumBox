// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TEROTEKRA
// DrumBox – 8-Voice-Drumsynthesizer, siehe LICENSE (GNU GPL v3)

#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Sieben feste Fabrik-Kits, die über die LEDs im Header geladen werden.
// Ein Kit ist lediglich ein kompletter Satz APVTS-Werte; die Klangerzeugung
// bleibt unverändert (reine Synthese, keine Samples). "909" usw. sind daher
// angenäherte Klangbilder, keine originalgetreuen Maschinen-Emulationen.
//==============================================================================
namespace DrumKits
{
inline constexpr int numKits = 7;
inline constexpr const char* const names[numKits] = {
    "909", "808", "707", "606", "TECHNO", "ACID", "RAVE"
};

void apply (DrumBoxAudioProcessor& proc, int kitIndex);
} // namespace DrumKits
