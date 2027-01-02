# DrumBox

Eine 8-stimmige Drum-Maschine mit rein synthetisch erzeugten Sounds (keine Samples)
im TEROTEKRA-/M303-Look: gebürstetes dunkles Metall, Amber-Akzente, große Pads und
mittelgroße Regler.

- **Handbuch:** [`Handbuch.html`](Handbuch.html) (offline im Browser öffnen)
- **Lizenz:** GNU GPL v3 oder später – siehe [`LICENSE`](LICENSE), [`LIZENZ.md`](LIZENZ.md), [`NOTICE`](NOTICE) und [`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md)
- **Build:** offline mit mitgeliefertem JUCE 7.0.12 unter `ThirdParty/JUCE`

## Screenshots

| Pads-Seite | Effektseite |
|---|---|
| ![Pads-Seite](Docs/pads.png) | ![Effektseite](Docs/effects.png) |

## Die 8 Sounds (Klangerzeuger)

| # | Sound | Synthese |
|---|-------|----------|
| 1 | **Bass Drum** | Sinus mit Pitch-Envelope, Click-Transient und Sättigung |
| 2 | **Snare** | Zwei Tonal-Oszillatoren + Bandpass-Rauschen |
| 3 | **Closed Hi-Hat** | 6 verstimmte Rechteck-Oszillatoren + Hochpass, kurzes Decay |
| 4 | **Open Hi-Hat** | Gleiche Synthese, längeres Decay |
| 5 | **Handclap** | Bandpass-Rauschen mit 4 kurzen Bursts + Tail |
| 6 | **Rimshot** | Zwei kurze Sinus-Töne + Noise-Click |
| 7 | **Maracas** | 4 Rechteck-Oszillatoren + LFO-Flutter |
| 8 | **Shaker** | Schmales Bandpass-Rauschen mit leichtem Flutter |

Jeder Sound hat vier mittelgroße Regler: **TUNE** (Stimmung), **TONE** (Klangfarbe),
**DECAY** (Abklingzeit) und **LEVEL** (Pegel). Zusätzlich gibt es bei allen Sounds
außer der Bassdrum einen kleinen **PAN**-Regler (30 % Reglergröße, direkt unter der
`LEVEL`-Anzeige): Der Bogen beginnt bei `<C>` in der Mitte und leuchtet je nach
Richtung nach links bis `L12` oder nach rechts bis `R12`; Equal-Power-Stereo.
Bei der Bassdrum zeigt der `TUNE`-Regler statt der Halbtonzahl den resultierenden
Notennamen (Grundfrequenz 52 Hz ≈ `G#1`, Bereich `G#0` … `G#2`).
Pro Sound stehen 4 überlagerbare Stimmen bereit, schnelle Wiederholungen schneiden
also nicht ab.

## Bedienung

| Element | Funktion |
|---|---|
| Pad anklicken | Sound auslösen (obere Pad-Hälfte = härterer Anschlag) |
| Tasten `1`–`8` | Sounds 1–8 auslösen |
| MIDI | Eine Oktave auf den weißen Tasten `C3`–`C4` (Ableton-Konvention, `C3` = 60): `C3` (60) Bass Drum, `D3` (62) Snare, `E3` (64) Closed Hat, `F3` (65) Open Hat, `G3` (67) Handclap, `A3` (69) Rimshot, `B3` (71) Maracas, `C4` (72) Shaker. Die alte Oktave (`C2` = 48 … `C3` = 60) bleibt für bestehende Projekte als Fallback. |
| Doppelklick auf Regler | Auf Defaultwert zurücksetzen |
| LED‑Kits im Header (zwei Reihen) | Fabrik‑Kit laden: alle 8 Sounds + Effekte werden auf einen Schlag umgestellt |
| `PADS` / `EFFECTS` (oben rechts) | Zwischen Pad-Seite und Effektseite wechseln |
| Drei kleine Schalter unten im Streifen | Effekt **pro Sound** zuschalten: Bassdrum `B` / `D` / `R`, alle anderen `D` / `D` / `R` |
| `VOLUME` (unten links) | Master-Lautstärke (−24 … +6 dB) |
| `COMPRESSOR` (unten links, bündig mit dem Bassdrum-Streifen; nur Pads-Seite) | Globaler Bus-Kompressor mit VU-Meter; LED rechts schaltet ihn ein/aus |
| `S` / `L` (unten links, vor `VOLUME`) | Preset speichern / laden – in allen Hosts und in der Standalone-App |
| Menü `Datei` → `Speicher` / `Laden` (nur Standalone, macOS) | Dasselbe über das Systemmenü |

## Globaler Kompressor

Unten links auf der Pads‑Seite, bündig mit der linken Kante des Bassdrum‑Streifens (über der Footer‑Linie), sitzt ein Bus‑Kompressor
mit den Reglern `THRESH` (−24…0 dB), `RATIO` (1…20:1), `ATTACK` (1…30 ms),
`RELEASE` (50…500 ms) und `MAKEUP` (0…12 dB). Die Regler haben **75 % der
Standardgröße** (39 statt 52 px). Das 3‑Zeilen‑VU‑Meter zeigt `IN`, `GR`
(Gain‑Reduction) und `OUT` mit 18 Segmenten und Threshold‑Markierung; die
kleine LED ganz rechts schaltet den Kompressor ein und aus (M303‑Optik).
Er sitzt im Signalweg nach dem Summen aller Sounds und vor dem Master‑Gain
und ist standardmäßig **aus**.

## Fabrik‑Kits

Die sieben LEDs im Header (zwei Reihen) laden feste Kits – obere Reihe `909`, `808`,
`707`, `606`, untere Reihe `TECHNO`, `ACID`, `RAVE`. Ein Klick setzt TUNE, TONE,
DECAY, LEVEL, PAN aller acht Sounds, die Effekt‑Schalter sowie die Regler auf der
Effektseite; die aktive LED leuchtet amber. Beim Start ist kein Kit aktiv, die
Regler stehen auf ihren Defaultwerten.

Das sind **angenäherte Klangbilder** mit unseren Synthese‑Voices, keine Samples
und keine 1:1‑Emulation der Hardware. Die Höhen/Decays/Levels sind so gewählt,
dass die charakteristischen Unterschiede hörbar sind (z. B. langer Sub‑Kick beim
`808`, trockener Snare‑Snap beim `909`, viel Hall beim `RAVE`).

## Effektseite (`EFFECTS`)

Die vier Panels stehen in **Signal-Reihenfolge** von links nach rechts:

1. **Bass Boost**: `AMOUNT` und `FREQ` (30–140 Hz) – wirkt **ausschließlich auf die Bassdrum**, deren Signal dafür separat vor dem Gesamtmix gerendert wird
2. **Distortion** (wie M303): `DRIVE` (0–24 dB), `TONE` (Post-Tiefpass), `MIX` (Dry/Wet) sowie `DIODE` / `TRANSISTOR` / `TUBE`
3. **Delay** (wie M303): `TIME`, `FEEDBACK`, `TONE` (Feedback-Dämpfung), `MIX`, `SYNC` und 11 Notenwerte (`1/32` … `1/1`, Referenz-Tempo 120 BPM)
4. **Reverb** (Drum-Hall): `PRE DELAY` (0–60 ms), `DECAY` (0,10–1,50 s), `DAMP` (500 Hz–14 kHz) und `MIX` (Dry/Wet). Kurze, dichte Kammern mit Allpass-Diffusion und 180-Hz-Send-Highpass, damit die Bassdrum trocken und punchig bleibt; Standard `DECAY = 0,35 s`, `PRE DELAY = 12 ms`

Alle Mix-Regler und alle Effekt-Schalter stehen standardmäßig auf **aus** – unverfälschter Sound, bis sie aktiviert werden. Jeder Sound besitzt einen eigenen Effekt-Satz (eigene Delay- und Hall-Zustände), deshalb wirkt ein Schalter ausschließlich auf seinen Streifen; die Regler auf der Effektseite bestimmen gemeinsam die Klangcharakteristik.

**Bassdrum:** `B` = Bassboost, `D` = Distortion, `R` = Reverb (kein Delay)
**Alle anderen Sounds:** `D` = Distortion, `D` = Delay, `R` = Reverb (kein Bassboost)

Die Pad-LEDs leuchten bei jedem Trigger (auch bei MIDI) und zeigen die Hüllkurve
des Sounds; rechts daneben befindet sich das Output-Level-Meter.

## Build (macOS, offline)

```bash
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build -j
```

Voraussetzungen: Xcode Command Line Tools, CMake ≥ 3.22, C++20.

Ergebnisse (Universal Binary `arm64` + `x86_64`, ad-hoc signiert) in
`build/DrumBox_artefacts/`:

- `Standalone/DrumBox.app`
- `VST3/DrumBox.vst3`
- `AU/DrumBox.component`

`COPY_PLUGIN_AFTER_BUILD` ist `FALSE`, d. h. VST3/AU werden nicht automatisch
nach `/Library/Audio/Plug-Ins` installiert.

## Tipp bei Knistern / Aussetzern

In der Standalone-App unten rechts auf das Zahnrad (Audio-Einstellungen) klicken
und die **Buffer Size auf 512 oder 1024 Samples** stellen; in der DAW die
Puffergröße entsprechend erhöhen.
