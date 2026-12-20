# Mops

Monophone Synth-Stimme mit drei Oszillatoren, nach Art des Minimoog Model D (1970).
Fune-Engine-Plugin, nur Ganzzahl-Rechnung, keine Division im DSP, läuft auf dem FM-1. Der Name auf dem Gerät ist „Mops“
(id `mops`); fremde Marken stehen nicht im Plugin.

## Signalweg

OSC 1, OSC 2, OSC 3 (je Fusslage 32' … 2' und Wellenform Dreieck, Sägezahn, Rechteck, schmaler Puls; OSC 3 auch fallender
Sägezahn; Kanten mit PolyBLEP bandbegrenzt), OSC 2 und OSC 3 in Cent verstimmt, Rauschen (weiss oder rosa-ähnlich) →
Mixer (OSC 1 an/aus, OSC 2, OSC 3 und Rauschen mit Pegel) → weiche Sättigung (voll aufgedrehter Mixer übersteuert wie beim
Original) → 4-Pol-Ladder-Tiefpass (24 dB/Okt., EMPH als Rückkopplung mit Softclip in der Schleife, bis zur Selbstoszillation)
→ VCA. Oszillatoren und Filter laufen mit doppelter Abtastrate.

Cutoff = CUT + Keyboard-Tracking (KTRK: aus, 1/3, 2/3, voll; Bezug C4) + Filter-Contour × CONT + Modulation durch OSC 3 +
Cutoff-Modulation des Hosts (LFO → FLT).

Zwei Contours wie beim Original, je Attack, Decay auf einen Sustain-Pegel:
- **Filter-Contour:** FATK, FDCY, FSUS (SEL, zweite Reihe).
- **Loudness-Contour:** die ENV-1-Seite des Tracks, A, D, S. **R ist der DECAY-Schalter:** R = 0 aus (Loslassen in 8 ms),
  R > 0 an (beide Contours klingen nach dem Loslassen mit ihrer Decay-Zeit aus). Der Wert von R über 0 spielt keine Rolle.

Single Triggering: Eine Note, die kommt, während die letzte noch gehalten ist (`voice_t.legato`), startet keine Contour neu,
sie gleitet nur. GLID ist ein Portamento auf jede Note, solange die Stimme klingt (aus der Stille kein Gleiten).
Velocity: Das Original hat keine; der Amp-Hook nimmt die Velocity des Hosts heraus.

**Modulation:** OCT3 = „Lo“ macht OSC 3 zum LFO: nicht mehr hörbar, frei laufend, Rate über DET3 (−50 … +50 → 0,2 … 20 Hz,
0 = 2 Hz), Form über WAV3. MOD > 0 schickt ihn auf das Filter (bis ±3 Okt.), MOD < 0 auf die Tonhöhe von OSC 1 und OSC 2
(bis ±1 Okt., quadratisch: feines Vibrato am Anfang des Wegs). Gerechnet einmal pro Block (0,73 ms), über den Block gerampt.

**Hüllkurven-Wahl:** Die Engine rechnet ihre Contours selbst (wie Stier): Der Amp-Hook hält die Hüllkurve des Hosts offen,
solange eine Taste gehalten ist oder die Loudness-Contour klingt, und lässt die Stimme danach los. Die ENV-1-Werte liest die
Engine als Loudness-Contour (`t->p[P_ATK]` …); die Routings von ENV 1 (ENV DEST) sehen eine konstante Hüllkurve.

## Parameter

| Seite | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEL 1 Filter | CUT (20 Hz … 14,5 kHz) | EMPH | CONT (bis +6 Okt.) | KTRK (Off/1/3/2/3/Full) |
| SEL 2 Contour | FATK (1 ms … 10 s) | FDCY (4 ms … 30 s) | FSUS | GLID (3 ms … 3 s, 0 aus) |
| SEL 3 Mixer | LV2 | LV3 | NOIS (> 0 weiss, < 0 rosa) | MOD (> 0 Filter, < 0 Tonhöhe) |
| EDIT 1 Osc 1+2 | OCT1 (32' … 2') | WAV1 (Tri/Saw/Sqr/Pls/Off) | OCT2 | WAV2 (Tri/Saw/Sqr/Pls) |
| EDIT 2 Osc 3 | DET2 (±50 ct) | OCT3 (Lo, 32' … 2') | WAV3 (Tri/Saw/RSaw/Sqr/Pls) | DET3 (±50 ct; in Lo die Rate) |
| ENV 1 | A (Loudness-Attack) | D (Loudness-Decay) | S (Loudness-Sustain) | R (DECAY-Schalter) |

