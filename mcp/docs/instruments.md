# The instruments (their notes, in German)

## Mutter

Perkussions-Stimme im Stil eines halbmodularen Analog-Drum-Synths mit zwei VCOs und Ladder-Filter
(Vorbild: Moog DFAM). Fune-Engine-Plugin, nur Ganzzahl-Rechnung, läuft auf dem FM-1.
Der Name auf dem Gerät ist „Mutter“; fremde Marken stehen nicht im Plugin.

## Signalweg

VCO 1 (Dreieck/Rechteck) → lineare FM → VCO 2 (Dreieck/Rechteck), optional Hard Sync von VCO 2 auf VCO 1 →
Mixer (VCO 1, VCO 2, Rauschen) → Sättigung → 4-Pol-Ladder (LP oder HP, Resonanz als Rückkopplung; Rauschen moduliert
den Cutoff) → VCA. Oszillatoren und Filter laufen mit doppelter Abtastrate.

Drei Hüllkurven, bei jedem Trigger neu gestartet und unabhängig von der Notenlänge:
VCO-EG (Tonhöhe, Tiefe pro VCO), VCF-EG (Cutoff, Tiefe × Velocity), VCA-EG (Attack schnell/langsam, Decay).
Die Velocity skaliert ausserdem die Lautstärke (über Fune).

## Parameter

| Seite | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEL 1 Osc | FRQ1 | EG1 | FRQ2 | EG2 |
| SEL 2 Tone | VDCY (VCO-EG-Decay) | FM | SYNC | SEQP (Sequencer-Tonhöhe auf VCO 1+2 / aus / VCO 2) |
| SEL 3 Mix | WAVE | LV1 | LV2 | NOIS |
| SEL 4 Filter | CUT | RES | VEG | FDCY |
| SEL 5 Env | MODE (LP/HP) | NMOD | ATK (Fast/Slow) | ADCY |

Live-Modus (Makros): CUT, VEG, FM, ADCY.

## Stand Version 1

- Prüfung `tools/check-plugins.sh` (Fune `fune-plugin-check`): bestanden, keine Übersteuerung, kein DC, alle
  Extremwerte klingen.
- FM-1-Image `tools/build-kpl.sh`: 5'148 Bytes, kein eigener RAM.
- Rechenzeit `tools/measure-plugin.sh dfam`: rund 11'500 Instruktionen pro 32-Sample-Block, also etwa
  1,7 Retro-Stimmen, mindestens 36 µs von 120 µs pro Spur. 4× Mutter ≈ 33 % CPU0 (Emulator).

## Version 2 (nach dem Handbuch)

Velocity skaliert Höhe und Decay aller drei Hüllkurven; Decay 10 ms bis 10 s; Slow-Attack 100 ms; VCO-Bereich ±5 Oktaven;
Filter selbstoszillierend ab etwa 80 % Resonanz (Version 3).
Fakten, Quellen und das Messprotokoll für den echten DFAM: [REFERENZEN.md](REFERENZEN.md).

## Noch zu prüfen (gegen Aufnahmen eines echten Geräts)

- Kurvenform der Decays; wie stark die Velocity die Decay-Zeiten verkürzt (angenommen bis 3,7×)
- HP-Resonanz-Skalierung und Selbstoszillation erst ab ~1 kHz bei voller Resonanz
- EG-Tiefen (±60 Halbtöne), FM-Tiefe (bis 2×) und FM-Typ (linear oder exponentiell), VCF-EG (±8 Oktaven)
- Charakter von Sättigung und Resonanz im Ladder-Filter


## Seiten (MuckeFM)

Seit 0.8.5 liegen alle zwanzig Werte auf SEL, fünf Reihen (Osc, Tone, Mix, Filter, Env); EDIT hat Mutter keine. Auf dem FM-1 (der Rahmen) zeigt eine Karte über dem Bild alle fünf Reihen, das Bild folgt der Reihe in der Hand: die beiden VCOs, wie ihre Hüllkurve den Ton fallen lässt; der Fall der VCO-Hüllkurve; die Pegel; die Filterkurve; der Schlag des VCA. Auf anderen Bildschirmen das Oszilloskop über den Reglern. Songs, Presets und Step-Locks behalten ihre Werte (nach Namen gefunden); eigene MIDI-CCs von vor 0.8.5 neu zuweisen.

