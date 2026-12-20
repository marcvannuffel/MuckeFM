# Stier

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
