# MuckeFM MCP server

Let an assistant such as Claude set up your FM-1 for you: *"Track 1 Kiesel with a four-to-the-floor, track 2 Stier rolling in F,
132 BPM, save it in slot 4"*. It reads and changes songs, sounds, drum lanes, scenes and the chain, keeps your own setups as
templates on your computer, backs the songs up, sets the MIDI clock and installs the instruments.

It runs on your **computer** and talks to the FM-1 over the USB cable, through the same console the Archiv and the Companion
use. Every song change goes through Fune's own core (compiled to WebAssembly, `dist/songtool.mjs`), the same code the FM-1
runs, so what it sends is a song the FM-1 loads.

## Set up

The FM-1 running MuckeFM, plugged in with a data cable. Nothing else to install for Claude Desktop; Docker for Claude Code.

**Claude Desktop (Windows, macOS):** download [`muckefm.mcpb`](https://marcvannuffel.github.io/MuckeFM/mcp/muckefm.mcpb)
and double-click it; Claude Desktop installs it (it brings its own Node.js). In its settings you can name the serial port, if it
is not found by itself.

**Claude Code, with Docker:**

```sh
docker build -t muckefm-mcp https://github.com/marcvannuffel/MuckeFM.git#main:mcp
claude mcp add muckefm -- docker run -i --rm -p 127.0.0.1:7466:7466 -v "$HOME/MuckeFM:/root/MuckeFM" muckefm-mcp
```

Docker can't reach the USB cable on Windows and macOS: switch Claude on in the Companion (below). The port is published on this
computer's 127.0.0.1 only; inside the container the bridge listens on all addresses (`MUCKEFM_BRIDGE_HOST=0.0.0.0`).

**From the source, with Node.js 20 or newer:** `npm install` here, then
`claude mcp add muckefm -- node /full/path/to/MuckeFM/mcp/src/server.js`.

Restart Claude Desktop. Then ask, for example, *"What is on my FM-1?"*

- **Through the Companion (recommended):** open the Companion in Chrome on the same computer, connect the FM-1 there, and switch
  on *Let Claude use the FM-1 through this page* (tab 6). The server reaches the FM-1 through it (a WebSocket on 127.0.0.1:7466,
  only the MuckeFM site let in; `MUCKEFM_BRIDGE_PORT=0` switches it off). Help and recording go on meanwhile.
- Without the Companion the server opens the cable itself; then close the Archiv, Companion or installer tab first (one program at a
  time on the console).
- The FM-1 is found by itself (USB 1209:0001). If not, set the port: `MUCKEFM_PORT=/dev/cu.usbmodem1101` (macOS),
  `COM5` (Windows), `/dev/ttyACM0` (Linux; your user in the `dialout` group).

## What it can do

| Tool | Does |
| --- | --- |
| `fm1_help` | answers how-to questions from MuckeFM's own docs (help, cheatsheet, manual, instruments, versions); without a question: what the page the FM-1 shows now does |
| `fm1_style` | how a style is made: tempos, drum lanes ready to use, bass, chords, presets, form, mix, for nine genres with four ways each (`docs/PRODUCTION.md`, the steps from Song Dice) |
| `fm1_status` | connected?, the firmware, song, slot, playing, page and track in hand |
| `fm1_instruments` | the engines a song can use (lane names of the drum kits), and which MuckeFM instruments are on the FM-1 |
| `fm1_read_song` | a song (what the FM-1 has now, or a slot): tracks, engines, lengths, scenes, chain; with every pattern's notes or lanes |
| `fm1_get_sound` | one page of a track (sound, edit, env1, env2, lfo, arp, scale, fx, mixer, clock; bus1 the reverb, bus2 the delay): every value by its card name, range and choices |
| `fm1_edit_song` | changes in order: tempo, name, engine, factory preset, any value by its card name, notes, drum lanes, clear, length, scene, chain. Loaded into the FM-1 at once; kept in a slot with `save_to` |
| `fm1_new_song` | a new song, from empty or from one of your templates |
| `fm1_slots`, `fm1_load_slot`, `fm1_save_slot` | the six song slots |
| `fm1_play` | start, stop |
| `fm1_cue` | changes the FM-1 makes on the beat: the next bar, n bars on, the next scene, the chain's end; a group at once, for n bars, a value gliding |
| `fm1_cues` | the waiting cues: list, clear |
| `fm1_live` | live mode on, off |
| `fm1_diag` | the FM-1's own counters: audio load (`stat`), USB audio (`uac`), USB, key scan, the last crash; optionally measured over some seconds of playing (`prof` first). Changes nothing |
| `fm1_midi_clock` | the tempo from the FM-1 (it sends clock) or from USB / TRS MIDI clock |
| `fm1_midi_setup` | the MIDI in one go: notes in to the track in hand or by channel, each track's channel in and out, the clock, each track's instrument and preset; `save_as` keeps it as a template (channels included) |
| `fm1_templates` | your own setups as files: keep, list, show, use |
| `fm1_backup` | every song as a file |
| `fm1_song_file` | a song file from your computer onto the FM-1, or the FM-1's song into a file |
| `fm1_install_instruments` | Mutter, Stier, Kiesel, Mops, Nebel from the website (ones already there are kept) |

Safety:
- A change that fails changes nothing.
- A used slot is never written unless you said so (`overwrite`).
- It warns when a song uses an instrument that is not on the FM-1.

The docs are also there as MCP resources (`muckefm://docs/help.md`, `cheatsheet.md`, `manual.md`, `instruments.md`, `versions.md`, `production.md`).
Only what is true on the FM-1: the manual's sections for a computer, the handhelds and Ableton Link are left out. So you can simply
ask *"How do I solo a track?"* or *"What can I do on this page?"*.

Your files live in `~/MuckeFM/` (`templates/`, `backups/`), or wherever `MUCKEFM_HOME` points.

## MIDI on the FM-1, in short

- **Sync:** the FM-1 follows MIDI clock from USB or the TRS jack, or leads and sends clock with start and stop (`fm1_midi_clock`).
- **Notes in:** over USB and TRS, with pitch bend: to the track in hand, or by channel (each track hears its own channel, so a computer plays all four): Settings, tab MIDI, or `fm1_midi_setup`.
- **Notes out:** a channel a track (1–4 unless set otherwise, or off); drum lanes as General MIDI notes (BD 36, SD 38, CH 42, OH 46, CP 39, LT 45, HT 50, RS 37).
- **Control change:** CC 100 opens page N, CC 102 play / stop; the others onto the values after the MIDI standard (1 mod wheel, 5 glide, 7 level, 10 pan, 16–19 macros, 71 resonance, 72 release, 73 attack, 74 cutoff, 75 decay, 76 / 77 LFO rate and to pitch, 91 / 93 the sends), to the same track as the notes; up to eight of a track's own with `fm1_midi_setup` (`cc`).

## For developers

```sh
npm test                 # the song tool and the server against a simulated FM-1
node sync-docs.mjs       # docs/ again from the repository (tools/build-web.sh does it too)
../tools/build-mcpb.sh   # the Claude Desktop extension: ../build/mcpb/muckefm.mcpb (in Docker; tools/build-web.sh does it too)
./build-songtool.sh      # dist/songtool.mjs again (Docker: emscripten/emsdk; needs ../build/fune-src: tools/fune-src.sh)
```

- `src/server.js`: the tools.
- `src/fm1.js`: the USB console.
- `src/song.js`: the song tool's interface.
- `songtool/songtool.c`: its C side.
- `vendor/`: Fune's `transfer.js` and `fm1_plugins.js`, unchanged.

Licence: MPL-2.0. The song tool contains Fune (MPL-2.0) and MuckeFM's instruments (MPL-2.0; Kiesel MIT).