## Steps: 8 oder 16 (oder jede Länge)

Mutter spielt vom Sequencer der Spur: bis 16 Steps, jeder mit eigener Tonhöhe (SEQP) und Velocity, wie die zwei
Regler-Reihen des Vorbilds, nur doppelt so lang. **SEQ halten + untere Taste N** macht die Spur N Steps lang:
8 wie das Original, 16, oder 5, 7 … gegen die anderen Spuren (Demo-Set VIER MUETTER: 8/7/6/5).

## Stand 13.12.2026 (Mutter 9)

- Drift: beide VCOs wandern leicht, jeder für sich (~1,7 Cent RMS), wie analoge Oszillatoren (`plugins/common/mfm_drift.h`).
- Hard Sync bandbegrenzt (`sync_blep` des SDK), die Kantenglättung von VCO 2 mit dem durch FM bewegten Inkrement; die FM bleibt bei
  null stehen statt rückwärts zu laufen.
- Resonanz über den ganzen Cutoff gleich (`DFAM_KC`, wie bei Mops); im HP singt sie erst ab etwa 1 kHz (Handbuch).
- Der Bass wird bei steigender Resonanz dünner wie beim Original (die Aufholverstärkung von + k/2 auf + k/8 reduziert).
- Offen: Halbband-Filter statt Zwei-Sample-Mittel beim Heruntertakten, Sättigung pro Filterstufe.

## Stand 13.12.2026 (2): Genre-Presets

Neue Presets für die Genres, für die MuckeFM gemacht ist (Techno, Rumble, Acid, Dub, DnB/Jungle, Goa, Electro, House/Balearic,
Ambient), eigene Skizzen hinter den bisherigen. Jedes allein gespielt und gemessen (`tools/preset-audit.sh`), im Pegel der
bisherigen. Am Gerät nach Gehör nachstimmen.

## Stand 19.12.2026 (Mutter 14): Knob-Glättung, genauere Ladder

- **Glättung:** CUT, RES und VEG laufen im DSP über einen Einpol pro Block (~120 ms) zum gespeicherten Wert. Jeder Schlag nimmt
  die Werte sofort, Step-Locks und geladene Sounds klingen also wie gespeichert; geglättet wird nur innerhalb eines Schlags
  (lange Ausklänge, Drones); ein Sprung um mehr als 24 kommt auch dort sofort. Gespeicherte Werte ändern sich nicht
  (`plugins/common/mfm_smooth.h`).
- **Ladder:** Die Stufen rechnen mit 8 Bit mehr und runden (`plugins/common/mfm_ladder.h`). Vorher bei tiefem Cutoff ein
  Gleichanteil (CUT 0, ein VCO: −320 bei einem Pegel von 340) und kleine hängende Reste (~−80 dB) nach dem Abschalten des Mixers. Die Presets
  klingen gleich (±0,1 dB). Test: `tools/check/plugin_dsp.c`.
- **CPU:** auf fm1-emu (Seq Bass, gehaltene Tasten, Auswahl am Bildschirm geprüft) ~22,6 k Instruktionen pro Block, ≥ 71 µs, alt und
  neu gleich. Die deklarierten Kosten steigen darum von 45 auf 80 µs (Reserve: die Messung ist eine Untergrenze;
  die ~11,5 k von früher stammten von einem älteren Image).

## Stand 19.12.2026 (Mutter 15): neue Nummer für den Installer

Der Code ist derselbe wie im Abschnitt davor (mit den Review-Korrekturen der Glättung). Die Testseite /dev hatte schon einen
früheren Stand unter Mutter 14 ausgeliefert; ein FM-1, das jenen installiert hat, hätte den neuen mit gleicher Nummer als vorhanden
behalten. Darum eine Nummer höher.

## Stand 20.12.2026 (Mutter 16): das Bild folgt jedem Regler

Im Bild über den Reglern (FM-1, SEL) verändert jetzt jeder Regler der Reihe etwas: Mix hat einen Balken über jedem Regler (über WAVE die beiden Wellen von VCO 1 und 2, dann 1, 2, N; vorher lagen die Balken einen Platz daneben), Filter punktet, wie weit VEG den Filter öffnet, und nennt FDCY, Env zeigt die Filterhüllkurve gepunktet (VEG hoch, FDCY lang, NMOD zittrig) und VEG als Zahl, Tone nennt SEQP, wenn es nicht 1+2 ist. Der Klang ist unverändert.


