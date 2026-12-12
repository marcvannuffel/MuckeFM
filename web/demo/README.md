# MUCKE ACID – das Demo-Set

Eigene Komposition für MuckeFM (keine Linie, kein Riff und kein Sample von einer Platte), A-Moll, 128 BPM, leichter Swing.
Erzeugt mit `tools/make-demo.sh` über Funes eigene Funktionen und mit `k_song_save` gespeichert – die Datei ist genau das, was
das FM-1 liest (942 Bytes, ein Song-Slot fasst 3584).

| Spur | Engine | Rolle |
|---|---|---|
| 1 | Kiesel | Drums: A Intro (Kick, Hats), B voll, C Break, D Fill |
| 2 | Acid (Fune) | die Linie mit Akzenten und Slides; Pattern B trägt einen aufgenommenen Cutoff-Sweep (16 Motion-Locks) |
| 3 | Mutter | 8-Step-Perkussion (die Spur ist 8 Steps lang gegen 16) |
| 4 | Stier | Sub-Bass |

Szenen und Kette (läuft in Schleife): Intro 4 Takte → A 8 → A' 4 → B (Sweep) 8 → Fill 1 → Break 4 → Fill 1 → B 8 → A 4 → Fill 1.

`mucke-acid.mp3`: die ersten 25 Takte, gerendert durch Funes Mix am Desktop (Intro, A, A', B mit Sweep).
Für das Gerät nötig: die Plugins Kiesel, Mutter, Stier (MuckeFM) und Acid (Fune-Katalog).


# VIER MUETTER – das zweite Demo-Set

Viermal dieselbe Engine (Mutter) als Perkussions-Stück in D-Moll, 118 BPM: KICK, SNARE, METALL, BASS. Jede Spur ist anders lang
(8, 7, 6, 5 Steps), die vier laufen gegeneinander und treffen sich erst nach 840 Steps wieder. Zeigt: jede Engine mehrfach,
Spurlängen, Kanalzug auf jeder Spur. `vier-muetter.krs` (683 Bytes), Hörprobe `vier-muetter.mp3`.
