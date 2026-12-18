# Live cues: voice-steering the live song through the MCP (design)

Date: 2026-12-18. Status: draft for the user's approval.

## Intent

While a song plays on the FM-1, the user talks to Claude ("make the bass more intense at the next drop", "a long drop
via punch-in", "after the last bar go to the next song"). Claude turns that into actions on the FM-1 through the MCP
server. For jamming at home (decided 2026-12-18): Claude acts at once, no confirmation step, a miss does no harm.

The point is that it feels musical: an action lands on the beat, although Claude needs a few seconds to answer. So the
FM-1 keeps **cues**: actions it runs itself at a musical moment (the next bar, the next scene change, the chain's end).

## Goals

- A cue queue in the firmware: an action plus when it runs, fired by the sequencer on the beat.
- Actions: set a value (by track, page and card), mute / unmute a track, a Live FX effect on (optionally for N bars:
  punch-in), launch a scene, the next song after the chain's end, play / stop, live mode on / off.
- "For N bars": the cue puts back what was there when the time is up (the value, the mute, the effect off).
- The MCP gets tools for cues (add, list, clear) and for acting now; their descriptions teach Claude the musical words
  (bar, drop, punch-in, the end of the song).
- The FM-1's display shows that a cue is waiting (a small mark in the top line, cheap to draw).
- Several changes at one moment (added 2026-12-18, the user): one request ("the bass duller, the drums more intense,
  the wave wider") becomes a group of changes that fire on the same beat and, "for N bars", go back together.
- Glides (added 2026-12-18): a value may move to its target over N bars instead of jumping ("let the reverb ring out
  over 2 bars, then short"); a chain of such requests is cues one after another.

## Non-goals

- Speech recognition itself: the user speaks through the Claude app's own voice input.
- The phone (Android) route, a relay so the Claude app on the phone reaches the FM-1 over the Companion: a later,
  separate stage, once this works.
- Stage safety (confirmations, fallbacks): not for jamming at home.
- Cues are never saved with a song.

## Anti-goals

- Anything that costs the sound: no audio dropouts, no measurable rise of the audio block (now 4.6 ms peak with Beton).
- A display that stutters (the live wave did: ~10 ms a frame). The cue mark must be as cheap as the reel.
- Brand names in the UI.

## Constraints

- RAM is tight (.data+.bss 427552 of 442368 B): the queue is small and fixed (16 changes).
- FM-1 code: no 64-bit multiply next to 16-bit loads (the CPU erratum, `kreisel_mul.h`).
- Fune changes are committed in `build/fune-src` and exported to `patches/fune/` (`tools/fune-src.sh export`).
- Tests: ctest in `build/fune-src` (`build/check/t2.sh`), the emulator checks, then on the device; flashing only with
  the user's OK.
- Docs follow: HELP, guide, the MCP's docs (`mcp/docs`), the console's help.
- A release counts the version up (a feature: 0.7.0 is a big step; the user decides).

## What exists (recon)

- Scenes: `K_ACT_SCENE` launches a scene at the next bar while playing (already quantized).
- The live mode's next song: `set_next`, loaded at the stop (`kreisel_save.c:668`).
- Live FX (`kreisel_live.h`): 16 effects (Low High Sweep Repeat Roll Stop Gate Crush Throw Echo Drop Kick Half Fill
  Wide Duck), rate and target, "locked" on; held state in `KApp.live`, never saved.
- Mute and solo: `KApp.mute`, `KApp.solo` (bits); a scene's rest: `KApp.rest`.
- Values by the link's absolute form: `K_ACT_PARAM_SET` (track << 16 | page << 8 | item, value); the MCP already maps
  card names to items (`fm1_get_sound`, `fm1_edit_song`).
- The bar: `kreisel.c` counts 16ths since play (`idx`); a new 16th runs the tracks' steps (line ~1803). The chain:
  `chain_play`, `chain_pos`, `k_chain_len`.
- Console (`platforms/fm1hw/fm1_console.c`): `act`, `ev`, `play`, `stat`, and since 2026-12-18 `live on|off`.
- MCP tools: status, play, read/edit song, get sound, slots, load/save, MIDI, templates, diag (`mcp/src/server.js`).

## Approaches

- **A · Act now only.** New MCP tools act at once; no firmware change. Cheap, but "at the next drop" lands seconds late,
  anywhere in the bar.
- **B · Cues on the beat (chosen 2026-12-18).** A as well, plus the queue in the firmware; the FM-1 fires each cue at its
  moment. Medium effort; the only way the timing is musical.
- **C · B plus the phone.** A relay on the internet, a connector in the user's Claude account, the Companion on Android.
  Big; a later stage.

## Design

### Firmware (Fune core)

- `KCue` (in `kreisel.h`): `when` (NOW, BAR — at the start of the bar `n` bars from now, 1 = the next; SCENE — when the
  next scene begins; END — when the chain reaches its end), `n`, the action (`kind` and its arguments), `bars` (0: stays;
  N: put back after N bars), and what to put back (the old value, mute bit, effect).
- `KApp.cue[16]` (each a change; a group id ties the changes of one request), not saved; cleared at stop? **No**: cues wait while stopped and run from the next play's bars,
  except NOW. Clearing is explicit (or a song load).
- Actions: PARAM (track, page, item, value; optionally gliding there over G bars), MUTE (track, on/off), LFX (effect, rate, target, depth; on), SCENE (n),
  NEXTSONG (slot: as the live mode's `set_next`, but at the chain's end instead of at the stop), PLAY, STOP, LIVE (on/off).
- Firing: in the sequencer's new-16th branch, when `idx % 16 == 0` (a bar begins) the due cues run, in order of adding;
  SCENE cues when a scene begins (the same place `pat_from` notices it); END when the chain wraps or ends. The revert of
  a "for N bars" cue is itself a cue added when it fires.
- Display: a small count or dot next to the tape reel while cues wait (drawn with the reel, no extra frames).

### Console

- `cue add WHEN N KIND ARGS... [for BARS]`, `cue list`, `cue clear [i]`. Replies `ok id=…` / `err …`.

### MCP

- `fm1_cue` (add with `when`, `bars_from_now`, `for_bars`, and an action in names: track, page, card, value / mute /
  effect name / scene / slot), `fm1_cues` (list, clear), `fm1_live` (on/off), `fm1_now` (the same actions, at once).
- Tool descriptions carry the vocabulary: "the next drop" = the next scene change if the song has scenes, else the next
  bar; "a drop for 2 bars" = the Live FX Drop for 2 bars; "after the last bar / the end of the song" = END; "more bass" =
  the bass track's value raised (Claude reads the song to find which track is the bass).
- The docs (`mcp/docs/help.md`, HELP) get a short "talk to it" section with example sentences.

## Left to the builder

- The exact KCue layout and how revert values are kept.
- Whether NEXTSONG can load without stopping; if a gap is unavoidable, measure it and say so.
- The cue mark's drawing (it must not need extra frames).
- Test cases: cues firing on bar starts, scene and chain end; revert after N bars; queue full; a song load clearing it.