Seit 0.8.5 (der Rahmen des FM-1) hat Mops eigene Seiten: ein Bild der Reihe in der Hand, rechts die Signalkette als kleine Symbole (die Stufe in der Hand in der Spurfarbe), unten links das Preset, unten rechts der Name der Stufe mit Punkten für die Reihen (gefüllt: die Reihe in der Hand)
(SEL: Filter, Contour, Mixer; EDIT: Osc 1+2, Osc 3), unten K1–K4. Das Bild: die Wellen von OSC 1 und 2, OSC 3 (in Lo als
LFO), die Pegel des Mixers, die Filterkurve aus CUT und EMPH, die Filter-Contour aus FATK FDCY FSUS. Songs, Presets und
Step-Locks behalten ihre Werte (nach Namen gefunden); eigene MIDI-CCs von vor 0.8.5 neu zuweisen.

Live-Modus (Makros K1 … K4): CUT, EMPH, CONT, GLID (wie im Konzept für „Mini“: Cutoff, Emphasis, Contour, Glide).

Factory-Presets (eigene Namen): „Fat Bass“, „Lead“, „Soft Pad“, „Brass“, „Sub“, „Pluck“, „Wobble“ (OSC 3 als LFO aufs Filter),
„Whistle“ (Dreieck 4' mit Vibrato aus OSC 3). Die Bass-Presets (16') sind für C2 … C3 gedacht.

## Was vom Original abweicht (20 Parameter sind die Grenze)

Das Original hat mehr Bedienelemente, als eine Fune-Engine Parameter haben darf (`K_ENGINE_PARAMS` = 20). Deshalb:
- Loudness-Contour und DECAY-Schalter liegen auf der ENV-1-Seite des Tracks (A, D, S, R), nicht auf eigenen Reglern.
- OSC 1 hat keinen eigenen Mixer-Pegel: an (voller Pegel) oder aus (WAV1 = Off).
- Rauschfarbe und Pegel teilen sich NOIS (Vorzeichen = Farbe); das Mod-Ziel und die Mod-Menge teilen sich MOD
  (Vorzeichen = Ziel; „Filter und Tonhöhe zugleich“ gibt es nicht). Das Rauschen ist keine Mod-Quelle (das Original mischt
  OSC 3 und Rauschen als Quelle).
- OSC 2 und OSC 3 verstimmen um ±50 Cent (das Original: etwa ±7 Halbtöne); Intervalle nur in Oktaven.
- OSC 3 moduliert nur in Lo (dann ist er stumm und folgt nicht der Tastatur); Audio-Rate-Modulation gibt es nicht.
- Das Mod-Rad des Originals ist MOD (fest, nicht gespielt); Pitch-Bend kommt vom Host.
- Alle Zeiten und Bereiche (Attack 1 ms … 10 s, Decay 4 ms … 30 s, Glide bis 3 s, Cutoff 20 Hz … 14,5 kHz, Contour bis +6 Okt.,
  LFO 0,2 … 20 Hz, schmaler Puls 12,5 %) sind Näherungen nach den veröffentlichten Bereichen, nicht nachgemessen.
- Selbstoszillation: ab EMPH ≈ 105 bei jedem Cutoff bis 10 kHz (die Rückkopplung wird mit dem Cutoff nachgeführt, Tabelle
  `MOPS_KC`); die Tonhöhe liegt über dem Cutoff (+3 % bei 270 Hz, +8 % bei 2 kHz, bei 10 kHz weit darüber): die Filter-Pfeife
  ist nicht gestimmt.

## Stand Version 1

- Prüfung `tools/check-plugins.sh mops`: bestanden, 0 Fehler, 0 Warnungen; alle Noten gehalten: Spitze 0,16,
  RMS −27,6 dBFS (mit S = 50 % der Prüf-Hüllkurve), A4 = 439,8 Hz (Nulldurchgänge); kein DC, keine Übersteuerung.
- FM-1-Image `tools/build-kpl.sh mops`: 10'424 Bytes (3 Sektoren), 4 Bytes RAM (der Rauschgenerator), keine Division,
  keine Gleitkomma- oder 64-Bit-Bibliotheksaufrufe.
- Rechenzeit (fm1-emu, `measure/mops.txt`): 18'523 Instruktionen pro Block in der Grundeinstellung (≥ 58 µs),
  22'639 mit drei Rechteck-Oszillatoren und Rauschen (≥ 71 µs). Angegeben: 75 µs (der schwere Fall plus Reserve).
