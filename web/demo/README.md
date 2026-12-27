# LICHT – der erste Song des Installers (14.12.2026)

Melodischer Techno, D-Moll, 124 BPM, eigene Komposition nach der Art des Genres, ohne Zitat; nur unsere Instrumente.
Erzeugt mit `tools/make-demo.sh` (`tools/demo/melodic_demo.c`). `licht.mp3`: der ganze Song (93 Takte), durch Funes Mix gerendert.

| Spur | Engine | Rolle |
|---|---|---|
| 1 | Kiesel | Drums: Kick auf B2 (der synthetische, tief und satt), Clap auf 2 und 4, dunkle Hats; A Start, B voll (Double Kick jeden 4. Takt), C Build, D Roller (Double Kick jeden 2. Takt) |
| 2 | Stier | Fat Saw eine Oktave tief: A/B Offbeat auf Dm–B / F–C, C rollende Sechzehntel, D Rumble auf D1 (dunkel, lang) |
| 3 | Mops | Sunset: A/B die Melodie, C die Acid-Linie (Filter per Locks) |
| 4 | Nebel | Deep Chord, dumpf; C/D dieselben Akkorde hell (Locks) |

Ablauf: Start, Groove, Melodie, Rumble, Roller, Acid, Break, Build mit Hochpass-Fade, ein Takt Stottern, Drop, Peak, Outro.
Die Szenen tragen Live-FX (Firmware ab 14.12.2026): Duck auf Rumble, Roller, Acid und Drop, High als Fade im Build, Roll + High im Takt vor dem Drop.

# ROST – der zweite Song (16.12.2026)

Langsam, düster, staubig: F-Moll, 74 BPM, Swing 22, eigene Komposition in der Stimmung des Genres, ohne Zitat; nur unsere Instrumente.
Erzeugt mit `tools/make-demo.sh` (`tools/demo/rost_demo.c`). `rost.mp3`: der ganze Song (47 Takte), durch Funes Mix gerendert.
Das Knistern ist der NOISE-Insert auf der Spur von Mops. Level-Locks auf allen 64 Steps heben die Spur nur an, wo die Stimme singt
oder das Knistern allein steht; im Beat liegt sie weit hinten.

# BRECHER – Drum and Bass (16.12.2026)

E-Moll, 174 BPM, ohne Swing, eigene Komposition nach der Art des Genres, ohne Zitat; nur unsere Instrumente.
Erzeugt mit `tools/make-demo.sh` (`tools/demo/dnb_demo.c`). `brecher.mp3`: der ganze Song (80 Takte), durch Funes Mix gerendert.
Der Bass (Stier) spricht über Filter-Locks pro Step; zwei Aufbauten mit Hochpass, der letzte Takt ein Roll, zwei Drops.

# SPIRALE – modularer Goa (16.12.2026)

E (phrygisch mit grosser Terz), 142 BPM, eigene Komposition nach der Art des Genres, ohne Zitat; nur unsere Instrumente.
Erzeugt mit `tools/make-demo.sh` (`tools/demo/goa_demo.c`). `spirale.mp3`: der ganze Song (97 Takte), durch Funes Mix gerendert.
Stier rollt zwischen den Kicks, Mutter spielt 12 Steps gegen 16 (alle drei Takte wieder zusammen), Mops die Linie mit Filter-Locks.

# BETON – vierte Fassung, neu geschrieben (16.12.2026)

Harter Industrial Techno, F, 146 BPM, eigene Komposition nach der Art des Genres, ohne Zitat; nur unsere Instrumente. Erzeugt mit
`tools/make-demo.sh` (`tools/demo/hard_demo.c`). `mucke-hard.mp3`: der ganze Song (92 Takte). Kiesel: verzerrter Kick mit langem Schwanz,
Rides und Hats als Wand; Stier: das Grollen läuft durch, Duck in den Szenen drückt es bei jedem Kick weg; Mops: eine Resonanz auf einem Ton;
Mutter: Metall in Sechzehnteln, an- und abschwellend. Die älteren Fassungen stehen unten.

