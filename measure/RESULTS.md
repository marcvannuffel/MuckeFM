# Rechenzeit im Emulator (Phase 1)

Stand: 2026-12-12. Gemessen mit fm1-emu 0.6.0 auf Fune `18248e6` (unverändert), Emulator-Image
(`EMU=1 tools/build-fm1.sh`). fm1-emu zählt **Instruktionen, nicht Takte**: Speicher- und
Flash-Wartezyklen auf dem echten Gerät fehlen. Die Zahlen sind deshalb eine Untergrenze und
müssen auf einem FM-1 bestätigt werden (Fune-Konsole: `audio_max_us`).

## Läufe

| Lauf | Dauer | Eingabe | CPU0 im Audio-ISR | M Instruktionen/s |
| --- | --- | --- | --- | --- |
| Leerlauf | 5,2 s | keine | 7,2 % | 17,6 |
| 6 Tasten | 5,2 s | 6 Tasten 2,6–4,8 s auf Spur 1 (Engine Retro, Standard) | 15,2 % | 37,8 |

Nachstellen:

```sh
E=tools/fm1-emu/target/release/fm1-emu
$E --fwsc fune-emu.fwsc --ms 5200 --steps 4000000000
$E --fwsc fune-emu.fwsc --ms 5200 --steps 4000000000 \
   --keys '2600-4800:k12,2600-4800:k14,2600-4800:k16,2600-4800:k17,2600-4800:k19,2600-4800:k21'
```

## Auswertung

- Kapazität CPU0: 17,6 / 7,2 % ≈ **244 M Instruktionen/s**.
- Zuwachs während der gehaltenen Töne: (37,8 − 17,6) × 5,2 / 2,2 ≈ 47,7 M/s für 5 Stimmen
  (fm1-emu spielt die sechste Taste nicht, siehe Fune `macro/dev/emu_cost.py`).
- **Eine Retro-Stimme ≈ 9,5 M/s ≈ 6'900 Instruktionen pro 32-Sample-Block.**
- Fune-Dokumentation: Acid (303) kostet etwa 1,25 Retro-Stimmen.

| Last | CPU0 gesamt (inkl. Leerlauf) |
| --- | --- |
| 4 Retro-Stimmen | 23 % |
| 8 Retro-Stimmen | 38 % |
| 12 Retro-Stimmen | 54 % |

## Folgerung

Vier einstimmige Engines (DFAM, 303, Taurus, Mini) dürfen zusammen grob 8–12
Retro-Stimmen kosten, also 2–3 pro Engine, und bleiben im Emulator unter 55 % CPU0.
Kanalzüge (Filter, EQ) und Busse kommen dazu; Fune schätzt einen Filter-Insert auf 12 µs.
Der zweite Kern wird von Fune nicht genutzt (X0X tut es) und ist Reserve.

Offen: Messung auf echter Hardware (altes und neues FM-1) und Messung der neuen Engines,
sobald es sie gibt.