- `tools/render.sh mops` (A4 Dreieck: 440,0 Hz; Presets C3/C4: Spitze 0,21 … 0,68, RMS −20 … −9 dBFS, Stier −15 dBFS).

## Noch zu prüfen

- Rechenzeit auf dem FM-1 (Wartezyklen fehlen im Emulator)
- Presets am Gerät nach Gehör abstimmen; Pegel gegenüber Stier und Mutter
- Kurven der Contours und des Glide gegen Aufnahmen des Originals

**Nachmessung 2026-12-13** (Messskript repariert: Töne auf ROLL gehalten, nach dem Boot-Logo): Grundeinstellung 23'009 Instruktionen pro Block, mindestens 72 µs (vorher gemessen: 58 µs). Angesetzt bleiben 75 µs.

## Stand 13.12.2026 (Mops 3)

- Drift aller drei Oszillatoren, jeder für sich (~1,8 Cent RMS, `plugins/common/mfm_drift.h`): das Schweben des Originals.
- Der Bass wird bei viel Emphasis dünner wie beim Original (Aufholverstärkung + k/8 statt + k/2).
- Offen: Haifischzahn- und breite Pulswelle, Sättigung in den Filterstufen.

## Stand 13.12.2026 (2): Genre-Presets

Neue Presets für die Genres, für die MuckeFM gemacht ist (Techno, Rumble, Acid, Dub, DnB/Jungle, Goa, Electro, House/Balearic,
Ambient), eigene Skizzen hinter den bisherigen. Jedes allein gespielt und gemessen (`tools/preset-audit.sh`), im Pegel der
bisherigen. Am Gerät nach Gehör nachstimmen.

## Stand 19.12.2026 (Mops 8): Knob-Glättung, genauere Ladder

- **Glättung:** CUT, EMPH und CONT laufen im DSP über einen Einpol pro Block (Zeitkonstante ~120 ms) zum gespeicherten Wert,
  statt mit jedem Encoder-Klick zu springen (~0,9 Halbtöne pro Klick bei CUT): Filterfahrten ohne Treppen, EMPH ohne Klicken.
  Jede neue Note (nicht ein Legato-Slide) nimmt die Werte sofort: ein geladener Sound, ein Song und ein Step-Lock klingen wie
  gespeichert. Ebenso springt ein Wert, der sich von einem Block zum nächsten um mehr als 24 bewegt (ein Step-Lock auch auf einem
  Slide, ein geladener Sound); kleinere Schritte gleiten: der Encoder bewegt ihn beschleunigt um bis zu 8 pro Klick (16, wenn
  zwei Klicks zusammenkommen), MIDI-CC um 1–2. Kleine Locks (bis 24) gleiten also auch, und eine aufgenommene Fahrt in kleinen
  Schritten klingt leicht geglättet. Gespeicherte Werte ändern sich nicht.
  Zustand im Speicher der Spur (`engine_t.mem`, `plugins/common/mfm_smooth.h`).
- **Ladder:** Die Stufen rechnen mit 8 Bit mehr unter dem Signal und runden (`plugins/common/mfm_ladder.h`). Vorher rundete jede
  Stufe ab: bei tiefem Cutoff ein Gleichanteil so gross wie der Ton selbst (CUT 0: je nach Lauf −2300 bis −2900 bei ebenso grossem Pegel) und ein
  Ausklang, der nach dem Abschalten des Mixers hängen blieb. Test: `tools/check/plugin_dsp.c` (in `tools/check-plugins.sh`).

## Stand 19.12.2026 (Mops 9): neue Nummer für den Installer

Der Code ist derselbe wie im Abschnitt davor (mit den Review-Korrekturen der Glättung). Die Testseite /dev hatte schon einen
früheren Stand unter Mops 8 ausgeliefert; ein FM-1, das jenen installiert hat, hätte den neuen mit gleicher Nummer als vorhanden
behalten. Darum eine Nummer höher.

## Stand 20.12.2026 (Mops 10): das Bild folgt jedem Regler

Im Bild über den Reglern verändert jetzt jeder Regler der Reihe etwas: Mixer hat einen Balken über jedem Regler (2, 3, N, M über LV2, LV3, NOIS, MOD; vorher 1, 2, 3, N, einen Platz daneben), Filter punktet, wie weit CONT den Filter öffnet, und nennt KTRK (KEY 1/3 …), Contour nennt GLID, Osc 3 zeigt DET3 als blasse zweite Welle und nennt DET2. Der Klang ist unverändert.
