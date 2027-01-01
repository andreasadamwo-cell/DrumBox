# DrumBox – Release

8-stimmiger Drum-Synthesizer (rein synthetisch, keine Samples) als Standalone, VST3
und AU – unter **GNU GPLv3**.

## Downloads
- **macOS (Universal `arm64` + `x86_64`, ad-hoc signiert):** `DrumBox-macOS.zip`
  - `Standalone/DrumBox.app`
  - `VST3/DrumBox.vst3`
  - `AU/DrumBox.component`
- **Quellcode:** `Source code (zip)` / `Source code (tar.gz)` (automatisch von GitHub,
  inkl. `ThirdParty/JUCE`)

## Installation
- **Standalone:** `DrumBox.app` nach `/Anwendungen` kopieren.
- **VST3:** `DrumBox.vst3` nach `/Library/Audio/Plug-Ins/VST3` kopieren.
- **AU:** `DrumBox.component` nach `/Library/Audio/Plug-Ins/Components` kopieren.

## Wichtig bei macOS / Gatekeeper
Die Bundles sind **ad-hoc signiert, aber nicht notarisiert**. Beim ersten Start kann
macOS melden: *„Der Entwickler kann nicht verifiziert werden."*
→ **Rechtsklick auf `DrumBox.app` → Öffnen** (oder im Terminal
`xattr -dr com.apple.quarantine /Pfad/zu/DrumBox.app`).
Auf Apple Silicon (M1–M6) ist die Signatur erforderlich, damit das Binary lädt.

## Systemanforderungen
- macOS 10.15 oder neuer, Intel oder Apple Silicon
- Für den Offline-Build aus dem Quellcode: Xcode Command Line Tools, CMake ≥ 3.22, C++20
  ```bash
  cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  cmake --build build -j
  ```

## Handbuch & Lizenz
- `Handbuch.html` (im Browser öffnen → Drucken → „Als PDF sichern")
- GNU GPL v3 or later – siehe `LICENSE`, `LIZENZ.md`, `NOTICE` und
  `THIRD_PARTY_LICENSES.md`
- DrumBox ist unabhängig und steht in keiner Verbindung zu Roland Corporation oder
  Raw Material Software Limited.

## Änderungen
- …