## Stier

Monophone Bass-Stimme im Stil eines Bass-Pedal-Synthesizers der 1970er (Vorbild: Moog Taurus I, 1975).
Fune-Engine-Plugin, nur Ganzzahl-Rechnung, läuft auf dem FM-1. Der Name auf dem Gerät ist „Stier“ (id `stir`);
fremde Marken stehen nicht im Plugin.

## Signalweg

VCO 1 und VCO 2 (Sägezahn, wahlweise Rechteck) → VCO 2 im Intervall INTV und um BEAT Cent verstimmt → Balance →
Drive (weiche Sättigung, „verzerrter Sägezahn“) → 4-Pol-Ladder-Tiefpass (24 dB/Okt., EMPH als Rückkopplung, Keyboard-Tracking)
→ VCA. Oszillatoren und Filter laufen mit doppelter Abtastrate.

Zwei eigene Hüllkurven (Filter-Contour, Loudness-Contour), je Attack, Decay auf einen Sustain-Pegel, Release.
REL (der DECAY-Schalter) An: das Loslassen klingt mit der Decay-Zeit aus; Aus: in 8 ms.
Single Triggering: Eine Note, die kommt, während die letzte noch gehalten ist (`voice_t.legato`), startet keine Hüllkurve neu,
sie gleitet nur. GLID ist ein Portamento auf jede Note, solange die Stimme noch klingt (aus der Stille kein Gleiten).
Velocity: Das Original hat keine. VEL 0 nimmt die Velocity des Hosts heraus (Amp-Hook), VEL 127 lässt sie durch.

**Hüllkurven-Wahl:** Die Engine rechnet ihre Hüllkurven selbst (wie Mutter): Der Amp-Hook hält die Hüllkurve des Hosts offen,
solange eine Taste gehalten ist oder die Loudness-Contour klingt, und lässt die Stimme danach los. `.gate = 1`: Die ENV-Seiten
des Tracks werden nicht gebraucht. Die Cutoff-Modulation des Hosts (LFO → FLT) wirkt.

## Parameter

| Seite | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEL 1 Filter | CUT (20 Hz … 10 kHz) | EMPH | CAMT (bis +7 Okt.) | KTRK (Off/Half/Full) |
| SEL 2 Filt Env | FATK (1 ms … 4 s) | FDCY (10 ms … 10 s) | FSUS | REL (An/Aus) |
| SEL 3 VCO | OCT (−3 … +1 Okt.) | INTV (VCO 2, ±12 HT) | BEAT (0 … 50 ct) | BAL (VCO 1 … beide … VCO 2) |
| EDIT 1 Drive | WAVE (Saw / S+Q / Sqr) | DRV | GLID (5 ms … 1,5 s, 0 aus) | LVL |
| EDIT 2 Amp Env | LATK | LDCY | LSUS | VEL |

Live-Modus (Makros): CUT, EMPH, CAMT, GLID.

Factory-Presets: „Stier“ (der namensgebende Preset des Originals: kräftiges Brüllen, das bei gehaltenem Pedal zu einem runden
Schnurren abklingt), „Tuba“, „Bass“ (gezupft, schneller Decay), „Posaune“ und „Variabel“ (die Grundeinstellung).

## Was belegt ist, was angenommen

Belegt (mehrere Quellen übereinstimmend):
- 13 Pedale, monophon, zwei Oszillatoren, 24-dB-Ladder-Tiefpass mit Cutoff, Emphasis und Contour (Amount, Attack, Decay).
- Drei feste Presets und ein variabler Klang; die Presets heissen in den Quellen **Bass, Tuba und Taurus**.
- Regler für Oszillator-Balance und BEAT (Verstimmung); Schalter GLIDE, DECAY (Release an/aus) und OCTAVE (eine Oktave höher).
- Keyboard-Tracking des Filters (Wikipedia).

Annahmen:
- Wellenform: Wikipedia nennt nur einen „verzerrten Sägezahn“, vintagesynth.com „Rechteck und Sägezahn“. Hier: Sägezahn,
  Rechteck wählbar; die Verzerrung als DRV.
