# Fune — user's guide

Fune is a small groovebox. It has four tracks on the M-VAVE FM-1 and eight on a computer. Each track gets:
- a 16-step sequencer with four patterns (a piano roll, steps, or eight drum lanes)
- a synth engine or a drum kit
- two insert effects

A mixer with two effect buses sits over all the tracks. Songs and presets are saved on the device.

The screens show no instructions. A key that does something is drawn as a keycap, so this guide is where the handling is written down. It is
written for the FM-1 first. The computer, the Cardputer Zero and handhelds with a pad are covered at the end.

## The FM-1's controls

| Control | What it is for |
| --- | --- |
| K1–K4 | the four values of the row in hand: turned slowly, one step a detent (the tempo 1 BPM); turned fast, up to eight. A value with few steps (a list, a note) is always one a detent |
| SELECT (encoder) | moves through rows; held HOME + SELECT changes the track |
| ALGORITHM (encoder) | the engine on a synth page, the effect on FX, the pattern A–D on a sequencer page |
| PRESETS (encoder) | the next or previous preset of the track in hand |
| Page buttons | SEQ, GLO, HOME, SEL (sound), EDIT, ENV, LFO, FX, ARP: a press opens the family's first page, the next press its next page; SEL, EDIT, ENV, LFO and FX: the next row, as SELECT |
| PLAY, REC | play (from the bar's first step) / stop; HOME held + PLAY plays on from where it stopped; arm recording |
| OCT+ / OCT- | (MuckeFM 0.8.12) the next or previous track, round. The octave: the last black key held + OCT (or HOME + OCT, HOME + PRESETS); where the keys are steps, the note a new step gets (C4 at first) moves too |
| SAVE | save, load, name and erase songs; on a synth page, overwrite the preset in hand; when something asks, OK |
| 27 keys | MuckeFM: the 16 lower keys are the steps of the track in hand on every page but ROLL (a drum track: of the lane in hand, the upper keys pick and play the lanes); on ROLL the keys play. Settings' *Keys: Notes* (or HOME + SEQ) plays them everywhere, as Fune did. In the live mode: scenes, mutes, tracks |

Rules that hold everywhere:
- **SAVE is OK, HOME is cancel.** Every question is a box in the middle of the screen with two keycaps at its foot: [HOME]
  Cancel at the left, [SAVE] OK at the right (OK red where something is lost: erase, clear all). The tools, a name and the
  SAVE page's menu answer the same way. While something asks, SAVE never opens the SAVE page and a HOME press never turns to
  the mixer; SAVE and HOME blink.
- **OCT+ / OCT-** only move the octave while something asks (the question stays); otherwise they pick the track (0.8.12), in a page's tools too (0.8.18).
- **A page button held + SELECT** opens that page's tools (see *Tools*). SEQ held alone a moment opens them too.
- **HOME held** a moment raises a list of what HOME + another control does, in words, keys square and knobs round (ARP Song Dice, GLO the live mode, REC undo, SELECT the track,
  PRESETS the octave, K1–K4 the default; under them FX + a white key, the punch-in FX). Its light breathes softly, and a note says that it can be held until the list was seen (Tips Off too); let go of HOME and the list stands (MuckeFM 0.8.33): HOME again opens the settings, any other key or knob closes it and does nothing else. Held
  while something asks, HOME only cancels it.
- **HOME held + K1–K4** sets that value back to its default (its card shows it, as a turn does).

**The frame (MuckeFM 0.8.5).** On the FM-1 every page is built the same, top to bottom: the top line, one line (below); the page's
picture; a knob band of four knobs for K1–K4 (name, ring, value; grey with *-* where the knob does nothing here). A knob just
turned glows in the track's colour for a second, then fades; while it plays, a knob whose value a lock, a recorded move or a recall
changes glows softer, and the band shows the playing step's lock. On the sound pages (SEL, EDIT, ENV, LFO) the picture carries the
signal chain as small icons in a column at the right (the stage the knobs set lit in the track's colour), bottom left the preset
(*INIT* when none, *\** when changed), bottom right the lit stage's name with a dot a row of four values (filled: the row in hand;
SELECT goes to the next). ENV says at the foot where the envelope goes and writes the segments' times in the graph. Pages without a
chain name their rows with pills (a bus, SCL, Kiesel's lanes); Mutter's five rows are a small map (a line a row, a bar a value).
There is no footer: short statuses (Saved, errors, *Preset: <name>*, *<Instrument> · MuckeFM / Fune / Plugin*, *Oct +1*, the
tempo, the pattern, Undo) show for a moment just above the knob band; questions (*Erase song 3?* HOME Cancel / SAVE OK) stay
until answered. Lime is only for play and Live FX; the rest is in the track's colour.

**Tips (MuckeFM).** Off out of the box since 0.8.5 (also after the update). Settings > Display > Tips On: opening a page shows one
of its hidden key combinations for four seconds (SYNTH: SEL + PRESETS for Fune's sounds; STEP: a step held + another step for the
note's length ...), the next one each time, round, and the pages' key hints show as a status (FX: *ALGORITHM picks the effect*;
the tracker: *PRESETS picks the column*; a step held: *K1-4 lock step · SELECT nudge*; the drum lanes). The same page opened again
within 20 s shows none; turning a knob drops it out of the way. Off: none of these; statuses and questions always show.

## First start

On the first start Fune opens an empty song: (MuckeFM) track 1 on Mutter or Kiesel, the others each on another of our
instruments, each on a random preset (without our instruments: Fune's first engine), 120 BPM, nothing playing. (MuckeFM 0.8.12) *New* and *Clear all* leave every track Empty instead: no instrument (silent, ALGORITHM picks one), no notes, no effects. Play the keys to hear the track in hand. After that Fune opens the song you saved
last, unless *Restore last* is off in the settings.

The top line of the screen shows:
- the track in hand (its number in its colour)
- the transport
- the preset's name
- the tempo
- the meters
- the page (MuckeFM: on the FM-1 the sound pages show only the instrument, the lit page button says the page; other pages a short subtitle, *Insert 1*, *Scale*; SAVE, the settings, PAGES and the live mode their name; where a page button has two or three pages, small stacked bars left of the tempo, the one shown white)

## Tracks and the mixer

- **HOME** opens the mixer: a strip per track, its meter and its level; the knobs LEVEL PAN BUS1 BUS2 of the track in hand.
- **HOME again** (0.9.5: one desk): its next panel on the knobs, round, as SELECT: *Mix*, *EQ*, *Sound* (the track's four macros, its most-used values), *More* (four others). Black 1-4 mute, 5-8 and OCT pick the track.
- **Change track**: OCT+ / OCT-, or HOME held + SELECT.
- **Mute and solo**: GLO held + a black key: 1–4 (MuckeFM 0.8.35) switch tracks 1–4 off and on in the scene sounding (the song's; with no scene: a mute; the live mode's mutes leave the song alone), 6–9 solo them (the mutes' layout an octave up; 5 does nothing).
- **A drum lane's mute**: on a drum track, SEQ held + the lane's black key (again: back). The lane is dimmed and its steps
  are silent; while SEQ is held the black keys light the lanes that sound. Lane mutes are not saved with the song.
- **Scenes**: GLO held + a white key (see *Scenes and the song*).
- **TRACKS** (in the page menu on a computer) lists the tracks one above another.

## Playing and recording

- The keys play the track in hand. OCT+ / OCT- pick the track; the last black key held + OCT, HOME + OCT or HOME + PRESETS move the octave.
- On the FM-1 the keys play at 100 unless the settings' *Velocity* is Keys or Soft: then as hard as they are pressed (the seven highest keys, C#5 to G5, cannot be read: they play as hard as the last key that was). Recording keeps it.
- To record live, press REC, then PLAY. Notes go into the pattern as you play, on the nearest step: a note played a little early lands on the beat. A note's length is how long you held it.
- **Count-in**: with *Count-in* on in the settings' *Metro* tab, REC then PLAY counts a bar first. A balloon shows a red ring
  whose arc is the bar still to come and the beats left inside it, an arrow, and the record circle; recording starts when it
  runs out.
- **A take can be undone**: one live recording pass (REC on, playing, until REC goes off or the transport stops) is one undo
  step. After it, REC's light stays dim while HOME held + REC can take the whole pass back (held 0.6 s: it comes back).
- **The metronome** sounds only with REC armed, while the transport runs (stopped, or not armed: silent). Turn it on in the settings' *Metro* tab. There you also choose its sound
  (Beep, Click, Wood) and whether a bar is counted in before recording starts.

## The sequencer (SEQ)

**A track's length (MuckeFM):** hold SEQ and press white key N: the track plays N steps (1–16), each track its own (8 against 16,
7 against 16 …). Also ARP twice, the row LEN. Then LOWS (0.8.30): Dry keeps the track's low end (under some 160 Hz) out of its effects and sends. Beside LEN SPD (or, 0.8.12, SEQ held + ALGORITHM): the track at 1x, 1/2, 1/4 or 1/8 of the speed (sixteen steps at 1/4: four bars), from step 1 in
the bar its pattern begins in.

A synth track holds 64 notes over its four patterns. When 8 or fewer are left, ROLL and STEP show a note and the count in
the picture's corner; a note that does not fit is refused with a shaking balloon (a note and 0).

SEQ opens ROLL. Each further press moves on: ROLL, then STEP, then the tracker view, then ROLL again. On a drum track the
turn is DRUM, then the tracker view.

- **ROLL** is a piano roll. SELECT moves through the steps and the notes of a chord. K1–K4 set the note's time, pitch, length and
  velocity. Time moves the note in twelfths of a step, a twelfth a detent (a fast turn crosses several); the card shows the step and the twelfths off it
  (*5*, *5+3*, *5-2*), and past +6 or -5 the note goes on into the next or the previous step, so one knob takes it anywhere. The
  chord's other notes and the length stay; HOME held + REC takes the turn back. A note's length stops at the next note.
- **STEP** shows the steps of the track.
- **DRUM** (on a drum track) has eight lanes. The black keys pick a lane, the white keys set its steps.
- (MuckeFM 0.8.43) **A lane's own way**: EDIT's last row on a drum track, for the lane in hand: *FX* (*1+2* both inserts, *2* the second alone, *Dry* past them), *BUS1*, *BUS2* (its own sends,
  before the inserts). A held step, PRESETS two clicks: K2 the same *FX* for that hit alone.
- **Patterns**: ALGORITHM picks pattern A, B, C or D of the track. While the music plays the change waits for the next bar (the balloon shows a ring counting down the beats left, 4 3 2 1, and *A→B*; MuckeFM 0.8.5 on the FM-1: a status says *Pattern B* and the top line's pill shows *A▸B* blinking until the bar; ALGORITHM again goes on from the one that waits, turning back to the one playing lets the wish go); stopped, it changes at once. Playing the chain, it leaves the chain; a track resting in a scene sounds again.
- **Condition** (the Prob card): the fourth card on STEP and DRUM, for the step in hand. A step can play 100, 75, 50 or 25 % of
  the time (drawn faint), or on some passes of its pattern: *1:2* and *2:2* every other pass, *1:4* .. *4:4* one pass in four,
  *1st* only the first pass, *!1st* every pass but the first. Passes count from when the pattern starts playing or is switched
  to. A step with a condition has a short line over it.
- **Holding a step** (STEP and DRUM): hold a step's white key and the knobs work on that step alone; let go and they are back.
  - K1–K4 *lock* the value on the card under them for this step only: the step plays it, the track keeps its own. The cards
    show the last SOUND or EDIT row you looked at (or the mixer's Level and Pan, after you turned them there). A locked value
    is white, the others faint, with a mark where the track's own value stands. A step with locks has a dot in its corner.
  - HOME + K1–K4 takes that lock off.
  - SELECT moves the step earlier or later, in twelfths of a step (5 early to 6 late): its line moves left or right.
  - ALGORITHM strikes it 1, 2, 3 or 4 times within the step (a ratchet): 2 to 4 lines.
  - Another step's key (a synth track; MuckeFM: on every page whose keys are steps): the held step's notes last up to that step (an empty step gets a note
    first); shorter works the same way. MuckeFM 0.8.11: an earlier step's key makes them last over the pattern's end, round to it; the notes' own last
    step again: one step long. The same key twice quickly: a copy there instead.
  - On DRUM another step's key (before MuckeFM 0.8.11 also an earlier one on a synth track) copies the step there: its notes, locks, timing, strength and condition.
  - Let go without turning anything: the step switches on or off, as a press always did (MuckeFM: one that plays, held 0.4 s to look at it, stays on). Once you turned something it stays
    as it is.
  - On a drum track K1 is the hit's strength (Soft, Mid, Hard; drawn darker or brighter), K2–K4 lock the lane's values.
    With the setting Velocity on Keys, a hard hit while recording goes in as Hard.
  - Motion recording (MuckeFM): with REC on while it plays, turning a value of the track's sound, its level or pan (a knob, a
    MIDI control) keeps the move as locks on the steps the track plays meanwhile. They play back from the start of their step,
    whether a note starts there or not, so a filter sweep runs over held notes too. (0.9.5) The last black key held + that knob takes every one of them off in the pattern in hand (a drum track: the lane in hand's), its value kept; HOME + REC has them back. HOME + K1–K4 on a held step takes one off. PRESETS on a held step (STEP, DRUM) brings the mixer's level, pan and sends onto the knobs, turned back the sound's.
  - A song holds 116 locks and 31 drum hits off their time or struck again. When 8 or fewer are left, a lock and the count
    show in the picture's corner (red at 0); a full pool refuses a new one and keeps every one it has.
- **(MuckeFM) The same on every page.** Where the 16 lower keys are steps (every page but ROLL; Settings' *Keys: Steps*, and a drum
  track always) a step key works as on STEP: it switches when you let go of it untouched; held, another step's key sets the length
  (an earlier one round the end; a drum track: a copy), the same key twice quickly copies. Only on STEP and DRUM do the knobs lock values.
- **(MuckeFM) The step menu.** Hold a step's key a moment without turning anything (as long as SEQ for its tools, the *Hold*
  setting) and a box opens for that step, on every page and in the web app: K1 its condition (100 %, 75 %, 50 %, 25 %, 1:2, 2:2,
  1:4 .. 4:4, 1st, !1st, Fill, !Fill), K2 its velocity (a drum hit: its strength), K3 its length (a synth step: 1 .. 16, *max* where the same note comes again), K4 its ratchet
  (1x .. 4x). SELECT moves the row and ALGORITHM turns it too. An empty step held long gets its note (its hit) first. The box stays
  when you let go of the step; SAVE, HOME or the step's own key closes it. On a synth track another step's key sets the
  length up to it (an earlier one: over the pattern's end and on from its start) and the box stays; on a drum track any step key closes it.
- **The tracker view** shows the same notes as a table: a row per step, a column per track.
  - SELECT moves through the rows (steps), as on ROLL. (MuckeFM 0.8.5) PRESETS moves between columns (tracks), on the same row;
    K1–K4 set what the knob band shows, as on the page under it (STEP, DRUM: BPM, SWG, LEN, PROB).
  - The keys write a note into the row.
  - On a drum column the white keys are the lanes' pads.

## Scenes and the song (GLO)

A **scene** is what every track plays at once: a pattern (A–D) or a rest. There are sixteen, one on each white key.

- **GLO held + a white key** launches that scene. While the music plays, every track changes together at the next bar
  (the balloon shows the same ring and *3→5*); press the key again before the bar to let it go. Stopped, it changes at once. The scene
  loops until you launch another.
- (MuckeFM 0.8.37) **GLO held + ALGORITHM**: another instrument for the track in hand in the scene sounding, taken on the bar (the first detent only
  shows it); the other scenes keep the track's own. An instrument is on a track once: its sound the same in every scene that plays it there.
- (MuckeFM 0.8.41) **GLO held + PRESETS**: a sound of its own for the pattern in hand, the same instrument's, a drum's lanes too: the track's, then the ones
  its patterns have, then a new one, a copy of what sounds. It comes with the pattern on the bar; a scene's other instrument goes before it.
- **GLO held + an empty white key** keeps what plays now in that scene (the balloon: *Scene 5*). A used scene is never
  overwritten from the keys: use SONG's *Store*.
- (MuckeFM) **A scene keeps Live FX.** Lock one or more Live FX (FX held, a white key tapped twice: Duck, High, Roll …), then keep
  the scene (an empty key, or *Store*): whenever the scene plays, from a key or the song, those effects play with it, at the
  depth, rate and tracks they had, and stop when the next scene comes. *Low* and *High* fade in over the scene's bars (a riser
  before a drop; a launched scene: over 8 bars). Stored with nothing locked, the scene has none. They are saved with the song; an
  effect you play yourself on top wins.
- A track that **rests** in a scene is silent while the scene plays; its mute is not touched. Changing that track's pattern
  with ALGORITHM brings it back.
- While GLO is held the key lights show the scenes (off: empty, dim: used, bright: playing, blinking: waiting for the bar)
  and which tracks sound, and the solos, on the black keys. Hold GLO a moment and a strip rises at the bottom of the screen with the same
  picture, laid out as the keys.

GLO opens SONG, then BUS 1, then BUS 2.

**SONG** is the song, a **chain** of scenes: each column an entry, a scene played for so many bars (the ruler says *3x4*:
scene 3, four bars). After the last entry comes its end, *Stop* or *Loop*.
- SELECT picks the entry. K1 sets its scene, K2 its bars (1–16). (0.8.12) K3 picks the track, K4 its pattern in that scene (– a rest, A–H): the scene itself changes, so every entry that plays it follows; an empty scene starts with every track resting. GLO held lights the entry's scene on the white keys.
- On the end's column, K1 adds an entry (the scene playing) and K2 chooses Stop or Loop. (0.8.18) K3 adds the last scene again as a new scene, K4 with each track's pattern copied too.
- (0.8.20) The last black key pulses gently wherever it switches the keys to another view (steps / notes, STEP / ROLL, SONG by its knobs / keys): dimmer in the first view, brighter in the second.
- (0.8.34) While it plays the black keys go with the sound: 1-4 how loud each track is where they are the tracks (here, GLO held, the live mode), 1-8 a drum track's hits, as hard as they are.
- (0.8.19) The last black key: SONG by its keys (drawn in the knobs' place). White 9–16 the entry, (0.8.23) black 9 and 10 eight entries back and on, (0.8.24) black 5 its bars (1, 2, 4, 8, 16), black 6 and 8 its scene down and up (the knobs one to the left there: K1 bars, K2 track, K3 pattern, K4 scene), black 7 an entry added at the end, black 1–4 the track (again: off or on in this
  scene), white 1–8 its pattern A–H. The same key, REC or another page ends it.
- PLAY plays the chain from the entry in hand, then stops or starts again from its first entry.
- Launching a scene while the chain plays leaves the chain: that scene loops.
- **Play it, then keep it**: everything you launch after PLAY is remembered with its bars. SONG's tool **Take** makes
  that the chain.

SONG's tools (GLO held + SELECT): Insert (the scene playing, before the entry in hand), Duplicate, Delete, Take, Store (what
plays now, into the entry's scene), Dynamite (the chain, or the chain and every scene) and Undo.

The tempo and swing are K1 and K2 on STEP, DRUM and the tracker (MuckeFM: K3 there is the track's length, LEN; K4 the step's
condition). On the FM-1 the clock source (internal or a MIDI clock in) is set from a computer (the MCP server's
`fm1_midi_clock`); on a computer it is on the Connect tab.

**Tap tempo**: hold SEQ and tap PLAY in time (the music keeps playing or stays stopped). From the second tap the tempo follows;
it is the mean of the last four taps, and a pause of two seconds starts again. The balloon shows the tempo and, as dots, the
taps counted. Following an outside clock, the taps change nothing.

## Live mode (MuckeFM)

HOME held + GLO turns the live mode on; HOME alone (or HOME + GLO again) turns it off. A page button (SEQ, SEL, EDIT, ENV, LFO,
FX, ARP, GLO) leaves it too, onto that page. Every other control has one job there, and nothing can be erased by mistake:

| Control | Does |
| --- | --- |
| White keys 1–16 | launch scene 1–16 (playing: at the next bar) |
| Black keys 1–4 | mute track 1–4 |
| Black keys 5–8 | pick track 1–4 |
| K1–K4 | the mixer's panel in hand (0.9.5: the live mode is the mixer) |
| ALGORITHM | the picked track's pattern A–D (playing: at the next bar; shown as A>C until then) |
| SELECT | the mixer's panels: Mix, EQ, Sound, More |
| OCT- / OCT+ | the track before or after (they blink) |
| Black keys 9, 10 | the set: the song slot before / after (its name over the strips for a moment) |
| Black key 11 | load that song: stopped at once; playing, it waits (blinking) and loads at the stop; again: let go |
| REC | a mark: the sound of all four tracks kept (values, effects, mixer; REC pulses, the screen says REC: ZURUECK). Turn what you like, here or on the pages; REC in the live mode again: everything back as it was. Tempo, key and length stay as they are now. (Motion recording: on the pages, not here) |
| PLAY, PRESETS, MASTER, SAVE | as everywhere |
| FX held + white keys | Live FX (Duck = the pump on the kick, Rpt/Roll = stutters, Low/High = filters…), tap twice = locked; FX held + black keys and K1–K4 as on any page. FX let go alone: out, onto the FX page |

The screen is the mixer; the title says LIVE, the scene sounding and the one waiting. A line over the strips comes when there is something to say: the chords, the live effects that play, the next song, the sound marked with REC.

## Sounds

Turning a knob shows a faint mark where the value stood before you touched it (on the knob's ring, a card's gauge, the
mixer's fader), until you let go for a moment. PRESETS over a sound you changed still refuses the first turn (it shakes);
the second turn lets the changes go, but HOME held + REC brings them back once.

The synth pages are Sound (the SEL button), EDIT, ENV 1 / ENV 2 and LFO. (MuckeFM 0.8.36) On Stier and Mutter ENV opens their own envelopes' rows first, then ENV 2. (MuckeFM 0.8.35) The LFO moves nothing until it is
sent somewhere: SELECT to Dest (pitch, filter, shape, level) or More (TO: the pan, a send, a value of the engine; AMT: how far; SYNC: RATE in the song's time). (MuckeFM 0.8.5) On the FM-1
they are rows of four, a dot each at the lit stage's name (bottom right); SELECT walks the rows, the knob band shows the row in hand.

- **ALGORITHM** on a synth page picks the engine: MuckeFM's own five, round (a status names it: *Mops · MuckeFM*). SEL held + ALGORITHM: the bin, Fune's built-in engines and other plugins (*· Fune* / *· Plugin*); with none of MuckeFM's installed, SEL and HOME show *No instruments* and a QR code to the installer, and ALGORITHM alone does nothing, round too; ALGORITHM alone from there: back to MuckeFM's. Each engine keeps its own values per track, so turning back brings the sound
  back.
- **PRESETS** steps through the sounds, round: MuckeFM's own instruments' presets (in ALGORITHM's order), then your own (MuckeFM).
  SEL held + PRESETS: the bin's, Fune's factory sounds and other plugins' presets, round too; PRESETS alone from there: back to
  MuckeFM's. A preset of another engine switches the track to it. When a sound has changed since its preset, the name shows a `*`.
- **To keep a sound**: on a synth page press SAVE, then SAVE again in the dialog (HOME keeps the preset as it was). This overwrites the user preset in hand. A new
  user preset is made from the SAVE page.

| Engine | Sound |
| --- | --- |
| Retro | two oscillators, a sub and noise into a filter |
| Phase | phase distortion: two lines, each with its own DCO, DCW and DCA envelope |
| Trio | three chip-style oscillators and a filter |
| Lofi | a pulse with motion (sweep, vibrato, arpeggio) and noise |
| Organ | nine drawbars, rotary, percussion and click; it plays as a gate (no envelope pages) |
| Digital | two FM operators |
| Formant | a sung vowel (three formants, a glide from one vowel to another), with a moving vocal tract on its page; on every device, the FM-1 too |
| Drum | eight lanes of synthesised pieces (and three samples) |
| Sampler | a WAV file across the keys or in slices, and recording (on a computer and the Cardputer Zero, not the FM-1) |
| Granular | the Sampler's files as a cloud of grains (the same devices) |
| SoundFont | a preset of an `.sf2` file (the same devices) |

There are 77 factory presets: 12 each for Retro, Trio, Lofi and Digital, 11 for Phase, 8 for Formant, 4 for Organ, and 6 drum kits. There
are 24 user preset slots.

**ARP** opens the arpeggiator: Mode, Rate, Oct, Gate and, SELECT past Gate, **Hold**: on, the keys you let go keep the arp
going; keys played after all were let go start a new set; turning Hold or the arp off, or stopping, lets them go. ARP again opens **SCL**, the scale: ROOT, SCL (the scale), QNT and TRN (semitones, moving
the keys and MIDI in). QNT says how the scale plays:

| QNT | The keys and MIDI in | The steps |
| --- | --- | --- |
| Off | as they are | as written |
| Snap | the nearest note of the scale | as written |
| White | the white keys walk the scale from C4, the root; the black keys are silent | as written |
| Seq | as Snap | snapped to the scale as they play |
| Seq+T | as Snap | moved by TRN, then snapped |
| Show | as Off (TRN moves them) | as written; the keys only light the scale, a guide |

With QNT on (Show too), the FM-1's keys show the scale where they play notes (ROLL, or *Keys: notes*): its notes dim, the root brighter.

## Effects

**FX** shows the track's two insert slots.
- In an empty slot, turn ALGORITHM to insert an effect: Dist, Cho, Dly, Rev, Gain, Filter, Fuzz, Wah, Crush, Phaser,
  Tremolo, Wobble, Noise, Pitch or Amp.
- K1–K4 set its values. K4 is the mix. (MuckeFM 0.8.12) An effect with more values has a second row; SELECT goes FX 1, its
  second row, then FX 2 and its second row.
- (MuckeFM 0.8.12) PRESETS turns through the effect's presets (3 or 4 each), its values and mix set, the name shown.
- A value with two positions is drawn as a switch.
- A value that picks a wave is drawn as that wave.

- (MuckeFM) An insert that finds no room in the effects' store (the FM-1: 80 KB, the buses' ~35 KB in it while sent to) or would
  take the track past its share of time is left out: NO ROOM in red under its name.
- (MuckeFM 0.8.17) NO CPU (the inserts together past their time): the picture shows that time as a bar, each running insert in its
  track's colour, and what this one needs; the knobs are the four dearest inserts, a knob turned left takes that one to MIX 0 (kept;
  at MIX 0 an insert runs and counts nothing). DIST, FUZZ and AMP come out as loud as no effect.

**BUS 1 and BUS 2** (GLO) are shared effects. Each track sends to them from the mixer.
- BUS 1 is a reverb (MuckeFM: a feedback delay network, dense and wide): SIZE, DCY (0.2 .. 4 s), TONE, RTN.
- BUS 2 is a delay in time with the song (MuckeFM): TIME is a note value (1/32 .. 1/1, triplets and dotted; 1/8D at the middle),
  FB the repeats, each one a little darker and rounder than the last (a tape echo's feedback), TONE, RTN. Longer than the line
  holds (~0.54 s on the FM-1), a time is halved on the grid.
- (MuckeFM 0.8.12) PRESETS on a bus: BUS 1 Room, Hall, Plate, Big; BUS 2 1/16, 1/8, Dotted, Dub (RTN stays).

**MASTER** (MuckeFM, GLO four times; 0.8.13): a compressor on the sum of all tracks, the song's. (0.8.14) SELECT, second row: an EQ
before it, K1 LOW, K2 MID, K3 HIGH, K4 FILT (KANAL's bands and DJ filter; all at 50 it runs nothing). First row: K1 DRIV how hard (0 off: nothing
runs), K2 SPD how fast it lets go, K3 SC what it listens to: Self (the sum) or a track T1 .. T4 (the whole mix pumps on it), K4 MIX.

**DUCK** (MuckeFM 0.8.13), an insert: the track gives way while another track sounds (its level followed, the track's fader down). K1
SRC the track it listens to, K2 REL how fast it comes back, K3 MODE Duck or Gate (the track sounds only while the source does), K4 (MIX)
how deep. Presets Pump, Soft, Gate. (0.8.15) Its picture: a bar, live, how far the track is held down; MASTER's picture has the same at its right.

## Tools

A page button held + SELECT opens that page's tools and picks a row; let go, and the list stays open. On SEQ, holding the button for half a second opens them as well.
- K1–K4 set the tool's values. You hear the result at once.
- SAVE does it; HOME lets it go (the list's foot shows both keys). (MuckeFM 0.8.18) OCT+ / OCT- go to the next track.

**Style (MuckeFM)**, the first tool of SEL and EDIT: a new sound at random, but only inside ranges a style has. K1 (AMT)
how far (100 % a new sound, less a nudge), K2 (STYL) the style (Techno, DnB, Prog, Goa, Dub, Jungle, Ambient, Balearic): **Techno** (Mutter kicks and metal, Stier rumble, Acid squelch,
Kiesel tight or metallic, Mops dark stabs, Nebel dark pads), **DnB** (reese basses: detuned, gliding; snappy high drums; wide
bright pads), **Prog** (smoother, filters half open, long tails, slow pads), **Goa** (rolling plucked basses, screaming resonant
leads, bright shimmering pads, punchy short drums). **ALGORITHM rolls again** (each detent a new roll, heard at once, also while it plays); SAVE keeps the one you hear, HOME lets it go; HOME + REC undoes it later.

**Groove (MuckeFM)**, a tool of SEQ: patterns to start from, in a style (K1: Techno, DnB, Prog, Goa, Dub, Jungle, Ambient,
Balearic). K2 says what: **A-D** writes this track's four patterns as a song's parts (A intro, B main, C break, D build: the
transition, a roll, the kick out before the drop, the bass running up); **This** the main part into the pattern in hand; **Song**
every track's A-D, scenes 1-4 as those parts, the chain (intro 8, main 16, break 8, build 4, main 16, intro 8) and the style's
tempo; HOME lets it go and HOME + REC takes the whole song back; **Part** the pattern every track plays now
(SEQ held + ARP does it at once). This and Part go by the song's own notes: its key, its scale, the chord that sounds. Groove rolls too: ALGORITHM gives another take (ghost hits, other
bass notes, another chord voicing) on the same parts.
A drum track gets all eight lanes, a synth track what
its engine is for, in the track's key: a bassline (Stier, Acid, Mops, the others), chords (Nebel), a percussion line (Mutter).

**Song Dice (MuckeFM 0.8.25; 0.9.5 the board)**, after power-on and with HOME held + ARP: a key gives a whole song. Three screens, OCT- and OCT+ between them while it plays: *one sound*, *the board*, *the song*.
On the board white 1-4 change the drums, 5-8 the bass, 9-12 the melody and the chords, 13-16 tempo, swing, space and key: soft a little, hard far; K1-K4 (black 1-4) the drums, bass, voice, chords anew; the last black key a new song, black 6 the one before; SELECT the genre, PRESETS its kind.
One sound: each white key a value of the instrument, the last black key a new sound, SAVE a preset of your own. The song: white 1-7 a part, 8-16 another genre, the last black key held + white 1-7 that part alone, black 8 other effects (held with black 1-4 only that track's, with white 1-7 another Live FX for that part).
REC goes between LIVE (nothing stops: what is pressed is loaded, the last black key fires it, a new song asks first) and PRODUCTION (at once). ARP: the white keys are chords for the whole song. Black 10 goes out to the four tracks and back. SAVE keeps it in the next free slot (none: it asks which one goes), EDIT goes to its pages, HOME brings the old song back.

The tools act on the pattern: Fill, Euclid, Random, Shift, Reverse, Duplicate, Dynamite (the clear) and others, depending on the page.
(MuckeFM 0.8.18) Duplicate: K1 TO the pattern it goes to (the whole pattern, a drum track's too; there K2 WHAT Lane: the lane alone); kept with SAVE, the track
is on the copy at once. OCT+ / OCT- in the list: the next track.
Dynamite's K1 says how much: on a synth track the pattern in hand (One) or every pattern of the track (All); on a drum track
the lane in hand or every lane. Undo brings all of it back.
**Undo** with HOME held + REC: each press goes one step back (a value turned, a step, a tool, a recording pass, the sound a
PRESETS turn let go). Keep REC held with HOME (0.6 s) to go one step forward again. While HOME is held and there is something to
undo, REC blinks. The FM-1 keeps the last 32 steps, the other devices 256. A tool, a take and a PRESETS turn keep the whole track,
one at a time: undoing past an older one stops there.

A page button held for a moment (SEL, FX, EDIT) raises a strip from the bottom of the screen: the SELECT key, an arrow, and
the pictures of the tools SELECT would open. GLO held shows the scenes and mutes instead.

## Saving

SAVE opens the song slots (six on the FM-1). Choose a slot with SELECT, then press SAVE for its menu (it opens on *Save*);
SELECT picks the row, SAVE does it, HOME backs out a step. ALGORITHM switches between Song and Sound.

(MuckeFM) *Sounds* on a song loads its sounds without the song: then *All tracks* (each track takes the sound of the song's track of the
same number; asked first where the song in hand has changes not saved), or one of the song's tracks, onto the track in hand (undo brings the
old one back). A sound is what a preset holds: the notes, scenes, tempo, key and mixer stay. An instrument that is not installed: that
track stays as it was.

(MuckeFM) *Save* onto a slot that holds another song (or another preset) asks first: SAVE overwrites it, HOME keeps it. The song goes in under
its own name. Back into the slot it came from it goes without a question.

| Action | Keys |
| --- | --- |
| Save where the song came from | SAVE, SAVE, SAVE |
| Load | SAVE, the slot, PLAY (stopped). Or: SAVE, the slot, SAVE, SELECT to *Load*, SAVE. If the song has changed since it was loaded or saved, a dialog asks first: SAVE (or PLAY) loads, HOME keeps the song |
| Name | SAVE, SAVE, SELECT to *Name*, SAVE; then K1 moves the cursor, K2 picks the letter, SAVE finishes (HOME lets it go) |
| Erase | SAVE, SAVE, SELECT to *Erase*, SAVE; a dialog asks: SAVE erases, HOME keeps it |

**Saving while playing**: Save in the menu (or SAVE over a user preset on a synth page) no longer asks you to stop. It waits:
a ring appears left of the tempo, and the song is written when you stop (the FM-1's flash write silences the sound, so it
never happens while playing). Press SAVE again before stopping to cancel. Renaming and erasing still need the transport
stopped.

**Changed since saved**: a small dot left of the tempo means the song differs from what was loaded or saved last. Put a
change back and the dot goes too. When the battery runs low (its picture turns red), the dot turns red as well: save now.

Songs and presets can be copied to and from a computer as `.fune` files ([TRANSFER.md](TRANSFER.md)).

## Settings (HOME held, then HOME again)

| Tab | Rows |
| --- | --- |
| Display | the LEDs (the FM-1), screen off, (MuckeFM) *Tips* (Off out of the box; On: each page opened shows one of its hidden key combinations, the next one each time; the row was called Help before 0.8.5); (MuckeFM) *Hold*: how long a hold takes – SEQ to its tools, a step to its menu: Normal 0.8 s, Long 1.2 s, Short 0.5 s (Fune's); (MuckeFM) *Scope*: the oscilloscope's window, Normal (~12 ms), Long (~23 ms), Short (~6 ms); System: (MuckeFM) *USB audio*: Standard (USB audio 2.0 for any computer or phone) or Companion (a vendor stream the MuckeFM Companion reads straight over WebUSB: Android's audio left out, stereo, every sample; the FM-1 reconnects when it changes) |
| System | restore last (open the last song at start), clear all (a dialog asks: SAVE clears, HOME keeps the song), about; on the FM-1, USB level (Fixed: full level whatever the volume knob; Volume: as the knob) and Velocity (Fixed: every key plays 100; Keys: as hard as it is pressed; Soft: the same, more for a light touch) |
| Metro | the metronome, its sound, count-in |
| Connect | on a computer and the Zero (the FM-1 has no Connect tab: it hears every channel, and its clock source is set from a computer): MIDI in, channel, clock (internal or external), *Learn* and *Link* (below) |

## MIDI

- **In**: notes (to the track in hand), the clock and pitch bend; over USB and TRS on the FM-1. Control changes: on a computer
  and the Zero, CC 7 the level, CC 10 the pan and CC 16–19 the four macros of the track in hand (and what a controller's
  profile maps); on the FM-1 only CC 100 (opens page N) and CC 102 (play / stop), the others are not heard.
- **Out**: the keys and the sequencer's notes, one channel per track. Drum lanes go out as General MIDI notes: BD 36, SD 38,
  CH 42, OH 46, CP 39, LT 45, HT 50, RS 37. When Fune runs on its own tempo, the clock goes out too, with Start and Stop (Continue after HOME held + PLAY).
- **The FM-1 over USB** is also an audio interface: a computer can record it (the device "MuckeFM"; Fune's own builds: "Felucca"). By default it
  records at full level whatever the MASTER knob says (the knob sets the headphones and the line out only); the settings'
  *USB level* set to Volume makes it follow the knob.
  (MuckeFM) To record on an Android phone, set *USB audio* (settings, System) to Companion and record in the MuckeFM
  Companion: stereo, every sample. On a computer keep it on Standard. The Companion's tab 3 explains it under *How recording works*.
- **On a computer**, Fune shows up as the MIDI source "Fune". To map a controller's knobs, use *Learn* in the Connect tab:
  1. Press OK on *Learn*.
  2. Touch the knob, fader or button on the screen.
  3. Move the controller's knob.

  The mapping is saved in a profile per controller ([CONTROLLERS.md](CONTROLLERS.md)).

## The web app

The pages have the same names as everywhere else, in words: Home, Seq (Roll, Step), Sound, Edit, Env, LFO, FX, Arp, Glo. On a computer
or a tablet the header has a tab for each (Arp is in the page list), the page you are on lit in the track's colour; a phone's header
holds Glo, Seq and Home and the rest are in the page list (Pages, in the right column). The speaker mark in the header is
Audio: it starts the sound, it is not the Sound page.

With a keyboard the digits open the pages as on the Mac app and the Cardputer Zero: 1 Home, 2 Seq, 3 Glo (held), 4 Sound,
5 Edit, 6 Env, 7 LFO, 8 FX, 9 Arp, 0 the page list. The letters play notes. More: `docs/WEB_ALPHA.md`.

With a mouse:

| Action | Does |
| --- | --- |
| Double click a track (a mixer strip, a Home or Tracks tile, a tracker column's head) | opens its Sound page; a single click only selects the track |
| Double click a value | back to its default (as Option-click) |
| Double click the preset's name (the header) or the song's name (Save) | write it in place: Enter keeps it, Esc lets it go |
| Right click a track | Sound, Name, Copy sound, Paste sound, Duplicate to another track, Clear notes, Mute, Solo |
| Drag over steps (Step, Drum) | they all take the first step's new state; Shift-click: every step from the last one clicked |
| Shift + drag, Shift + wheel | turns the value finely |
| The pointer over a value | its edge lights (the wheel turns it); a knob's ring lights |
| On Roll: click a note, Shift-click, drag a frame | select notes (a click on the empty grid draws one) |
| On Roll: drag a selected note; its right end | moves every selected note; sizes it |
| On Roll: Delete, Cmd+A, Cmd+D, the arrows (Shift: an octave), Esc | remove, select all, duplicate after, move, select none |
| Drop a preset file on a track (a mixer strip, a tile) | the preset goes into that track |
| Tab, Shift+Tab | the next or the previous page tab |
| Esc | closes the list, menu, sheet or Live page that is open |
| Cmd+Z, Cmd+Shift+Z | undo, redo, as many steps as you like (values, steps, notes, tools) |
| Cmd+1 .. Cmd+4 | that track |

## The web app as the FM-1's big screen (Link)

In Chrome or Edge, open the Fune web app with the FM-1 on USB and click the Link mark (two rings) in the header: the web app takes the FM-1's song, and from then on what you do on either one happens on both, on whatever page each is on. The FM-1 plays the sound; the web app is silent until you click the mark again or pull the cable. The web app's own song is kept in the browser before the FM-1's comes over. What you play on the FM-1 lights the web app's keyboard and pads (its Bend and Mod strips follow too). Details and limits: `docs/WEB_ALPHA.md`.

## When something goes wrong

- **Keep M-VAVE's stock bootloader** on the FM-1 (and the SMK-37): Fune is tested on it, and replacement bootloaders
  are not recommended ([FM1_INSTALL.md](FM1_INSTALL.md)).
- **The FM-1 restarts or hangs at start**: hold HOME while it starts. It then opens without the saved song.
  [FM1_INSTALL.md](FM1_INSTALL.md) explains how to get out of a crash loop and how to install again.
- **A song from a newer version** can still be opened. A sound whose engine this version lacks stays silent and is marked
  *Update*; it is kept as it was.
