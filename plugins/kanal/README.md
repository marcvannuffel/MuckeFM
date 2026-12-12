# Kanal – Kanalzug (DJ-EQ + DJ-Filter)

Insert-Effekt für jede Spur: der Kanalzug des MuckeFM-Mischpults. Eigene Entwicklung (MPL-2.0), nur Ganzzahlen.

| Regler | Wirkung |
|---|---|
| FILT (K1) | 50 = aus. Nach links Tiefpass (18 kHz → 50 Hz), nach rechts Hochpass (25 Hz → 9 kHz), 12 dB/Okt. |
| LOW (K2) | Bass unter 250 Hz: 0 = Kill, 50 = 0 dB, 100 = +6 dB |
| MID (K3) | Mitten 250 Hz – 2,5 kHz, wie LOW |
| HIGH (K4) | Höhen über 2,5 kHz, wie LOW |
| RES | Resonanz des Filters (Q 0,7 → 4) |

- Linkwitz-Riley-Weiche 24 dB/Okt. wie ein DJ-Isolator: alle Bänder auf 0 dB ergeben wieder flachen Frequenzgang.
- Alle Regler auf 50: der Kanalzug ist ausgeschaltet (Bit für Bit das Eingangssignal, keine Rechenzeit).
- Beim Wählen von KANL setzt MuckeFM den MIX des Inserts auf 100 % (Fune-Patch 0005).

Gemessen (`tools/analysis/kanal_response.c`, dB):

| Einstellung | 40 Hz | 100 Hz | 600 Hz | 1 kHz | 5 kHz | 10 kHz |
|---|---|---|---|---|---|---|
| alles neutral (HIGH 51) | 0,0 | 0,0 | 0,0 | 0,0 | +0,1 | +0,1 |
| LOW-Kill | −63,5 | −32,1 | −0,3 | 0,0 | 0,0 | 0,0 |
| MID-Kill | 0,0 | −0,2 | −29,8 | −31,1 | −0,5 | 0,0 |
| HIGH-Kill | 0,0 | 0,0 | 0,0 | −0,2 | −25,7 | −54,4 |
| FILT 23 (Tiefpass) | 0,0 | 0,0 | −0,6 | −3,5 | −29,6 | −44,2 |
| FILT 77 (Hochpass) | −43,0 | −27,1 | −1,4 | −0,2 | 0,0 | 0,0 |

Rechenzeit: geschätzt ~25 µs pro Block mit EQ und Filter aktiv (~90 32-Bit-Multiplikationen pro Sample); auf dem Gerät nachmessen.
