# Third-Party Licenses / Fremdlizenzen

DrumBox wird unter GPLv3 veröffentlicht. Die folgenden Komponenten sind
eingebunden; ihre Lizenzen bleiben unverändert erhalten und sind GPLv3-kompatibel.

## JUCE 7.0.12

- **Pfad:** `ThirdParty/JUCE/`
- **Urheber:** Raw Material Software Limited
- **Lizenz:** Dual – kommerziell oder **GPLv3**. Dieses Projekt nutzt die GPLv3-Option
  und stellt den Anwendungsquellcode zur Verfügung.
- **Volltext:** [`ThirdParty/JUCE/LICENSE.md`](ThirdParty/JUCE/LICENSE.md)
- **Umfang:** Nur `modules/` und `extras/Build/` (juceaide/CMake-Helfer) sind
  enthalten. Beispiele, Demo-Sounds, Projucer und nicht benötigte SDKs wurden
  entfernt, damit keine zusätzlichen Assets oder Lizenzen ins Repository wandern.

Die Module `juce_audio_basics`, `juce_audio_devices`, `juce_core` und
`juce_events` stehen zusätzlich unter der ISC-Lizenz. Der Wortlaut findet sich
in den Modul-Headern, u. a. `ThirdParty/JUCE/modules/juce_core/juce_core.h`:

> The code included in this file is provided under the terms of the ISC license.
> Permission to use, copy, modify, and/or distribute this software for any purpose
> with or without fee is hereby granted provided that the above copyright notice
> and this permission notice appear in all copies.
>
> JUCE IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL WARRANTIES, WHETHER
> EXPRESSED OR IMPLIED, INCLUDING MERCHANTABILITY AND FITNESS FOR PURPOSE, ARE
> DISCLAIMED.

## Eingebettete SDKs und Bibliotheken in JUCE

Die folgenden Bestandteile liegen unverändert innerhalb von `ThirdParty/JUCE/`
und behalten ihre eigenen Lizenzdateien:

| Komponente | Pfad | Lizenzdatei |
|---|---|---|
| Steinberg VST3 SDK | `ThirdParty/JUCE/modules/juce_audio_processors/format_types/VST3_SDK/` | `LICENSE.txt`, `VST3_License_Agreement.pdf` |
| Apple AudioUnit SDK | `ThirdParty/JUCE/modules/juce_audio_plugin_client/AU/AudioUnitSDK/` | `LICENSE.txt` |
| Oboe (Android Audio) | `ThirdParty/JUCE/modules/juce_audio_devices/native/oboe/` | `LICENSE` (Apache-2.0, GPLv3-kompatibel) |
| libpng | `ThirdParty/JUCE/modules/juce_graphics/image_formats/pnglib/` | `LICENSE` |

Diese Dateien wurden nicht verändert und werden nur für den Build benötigt.

## M303 (TEROTEKRA, GPLv3)

Folgende Teile stammen aus dem Schwesterprojekt **M303** von TEROTEKRA (ebenfalls
GPLv3) und wurden für DrumBox angepasst:

- `Source/DelaySync.h` – Notenwert-Raster und freie Delay-Zeit
- `Source/EffectsDSP.cpp` – Sättigungskennlinien (Diode/Transistor/Röhre),
  DC-Blocker, LP-gedämpftes Delay-Feedback
- `Source/BusCompressor.cpp` – RMS-Detektor, Soft-Knee und Meter-Ballistik
- LED-Schalter- und Compressor-Meter-Konzept (visuell nachgebaut)

Diese Übernahmen sind durch die GPLv3 abgedeckt; der Urheberhinweis bleibt
hiermit erhalten.

## Eigene Inhalte

- Alle Dateien unter `Source/` (außer den oben genannten Anpassungen) sowie
  `CMakeLists.txt`, `README.md` und `LIZENZ.md` stammen von TEROTEKRA und stehen
  unter `GPL-3.0-or-later`.
- DrumBox enthält **keine Audio-Samples** und keine externen Bild-/Sound-Assets.
