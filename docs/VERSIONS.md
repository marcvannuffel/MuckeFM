# Versions

| Part | Version | Where it is set | Counts up when |
| --- | --- | --- | --- |
| **MuckeFM firmware** | **0.1.0 Alpha** | `VERSION` (the package's identity follows: `FM-1_6633` + `000100`) | semver: a fix → 0.1.**1**, new things → 0.**2**.0, a break (a song format the old one cannot read) → **1**.0.0 |
| Mutter | 8 | `plugins/dfam/dfam.c` (`KPlugin`'s third field) | its sound or its values change: + 1 (the installer replaces an older one) |
| Stier | 3 | `plugins/taurus/taurus.c` | the same |
| Kiesel | 3 | `plugins/plaits/plaits.c` | the same |
| Mops | 2 | `plugins/mops/mops.c` | the same |
| Nebel | 2 | `plugins/nebel/nebel.c` | the same |
| MCP server | 0.1.0 | `mcp/package.json` | semver, as the firmware |
| Fune (the base) | 0.0.3 Alpha | Fune's `src/kreisel_version.h` | Fune's own; the console's `ver` shows it, About shows MuckeFM's |

The website writes what it serves into `version.json` (the firmware's build: `0.1.0-<date>-<commit>`) and
`plugins/versions.json` (each instrument's number). The Archiv, the Companion and the MCP server compare them with what the
FM-1 says when it connects and offer the update.

## History

- Mutter 8, Stier 3, Kiesel 3, Mops 2, Nebel 2: the LFO runs free across notes (a sequence moves it); no ENV 1 page where the instrument
  has envelopes of its own (Mutter, Stier, Kiesel); Kiesel: FLT moves each hit's TONE, SHP its DECAY. (Mutter 7: FLT the cutoff,
  SHP the FM amount; before they did nothing.)

- **0.1.0** (2026-12-13): the first public release. Live mode with Live FX, scenes, snapshots; five instruments; style dice and Groove; the
  installer in four steps (firmware, instruments, the demo song Beton, the Companion), on a computer or Android; own package identity
  and USB name; the Hold setting; a step held + a later step sets the note's length; PRESETS starts with MuckeFM's instruments (SEL + PRESETS: Fune's); the Companion (help, recording, mastering, sharing) and the Archiv; the MCP server.
- 0.0.3: Fune's number, used while MuckeFM was being built (not released).