- Sustain: Die Quellen nennen für den VCA „Attack + Decay + Sustain“, aber nicht, ob Sustain ein Schalter oder ein Pegel ist.
  Hier ein Pegel je Contour (0 und 127 decken beide Schalterstellungen ab).
- „Trombone“ und „Bass Guitar“ als Preset-Namen fanden wir nicht belegt; „Posaune“ ist zusätzlich, „Bass“ steht für den
  gezupften Bass. Die Einstellungen aller Presets sind nach Gehör geschätzt, nicht nachgemessen.
- Alle Zeiten und Bereiche (Attack 1 ms … 4 s, Decay 10 ms … 10 s, Glide bis 1,5 s, Cutoff bis 10 kHz, Contour bis +7 Okt.,
  BEAT bis 50 ct, VCO-2-Intervall, Single Triggering) sind Annahmen nach Minimoog-Art.
- Lautstärke-Pedal und Cutoff-Pedal des Originals: hier LVL und CUT (CUT ist Makro K1).

Quellen:
- Wikipedia, „Moog Taurus“: https://en.wikipedia.org/wiki/Moog_Taurus
- Sound On Sound, „Moog Taurus“ (Test): https://www.soundonsound.com/reviews/moog-taurus
- Vintage Synth Explorer, „Moog Taurus I“: https://www.vintagesynth.com/moog/taurus-i
- Das Owner's/Service Manual (Modell 205A) ist verzeichnet (manualslib, lost-manuals.com), aber nicht eingesehen.

## Stand Version 1

- Prüfung `tools/check-plugins.sh taurus`: bestanden, 0 Fehler, 0 Warnungen; alle Noten gehalten: Spitze 0,24,
  RMS −20,6 dBFS (Dauerton, daher höher als Mutters perkussives −30 dBFS); kein DC, keine Übersteuerung.
- FM-1-Image `tools/build-kpl.sh taurus`: 7'400 Bytes, kein eigener RAM.
- Rechenzeit: noch nicht gemessen; angegeben 45 µs (geschätzt nach Mutter, gleicher Aufbau ohne Rauschen und FM).

## Noch zu prüfen

- Rechenzeit auf dem FM-1 (`tools/measure-plugin.sh taurus`)
- Owner's Manual: echte Bereiche, Sustain-Schalter, Wellenform, Preset-Einstellungen
- Selbstoszillation bei EMPH-Maximum (nicht ohne Eingang gemessen), Basseinbruch bei hoher Resonanz


## Seiten (MuckeFM)

Seit 0.8.5 (der Rahmen des FM-1): ein Bild der Reihe in der Hand, rechts die Signalkette als kleine Symbole (die Stufe in der Hand in der Spurfarbe), unten links das Preset, unten rechts der Name der Stufe mit Punkten für die Reihen (gefüllt: die Reihe in der Hand) (SEL: Filter, Filt Env, VCO; EDIT: Drive, Amp Env), unten K1–K4. Das Bild: die Filterkurve, die Hüllkurven, die beiden VCOs, die Welle in der Sättigung. Auf anderen Bildschirmen das Oszilloskop über den Reglern. Songs, Presets und Step-Locks behalten ihre Werte (nach Namen gefunden); eigene MIDI-CCs von vor 0.8.5 neu zuweisen.

## Stand 13.12.2026 (Stier 4)

- Drift beider VCOs (~1,8 Cent RMS, `plugins/common/mfm_drift.h`), Resonanz über den ganzen Cutoff gleich (`TAU_KC`), der Bass wird
  bei viel Emphasis dünner wie beim Original (Aufholverstärkung + k/8 statt + k/2).
- Offen: Abgleich mit dem Service-Manual (Wellenformen, Zeiten), Halbband-Filter, Sättigung pro Stufe.

## Stand 13.12.2026 (2): Genre-Presets

Neue Presets für die Genres, für die MuckeFM gemacht ist (Techno, Rumble, Acid, Dub, DnB/Jungle, Goa, Electro, House/Balearic,
Ambient), eigene Skizzen hinter den bisherigen. Jedes allein gespielt und gemessen (`tools/preset-audit.sh`), im Pegel der
bisherigen. Am Gerät nach Gehör nachstimmen.

## Stand 19.12.2026 (Stier 9): Knob-Glättung, genauere Ladder

