# Cheatsheet page 1, redesigned (2026-12-18)

## Intent
The cheatsheet is printed (A4 landscape) and lies next to the FM-1 while playing; on screen it is the same sheet. Today it has too
much text, mixes two orders (by control and by mode), repeats itself and misses entries (how to get into live mode). Page 1 becomes
"mega simple, clear, tidy"; details live in the guide, which must be complete and understandable.

## Approaches
- A · device map only (callouts on a big FM-1): finds by place, but sequences and combinations crowd it.
- B · task blocks only: clear sequences, but you search by topic, not by key.
- **C · both (picked by Marc)**: the FM-1 on top, each control labelled with what it does; below, task blocks, each starting with
  how to get there; below that, four short recipes.

## Design (as sketched and approved)
- Top: title, a QR code to the guide (with the address as text).
- The device, laid out as the FM-1: MASTER, SELECT, PRESETS, ALGORITHM, OCT±, the screen, K1–K4, the twelve buttons (page name under
  each page key), 11 black and 16 white keys. Nothing may overlap (the sketch's white keys crossed the frame).
- Six blocks, at most six lines, one combination and two or three words each, entry first in a dark bar:
  Play & record (any page) · Sound (press SEL) · Steps (press SEQ) · Scenes & song (hold GLO) · Live (in: HOME + GLO, out: HOME) ·
  Save & undo (press SAVE).
- Four recipes, five steps each, ending with the guide chapter: A your first song, B edit the song, C live FX, D a page's tools.
- One notation: dark key = hold, light key = press.
- Out of page 1 (to the guide): FX rates/track keys beyond one line, dice and groove tables, MIDI CCs, chance values, exceptions in
  brackets. Page 2 (the instruments) stays.
- The guide gets two chapters the recipes point at: "your first song" and "edit a song".

## Constraints
No scripts in the cheatsheet (its CSP has script-src 'none'): the QR code is baked SVG. No inline styles. Every recipe step is
checked against the firmware before it is printed. Print stays within A4 landscape for page 1.
