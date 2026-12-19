# Display Frame (MuckeFM 0.8.0) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Every page of the FM-1's 240 x 240 screen gets one frame (header, title bar, content, a band of four knobs, a footer), tips are off by default, short status messages move into the footer, the tracker's column moves to PRESETS; released as MuckeFM 0.8.0.

**Architecture:** Two pure core functions describe what the frame shows (`k_frame`: title, page index, footer, status; `k_band`: the four knobs, the rows and the map) so they are testable without drawing. A new `src/ui/draw_frame.c` draws title, band, rows/map and footer with one knob widget (Fune's FM-1 knob, moved out of draw_skin.c). Then every page drawer is moved onto it, group by group, each group leaving the firmware working and tested.

**Tech Stack:** C (Fune core and UI in `build/fune-src`, ctest), our plugins in `plugins/` (C, `.kpl`), the web build and docs. Everything runs in containers (`muckefm/dev`, `tools/build-fm1.sh`, `tools/build-kpl.sh`, `tools/build-web.sh`, `tools/guide-shots.sh`) — never a toolchain on the host.

**Spec:** `docs/superpowers/specs/2026-12-19-display-design.md`. Mock-ups (the reference for each page's layout): the canvas https://claude.ai/artifact/7PYhQEwTQxoqdwTnJNKzGp (boards drawn at 2x).

## Global Constraints

- Never run toolchains on the host; Docker only (git and gh on the host are fine). Tell every subagent this.
- Fune changes are committed in `build/fune-src` (own git), then `sh tools/fune-src.sh export` writes `patches/fune/`; commit both.
- Never commit `mcp/src/fm1.js` or `.mcp.json`. Stage files by name.
- No brand names in the UI, no Fune logo. Never ship an `EMU=1` image. Flashing the FM-1 only with the user's OK.
- Functions, key combinations and page order stay as they are; the only behaviour change besides the look is the tracker column (Task 2) and Tips Off (Task 1).
- Colours: black ground, `surf` surface, `line` grey, `dim` text, white text; lime `#C8FF00` only for play and Live FX; everything else in the track colour (`track_hue(t)`).
- Frame sizes at 1x on the FM-1 (start values, adjust only if text does not fit): header as today (`LINE_Y` 27), title bar 16, knob band 58, footer 13, content the rest (126).
- The frame is drawn on the FM-1 screen (240 x 240, also the browser build). Other profiles may use the shared widgets but are not redesigned.
- FM-1 code: no 64-bit multiply next to 16-bit loads (`kreisel_mul.h`); watch RAM (.data+.bss) and the code window (HANDOFF.md: 6 KB code, 18 KB RAM free) — report both after each task that adds code.
- Audio first: drawing must not raise `audio_over` (the emulator's `stat`).
- One release only, 0.8.0, at the end (Task 12). Commit messages in English, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

Test command (used by every task; `-R` narrows it):

```bash
cd /c/Users/marc/Desktop/CLAUDE/MuckeFM
MSYS_NO_PATHCONV=1 docker run --rm -v "$PWD:/work" -w /work/build/fune-src muckefm/dev sh -c 'cmake --build build/native -j3 2>&1 | grep -E "error|undefined|warning" ; cd build/native && ctest --output-on-failure -R "<NAME>" 2>&1 | tail -30'
```

## Review Focus

1. An engine or plugin with no layout and no skin, with 3 values or with 13: the band shows "–" for unused knobs, the rows count right, nothing reads past the parameter list (Task 4 test `band_odd_counts`).
2. Bipolar values (LFO targets, TRN, pan) draw their arc from the top centre, not from the left (Task 5 test `knob_bipolar_arc`).
3. Long preset and instrument names cut off in the title bar before the page index, never under it (Task 3 test `frame_long_name`).
4. A settings record written by 0.7.0 with Help On: after the update Tips are Off; a record written by 0.8.0 with Tips On stays On (Task 1 tests).
5. A status message while Tips are On and a tip shows: the footer shows the status, the tip still appears; with Tips Off no balloon at all (Task 3 test `status_with_tip`).

---

### Task 1: Tips off by default, the row renamed, the settings moved

**Files:**
- Modify: `build/fune-src/src/kreisel.c` (SETS row ~1034: `"Help"` → `"Tips"`; `k_init` ~951: `set_v[K_SET_HELP]=1`; the tip `TIP_HOME` text "settings (Help: tips off)" → "settings (Tips)"), `build/fune-src/src/kreisel_save.c:333-355` (record version 2)
- Test: `build/fune-src/tests/settings_tips_test.c` (new, registered in `CMakeLists.txt` like `kreisel_ui_test`)

**Interfaces:**
- Produces: `K_SET_HELP` value 1 = Off (unchanged meaning), the default now 1; "KRST" records written with version 2.

- [ ] **Step 1: Write the failing tests** `fresh_device_tips_off` (after `k_init`, `set_v[K_SET_HELP]==1`, `k_setting_value` gives "Off", the row's name is "Tips"); `v1_record_help_on_becomes_off` (a store returning a version-1 record with byte for Help = 0 → after `k_settings_load`, `set_v[K_SET_HELP]==1`); `v2_record_tips_on_stays_on` (version-2 record with 0 → stays 0); `save_writes_v2` (`k_settings_save` writes byte 4 == 2).
- [ ] **Step 2: Run** with `-R settings_tips` → FAIL.
- [ ] **Step 3: Implement**: default 1 in `k_init`; `k_settings_load` accepts version 1 and 2, and for version 1 sets `K_SET_HELP` to 1 after reading; `k_settings_save` writes 2. Rename the row and the tip text.
- [ ] **Step 4: Run** `-R settings_tips`, then the whole suite → PASS.
- [ ] **Step 5: Commit** in build/fune-src: "Tips off by default; the settings row Tips; records from 0.7 move to Tips Off".

### Task 2: The tracker's column on PRESETS

**Files:**
- Modify: `build/fune-src/src/kreisel.c:2824-2844` (the `rows_view` remap)
- Test: `build/fune-src/tests/play_test.c` (or the test that already drives `rows_view`; add there)

- [ ] **Step 1: Write the failing tests** `tracker_presets_picks_column` (rows_view on STEP, track 0: a `K_ACT_SOUND_DELTA` +1 → `a->track==1`, `cur[1]==` the old step; -1 at track 0 stays 0); `tracker_k1_is_its_value` (rows_view on DRUM: `K_ACT_PARAM_DELTA` a=0 b=+1 changes the page's first parameter (the tempo, BPM, as the bottom bar shows today) and leaves `a->track` unchanged).
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement**: in the remap, `K_ACT_SOUND_DELTA` with `e.a` becomes `K_ACT_RIGHT`/`K_ACT_LEFT` by sign; drop the `PARAM_DELTA e.a==0` case so K1 reaches its parameter. Update the comment (2026-12-19: PRESETS the column).
- [ ] **Step 4: Run** the suite → PASS.
- [ ] **Step 5: Commit**: "Tracker: PRESETS picks the column, K1 its value again".

### Task 3: What the frame says: `k_frame`

**Files:**
- Create: `build/fune-src/src/kreisel_frame.h`, `build/fune-src/src/kreisel_frame.c` (add to the core sources in CMakeLists and the FM-1 build list)
- Test: `build/fune-src/tests/frame_test.c`

**Interfaces:**
- Produces:
  ```c
  typedef struct KFrame {
      char page[10];      /* "SEL", "ENV 2", "SEQ", "STEP", "SONG", "BUS 1", "TIPS"... as drawn */
      char sub[28];       /* "Mops · Acid Bass", "Pattern A · 16 steps", "Reverb", "Tracker · scene 2B" */
      uint8_t idx, of;    /* the press of the same page key: 2 of 3; of==0: none (HOME, MIXER) */
      char foot[2][22];   /* what the page's controls do: {"SELECT row", "PRESETS preset"} */
      const char *status; /* a short status for the footer now (Saved, Tempo 128 ...), 0 when none */
  } KFrame;
  void k_frame(const KApp *a, KFrame *f);
  int k_status_in_footer(int balloon_kind); /* 1: this balloon kind is shown in the footer, not as a balloon */
  ```
- Consumes: `k_page_tabs` (kreisel.c:1377), the groups table (kreisel.c:15), `rows_view`, the balloon state.

- [ ] **Step 1: Write the failing tests** — page index per spec: `frame_index` asserts SOUND 1/1, EDIT 1/1, LFO 1/1, FX 1/1, ENV1 1/2, ENV2 2/2, ARP 1/2, SCL 2/2, SONG 1/3, BUS1 2/3, BUS2 3/3, ROLL 1/3, STEP 2/3, STEP with rows_view 3/3 on a synth track, DRUM 1/2 and DRUM with rows_view 2/2 on a drum track, HOME and MIXER `of==0`. `frame_sub` asserts SOUND's sub is "<instrument> · <preset>". `frame_long_name` (a 24-char preset name: `strlen(f.sub) < sizeof f.sub`, ends cut, no overflow). `status_kinds` (`k_status_in_footer` is 1 for SAVED, PRESET, OCTAVE, TEMPO, PATTERN, SCENE, UNDO, DIRTY, LEARN, LINKED and 0 for the save-ask and dialog kinds and for `K_BALLOON_HINT`). `status_with_tip` (Tips On, a tip active and a TEMPO balloon: `f.status` is the tempo text, `k_tip_active` still 1).
- [ ] **Step 2: Run** `-R frame` → FAIL.
- [ ] **Step 3: Implement** `k_frame` with one table of footer texts per page (English, short; the wording from what each page's SELECT/PRESETS really do — read the page's input code). Status text from the balloon state for the kinds `k_status_in_footer` accepts, while it is shown (the balloon's own timing).
- [ ] **Step 4: Run** → PASS; report RAM/code size.
- [ ] **Step 5: Commit**: "k_frame: the title, page index, footer and status of every page".

### Task 4: What the band shows: `k_band`

**Files:**
- Modify: `build/fune-src/src/kreisel_frame.h/.c`
- Test: `build/fune-src/tests/frame_test.c`

**Interfaces:**
- Produces:
  ```c
  typedef struct KBandKnob { char label[6]; char value[10]; int16_t pct; uint8_t bip, active; } KBandKnob;
  typedef struct KBand {
      KBandKnob k[4];
      uint8_t rows, row;          /* rows of four on this page, the one on K1..K4 */
      char row_name[8][10];       /* pills: "Filter", "BD" ...; empty: numbered */
      uint8_t map[8][4];          /* 0..100 per value, for the map (rows >= 5) */
  } KBand;
  void k_band(const KApp *a, KBand *b);
  ```
- Consumes: the page's parameter lists (the descriptors behind `knob_text`, draw_mixer.c:598, and the vanilla `synth_control` values, draw_synth.c:16), a plugin's `KLayout` order of `K_W_KNOB` widgets, the row SELECT is on.

- [ ] **Step 1: Write the failing tests**: `band_env` (ENV1: labels ATK DCY SUS REL, values as `k_setting`/param text, `active` 1); `band_tracker` (STEP with rows_view: BPM SWG CLK PROB); `band_rows_mutter_like` (an engine with 20 values: rows 5, row follows SELECT, `map` filled); `band_odd_counts` (3 values: k[3].active 0 and label "" ; 13 values: rows 4, the last row has one active knob); `band_bipolar` (an LFO target: `bip` 1, pct 50 at 0).
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** `k_band`: four values from the row in hand; a plugin layout's knobs in their table order, four to a row; Fune's engines from their parameter list; row names from the layout's `K_W_LABEL` / the engine's groups / the drum lanes.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit**: "k_band: the four knobs, rows and map of every page".

### Task 5: Drawing the frame

**Files:**
- Create: `build/fune-src/src/ui/draw_frame.c` (add to `K_SRC_ui`)
- Modify: `build/fune-src/src/ui/draw_int.h` (declarations, frame constants), `build/fune-src/src/ui/draw_skin.c:36` (`sk_knob` becomes the shared `ui_knob`), `build/fune-src/src/ui/draw.c:174-183,409-520` (`layout_for`: title, pic, band, foot rects when framed; `ui_draw`: title and footer after the page; `draw_balloon` skips kinds in the footer), `build/fune-src/src/ui/draw_header.c:84` (balloon skip)
- Test: `build/fune-src/tests/ui_test.c`, new target `kreisel_frame_draw_test` (tests/frame_draw_test.c) compiled with `-DG_RECORD` like `kreisel_plug_list_test` (CMakeLists ~400-415)

**Interfaces:**
- Consumes: `k_frame`, `k_band` (Tasks 3, 4).
- Produces:
  ```c
  int  ui_framed(void);                                  /* 1 on the 240 x 240 screen */
  void ui_knob(int cx, int cy, int pct, int bip, int lit, int hot);   /* was sk_knob */
  void draw_title(const KApp *a, const KFrame *f, KRect r);
  void draw_band(const KApp *a, const KBand *b, KRect r);
  KRect draw_rows(const KApp *a, const KBand *b, KRect pic); /* pills (rows 2..4) or the map (>= 5); returns the pic left */
  void draw_footer(const KApp *a, const KFrame *f, KRect r);
  ```

- [ ] **Step 1: Write the failing tests**: in ui_test `frame_rects_fm1` (on the fm1 profile `layout` gives title y=27 h=16, band h=58 ending 13 px above the bottom, foot h=13; other profiles unchanged); `knob_bipolar_arc` (pixel test: a bipolar knob at 50 draws no arc pixels left of centre); in frame_draw_test `title_strings` (draw SOUND on fm1 with G_RECORD: the recorded text calls contain "SEL" and "1/1", and the instrument name), `footer_status` (a SAVED balloon: the footer text call contains the status, no balloon box recorded).
- [ ] **Step 2: Run** `-R "ui_test|frame_draw"` → FAIL.
- [ ] **Step 3: Implement** the drawers to the canvas board "Regeln" (title: page name in the track colour, sub in white, index right in dim; band: four equal cells, `ui_knob`, label above in dim, value below; footer: `surf` ground, dim text, the status in white while it shows). Pages are not moved yet: `ui_draw` draws title and footer only when the page drawer has been converted (a per-page flag table in draw.c, all 0 now).
- [ ] **Step 4: Run** the suite → PASS. `tools/guide-shots.sh` still renders.
- [ ] **Step 5: Commit**: "draw_frame: title bar, knob band, rows and map, footer; Fune's knob shared".

### Task 6: The sound pages (SEL, EDIT, ENV 1/2, LFO) for vanilla engines and plugins

**Files:**
- Modify: `build/fune-src/src/ui/draw_synth.c` (`pic_synth_vanilla` :528, `plugin_layout_view` :431, `plug_layout` :344: knobs to the band, SCOPE/ENV/PICTURE widgets into the content), `build/fune-src/src/ui/draw_engines.c` (`pic_env` :514, `lfo_view` :415, `env*_view`), `build/fune-src/src/ui/draw_fx.c` (`pic_lfo` :180), `draw.c` (flags on for SOUND, EDIT, ENV1, ENV2, LFO; drop the `sk_c` lift :442-444 for framed pages)
- Test: `tests/ui_test.c`, `tests/plugin_ui_test.c`, `tests/frame_draw_test.c`

- [ ] **Step 1: Failing tests**: `sound_pages_framed` (each of the five pages on fm1, vanilla engine: title and four band labels recorded, no text drawn inside the band rect except the band's); `plugin_layout_in_band` (a test plugin with 8 knobs and a SCOPE: two rows, the scope inside pic); plugin_ui_test's `check()` stays green for all profiles.
- [ ] **Step 2: Run** → FAIL. **Step 3: Implement** to the canvas boards "Klang" and "Viele Regler" (picture per page: filter or wave curve, envelope, LFO wave). **Step 4: Run** → PASS. **Step 5: Commit**: "Sound pages in the frame (vanilla engines, plugin layouts)".

### Task 7: Fune's own engines in the frame

**Files:**
- Modify: `build/fune-src/src/ui/draw_skin.c` (`synth_view_kanalog`, `edit_view_kanalog`, `lofi_view_sel/edit`, `edit_view_ktrio`, `sk_screen` :399, `sk_rows` :424, `sk_frame` :350), `build/fune-src/src/ui/draw_engines.c` (`synth_view_ktrio`, `*_kphase`, `*_korgan`, `*_kfm2`, `drum_view_sel/edit`), `build/fune-src/src/ui/draw_formant.c` (`formant_view`, `formant_edit_view`)
- Test: `tests/frame_draw_test.c`

- [ ] **Step 1: Failing test** `fune_engines_framed`: for each of ANALOG, ORGAN, PHASE, FM2, TRIO, DRUM, LOFI, FORMANT on SOUND and EDIT: the title shows its name, the band has its labels, every recorded draw call of the engine's picture lies inside `pic`.
- [ ] **Step 2: Run** → FAIL. **Step 3: Implement**: each view keeps its characteristic picture (the organ's drawbars and rotor, the analog's panel art ...) drawn into `pic`; its knobs go to the band via `k_band` rows; `sk_engine_bar` and the old page boxes go (the title bar replaces them). **Step 4: Run** → PASS; guide shots of all eight. **Step 5: Commit**: "Fune's engines in the frame, their pictures kept".

### Task 8: Our instruments (plugins): Mops pages, Kiesel lanes, Mutter rows, Nebel, Stier

**Files:**
- Modify: `plugins/mops/mops.c` (a `KLayout` for SOUND and EDIT: rows Filter CUT EMPH CONT KTRK, Filter envelope FATK FDCY FSUS GLID, then the rest; a PICTURE widget: the filter curve), `plugins/plaits/plaits.c` (Kiesel: row names = the lanes BD SD CH OH CP RS LT CB, a PICTURE: the lane's hit shape), `plugins/dfam/dfam.c` (Mutter: 5 rows, Osz Klang Mix Filter Hüllk.), `plugins/nebel/nebel.c`, `plugins/taurus/taurus.c` (rows from their 4 x 5 / 4 x 4 grids, a picture each)
- Test: `tests/fm1_plugins_test.mjs` / `tools/check-plugins.sh`, `tests/plugin_ui_test.c`

- [ ] **Step 1: Failing check**: `tools/check-plugins.sh` asserts each of our five plugins has a SOUND layout on `K_SCR_SQUARE` whose knobs map to whole rows and a picture inside pic (extend the script).
- [ ] **Step 2: Run** → FAIL. **Step 3: Implement** the layouts (the canvas boards "Klang", "Weitere Seiten" (Kiesel), "Viele Regler" (Mutter)); rebuild with `tools/build-kpl.sh`; the installer packs the new `.kpl`. **Step 4: Run** → PASS. **Step 5: Commit** (main repo): "Our instruments in the frame: Mops pages, Kiesel lanes, Mutter rows".

### Task 9: FX, ARP, SCL, GLO (SONG, BUS 1, BUS 2)

**Files:**
- Modify: `build/fune-src/src/ui/draw_fx.c` (`pic_fx` :92: the two inserts as a list, the chosen one framed, its picture, `k_effect_layout` knobs to the band; `pic_arp` :243; `pic_scl` :276), `build/fune-src/src/ui/draw_song.c` (`page_song` :36), `build/fune-src/src/ui/draw_mixer.c` (`pic_bus` :657, `knob_stack` replaced by the band), `draw.c` flags
- Test: `tests/frame_draw_test.c`

- [ ] **Step 1: Failing test** `effects_and_glo_framed`: FX (both insert names recorded, band = the chosen insert's knobs), ARP, SCL, SONG (band K1 scene, K2 bars, K3/K4 inactive), BUS1 2/3 and BUS2 3/3 (band = the bus knobs; the sends row on SELECT).
- [ ] **Step 2–4** as before (canvas boards "Effekte", "Sequencer" (SONG), "Weitere Seiten" (BUS 2)). **Step 5: Commit**: "FX, ARP, SCL, SONG and the buses in the frame".

### Task 10: Sequencer, overview, live, settings

**Files:**
- Modify: `build/fune-src/src/ui/draw_seq.c` (`pic_step` :108, `pic_drum` :209, `pic_roll` :430, `pic_rows` :539, `notes_left` :46: the bottom bar becomes the band), `build/fune-src/src/ui/draw_mixer.c` (`pic_home` :300, `pic_tracks` :288, `pic_mixer` :541 (each ring its track's colour), `pic_stage` :346 (live)), `build/fune-src/src/ui/draw_sheets.c` (`page_settings` :239, `page_save` :11, `page_menu` :537: title and footer), `draw.c` flags all on, `cards()` dropped where the band replaces it
- Test: `tests/frame_draw_test.c`, `tests/ui_test.c`

- [ ] **Step 1: Failing test** `all_pages_framed`: loop over every `KPage` (and rows_view, live mode, settings, save, menu) on fm1: the title recorded, the footer recorded, no draw call overlaps the title or footer rect except their own.
- [ ] **Step 2–4** as before (canvas boards "Sequencer", "Übersicht"). **Step 5: Commit**: "Sequencer, overview, live mode and settings in the frame".

### Task 11: Check it on the screen, docs

**Files:**
- Modify: `docs/HELP.md`, `docs/MANUAL.md` (the footer, Tips, the tracker's PRESETS), the guide and cheatsheet sources (`web/guide/`), `tools/guide-shots.sh` outputs, `docs/hub/` card and tour if they show the screen
- Test: emulator, guide shots

- [ ] **Step 1**: `EMU=1 tools/build-fm1.sh`, run the emulator checks (HANDOFF.md "Bedienungs-Check") on a busy demo song: page through every page while playing, turn knobs; `stat` shows `audio_over=0`. Then rebuild WITHOUT `EMU`.
- [ ] **Step 2**: `tools/guide-shots.sh`: every page's shot; compare with the canvas; fix what is cut off or overlaps.
- [ ] **Step 3**: Update the docs (German and English as the files are), the help's tip about tips (Settings › Tips), the tracker.
- [ ] **Step 4**: Full ctest, `tools/check.sh`. **Step 5: Commit** (fune-src export + main): "Display frame: docs and shots".

### Task 12: Release 0.8.0

- [ ] **Step 1**: `VERSION` 0.8.0, `docs/VERSIONS.md` entry (one frame on every page, Tips off, status in the footer, tracker column on PRESETS, Mops' own pages).
- [ ] **Step 2**: `tools/build-fm1.sh` (no EMU), `tools/build-web.sh`, checksum into `docs/RELEASE-0.8.0.md`.
- [ ] **Step 3**: Ask the user before flashing the FM-1 for a last look; then main, gh-pages, the GitHub release.
- [ ] **Step 4**: Draft the texts for all channels (Hub, resource hub, awesome list, Reddit, Elektronauts; HANDOFF.md §3), show them to the user, post only after the OK.
