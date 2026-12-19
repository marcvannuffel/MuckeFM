# One frame for every page: the FM-1 display redesign (design)

Date: 2026-12-19. Status: approved by the user (the canvas, 2026-12-19).
Mock-ups: the design canvas "MuckeFM Display-Design" (https://claude.ai/artifact/7PYhQEwTQxoqdwTnJNKzGp), seven boards:
rules, sound pages, effect pages, sequencer pages, overview pages, further pages (ENV 2, BUS 2, STEP, a Kiesel lane), many knobs
(Mutter).

## Intent

On the Firmware Hub MuckeFM sells itself badly (1 install, 3.75 stars from 4 ratings; the leaders SLOOP, Felucca, Skiff have
thousands). Their screens share one calm frame on every page; ours look different on every page: our instruments partly show only
numbers (Mops has no page of its own, Kiesel's SEL is columns of text), FX has its own boxes, and tips pop up as balloons over half
the screen on almost every page change. The user finds the firmware "extremely restless" and wants a constant design through all
screens. The functions are fine as they are (the user, 2026-12-19): this is a redesign of the look and of the layout of the
controls, not of what the pages do.

The user's reference is our own GLO pages (SONG, BUS): a titled box with the page count, a picture in the middle, four knobs below.

## Goals

- One frame on every page of the FM-1's 240 x 240 screen, top to bottom:
  1. **Header**: as today (track, play state, scene pill, instrument, tempo, step line), its line in the track colour.
  2. **Title bar** (new, every page): the page's name in the track colour, then instrument · preset (or what the page is about:
     "Pattern A · 16 steps", "Reverb", "Tracker · scene 2B"), right-aligned the page index.
  3. **Content**: the page's picture (filter curve, envelope, LFO wave, step grid, piano roll, scene grid, list).
  4. **Knob band**: always four identical knob widgets for K1..K4, left to right: label (small caps, dim), a ring with an arc in
     the track colour, the value. A knob that does nothing on this page is drawn grey with "–".
  5. **Footer** (new, every page): a quiet fixed line naming what SELECT and PRESETS (or the page's other controls) do here.
- **Page index** = which press of the same page key this is: SEQ 1/3 ROLL, 2/3 STEP, 3/3 tracker (a drum track: 1/2 DRUM,
  2/2 tracker); GLO 1/3 SONG, 2/3 BUS 1, 3/3 BUS 2; ENV 1/2, 2/2; ARP 1/2, SCL 2/2; SEL, EDIT, LFO, FX 1/1. HOME and the
  mixer show none.
- **More than four values**: rows of four. Pills above the picture name the rows (the active one filled in the track colour);
  SELECT walks the rows. With five or more rows (Mutter: about 20 values) a small **map** replaces the pills: one line per row,
  one thin bar per value, the active row in the track colour.
- **Our instruments** (Mutter, Stier, Kiesel, Mops, Nebel) all get this frame; Mops gets pages of its own for the first time;
  Kiesel's SEL shows its lanes as pills (BD, SD, ...), the lane's hit shape as the picture, and knobs instead of text columns.
- **FX**: both inserts as a two-line list (FX 1, FX 2, the chosen one framed in the track colour), the chosen effect's picture,
  its four knobs below.
- **Tips off by default** (the user, 2026-12-19). The settings row "Help" is renamed "Tips" and is Off out of the box, also on
  devices that already keep a settings record (a one-time move at the update). The footer takes over the tips' job. The drum-lane
  hint and the SYNTH row balloon follow the same setting. With Tips On the tips still appear as today.
- **Tracker fix** (SEQ 3/3, the user found it 2026-12-19): today K1 picks the column (the track), so the BPM shown on K1 cannot be
  changed there. New: PRESETS picks the column, SELECT the row, K1..K4 are BPM, SWG, CLK, PROB as the band says.
- **Live mode**: the same frame, its content large and readable (the scene, the locked Live FX in lime); it keeps its coloured
  reel in the header.

## Non-goals

- No new functions, no changed key combinations, no changed page order (except the tracker fix).
- Other screen kinds Fune supports (wide handheld screens, desktop windows) are not redesigned; they may pick up shared widgets
  where that is free.
- No changes to the browser Companion, the Archiv or the website, beyond screenshots and docs.

## Anti-goals (a failure even if it works)

- A page that is busier than today: no animation besides the sequencer's running light, no extra colours.
- A control that moves: the knob band must never show a value K1..K4 does not set.
- Slower drawing that costs audio: the FM-1 must not drop audio (audio_over stays 0) while pages redraw.

## Constraints

- All changes live in `build/fune-src` (own git), exported with `tools/fune-src.sh export` to `patches/fune/`.
- No brand names in the UI. No Fune logo.
- Tests (ctest in build/fune-src) stay green; new drawing gets tests where the draw recorder allows.
- Every release raises VERSION (docs/VERSIONS.md); never an EMU=1 image.
- Colours: black ground, a dark surface, a line grey, a dim text grey, white text, lime (#C8FF00) only for play and Live FX;
  everything else in the track colour. One font family, three sizes (title, value, quiet label), as the FM-1's fonts allow.

## Approaches

1. **All pages, staged** (chosen by the user, 2026-12-19): a shared frame (title bar, knob band, footer) drawn by common code;
   then the pages move onto it group by group: sound pages, effects, sequencer and song, overview pages. The most calm and the
   most work; our patch set against Fune grows clearly.
2. **Sound pages only**: the frame only where one turns instrument knobs; sequencer and song stay. About half the work, but the
   break between pages stays visible.
3. **Only our instruments onto Fune's knobs** (Mops layout, Kiesel and Nebel completed) plus tips off: small, but leaves the
   inconsistency the user wants gone.

## Decided

- The frame and its five parts as above; the page index rule; rows with pills, the map from five rows.
- Knob arcs in the track colour (calm; position K1..K4 by order, not by colour). In the mixer each ring takes its own track's colour.
- Tips Off by default with a migration of stored settings; the row renamed Tips.
- The tracker's column on PRESETS. The tracker's knob band shows what the page under it (STEP, DRUM, ROLL) sets on K1..K4;
  K1 gets its value back, drum tracks too (Claude's call).
- **Fune's own engines** (ANALOG, ORGAN, PHASE, FM2, TRIO, DRUM, LOFI, FORMANT; their FM-1 skins in draw_skin.c and
  draw_engines.c) go into the frame too: their characteristic picture stays as the content (the organ's drawbars ...), they get
  the title bar, the footer and the knob band in rows of four (the user, 2026-12-19).
- **The knob widget everywhere takes the look of Fune's own FM-1 knobs** (sk_knob; the user finds them better), so all pages match.
- **Short status messages** (Saved, tempo, octave, pattern, scene, undo, dirty, learn, linked ...) show for about a second in the
  footer instead of as a balloon over the content; real questions (overwrite?, the save dialogs) stay boxes (the user, 2026-12-19).
- **One release: 0.8.0** with everything, no release in between (the user, 2026-12-19). Stages are steps of the work, each
  leaving the firmware working and tested, not releases. One announcement round on all channels at the end.
- Other screen kinds may pick up the shared widgets; the browser build shows the FM-1 screen and follows it (Claude's call).
- The canvas boards are the reference for every page's layout (Claude's call).

## Left to the builder

- Pixel sizes at 1x (the mock-ups are drawn at 2x: header 18, title 16, knob band 58, footer 13 px are the starting point).
- Which values go into which row for each instrument (the mock-ups' grouping is an example), the pictures' exact drawing, and the
  footer's wording per page (from what the page's controls really do).
- The BUS 2 knob labels and HOME's band follow what those pages set today.
- How the settings migration is keyed (a record version bump or a one-time flag).