- **Glättung:** CUT, EMPH und CAMT laufen im DSP über einen Einpol pro Block (~120 ms) zum gespeicherten Wert, statt pro Klick zu
  springen. Jede neue Note (nicht ein Legato-Slide) nimmt die Werte sofort (geladener Sound, Song, Step-Lock wie gespeichert),
  ebenso ein Sprung um mehr als 24 von einem Block zum nächsten (Step-Lock auch auf einem Slide). Kleinere Schritte gleiten:
  der Encoder (beschleunigt bis 8 pro Klick, 16 bei zwei Klicks zusammen), MIDI-CC, kleine Locks; eine aufgenommene Fahrt in
  kleinen Schritten klingt leicht geglättet.
  Gespeicherte Werte ändern sich nicht (`plugins/common/mfm_smooth.h`).
- **Ladder:** Die Stufen rechnen mit 8 Bit mehr und runden (`plugins/common/mfm_ladder.h`). Vorher erzeugte das Abrunden bei
  tiefem Cutoff einen Gleichanteil, der grösser war als der Ton (bis CUT ~25 bei einer tiefen Note fast nur Gleichanteil), am
  Ausgang als Wummern bei jedem Ein- und Ausschwingen. Am meisten betroffen: «Jungle Sub» (1 dB leiser, Spitze −4,6 dB; LVL dafür
  120 → 127, sauberer Sub), «Dub Sub» −0,2 dB; alle anderen Presets ±0,1 dB. Test: `tools/check/plugin_dsp.c`.

## Stand 19.12.2026 (Stier 10): neue Nummer für den Installer

Der Code ist derselbe wie im Abschnitt davor (mit den Review-Korrekturen der Glättung). Die Testseite /dev hatte schon einen
früheren Stand unter Stier 9 ausgeliefert; ein FM-1, das jenen installiert hat, hätte den neuen mit gleicher Nummer als vorhanden
behalten. Darum eine Nummer höher.

## Stand 20.12.2026 (Stier 11): das Bild folgt jedem Regler

Im Bild über den Reglern verändert jetzt jeder Regler der Reihe etwas: Filter punktet, wie weit CAMT den Filter öffnet, und nennt KTRK (KEY HALF, KEY FULL), VCO zeichnet OCT als Zahl der Zyklen und BEAT als blasse zweite Welle, Drive zeigt LVL als Höhe der Welle und nennt GLID, Amp Env nennt VEL. Der Klang ist unverändert.


## Kiesel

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


## Mops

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


## Nebel

Polyphone Flächen-Engine („Pad“): String-Maschine und Ensemble-Pad nach Art der String-Maschinen der späten 70er und der
Polysynth-Flächen jener Zeit, für Akkorde in Techno und Ambient. Eigener Entwurf, eigener Code (kein GPL-Code), eigener Name
(id `nebl`); fremde Marken stehen nicht im Plugin. Fune-Engine-Plugin, nur Ganzzahl-Rechnung, keine Division im DSP, läuft auf
dem FM-1.

## Signalweg

**Je Stimme** (bei der Abtastrate des Hosts, 44,1 kHz):

