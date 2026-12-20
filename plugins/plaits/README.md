# Kiesel

Drum-Kit nach den Drum-Modellen von Mutable Instruments Plaits (MIT, Emilie Gillet). Fune-Engine-Plugin
als Drum (acht Lanes), nur Ganzzahl-Rechnung, läuft auf dem FM-1. Der Name auf dem Gerät ist „Kiesel“;
„Plaits“ und „Mutable Instruments“ stehen nur in den Quellenangaben.

## Lanes

Jede Lane ist eine Plaits-Stimme mit eigener Grundeinstellung (TONE/DCAY/CHAR auf 64 = diese Einstellung).

| Lane | Modell (Plaits) | Grundton | TIMBRE / MORPH / HARMONICS |
| --- | --- | --- | --- |
| BD | Analog Bass Drum (+ Overdrive der Engine) | G#1 (52 Hz) | 0,45 / 0,55 / 0,35 |
| B2 | Synthetic Bass Drum | A1 (55 Hz) | 0,50 / 0,50 / 0,30 |
| SD | Analog Snare Drum | G3 (196 Hz) | 0,45 / 0,45 / 0,55 |
| S2 | Synthetic Snare Drum | G3 (196 Hz) | 0,35 / 0,40 / 0,60 |
| CH | Hi-Hat (808-Rechtecke, Swing-VCA), kurz | G#3 | 0,65 / 0,25 / 0,25 |
| OH | Hi-Hat, lang; ein CH-Schlag schliesst sie (Choke) | G#3 | 0,65 / 0,65 / 0,25 |
| LT | Analog Bass Drum hoch gestimmt (Tom) | A2 (110 Hz) | 0,40 / 0,60 / 0,20 |
| RS | Analog Snare Drum hoch gestimmt (Rim) | A#4 (466 Hz) | 0,90 / 0,15 / 0,15 |

Jede Lane ist einstimmig wie auf dem Modul: ein neuer Schlag übernimmt den Zustand der Lane (die Resonatoren
klingen in den neuen Schlag hinein, wie bei Plaits). Die Velocity ist Plaits' ACCENT (Pulshöhe, Hüllkurven) und
skaliert zusätzlich über Fune die Lautstärke.

## Parameter (pro Lane)

| Seite | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEL 1 Tone | TONE (TIMBRE) | DCAY (MORPH) | CHAR (HARMONICS) | TUNE (±24 Halbtöne) |
| SEL 2 Level | LVL | DENS (Dichte: unter 127 fallen Schläge zufällig aus) | | |

TONE, DCAY, CHAR: 0 und 127 erreichen Plaits' Enden, 64 ist die Lane-Einstellung (stückweise linear).
CHAR heisst je Modell: BD/LT Attack-FM, Self-FM und ab der Hälfte Overdrive; B2 FM-Hüllkurve (Tiefe, dann Länge);
SD/RS und S2 „Snappy“ (Rauschanteil); CH/OH Rauschanteil. Live-Makros: TONE, DCAY, CHAR, TUNE.
Kein Kit-Parameter (die EDIT-Seite ist leer).

Seit 0.8.5 (der Rahmen des FM-1): auf SEL oben die acht Lanes als Pillen (die in der Hand gefüllt; die schwarzen Tasten wählen
sie), darunter die Reihen Tone und Level, als Bild die Form des Schlags der Lane, unten K1–K4 als Regler statt Textspalten. Die
Werte und ihre Reihenfolge sind gleich geblieben (eigene MIDI-CCs auf Kiesel gelten weiter).

## Umsetzung

- Portiert aus dem Original: `plaits/dsp/drums/*.h`, `plaits/dsp/fx/overdrive.h`, stmlib `Svf`, `OnePole`, `SoftClip`
  (github.com/pichenettes/eurorack, MIT). Gleiche Signalwege, Konstanten und Formeln; Zeiten in Sekunden bei 44,1 kHz.
- Ganzzahl: Signale Q24, Filterkoeffizienten Q28/Q30, Produkte aus 32-Bit-Teilprodukten (kein 64-Bit-Multiply,
  keine Division, auch nicht beim Anschlag: Kehrwerte per Tabelle + Newton). Tabellen: `tools/gen_kiesel_tables.py`
  → `plaits_tables.h` (2^x, u/(1+u), SoftClip, Kehrwert-Startwerte, Wurzel, die beiden „Distorted Sines“).
- Zustand der acht Lanes im Part-Speicher des Hosts (`KHostApi.part_mem`, 1,6 KB von 2 KB).
- CPU-Sparmassnahmen: abklingende Hüllkurven einmal pro Block (k^32, linear über den Block), verstummte Teile
  (Trigger-Puls, Klick/Rauschen der B2, FM-Sweep, Snare-Rauschen) werden nicht mehr gerechnet, die BD folgt ihrer
  Tonhöhe im Attack jedes Sample, danach jedes vierte.

### Treue (gemessen gegen das Float-Original bei 44,1 kHz, Desktop-Test)

- Alle Lanes in der Grundeinstellung: Hüllkurven (10-ms-Fenster) bis −60 dB innerhalb von 1–2 dB, gleiche
  Grundfrequenz und Spektralschwerpunkt; BD/LT/CH/OH Korrelation 0,99 (die Snares sind rauschbestimmt).
