# Lizenz & Weitergabe

## DrumBox

Copyright (C) 2026 TEROTEKRA

DrumBox ist freie Software unter der **GNU General Public License, Version 3
oder später** (`SPDX-License-Identifier: GPL-3.0-or-later`). Der vollständige,
unveränderte Lizenztext liegt in [`LICENSE`](LICENSE).

Das bedeutet für die Weitergabe:

- Du darfst das Programm (Standalone, VST3, AU) und den Quellcode frei kopieren,
  nutzen, verändern und weitergeben – **auch kommerziell**, solange die
  GPLv3-Bedingungen eingehalten werden.
- Bei Weitergabe von Binaries muss der **entsprechende Quellcode** mitgeliefert
  oder zugänglich gemacht werden. Dafür ist dieses Repository vollständig:
  `Source/`, `ThirdParty/JUCE/` und `CMakeLists.txt`.
- Änderungen an DrumBox müssen unter derselben GPLv3 veröffentlicht werden.
- Es gibt **keine Gewährleistung** (siehe GPLv3, Abschnitt 11).
- Alle Quelldateien tragen einen `SPDX-License-Identifier`-Header; siehe auch
  [`NOTICE`](NOTICE) und [`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md).

## Mitgelieferte Fremdsoftware

- **JUCE 7.0.12** unter [`ThirdParty/JUCE`](ThirdParty/JUCE): dual lizenziert.
  Wir nutzen die **GPLv3-Option** und machen den Anwendungsquellcode verfügbar.
  Die Lizenz liegt in [`ThirdParty/JUCE/LICENSE.md`](ThirdParty/JUCE/LICENSE.md);
  einzelne Module stehen zusätzlich unter ISC. Details in
  [`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md).
- **Code aus dem M303-Projekt** (ebenfalls GPLv3, TEROTEKRA): Sättigungskennlinien,
  Delay- und Kompressor-Algorithmik, `DelaySync.h` sowie LED-/Meter-Konzepte.
- Eingebettete SDKs (VST3, AudioUnit, oboe, libpng) behalten ihre eigenen
  Lizenzen in den jeweiligen Verzeichnissen unter `ThirdParty/JUCE/`.

## Markenrechtlicher Hinweis

`909`, `808`, `707` und `606` sind Bezeichnungen klassischer Drum-Machines von
Roland Corporation. Sie werden hier **nur beschreibend** für angenäherte
Klangbilder verwendet. DrumBox ist ein unabhängiges Projekt und **steht in
keiner Verbindung zu Roland**. Ebenso ist JUCE eine Marke von Raw Material
Software Limited.

## macOS / Apple Silicon

Alle drei Bundles sind **Universal Binaries** (`arm64` + `x86_64`) und
**ad-hoc signiert**, damit sie auf Apple-Silicon-Macs geladen werden. Sie sind
**nicht notarisiert**: Beim ersten Start auf einem fremden Mac kann Gatekeeper
melden *„Der Entwickler kann nicht verifiziert werden"* → **Rechtsklick →
Öffnen** (oder `xattr -dr com.apple.quarantine DrumBox.app`). Für eine
notarisierte Version wäre ein Apple Developer Account nötig.
