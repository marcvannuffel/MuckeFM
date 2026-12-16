<p align="center"><img src="docs/hub/card.png" width="560" alt="MUCKE FM: play it live. Four tracks, five engines. Screens of the synth page, the live FX and the live mode"></p>

# MuckeFM

A free, open-source live groovebox firmware for the M-VAVE FM-1, built on [Fune](https://github.com/hugelton/Fune).
Four tracks, five instruments of its own, scenes and a song chain, and effects you punch in while it plays.

**[Try it in the browser](https://marcvannuffel.github.io/MuckeFM/app/)** (no FM-1 needed) ·
**[Install](https://marcvannuffel.github.io/MuckeFM/install/)** ·
**[User guide](https://marcvannuffel.github.io/MuckeFM/guide/)** ·
[Cheatsheet](https://marcvannuffel.github.io/MuckeFM/cheatsheet.html) ·
[Releases](https://github.com/marcvannuffel/MuckeFM/releases) ·
[Video](docs/hub/tour.mp4)

> **Alpha.** It is played on real FM-1s, but things still change. Back up your songs before an update. You install it at your own
> risk; [M-VAVE's own firmware](https://www.m-vave.com/download.html) can be put back at any time.

## What it does

- **Four tracks, any instrument on any track.** Fune's engines are there too.
- **Up to 16 steps a track**, each track its own length and speed (1x to 1/8). Every step can have its own length, chance, ratchet and sound values.
- **16 scenes and a song chain.** Launch scenes by hand, or let the chain play the whole song.
- **16 live FX** under the white keys: stutter, filter sweeps, gate, throw, the pump. Hold to punch in, tap twice to lock, keep
  them in a scene.
- **Live mode**: scenes, mutes, macros and song sets on fixed keys. One key remembers the sound, the same key brings it back.
- **Dice**: a new sound or a whole groove in the style of techno, dub, jungle, goa, ambient and more.
- **USB sound card**: the FM-1 records into any program on your computer.

| Instrument | What it is |
| --- | --- |
| **Mutter** | a drum voice: two oscillators, noise, ladder filter, three envelopes |
| **Stier** | a bass: thick, with a drive and a glide |
| **Kiesel** | a drum kit with eight lanes |
| **Mops** | a mono synth: three oscillators, ladder filter |
| **Nebel** | string-machine pads for chords |

Everything is synthesised. There are no samples.

<p align="center">
<img src="web/guide/img/song.png" width="180" alt="SONG: a chain of scenes">
<img src="web/guide/img/drum.png" width="180" alt="DRUM: eight lanes">
<img src="web/guide/img/livefx.png" width="180" alt="Live FX held">
<img src="web/guide/img/live.png" width="180" alt="Live mode">
</p>

## Install

Open the [installer](https://marcvannuffel.github.io/MuckeFM/install/) in Chrome or Edge, on a computer or an Android phone, with
a USB data cable. It puts on the firmware, the instruments and first songs to pick.

The firmware file alone (`muckefm-fm1.fwsc`) is in the [releases](https://github.com/marcvannuffel/MuckeFM/releases); it works with
other FM-1 installers too. Both hardware versions of the FM-1 are supported.

## Beside the FM-1

- **[Companion](https://marcvannuffel.github.io/MuckeFM/companion/)**: a page for your phone or computer. It shows help for the page
  you are on, records, masters and shares your takes, and backs up your songs. The FM-1 shows its QR code when it starts.
- **[Archiv](https://marcvannuffel.github.io/MuckeFM/archiv/)**: your songs and sounds, kept in the browser.
- **[MCP server](mcp/README.md)**: Claude reads and edits the song on your FM-1. *"Track 2 Stier rolling in F, 132 BPM, keep it in
  slot 4."*

These pages need USB in the browser: Chrome or Edge, not an iPhone. Nothing you record is uploaded.

## Found a bug, have an idea?

[Open an issue](https://github.com/marcvannuffel/MuckeFM/issues). Tell us the version (hold HOME → System → About), what you did and
what happened. German is fine too.

## Build it yourself

All tools run in Docker; nothing else goes on your computer.

```sh
git clone --recurse-submodules https://github.com/marcvannuffel/MuckeFM.git
cd MuckeFM
tools/fune-src.sh      # build/fune-src: Fune with our patches applied
tools/build-fm1.sh     # the firmware: build/fune-src/build/fm1/
tools/build-web.sh     # the firmware and the website: site/
```

The firmware needs JieLi's Linux toolchain in `~/.jieli/toolchain`:

```sh
mkdir -p ~/.jieli && curl -fL https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C ~/.jieli
mv ~/.jieli/jieli-linux-toolchains-* ~/.jieli/toolchain
```

The installable `.fwsc` also takes three files from JieLi's AC79 SDK (in `~/.jieli/ac79-sdk`). [HANDOFF.md](HANDOFF.md) (in German)
has the details: Windows, the tests, the emulator and how a release is made. Never install an image built with `EMU=1` on a real FM-1.

| Folder | What is in it |
| --- | --- |
| `patches/fune/` | all our changes to Fune, one patch each |
| `plugins/` | the instruments |
| `web/` | the website, guide, Companion and Archiv |
| `mcp/` | the MCP server |
| `tools/` | build scripts, checks, the demo songs as code |
| `docs/` | [help](docs/HELP.md), [versions](docs/VERSIONS.md), release notes |
| `extern/Fune`, `tools/fm1-emu` | Fune and the FM-1 emulator, unchanged (submodules) |

## Thanks and licence

MuckeFM stands on [Fune](https://github.com/hugelton/Fune) by Leo Kuroshita, Hügelton Instruments, and is tested in
[fm1-emu](https://github.com/joakimeriksson/fm1-emu) by Joakim Eriksson.

It is under the [Mozilla Public License 2.0](LICENSE), as Fune is: each source file names its licence in its
`SPDX-License-Identifier` line. Third parties keep their own licences:

- Kiesel (`plugins/plaits/`): MIT, ported from the drum models of Mutable Instruments Plaits by Emilie Gillet
- fm1-emu: MIT
- lamejs on the website: LGPL-3.0 (`web/lib/LICENSE-LAME.txt`)

MuckeFM is an independent project. It is not affiliated with or endorsed by M-VAVE or the makers of the instruments that inspired it.

Made in Zürich for Berlin.
