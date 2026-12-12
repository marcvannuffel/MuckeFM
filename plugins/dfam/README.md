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
| SOUND 1 | SEQP (Sequencer-Tonhöhe auf VCO 1+2 / aus / VCO 2) | VDCY (VCO-EG-Decay) | FRQ1 | EG1 |
| SOUND 2 | FRQ2 | EG2 | FM | SYNC |
| SOUND 3 | WAVE | LV1 | LV2 | NOIS |
| EDIT 1 | CUT | RES | MODE (LP/HP) | VEG |
| EDIT 2 | FDCY | NMOD | ATK (Fast/Slow) | ADCY |

Live-Modus (Makros): CUT, VEG, FM, ADCY.

## Stand Version 1

- Prüfung `tools/check-plugins.sh` (Fune `fune-plugin-check`): bestanden, keine Übersteuerung, kein DC, alle
  Extremwerte klingen.
- FM-1-Image `tools/build-kpl.sh`: 5'148 Bytes, kein eigener RAM.
- Rechenzeit `tools/measure-plugin.sh dfam`: rund 11'500 Instruktionen pro 32-Sample-Block, also etwa
  1,7 Retro-Stimmen, mindestens 36 µs von 120 µs pro Spur. 4× Mutter ≈ 33 % CPU0 (Emulator).

## Noch zu prüfen (gegen Aufnahmen eines echten Geräts)

- Decay-Bereiche (angenommen 5 ms bis 10 s auf −60 dB), langsamer Attack (angenommen 60 ms)
- Bereiche von FRQ (±48 Halbtöne), EG-Tiefen (±60 Halbtöne), FM-Tiefe (bis 2×), Cutoff (20 Hz–20 kHz), VCF-EG (±8 Oktaven)
- Richtung des Hard Sync und das Verhalten der FM (linear, durch null)
- Wohin die Velocity im Original wirkt (hier: VCF-EG-Tiefe und Lautstärke)
- Charakter von Sättigung und Resonanz im Ladder-Filter
- Ein eigener 8-Step-Sequencer braucht Tempo und Takt vom Host (Fune-Erweiterung, Konzept Phase 3)
