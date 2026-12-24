# Mutter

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