OSC 1: Sägezahn (polyBLEP an der Kante) in der Lage OCT (16', 8', 4'); daraus SUB, ein Rechteck eine Oktave tiefer, aus den
Nulldurchgängen von OSC 1 heruntergeteilt (wie bei den Teiler-Orgeln; es teilt sich die Kantenkorrektur mit OSC 1) →
OSC 2: Sägezahn oder Puls (WAV2) im Intervall INTV (−12, 0, +7, +12 Halbtöne) zu OSC 1; die Pulsbreite wandert mit einem
langsamen LFO der Stimme (~0,5 Hz, je Stimme etwas anders; Tiefe PWM, dazu die SHP-Modulation des Hosts) →
DTUN zieht OSC 1 und OSC 2 auseinander (je die halben Cent, gegenläufig), DRFT lässt jede Stimme langsam zufällig wandern
(wie die Stimmung alter Teiler und VCOs) →
Mixer (OSC 1 fest, LV2, SUB) → zwei Einpol-Tiefpässe (12 dB/Okt., ohne Resonanz: die weiche Höhe einer String-Maschine),
Cutoff aus BRIT, Keyboard-Tracking (KTRK, Bezug C4), Filter-Hüllkurve × FENV und Cutoff-Modulation des Hosts (LFO → FLT),
über jeden Block gerampt → VCA (die Lautstärke-Hüllkurve; die Velocity, so weit VEL sie lässt) → Summe der Spur.

**Einmal je Spur** (Post-Stufe des SDK, Interface 1.5; die Verzögerung im Part-Speicher des Hosts):

LOW (Einpol-Hochpass, Tiefen-Schnitt) → **ENSEMBLE**: eine Verzögerungsleitung von 512 Samples (11,6 ms), drei Abgriffe, jeder
von einem langsamen (~0,6 Hz) und einem schnellen Sinus (~5,8 Hz) moduliert, die drei um ein Drittel Periode versetzt.
MODE I: nur der langsame (weicher Chorus), II: beide (das klassische Streicher-Ensemble), III: beide, tiefer. RATE skaliert
beide Raten (× 0,33 … 3), ENS den Nass-Anteil und die Tiefe (0: trocken). Mono (die Spur ist in Fune mono, die Post-Stufe auch).
Nach der letzten Stimme klingt die Stufe 20 Blöcke nach (länger als die Leitung), dann ruht sie.

**Hüllkurven-Wahl:** Lautstärke und Filter haben je eine eigene Hüllkurve, beide einmal je Block im Amp-Hook gerechnet:
- **Lautstärke:** ATK DCY SUS REL auf SEL (eigene Parameter, damit ATK und REL Live-Makros sein können). Attack wie ein
  RC-Glied, das auf 1,3 lädt und bei 1,0 abgeschnitten wird (2 ms … 12 s), Decay auf SUS 5 ms … 20 s, Release 8 ms … 25 s
  (Zeiten bis −60 dB). Der Amp-Hook hält die Hüllkurve des Hosts offen, solange die Stimme klingt (wie bei Mops), und gibt
  die Kurve zurück: ENV DEST des Tracks (Pitch, Filter) folgt damit dieser Kurve.
- **Filter:** die ENV-1-Seite des Tracks (A D S R), mit den Kurven des Hosts gerechnet (linearer Attack, exponentieller
  Decay und Release), Tiefe FENV (bis +5 Okt.). ENV 1 ist bei Nebel also die Filter-Hüllkurve, nicht die Lautstärke.

Ein neuer Anschlag auf einer klingenden Stimme startet beide Hüllkurven von ihrem aktuellen Stand neu (kein Klick).
Oszillator-Phasen laufen frei und starten je Stimme anders (kein Kammfilter-Einschwingen).

## Parameter

| Seite | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEL 1 Filter | BRIT (120 Hz … 15 kHz) | LOW (aus, 20 … 800 Hz) | FENV (ENV 1 → Cutoff, bis +5 Okt.) | KTRK |
| SEL 2 Env | ATK (2 ms … 12 s) | DCY (5 ms … 20 s) | SUS | REL (8 ms … 25 s) |
| SEL 3 Ensemble | ENS (Ensemble: Anteil, Tiefe) | RATE (× 0,33 … 3) | MODE (I / II / III) | VEL (Velocity-Anteil) |
| EDIT 1 Osc | OCT (16' / 8' / 4') | WAV2 (Saw / Puls) | INTV (−12 / 0 / +7 / +12) | DTUN (0 … 50 ct) |
| EDIT 2 Mix | LV2 (Pegel OSC 2) | SUB (Pegel Sub-Oktave) | PWM (Pulsbreiten-LFO) | DRFT (Drift) |
| ENV 1 | A (Filter-Attack) | D (Filter-Decay) | S (Filter-Sustain) | R (Filter-Release) |

Seit 0.8.5 (der Rahmen des FM-1) ein Bild der Reihe in der Hand, rechts die Signalkette als kleine Symbole (die Stufe in der Hand in der Spurfarbe), unten links das Preset, unten rechts der Name der Stufe mit Punkten für die Reihen (gefüllt: die Reihe in der Hand) (SEL: Filter, Env, Ensemble; EDIT: Osc, Mix), unten K1–K4: das Filterband (LOW, BRIT), die Hüllkurve, die drei Stimmen des Ensembles, die Oszillatoren, OSC 2 / Sub / Drift so laut wie gestellt. Auf anderen Bildschirmen das Oszilloskop über den Reglern (wie Mutter). Songs, Presets und Step-Locks behalten ihre Werte (nach Namen gefunden); eigene MIDI-CCs von vor 0.8.5 neu zuweisen.

**Live-Modus (Makros K1 … K4):** BRIT, ENS, ATK, REL.

**Factory-Presets** (eigene Namen; A D S R darin = Filter-Hüllkurve):
„Nebelbank“ (die Grundeinstellung: zwei Sägezähne, Sub, Ensemble II), „Saiten“ (Streicher, OSC 2 eine Oktave höher, viel
Ensemble), „Glas“ (heller Puls mit PWM, Oktave darüber, Ensemble I), „Kathedrale“ (Quinte, Sub, sehr langsam, Ensemble III),
„Dunkel“ (Oktave darunter, viel Sub, dunkel), „Morgen“ (Filter öffnet sich langsam über ENV 1), „Stich“ (kurzer Akkord-Stab
für Techno: schneller Attack, Decay auf mittleren Sustain) und „Schwebe“ (PWM-Fläche aus 16' und 8').

## Stand Version 1

- Prüfung `tools/check-plugins.sh nebel`: bestanden, 0 Fehler, 1 Warnung (`pitch.a4`: die Nulldurchgänge zählen bei zwei
  verstimmten Sägezähnen, Sub und Ensemble die Obertöne mit; mit nur OSC 1, dunkel und ohne Ensemble misst `tools/render.sh`
  439,9 Hz). Alle Noten gehalten: Spitze 0,07, RMS −35,3 dBFS (die Prüf-Noten sind kurz gegen den langsamen Attack der
  Grundeinstellung); kein DC, keine Übersteuerung, alle 40 Extremwerte klingen.
- FM-1-Image `tools/build-kpl.sh nebel`: 11'744 Bytes (3 Sektoren), 8 Bytes RAM (der Drift-Rauschgenerator, der Host-Zeiger);
  das Ensemble (1052 Bytes) liegt im Part-Speicher des Hosts. Im Disassembly: keine Division, keine Gleitkomma- oder
  64-Bit-Bibliotheksaufrufe (der einzige `call` ist `part_mem` des Hosts).
- Rechenzeit (fm1-emu, `measure/nebel.txt`; Untergrenzen, der Emulator kennt keine Wartezyklen). Akkorde auf der ROLL-Seite
  gehalten (die unteren Tasten schalten bei MuckeFM sonst Steps, siehe dort):

  | gehaltene Noten | Grundeinstellung | schwer (Puls, PWM, SUB, ENS 127, MODE III, LOW) |
  | --- | --- | --- |
  | 1 | 13'035 Instr./Block, ≥ 41 µs | 13'721, ≥ 43 µs |
  | 4 | 23'669, ≥ 74 µs | 26'070, ≥ 81 µs |
  | 6 | 30'700, ≥ 96 µs | 34'302, ≥ 107 µs |

  Je Stimme ~3,5 k Instruktionen (schwer ~4,1 k), das Ensemble ~3,1 k je Block und Spur. **Alle sechs Stimmen des FM-1**
  passen ins Budget von 120 µs je Spur; angegeben: 19 µs je Stimme (6 × 19 = 114 µs, der schwere Fall). Keine Begrenzung über
  `KPluginExt.voices`; bei Überlast greift der Lastwächter des FM-1.
- `tools/render.sh nebel` (4-Ton-Akkord Cmaj7, Velocity 100, Grundeinstellung): C3 Spitze 0,61, RMS −16,1 dBFS; C4 Spitze
  0,60, RMS −16,5 dBFS (ohne Ensemble −15,3 dBFS); sechs Töne mit Velocity 127: Spitze 0,55, RMS −16,3 dBFS. Ein Ton C4:
  RMS −22,9 dBFS (Mops −23,0). Presets C3/C4: Spitze 0,31 … 0,72, RMS −23,4 („Stich“, Sustain tiefer) … −16,2 dBFS; nirgends
  Übersteuerung. ATK 127: 90 % nach 10,6 s; REL 127: −60 dB nach 24,1 s; A4 = 439,9 Hz.

## Grenzen

- **Mono:** Die Post-Stufe des SDK bekommt die Summe der Spur mono; ein Stereo-Ensemble (die Abgriffe links/rechts verteilt)
  ist ohne Erweiterung des SDK nicht möglich.
- Kein Resonanz-Regler: das Filter ist ein sanfter 12-dB-Tiefpass ohne Rückkopplung (Absicht, String-Maschinen hatten keinen).
- Die Velocity-Kompensation (VEL < 127) rechnet in `render`; die Velocity des Hosts bleibt in `m->amp*`.
- ENV 1 ist die Filter-Hüllkurve; wer die Lautstärke über die ENV-1-Seite erwartet, findet sie auf SEL, Reihe 2 (Env).
- Die Taps lesen linear interpoliert; bei sehr hohen Tönen und RATE weit oben dämpft das die Höhen des Nass-Signals leicht.
- Zeiten, Raten und Tiefen des Ensembles sind eigene Wahl nach Gehör und veröffentlichten Beschreibungen solcher Ensembles,
  nicht nachgemessen an einem Original.

## Noch zu prüfen

- Rechenzeit auf dem FM-1 selbst (fm1-emu zählt Instruktionen, keine Wartezyklen)
- Presets am Gerät nach Gehör abstimmen; Pegel gegenüber Mops, Stier und Mutter im Mix
- Verhalten mit dem Lastwächter des FM-1 (`K_SYS_VOICES` 16 für alle Spuren zusammen)

## Tabellen

`tools/gen_nebel_tables.py` schreibt `nebel_tables.h` (Hüllkurven-Koeffizienten, Filter-Koeffizienten, polyBLEP-Kehrwerte,
Velocity-Kehrwerte, Ensemble-Raten, LOW-Koeffizienten).

## Stand 13.12.2026 (Nebel 3)

- Ensemble: die Verzögerungsleitungen schneiden die Höhen (~9 kHz, ein Pol) wie Eimerketten-Leitungen; ENS ganz auf: fast nur noch
  das verzögerte Signal (ein Achtel trocken).

## Stand 13.12.2026 (2): Genre-Presets

Neue Presets für die Genres, für die MuckeFM gemacht ist (Techno, Rumble, Acid, Dub, DnB/Jungle, Goa, Electro, House/Balearic,
Ambient), eigene Skizzen hinter den bisherigen. Jedes allein gespielt und gemessen (`tools/preset-audit.sh`), im Pegel der
bisherigen. Am Gerät nach Gehör nachstimmen.

## Stand 19.12.2026 (Nebel 8): Knob-Glättung

- BRIT und LOW laufen im DSP über einen Einpol pro Block (~120 ms) zum gespeicherten Wert, einmal pro Spur (nicht pro Stimme;
  BRIT im `block`-Hook, LOW in der Post-Stufe), zwischen den Tabellenpunkten interpoliert: Filterfahrten auf dem Pad ohne
  Treppen. Jede neue Note nimmt die Werte sofort (geladener Sound, Song, Step-Lock wie gespeichert), ebenso ein Sprung um mehr
  als 24 zwischen zwei Blöcken (kleinere, auch eine aufgenommene Fahrt, gleiten). Weil die Werte pro Spur gelten, springen sie auch für die klingenden Stimmen, wenn während einer
  Knob-Fahrt eine neue Stimme einsetzt (ein Pad, auf dem man spielt, folgt dann in kleinen Schritten). Gespeicherte Werte ändern
  sich nicht. Der Zustand liegt im Speicher der Spur (`Part`). Nebel hat keine Ladder, die Rundungskorrektur betrifft es nicht.
  Test: `tools/check/plugin_dsp.c`.

## Stand 19.12.2026 (Nebel 9): neue Nummer für den Installer

Der Code ist derselbe wie im Abschnitt davor (mit den Review-Korrekturen der Glättung). Die Testseite /dev hatte schon einen
früheren Stand unter Nebel 8 ausgeliefert; ein FM-1, das jenen installiert hat, hätte den neuen mit gleicher Nummer als vorhanden
behalten. Darum eine Nummer höher.

## Stand 20.12.2026 (Nebel 10): das Bild folgt jedem Regler

Im Bild über den Reglern verändert jetzt jeder Regler der Reihe etwas: Filter punktet, wie weit FENV den Filter öffnet, und nennt KTRK, Ensemble nennt VEL, Osc zeigt DTUN als blasse zweite Welle. Der Klang ist unverändert.
