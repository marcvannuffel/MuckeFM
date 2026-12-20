# Nebel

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
| SEL 1 Filter | BRIT (120 Hz … 15 kHz) | KTRK | FENV (ENV 1 → Cutoff, bis +5 Okt.) | LOW (aus, 20 … 800 Hz) |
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