# MUCKE ACID – das Demo-Set

Eigene Komposition für MuckeFM (keine Linie, kein Riff und kein Sample von einer Platte), A-Moll, 128 BPM, leichter Swing.
Erzeugt mit `tools/make-demo.sh` über Funes eigene Funktionen und mit `k_song_save` gespeichert – die Datei ist genau das, was
das FM-1 liest (rund 1,1 KB, ein Song-Slot fasst 3584 Bytes).

| Spur | Engine | Rolle |
|---|---|---|
| 1 | Kiesel | Drums: A Intro (Kick, Hats), B voll, C Break, D Fill |
| 2 | Mops | die Acid-Linie auf dem Ladder-Filter (Resonanz hoch, kurze Kontur), Slides gleiten; Pattern B trägt einen aufgenommenen Cutoff-Sweep (16 Motion-Locks) |
| 3 | Mutter | 8-Step-Perkussion (die Spur ist 8 Steps lang gegen 16) |
| 4 | Stier | Sub-Bass |

Szenen und Kette (läuft in Schleife): Intro 4 Takte → A 8 → A' 4 → B (Sweep) 8 → Fill 1 → Break 4 → Fill 1 → B 8 → A 4 → Fill 1.

`mucke-acid.mp3`: die ersten 25 Takte, gerendert durch Funes Mix am Desktop (Intro, A, A', B mit Sweep).
Für das Gerät nötig: Kiesel, Mops, Mutter, Stier – alles MuckeFM-Instrumente (Installer, Schritt 2). (Bis 2026-12-13 lag die Linie auf Funes Acid-Plugin.)
Zweite Fassung (14.12.2026): die Genre-Presets (Mops *Acid Line*, Mutter *Rim*, Stier *Dub Sub*), jede Drum-Lane mit eigenen
Werten (Kick ~55 Hz kurz und gedrückt, Clap statt Snare, helle kurze Hats mit Akzenten), ein langsamer LFO auf dem Filter der
Linie neben dem aufgenommenen Sweep, die Linie im Raum und im Echo, die Kick vorn.


# VIER MUETTER – zweite Fassung, neu geschrieben (16.12.2026)

Vier Freunde mit Djemben am See, 112 BPM, Swing 26, eigene Komposition, ohne Zitat. Viermal Mutter: DUNDUN (tief, offen ausklingend oder
abgedämpft, über ADCY-Locks), DJEMBE 1 und 2 (Bass, Tone, Slap; Nummer 2 mit 12 Steps gegen 16) und SOLO (Steps mit Zufall, Wirbel).
Erzeugt mit `tools/make-demo.sh` (`tools/demo/mutter_demo.c`), `vier-muetter.mp3`: der ganze Song (76 Takte).

# VIER MUETTER – das zweite Demo-Set (erste Fassung, nicht mehr in den Dateien)

Viermal dieselbe Engine (Mutter) als Perkussions-Stück in D-Moll, 118 BPM: KICK, SNARE, METALL, BASS. Jede Spur ist anders lang
(8, 7, 6, 5 Steps), die vier laufen gegeneinander und treffen sich erst nach 840 Steps wieder. Zeigt: jede Engine mehrfach,
Spurlängen, Kanalzug auf jeder Spur. `vier-muetter.krs` (683 Bytes), Hörprobe `vier-muetter.mp3`.


# BETON (MUCKE HARD) – frühere Fassungen, nicht mehr in den Dateien (bis 14.12.2026 der erste Song des Installers)

Dunkler Rumble-Techno, G-Moll, 143 BPM, nur unsere Instrumente. Mutter ist die ganze Drum-Maschine wie ein DFAM in so einem Set:
Kick auf den Vierteln, dazwischen gestimmte Percussion, Tonhöhe und Velocity pro Step (leiser = kürzere Hüllkurven). Stier rollt
das Rumble in den Sechzehnteln nach jeder Kick, Mops spielt eine Acid-Linie (ein Sägezahn, viel Resonanz, kurze Kontur, Slides),
deren Filter ein langsamer LFO über die Takte öffnet, Nebel eine dunkle Fläche in Intro und Breaks. Eigene Komposition nach der
Dynamik des Genres (dunkel, der Sub immer da, kaum Höhen, Breaks ohne Kick), ohne Zitat. Szenen: Intro, Kick + Rumble, Acid, Main,
Break, Build, Main 2, Outro; die Kette läuft im Kreis (76 Takte).
Die Kick (zweite Fassung, 13.12.2026) tief und lang: Mutter fällt von 160 auf ~45 Hz (FRQ1 −5, die Percussion dafür eine Quinte
höher geschrieben), klingt etwa ein Drittel eines Schlags aus und liegt im Mix ~8 dB über dem Rumble (Mutter und Stier auf 100).

# NACHTZUG (MUCKE TECHNO) – das dritte Demo-Set

Eigene Komposition, F-Moll, 130 BPM, nur mit MuckeFMs eigenen Instrumenten – läuft also, sobald der Installer (Schritt 2) sie
draufgespielt hat. (Bis Dezember 2026 der erste Song des Installers.) Erzeugt mit `tools/make-demo.sh` (`tools/demo/techno_demo.c`).

| Spur | Engine | Rolle |
|---|---|---|
| 1 | Kiesel | Drums: A Groove, B voll, C Break (ohne Kick), D Build (Snare-Roll) |
| 2 | Stier | Rolling Bass (die drei Sechzehntel nach jeder Kick); C lange Töne, D steigt |
| 3 | Mutter | METALL: 7 Steps gegen die 16 |
| 4 | Nebel | Pad: Fm – Db, im Break offen |

Ablauf: Intro, Groove, Main, Break, Build, Main, Groove; die Längen der dritten Fassung stehen unten.
Zweite Fassung (14.12.2026): Stier *Goa Roll*, Mutter *Metal*, Nebel *Weite*; jede Drum-Lane mit eigenen Werten (Kick ~52 Hz
gedrückt, Clap auf 2 und 4, Hats mit Akzenten auf den Offbeats und ab und zu einem ausgelassenen Schlag); langsame LFOs auf der
Fläche und dem Metall, Metall und Fläche im Raum und im Echo, die Kick vorn, der Bass ~8 dB darunter.

## Dritte Fassungen (14.12.2026): Nachtzug und Beton

- **Nachtzug:** Kick auf Kiesels B2 (der synthetische, tief und satt; BD nur noch der Ghost-Kick), Hats und Rim dunkler,
  Stier *Fat Saw* kurz gezupft als Roll, Metall und Fläche etwas lauter. Szenen-FX: Duck in Groove und Main, der Build 4 Takte
  mit Hochpass-Fade, danach ein Takt Stottern (Roll + High). 57 Takte, `mucke-techno.mp3` der ganze Song.
- **Beton:** Mutter *Hard Kick* (FRQ1 0, die Percussion wie geschrieben), Stier *Fat Saw* als Rumble, Intro 2 Takte, der Mix neu
  (die Drums vorn bei −12,5 dB statt −9, das Rumble ~6 dB darunter, Acid und Fläche hörbar). Szenen-FX: Duck auf Kick + Rumble,
  Main und Main 2, Fade im Build, ein Takt Stottern vor Main 2. 79 Takte (ersetzt durch die vierte Fassung, oben).

## Keller und Rauch (27.12.2026)

- **Keller:** Techno, e-Moll, 125 BPM, 103 Takte (`tools/demo/keller_demo.c`). Kiesel mit gestimmtem Holz und Fell in den Lücken des Basses, Stier als Dub-Bass,
  Mutter ein geschlagenes Rohr in zwölf Schritten, Nebel die Fläche (SPD 1/4, DUCK von Spur 1). Song im Film How-to 02.
- **Rauch:** Trip Hop, d-Moll, 80 BPM, Swing, 60 Takte (`tools/demo/rauch_demo.c`). Kiesel ein staubiger Break, Stier der Bass, Mops eine rauchige
  Rohrblatt-Stimme, Nebel die Streicher (Tremolo, Knistern). Song im Film How-to 03.
