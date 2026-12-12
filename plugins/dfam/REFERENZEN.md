# Mutter: Referenzen und Messprotokoll

Stand 12.12.2026, nach dem offiziellen Handbuch (Ausgabe 2017). Ziel: die Engine Mutter gegen das Original (Moog DFAM) abgleichen.

## Fakten aus dem Handbuch und Tests

| Thema | Original | Mutter v2 | Quelle |
| --- | --- | --- | --- |
| VCO-Bereich | 10 Oktaven pro VCO; Sequencer-PITCH ±5 V (10 Oktaven) | ±5 Oktaven (FRQ ±60 Halbtöne); Sequencer-Tonhöhe über die Note | offizielles Handbuch S. 12, 22 |
| Tempo | 10–10'000 BPM | Fune-Tempo | offizielles Handbuch S. 40 |
| VCF-Decay | 10 ms bis 10 s | 10 ms bis 10 s, alle drei EGs | Handbuch ([ManualMachine](https://manualmachine.com/moog/dfam/2556908-user-manual/)) |
| Attack | VCA: Fast 1 ms, Slow 100 ms; VCO- und VCF-EG: 1 ms | VCA wie Original; VCO-/VCF-EG springen sofort hoch (unter einem Block) | offizielles Handbuch S. 20 |
| Velocity | Spannung auf Höhe **und** Decay-Zeit aller drei Hüllkurven | Höhe aller drei; Decay bis 24 Stufen kürzer bei kleiner Velocity (Mass angenommen) | offizielles Handbuch ([Moog-PDF](https://cdn.inmusicbrands.com/Moog/DFAM/DFAM_Manual.pdf)), S. 15, 18, 20 |
| EG-Tiefen | VCO- und VCF-EG-Amount bipolar | bipolar | [Sound On Sound](https://www.soundonsound.com/reviews/moog-dfam) |
| Noise/VCF-Mod | unipolar, Nullpunkt nicht in der Mitte | unipolar | Sound On Sound |
| Filter | 4-Pol-Ladder (−24 dB/Okt.), 20 Hz–20 kHz, LP/HP; Selbstoszillation im LP ab etwa 3 Uhr; im HP andere Resonanz-Skalierung; bei maximaler Resonanz setzt die Selbstoszillation erst ab etwa 1 kHz Cutoff ein | 4-Pol, 20 Hz–20 kHz, LP/HP, Rückkopplung bis 5 (Selbstoszillation ab etwa 80 %); HP-Skalierung und 1-kHz-Effekt noch nicht nachgebildet | offizielles Handbuch S. 18, 40 |
| Hard Sync | VCO 2 folgt VCO 1 | VCO 2 auf VCO 1 | Handbuch |
| 1→2 FM | VCO 1 moduliert VCO 2; linear oder exponentiell nicht belegt | linear, durch null | Handbuch; Typ offen |

## Frei verfügbare Aufnahmen zum Vergleich

Nur zum Abhören und Messen. Nicht ins Repo legen: Die Lizenzen erlauben in der Regel keine Weitergabe.

- [The Motherdrummer](https://soundpacks.com/free-sound-packs/the-motherdrummer): 92 Minuten Patterns und Sequenzen, 62 Stems, WAV, „Name your price“ über den [Shop von Drum Depot](https://store.drumdepot.net/p/the-motherdrummer-92-minutes-of-moog-dfam/) ([Synthtopia](https://www.synthtopia.com/content/2021/12/28/free-sample-library-the-motherdrummer-features-92-minutes-of-sounds-from-the-moog-dfam/))
- [50 Free Moog DFAM Samples](https://www.elektronauts.com/t/50-free-moog-dfam-samples/142128): 50 unbearbeitete Einzelhits; der Google-Drive-Ordner ist nicht mehr erreichbar (Stand 12.12.2026)
- [DFAM Sample Pack](https://soundpacks.com/free-sound-packs/dfam-sample-pack): Kicks, Sub-Bässe, Snares, Hats
- [Vice Cooler: DFAM Sample Folder](https://vicecooler.bandcamp.com/album/dfam-sample-folder): 300 One-Shots und 36 Loops (Preis prüfen)

Weitere Nachbauten als Vergleich (Code noch nicht geprüft, Lizenz offen):
[hdslave Anvil](https://github.com/hdslave/hdslave-Anvil-Synth) (8-Step-Perkussions-Synth im DFAM-Stil, CLAP).

## Messprotokoll für den echten DFAM

Ziel: wenige, saubere Aufnahmen, aus denen sich Zeiten, Bereiche und Kurven ablesen lassen.
Aufnahme: Line-Out direkt ins Interface, 48 kHz oder 44,1 kHz, 24 Bit, kein Effekt, Pegel mit Reserve (Spitzen um −6 dBFS).
Pro Aufnahme die Knopfstellungen notieren (Uhrzeit-Schreibweise, z. B. „VCA DECAY 3 Uhr“) oder ein Foto des Panels machen.

**Grundeinstellung** (vor jeder Reihe): alle Mixer-Pegel zu ausser dem gemessenen; FM 0; Sync aus; Cutoff ganz auf; Resonanz 0;
alle EG-Amounts 0; Velocity aller Steps voll; Tempo langsam; nur Step 1 mit Trigger, oder Trigger-Eingang verwenden.

| # | Was | Einstellung | Aufnahmen |
| --- | --- | --- | --- |
| 1 | VCA-Decay-Kurve | VCO 1 Dreieck, Pegel voll; VCA DECAY auf 7, 9, 12, 3, 5 Uhr | je 3 Schläge |
| 2 | VCA-Attack | wie 1, Schalter Fast und Slow, Decay 3 Uhr | je 3 Schläge |
| 3 | VCO-Bereich | VCO 1 FREQ ganz links, 9, 12, 3 Uhr, ganz rechts; Ton gehalten (Decay max.) | je 2 s |
| 4 | VCO-EG-Tiefe und -Decay | VCO 1 EG AMOUNT voll positiv und voll negativ; VCO DECAY 9, 12, 3 Uhr | je 3 Schläge |
| 5 | FM | VCO 2 hörbar, VCO 1 stumm; 1→2 FM auf 0, 9, 12, 3 Uhr, Maximum | je 2 s |
| 6 | Hard Sync | Sync an; VCO 2 FREQ langsam von links nach rechts drehen | eine Fahrt, 10 s |
| 7 | Filter-Kennlinie | Noise voll; Cutoff 7, 9, 12, 3, 5 Uhr; LP und HP | je 3 s |
| 8 | Resonanz | VCO 1 tief; Cutoff 12 Uhr; Resonanz 0, 12 Uhr, 3 Uhr, Maximum (Selbstoszillation) | je 3 s |
| 9 | VCF-EG | VCF EG AMOUNT voll positiv und voll negativ; VCF DECAY 9, 12, 3 Uhr | je 3 Schläge |
| 10 | Velocity | Grundeinstellung mit VCO-, VCF- und VCA-EG aktiv; Velocity Step 1 auf 25, 50, 75, 100 % | je 3 Schläge |
| 11 | Sättigung | Alle Mixer-Pegel voll, Cutoff halb, Resonanz 0 | 3 s |
| 12 | Referenz-Patterns | 3–4 typische eigene Patterns (Kick, Tom, Metall, Acid-artig), mit Foto des Panels | je 8 Takte |

Dateinamen: `dfam_<nr>_<einstellung>.wav`, z. B. `dfam_01_vcadecay_3uhr.wav`.
Der Abgleich läuft danach automatisch: dieselbe Einstellung in Mutter rendern und Hüllkurve, Spektrum und Tonhöhe vergleichen.

## Freesound-Aufnahmen (geladen am 12.12.2026)

90 öffentliche Hörproben (MP3, 128 kbit/s) aus 10 Freesound-Packs liegen lokal in `refs/dfam/freesound/`
(nicht im Repo), mit Titel, Urheber, Lizenz und Link in `LICENSES.csv`. Lizenzen: 22 × CC BY 4.0, 13 × CC BY-NC 4.0,
55 ohne erkannte CC-Angabe (auf der Seite prüfen). Nur zur Analyse; nicht weitergeben. Neu laden: die Skripte in diesem
Abschnitt sind im Gesprächsverlauf beschrieben, die Liste der Packs steht in `refs/dfam/freesound/packs.json`.

Brauchbar als DFAM-Referenz: Pack 37897 (DFAM Kick / FM Kick, trocken), 41006 (Loops, Rohsignal), 46275 und 46372
(„Dry DFAM“), 38669 (Kicks, mit Effekt), 34646 (Perkussion), 29312 (Loop). In 31899 und 33447 sind auch andere Geräte.

Erste Messung (`tools/analysis/hits.py`), Pack 37897, auf A gestimmt:

| Sound | −20 dB | −40 dB | Tonhöhe 5 ms | 30 ms | 120 ms | Schwerpunkt |
| --- | --- | --- | --- | --- | --- | --- |
| DFAM Kick 1–4 (A) | 245–282 ms | 336–365 ms | 106–149 Hz | 85–106 Hz | 57–65 Hz | 240–400 Hz |
| DFAM FM Kick 1–6 (A) | 128–236 ms | 228–303 ms | 54–56 Hz | 58–59 Hz | 52–55 Hz | 125–164 Hz |

Folgerung für Mutter: Ein typischer DFAM-Kick fällt in rund 120 ms um etwa 1,3 Oktaven auf den Grundton
(A1, 55 Hz) und ist nach 230–365 ms 40 dB leiser. Die FM-Kicks haben keinen Pitch-Drop, ihr Charakter kommt aus der FM.
Nächster Schritt: Mutter mit passenden Einstellungen rendern und mit denselben Kennzahlen vergleichen.

## Kalibrierung Version 4 (12.12.2026)

Renderer `tools/render.sh` spielt Mutter mit festen Einstellungen; gemessen mit `tools/analysis/hits.py` (Tonhöhe über
Nulldurchgänge in 12-ms-Fenstern nach Tiefpass, damit schnelle Pitch-Sweeps stimmen).

| | Tonhöhe 8 ms | 30 ms | 120 ms | Schwerpunkt | −20 dB |
| --- | --- | --- | --- | --- | --- |
| DFAM Kick 1, 3, 4 (A), Original | 205–206 Hz | 129–133 Hz | 67–69 Hz | 240–400 Hz | 259–282 ms |
| Mutter, Preset „Kick“ (EG1 58, VDCY 68, CUT 90, VEG 60, FDCY 40, ADCY 80) | 201 Hz | 135 Hz | 67 Hz | 263 Hz | ~230 ms |

Erkenntnisse:
- Die VCO-Hüllkurve des Originals fällt exponentiell (Zeitkonstante ~55–60 ms aus zwei Intervallen gleich): passt zum Modell.
- Die Helligkeit des DFAM-Kicks kommt aus der Sättigung am Filtereingang: Mutter treibt den Ladder jetzt mit dem Mixer
  (DFAM_DRIVE 8); ohne Drive lag der Schwerpunkt bei 150 Hz.
- Der Ausklang der Original-Dateien ist nicht verlässlich (alle Dateien 0,43 s lang, vermutlich abgeschnitten).
