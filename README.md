# MuckeFM

Live-Firmware für das M-VAVE FM-1: 4 Spuren, jede Engine frei und mehrfach wählbar
(DFAM-Voice, Acid/303, Taurus-Bass, Mini, Plaits-Drums), einfache Live-Bedienung,
Bänke und Sets, Motion Recording, Handy als Archiv.

Basis ist [Fune](https://github.com/hugelton/Fune) (MPL-2.0) als Submodul.
Konzept: siehe Konzeptdokument „Konzept: Live-Firmware für das M-VAVE FM-1“.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `extern/Fune` | Fune (Submodul, unverändert) |
| `tools/fm1-emu` | FM-1-Emulator (Submodul, MIT) für Tests ohne Gerät |
| `docker/` | Build-Container (Debian x86-64 + Python, Pillow, fontTools, libraqm) |
| `tools/` | Build-Skripte, alle über Docker |
| `measure/` | Rechenzeit-Messungen im Emulator |
| `plugins/` | unsere Engines (folgt: DFAM-Voice, Taurus-Bass, Plaits-Drums) |

## Einrichten

```sh
git clone --recurse-submodules https://github.com/marcvannuffel/MuckeFM.git
cd MuckeFM
```

JieLi-Linux-Toolchain (für den FM-1-Build) nach `~/.jieli/toolchain` legen:

```sh
mkdir -p ~/.jieli && curl -fL https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C ~/.jieli
mv ~/.jieli/jieli-linux-toolchains-* ~/.jieli/toolchain
```

Auf einem Mac läuft die Toolchain im Linux-Container (Docker Desktop, Rosetta auf Apple Silicon).

## Bauen (Docker)

```sh
tools/build-emu.sh          # Emulator: tools/fm1-emu/target/release/fm1-emu
EMU=1 tools/build-fm1.sh    # Fune-Image nur für den Emulator (Boot-Check aus)
tools/build-fm1.sh          # Fune-Image für ein echtes FM-1
```

Ausgabe: `extern/Fune/build/fm1/` (`kreisel.bin`, `loader/ota.bin`). Für das installierbare
`.fwsc`-Paket braucht Fune zusätzlich drei Dateien aus dem JieLi-AC79-SDK (`AC79_SDK`).

Ein Image mit `EMU=1` niemals auf ein Gerät spielen.

## Licence

MuckeFM is under the [Mozilla Public License 2.0](LICENSE), as Fune is: each source file names its licence in its
`SPDX-License-Identifier` line. The Kiesel percussion engine (`plugins/plaits/`) is MIT, ported from the MIT original.
Third parties keep their own licences: Fune (MPL-2.0), fm1-emu (MIT), lamejs on the website (LGPL-3.0,
`web/lib/LICENSE-LAME.txt`). The firmware's sounds are all synthesised: no samples.
