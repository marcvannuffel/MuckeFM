# Versions

| Part | Version | Where it is set | Counts up when |
| --- | --- | --- | --- |
| **MuckeFM firmware** | **0.9.7 Beta** | `VERSION` (the package's identity follows: `FM-1_6633` + `000907`) | a fix or a small feature → 0.1.**1**, a big step (several features, a new way of working) → 0.**2**.0, a break (a song format the old one cannot read) → **1**.0.0 |
| Mutter | 24 | `plugins/dfam/dfam.c` (`KPlugin`'s third field) | its sound or its values change: + 1 (the installer replaces an older one) |
| Stier | 20 | `plugins/taurus/taurus.c` | the same |
| Kiesel | 13 | `plugins/plaits/plaits.c` | the same |
| Mops | 17 | `plugins/mops/mops.c` | the same |
| Nebel | 17 | `plugins/nebel/nebel.c` | the same |
| MCP server | 0.1.0 | `mcp/package.json` | semver, as the firmware |
| Fune (the base) | 0.0.3 Alpha | Fune's `src/kreisel_version.h` | Fune's own; the console's `ver` shows it, About shows MuckeFM's |

The website writes what it serves into `version.json` (the firmware's build: `0.1.0-<date>-<commit>`) and
`plugins/versions.json` (each instrument's number). The Archiv, the Companion and the MCP server compare them with what the
FM-1 says when it connects and offer the update.

## History

- **0.9.7** (2027-01-02): Song Dice: every track at its level from the first bar; round, clear knobs, the sound a low wave behind them; less work for the screen while you turn.
- **0.9.6** (2027-01-02): the sound landscape is the whole song, your track in colour; Song Dice: every rolled sound in tune with the song; new films.
- **0.9.5** (2027-01-01): the Song Factory: Song Dice on the board, one sound and the song beside it; new genres and sounds, it balances itself; one mixer for the tracks, one for the eight drums, up to +12 dB; the sound and the song as landscapes.
- **0.9.4** (2026-12-31): Song Dice: the way over to the next song fits the part it comes in at: a roll and a hit into a drop, straight on into a build, softly into a break or a beginning.
- **0.9.3** (2026-12-31): Song Dice: the next song comes in at the part this one is in, or at the one picked with white 1-7; BACK says that it cancels; black 10 is called TrX.
- **0.9.2** (2026-12-30): Song Dice: black 10 goes out to the live mode's four tracks and their pages, and back; what is loaded waits; held for a second it leaves Song Dice, the song plays on.
- **0.9.1** (2026-12-30): Song Dice's studio mode and live mode (REC): in live mode tracks, parts, effects and the next song are loaded, and fired with the last black key; the tempo goes over as a DJ does it.
- **0.9.0** (2026-12-30): Song Dice goes from one song to the next without a stop: the next one waits in the style you pick, then four bars over to it. What is rolled alone shows its name; the roll key held long with nothing chosen rolls nothing.
- **0.8.58** (2026-12-29): Song Dice on your own songs: every roll brings as much new as the first; after EDIT, rolling one part or track keeps what you made by hand.
- **0.8.57** (2026-12-29): Song Dice rolls one part or one track alone, and songs of your own; SEQ + ARP no longer loses the kick; four older faults fixed.
- **0.8.56** (2026-12-29): one track's pattern, or the part that sounds, rolled anew to fit the song; HOME + REC brings back all of what was there.
- **0.8.55** (2026-12-28): empty steps are dark, 1, 5, 9 and 13 with a trace of light only, so the steps set stand out.
- **0.8.54** (2026-12-28): the steps set are dimmer, playing and stopped, so the step playing is plain with every step set too.
- **0.8.53** (2026-12-28): what is now is the brightest key: the step playing is easy to see, the rest stands still and dimmer, the notes spread by how many they are; the tempo is green when an outside MIDI clock leads, grey while it waits for one.
- **0.8.52** (2026-12-28): the pattern's notes are lit on the keys on every page whose white keys play notes, not only on the piano roll.
- **0.8.51** (2026-12-28): the piano roll's keys show the pattern's notes, brighter the sooner they come; the line under the header shows the steps and the one in hand on every page; a copied pattern no longer takes the values of switched-off steps along.
- **0.8.50** (2026-12-28): one behaviour for steps and notes: a step switched off keeps all of it and blinks, the last black key deletes, playing writes only with REC; every step value and the whole step back to normal; the octave goes to the notes.
- **0.8.49** (2026-12-28): a chord step switched off and on again comes back with all its notes; on ROLL the key of a chord's note selects that note.
- **0.8.48** (2026-12-28): a step held long opens its menu on every page again, SELECT walks through it; the foot of the sequencer page keeps BPM, SWG, LEN, PROB.
- **0.8.47** (2026-12-28): a tap selects a step, the next one takes it off; SELECT walks through all the values of a step; the breathing lights calmer and easier to see.
- **0.8.46** (2026-12-28): a new step gets the note you touched last; SEQ held + OCT moves the whole track a semitone; calmer step lights; the Companion's live help in plain words.
- **0.8.45** (2026-12-28): even levels in new songs (Nebel up, Fune's synths down), Kiesel's *Weak* really soft there; songs made before sound as they did.
- **0.8.44** (2026-12-28): what the how-to films taught: DUCK on the kick alone, PRESETS leaves the effects in place, swing turned while playing keeps the beat, Stier's presets nearer in level, two new sounds.
- **0.8.43** (2026-12-25): a drum lane on its own way: through the effects or past them, its own sends to reverb and delay; one hit's own way too.
- **0.8.42** (2026-12-24): ENV pressed again and SELECT walk the same rows; SEL, EDIT, LFO and FX pressed again go to the next row.
- **0.8.41** (2026-12-24): a sound of its own for a pattern (GLO + PRESETS), drum tracks too.
- **0.8.40** (2026-12-24): the Companion's Match, a master towards a song you like. The firmware is 0.8.38's.
- **0.8.39** (2026-12-24): the Companion's and the Archiv's masters (Clear, Warm, Club) no longer break up on loud songs. The firmware is 0.8.38's.
- **0.8.38** (2026-12-24): letters that can be read on the device: the shortcuts large, the settings' values white, pink and violet text lighter.
- **0.8.37** (2026-12-24): a sign for every instrument in the top line and on SONG, moving on the beat; another instrument on a track in a scene
  (GLO held + ALGORITHM); HOME's list shows the page's shortcuts; step values on held notes are saved; 8.7 KB of flash and 7.6 KB of RAM free.
- **0.8.36** (2026-12-24): ENV opens Stier's and Mutter's own envelopes first; the sound itself in the envelope pictures; Mutter 21 and Nebel 16: the filter
  envelope's depth on K3; Nebel's ENV 1 says when it needs FENV.
- **0.8.35** (2026-12-23): the LFO in the song's time and on the pan, a send or any value; GLO + black 1-4 switches a track in the scene; the screen says why
  a track is silent and what a value needs to be heard; every knob measured.
- **0.8.34** (2026-12-23): lights that go with the sound (the tracks, a drum's hits); Song Dice: SAVE and EDIT breathe while the song is in no slot, EDIT is its own
  button, other effects for one track or one part, HOME + ARP goes back to the dice of a song not saved yet.
- **0.8.33** (2026-12-23): HOME held: its list stays once HOME is let go, to be read in peace; HOME again opens the settings, any other key or knob closes it.
- **0.8.32** (2026-12-23): HOME held shows a list of what HOME + a key or knob does, its light breathes and a note says so once; Song Dice's screen names BACK, EDIT and FX over their keys
  and says how to go back or out. A step held + PRESETS: its own level, pan, reverb and delay on the knobs. 5.2 KB of the flash free again.
- **0.8.31** (2026-12-23): Song Dice: a melody over 2, 4 or 8 bars, stretched; the sticks soft, loud or none under it; taps keep their own timing; BACK to the
  roll before, EDIT without saving, FX rolls only the effects (in any song: the FX page's tools). A step's own reverb and delay send. Fixed: steps in
  patterns E-H take their own values and timing.
- **0.8.30** (2026-12-23): LOWS (SCALE, second row, K3): a track's low end past its effects, the reverb and the delay, off by default; Song Dice sets it
  on the drums and the bass, its drum effects and the drums' reverb set anew by genre.
- **0.8.29** (2026-12-23): Song Dice rolls the kind of drums too (Kiesel through effects, drum machine and break kits, Mutter as the kick), bends the
  sounds far from their presets, has an acid line that opens over the song and one to three surprises a song; a played chord sounds as it was gripped;
  the sticks and the whistle reach lower.
- **0.8.28** (2026-12-23): Song Dice's whistle sounds whistled with the mouth: breath on the note, notes that slide into one another, a vibrato that
  comes only as a note is held; in the whistling step and in the songs that take it.
- **0.8.27** (2026-12-23): Song Dice sounds like its genres: who plays is rolled too (voice, chords, a second drummer, an acid line, a drone), each genre
  has its own drums, chord grips, filter movement and effects, and the kick and the bass carry the song. Its input keeps what was played: a tap or a
  note replaces only what stands exactly there, keys pressed together are one moment, a chord leaves the melody alone. Stier 16, Kiesel 10, Mops 15:
  the same sound to the bit for 28, 12 and 32 % less time.
- **0.8.26** (2026-12-22): Song Dice's songs build up layer by layer and have a second, bigger drop; every song has all seven parts, so the white keys
  1–7 always go somewhere (dub and ambient had no build).
- **0.8.25** (2026-12-22): Song Dice (HOME + ARP): pick a genre, tap a beat with sticks, whistle a melody, and a whole song is rolled from it, nine
  genres in four ways each, its name as the picture; SAVE puts it into the next free slot. Synth tracks sound in patterns E–H too; Groove sets the song's
  tempo, and has Trip Hop.
- **0.8.24** (2026-12-22): a whole song by its keys: on SONG's keys black 5 the step's bars, 6 and 8 its scene, 7 a step added at the end; the
  knobs there one to the left (K1 bars, K2 track, K3 pattern, K4 scene).
- **0.8.23** (2026-12-22): SONG by its keys: black 9 and 10 go eight steps back and on, lit and drawn as arrows where there are steps.
- **0.8.22** (2026-12-22): the last black key's pulse is eased and in finer steps: it fades out and in softly instead of jumping at the dark end.
- **0.8.21** (2026-12-22): the last black key's pulse goes all the way off and is half as bright.
- **0.8.20** (2026-12-22): the last black key pulses gently wherever it switches the keys to a second view (steps / notes, STEP / ROLL,
  SONG by its knobs / keys): dimmer in the first, brighter in the second.
- **0.8.19** (2026-12-22): SONG by its keys: the last black key, then white 9-16 the step, black 1-4 the track (again: off or on), white 1-8
  its pattern; drawn as the keys in the knobs' place, the lights telling the groups apart (still, breathing, blinking). A looping scene
  takes a changed pattern at the next bar. The instruments are unchanged.
- **0.8.18** (2026-12-22): Duplicate copies a whole pattern, a drum track's too, and the track is on the copy at once; OCT picks the track in
  a page's tools; SONG's end: K3 the last scene again, K4 with every track's pattern copied. Scenes with patterns E-H are known as
  playing. The instruments are unchanged.
- **0.8.17** (2026-12-22): NO CPU shows what takes the time (a bar in the tracks' colours, the dearest effects on the knobs, a knob
  turned left: that one to MIX 0); MASTER's EQ row draws its curve; DIST, FUZZ and AMP as loud as no effect; DUCK starts as Duck on
  track 1 and its SRC stops at T4 (a choice in an effect one step a detent). The instruments are unchanged.
- **0.8.16** (2026-12-22): room in the flash: the small and middle fonts stored in two positions a letter, not four (15.7 KB back,
  the screens look the same). Nothing else changes; the instruments are unchanged.
- **0.8.15** (2026-12-22): a live meter of the hold-down: MASTER's picture a bar at its right, DUCK's picture a bar under its
  name, how far the mix or the track is held down now. The instruments are unchanged.
- **0.8.14** (2026-12-22): MASTER has an EQ, its second row (SELECT): LOW, MID, HIGH and a DJ filter on the whole mix, before the
  compressor; all at 50 it runs nothing. The instruments are unchanged.
- **0.8.13** (2026-12-21): MASTER is the sum's compressor, as a groovebox's: DRIV, SPD, SC (Self, or a track: the whole mix
  pumps on it), MIX; Drive and Filter on the sum gone. DUCK, a new effect for a track's slot: the track gives way while another
  sounds (SRC, REL, MODE Duck or Gate, K4 the depth; presets Pump, Soft, Gate). The instruments are unchanged.
- **0.8.12** (2026-12-21): a new or loaded song no longer takes the old song's last scene (every track resting), and an empty scene
  in the song is a hole, not silence. New is blank (every track Empty until ALGORITHM picks, no notes, no effects). OCT picks the
  track (the last black key held + OCT the octave). SONG: K3 a track, K4 its pattern in the entry's scene; REC + white keys add
  scenes in a row; GLO held lights the entry's scene. SEQ + REC clears, SEQ + PRESETS Groove anew, SEQ + ALGORITHM the speed.
  ARP: OCT -3 .. +3, a second row HOLD PROB VEL SWG, SELECT by rows. FX: the rows a slot after the other, PRESETS the effect's
  presets; the buses' presets; MASTER (GLO four times): Drive, Glue, Filter on the sum. The instruments are unchanged.
- **0.8.11** (2026-12-21): QNT *Show* lights the scale on the keys and corrects nothing; with the LEDs on DIM the scale's light
  stays. A note's length: an earlier step makes it last over the pattern's end, its own last step again makes it one step; a held
  step shows its start and end bright, the steps between dim. The LFO's line fades by its age, its beam fades out at the right edge
  and in at the left; ENV 1's traces fade by their age the same way, and its picture holds still (the time axis only grows, the
  shape keeps the hold of the last note let go, no flash of the plain shape at a new note). Installer: when another tab holds the
  FM-1's connection it asks again, then names the tabs to close. The instruments are unchanged.
- **0.8.10** (2026-12-21): ENV 1 in real time (the envelope as the sound runs over whole beats, 16ths as lines, the last note's
  trace with a beam, the note before faint, a mark where the key went up; Mops: the traces alone, its own laws; Nebel says Filter);
  ENV 2 AMT sets the height (bipolar); our instruments' pictures move with the sound (the filter where the contour has it, a dot on
  the contours, the mixers as they sound, Mutter's step, Kiesel's pills light) and draw smooth curves (KPluginExt.live, KDraw 4 and
  5: live, trail, step, curve); the LFO in the track's colour at depth 0, no depth-0 words; Mops NOIS MOD DET3 and Nebel PWM drawn;
  the installer can put the songs over the ones the FM-1 has. Mutter 20, Stier 15, Kiesel 9, Mops 14, Nebel 15.
- **0.8.9** (2026-12-20): the LFO page draws the LFO as a scope does: a beam runs over its cycles as it runs, the new pass
  behind it, the pass before ahead of it fading from its oldest end (turn RATE or WAVE and compare); no dot. The audio counts the
  LFO's cycles for it; the sound is unchanged.
- **0.8.8** (2026-12-20): step entry on ROLL and the song's slot. A note's key again on its step takes it away (a chord: that
  note); the length is how long the key was held, or SELECT turned while holding; LEN and VEL turned while entering stay; the box
  goes on past the note. PRESETS on ROLL switches what the keys give (Knobs, Length, Velocity, Both) and keeps it. Erasing the slot of
  the song in hand leaves a blank song; an empty slot has *New*; power-on brings the song you were working on (a new one blank), not
  the one written last. A page key leaves the SAVE screen as HOME does. Fune's engines draw their pictures as ours: every knob moves the
  picture (Organ's drawbars, Lofi's chip wave, Drum's pads, Digital's FM wave). Website: the guide page *a song from scratch*.
- **0.8.7** (2026-12-20): Kiesel 8 has kits as its presets: *Classic*, then one for each of Groove's styles (Techno, DnB, Prog,
  Goa, Dub, Jungle, Ambient, Balearic), each setting all eight lanes. A factory preset of a drum plugin can now set each lane
  (LABEL.n=V).
- **0.8.6** (2026-12-20): the instruments' pictures follow every knob of their row (Mutter 16, Stier 11, Kiesel 7, Mops 10,
  Nebel 10). Mops' and Mutter's mixer bars stood one place beside their knobs; now a bar is over each knob. Dotted curves for how far
  an envelope opens the filter, a faint second wave for a detune or beat, and a word with the value (GLIDE, VEL, KEY, DET2, VEG) for
  what has no shape. The sound is unchanged. PRESETS stays on the track's instrument (its presets, then the user's saved from it);
  ALGORITHM goes through MuckeFM's five, then Fune's engines and other plugins after them.
- **0.8.5** (2026-12-19; 0.8.0–0.8.4 skipped): a new screen on every page – one top line with the instrument (the lit page button
  says the page), sub-pages as small bars, the instrument's signal chain as icons with the stage being edited lit, the preset at the
  foot, bigger knobs that glow when turned (softer when a lock moves them while playing), short messages above the knobs, no footer,
  Tips off by default. Smoother instruments (Mutter 15, Stier 10, Kiesel 6, Mops 9, Nebel 9: knob glide, the ladder filter's rounding
  fixed). The installer's *Install everything* and its own room-making; the FM-1 shows ADD / UPDATE THE INSTRUMENTS with a QR code
  when ours are missing or old. A resting channel EQ counts 4 µs, the insert budget is 104 µs (reverb, filter and distortion fit).
- **0.7.0** (2026-12-18): live cues. While a song plays, Claude (MCP `fm1_cue`, console `cue`) asks the FM-1 for changes at a
  musical moment (the next bar, n bars on, the next scene, the chain's end), in groups, for n bars, gliding; a white dot at the reel
  while one waits. A line under the top line: the steps of the scene that sounds (gaps at the bars), else of the pattern. Live mode:
  the reel in the colour of the pitch; a resting track as a rest sign; the instrument's name lighter. Console `live on|off`.
- **0.6.2** (2026-12-18): a calmer top line. The tape reel stands for play and stop (turning or still; green with a song, grey
  without), instead of the ▶ and ■ signs; a track resting in the scene shows a small hushing face instead of *-*; the FM-1's top line
  drops the page icon (the lit buttons say the page), so the instrument has more room.
- **0.6.1** (2026-12-18): the top line says more. While a song or scenes play, the pill after ▶ shows the scene with the pattern
  of the track in hand and what comes (*2A › 3B*); a turning tape reel with the song's step instead of the disc, pulsing while a step loops;
  the live mode turns the whole top line red instead of a LIVE label; the track's instrument in the top line where there is room.
  Website: search and share data on every page, sitemap, questions and answers.

- **0.6.0** (2026-12-17): a big step. MIDI: each track its own MIDI channel in and out (settings → MIDI, *Notes in: By channel*),
  control changes onto the sounds after the MIDI standard, up to eight own CCs a track kept in the song; the MCP server's
  `fm1_midi_setup` sets channels, clock, instruments, presets and CCs and keeps them as a template. Eight patterns a track (A–H; the song
  file adds PAT8, DRM8 and CON8, older firmware still opens it without E–H). Working through a song: GLO + OCT walks its steps (stopped:
  the patterns in hand; looping: the next from the bar), GLO + PLAY goes on with the song from there, GLO + SAVE gives a step its own
  pattern, HOME + SAVE saves the song into its slot from any page. SONG opens on the step you are at.

- **0.5.6** (2026-12-17): a fix: playing a song marked it as changed (not saved) as soon as the song chain switched scenes; the song's
  fingerprint now leaves out the patterns in play, so only a real change counts. The track number breathes for a song not saved
  (lighter and back, in the track's colour) instead of a glow round it.

- **0.5.5** (2026-12-17): a calmer screen. The scene sits in the header (the one playing and the one to come, *3 › 4*) instead of a box
  dropping in at every change; the live mode shows LIVE in the header and its first tip says how to leave it; all boxes and tips fade in
  and out where they rest. A tip draws its keys as button, knob or piano key and says how to switch tips off. A slimmer header: a glow
  round the track number instead of the dot for a song not saved, the level upright, a slim battery.

- **0.5.4** (2026-12-16): a fix, found on a real FM-1: in a song too heavy for it (Beton) the sound stopped for two seconds and began again at
  the same place, over and over. The sound's busiest code (14 KB) now runs from RAM: every demo song plays in full. A song that is still too
  heavy is thinned and goes on: fewer voices, then no reverb and delay, then no second inserts; the sound stops only as the very last
  resort. Nachtzug among the installer's songs.
- **0.5.3** (2026-12-16): SAVE onto a slot that holds another song or preset asks before it overwrites it; a song saved there keeps its own
  name. The website, the README and the hub's card show what the five instruments are modelled on, their schemes and the demo songs.
- **0.5.2** (2026-12-16): the sounds of a song without the song (SAVE, the song, *Sounds*: all tracks, or one onto the track in hand); Vier Mütter
  written anew. A fix: SCALE's second row showed two cards that are none beside LEN and SPD (their knobs set nothing that sounds); they are
  blank now. The guide, the cheatsheet, the help and the manual checked against the firmware and put right; the MCP server knows SPD.

- **0.5.0** (2026-12-16): a track's speed (SCALE's SPD: 1x, 1/2, 1/4, 1/8); notes up to 16 steps from any step, over the pattern's end; in
  the step menu another step sets the length and the menu stays, a chord's notes go together; live recording on a track shorter than 16 steps
  writes on its own steps (it wrote on the bar's); Beton written anew; the installer offers five songs to pick.

- **0.4.0** (2026-12-16): a step held shows alone on the keys (its length; the others, the beats and the playhead dark) until it is let
  go or its menu shut; three new demo songs: Rost, Brecher, Spirale; the installer puts Rost into a second free slot.

- **0.3.1** (2026-12-16): a fix: once the tracker had been opened and left by another page key, no page let a step be held any more (its
  length, a later step, its menu), until the tracker was left with SEQ. Held steps work on the tracker too; SEQ opens the piano roll
  after it; the last black key leaves it for the piano roll.

- **0.3.0** (2026-12-16): the Companion easier to find: its QR code for 2 s after the boot logo (a key skips it; settings > Display >
  Boot QR: Off) and at any time (Display > Companion); the FM-1 has a USB serial number of its own (a hash of its flash part's id), so
  browsers keep the permission over an unplug, and the open Companion connects by itself when the cable is plugged in.

- **0.2.1** (2026-12-16): fixes from an operation check on the emulator (the real firmware played by a script, Licht rebuilt
  with the controls alone): a step that plays, held a moment to see its length, stays on when let go (a tap still switches); a
  page's tip gives way to a balloon (Keys: notes, Scene 5 ...) and shows over no window (SAVE, the settings, a menu); a muted
  track rests in a scene kept (the device's way to a rest); the step entry on ROLL (REC, stopped) in the guide, the help and a tip.

- **0.2.0** (2026-12-16): a new song (CLEAR ALL, a first start) on our own instruments with random presets; HOME + SEQ switches
  the white keys between steps and notes, the last black key too (ROLL / STEP swapped); the other black keys play notes where the white ones are steps; a held step shows its
  length; the playhead runs over the keys on synth tracks too, at the track's length; the steps stay visible with the arp or QNT on.
  From here every release counts the version up (`VERSION`), never a second build under the same number.

- Presets for the genres, Mutter 10, Stier 5, Mops 4, Nebel 4 (the sound unchanged): techno and rumble, acid, dub, DnB and
  jungle, goa, electro, house and balearic, ambient. Mutter 16 presets, Stier 12, Mops 14, Nebel 14; each played and measured
  alone (`tools/preset-audit.sh`), at the level of the ones before.
- Effects, Mutter 9, Stier 4, Kiesel 4, Mops 3, Nebel 3 (toward the originals): the reverb (BUS 1, REV) a feedback delay network
  (dense, modulated, wide) instead of combs; the delay's repeats darker and rounder each time (a tape echo's feedback), the bus
  delay in time with the song (BUS 2 TIME: a note value, 1/8D at the middle). Mops, Stier, Mutter: their oscillators drift a
  little, each its own way, as analogue ones do. Mutter: hard sync and FM band-limited, the FM stalls at zero instead of running
  backwards; Mutter, Stier: the resonance alike over the cutoff (Mutter's HP sings only from ~1 kHz, as the manual says); Mutter,
  Stier, Mops: the bass thins as the resonance rises (the make-up that hid it mostly gone). Kiesel: the velocity as Plaits takes
  its LEVEL input (the accent 1.3 v / (0.3 + v)), no second loudness from the host. Nebel: the ensemble's delay lines cut the top
  (~9 kHz, as bucket-brigade lines do), ENS at the top almost all delayed.

- Mutter 8, Stier 3, Kiesel 3, Mops 2, Nebel 2: the LFO runs free across notes (a sequence moves it); no ENV 1 page where the instrument
  has envelopes of its own (Mutter, Stier, Kiesel); Kiesel: FLT moves each hit's TONE, SHP its DECAY. (Mutter 7: FLT the cutoff,
  SHP the FM amount; before they did nothing.)

- **0.1.0** (2026-12-13): the first public release. Live mode with Live FX, scenes, snapshots; five instruments; style dice and Groove; the
  installer in four steps (firmware, instruments, the demo song Beton, the Companion), on a computer or Android; own package identity
  and USB name; the Hold setting; a step held + a later step sets the note's length; PRESETS starts with MuckeFM's instruments (SEL + PRESETS: Fune's); the Companion (help, recording, mastering, sharing) and the Archiv; the MCP server.
- 0.0.3: Fune's number, used while MuckeFM was being built (not released).