- 300 Zufallseinstellungen (alle Knöpfe, TUNE, Velocity): RMS überall innerhalb 3 dB.

### Näherungen

- Plaits läuft mit 48 kHz. Zeitkonstanten in Sekunden sind übernommen, die wenigen festen Pro-Sample-Konstanten
  (z. B. Glätter 0,1, 0,05, 0,002) nicht umgerechnet: diese Glätter liegen rund 9 % tiefer als auf dem Modul.
- Nicht portiert: der „Sustain“-Modus (Plaits ohne Trigger-Kabel) und das zweite Hi-Hat-Modell (Ringmod-Rauschen).
- Hüllkurven blockweise linear interpoliert (32 Samples); der Choke ist eine Ergänzung (Plaits hat keinen).
- Extreme: BD mit DCAY 0 und CHAR 127 (volle Self-FM und Overdrive ×24) weicht unter −30 dB ab;
  Hi-Hat bei TUNE −24 mit viel CHAR (langsames S&H-Rauschen) streut ±4 dB (Zufall).
- Ganzzahl-Ausklang: statt bis −180 dB enden die Modelle bei −105 bis −125 dB (Rundung); die Lane endet bei −80 dB.

## Stand Version 1

- `tools/check-plugins.sh plaits`: PASS, 0 failed, 1 Warnung (Float-Literale in den
  Konstanten-Makros, vom Compiler gefaltet). Alle Lanes: Peak 0,22, RMS −30,7 dBFS, kein DC, kein Clipping.
- FM-1-Image `tools/build-kpl.sh plaits`: 20'716 Bytes (6 Sektoren), 4 Bytes RAM, keine Bibliotheksaufrufe.
- Rechenzeit, gemessen auf fm1-emu (`measure/plaits.txt`): vier gleichzeitig ausklingende Lanes ≈ 31 400 Instruktionen
  pro 32-Sample-Block, ≥ 98 µs bei 320 MHz (also ~25 µs pro Lane) – knapp im 120-µs-Budget einer Spur.
  Vorher aus dem Disassembly geschätzt: 20–33 µs pro Lane, Anschlag/Fünf-Moden-Snare bis ~45 µs.
  Deklariert: 30 µs, `poly` 4 (vier Lanes gleichzeitig).

## Offene Punkte

- Rechenzeit auf dem echten Gerät nachmessen (Emulator zählt Instruktionen, nicht Takte).
- Lane-Noten: General MIDI (36 35 38 40 42 46 45 37). Der Fehler im Prüfwerkzeug (spielte die Noten statt der
  Lanes) ist mit Fune-Patch 0004 behoben; an Fune upstream melden.
- Hortator (github.com/DeadActive/hortator) hat eigene Integer-Ports derselben Modelle; deren Dateien tragen
  `SPDX-License-Identifier: GPL-3.0-only` (LICENSING.md nennt sie MIT). Wegen dieses Widerspruchs ist hier nichts
  daraus übernommen: alles ist direkt aus dem MIT-Original portiert.


## MuckeFM-Ergänzungen (v2)

- **DENS** (Dichte) pro Lane, auf K3 im Live-Modus: 127 = jeder Schlag, darunter fallen Schläge zufällig weg (Hi-Hats live
  ausdünnen). Swing kommt von Funes globalem Swing (SEQ-Karte).
- Eigene DRUM-Seite: auf dem FM-1 (der Rahmen seit 0.8.5) die Lanes als Pillen, darunter die Reihen Tone und Level; das Bild ist der Schlag der Lane in der Hand (Bassdrum: fallender Sinus, Snare: Ton und Rauschen, Hats: Rauschen), auf der Reihe Level sein Umriss und 16 Schritte nach DENS. Auf anderen Bildschirmen das Oszilloskop über den Lane-Reglern.

## Stand 13.12.2026 (Kiesel 4)

- Velocity wie Plaits' LEVEL-Eingang (voice.cc: Akzent 1,3·v/(0,3+v), höchstens 1). Die Drums umgehen Plaits' LPG, darum keine
  zweite Lautstärke vom Host: `ks_amp` nimmt die Velocity des Hosts wieder heraus.
- LFO/ENV 2 des Hosts: FLT bewegt TONE, SHP DECAY eines Schlags (beim Anschlag gelesen; Plaits liest TIMBRE/MORPH laufend).
- Offen: die 48-kHz-Glätter auf 44,1 kHz umrechnen.

## Stand 20.12.2026 (Kiesel 7): das Bild folgt jedem Regler

Im Bild über den Reglern verändert jetzt auch TONE etwas: dunkel glättet die Kurve des Schlags, hell lässt ihre Kanten stehen. Der Klang ist unverändert.

## Stand 20.12.2026 (Kiesel 8): Kits als Presets

Kiesel hat jetzt eigene Presets: Kits, die alle acht Lanes einstellen (`kiesel_presets.h`, Werte pro Lane als `LABEL.n=V`, das versteht der Host seit 0.8.7 auch bei Plugin-Drums). *Classic* und je eines für die Groove-Stile Techno, DnB, Prog, Goa, Dub, Jungle, Ambient, Balearic, in Groove-Reihenfolge. Probehören: `tools/kit-audition.sh` (jedes Kit mit dem Haupt-Pattern seines Stils, 4 Takte, nach `build/kits/`).
