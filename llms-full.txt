# MuckeFM: questions people ask

## Install MuckeFM (firmware, instruments, first songs)

Open https://marcvannuffel.github.io/MuckeFM/install/ in Chrome or Edge, on a computer or an Android phone, with a USB data
cable (not a charging-only one). **Install everything** at the top does it all in one go: the firmware (skipped when it is
current), the instruments, the first songs; it finds the FM-1 again after each restart (at most about two), makes room for the
instruments itself (other plugins may be switched off and erased), and pressed again after a stop it goes on where it stopped. Or the
four steps below it, one by one:

1. **The firmware.** Connect, tick "At my own risk", Install. Do not unplug while it writes.
2. **The instruments**: Mutter, Stier, Kiesel, Mops, Nebel, all at once, about a minute. Older versions go out first; ours have
   priority (where room is short, other plugins are switched off and erased). Where room is left, three from Fune's catalog that suit
   MuckeFM: Acid (a 303), Macro (eight models after Plaits: stabs, chords, FM, noise), Vector (moving wavetable pads). The installer restarts the FM-1 itself when it needs to (firmware 0.1.0 from 13 Dec on;
   an older one asks you to switch it off and on, then Install again).
3. **First songs**: Licht, Rost, Brecher, Spirale, Beton, Vier Mütter, Keller, Rauch, Nachtzug, only MuckeFM's instruments: listen, pick, and each goes into a free song slot;
   the first is loaded: press PLAY. A song the FM-1 already has stays as it is (your changes in it kept); tick **Replace the ones the
   FM-1 already has with the originals** to put them over again as they ship (since 0.8.10). Your own songs are never touched.
4. **The Companion** opens and connects by itself.

On Android a list of devices opens at the top of the screen: tap **MuckeFM** in it, only then does *Verbinden / Connect* light
up. Android may also ask which app should handle "MuckeFM" (for example an audio app): Cancel.

The installer supports the old and the new FM-1 (both hardware versions).

**The FM-1 says when its instruments are missing or old.** After the boot logo, with none of MuckeFM's five on it, it shows
**ADD THE INSTRUMENTS** with a QR code to the installer (scan it with a phone: the five instruments and the demo songs, about a
minute); with one missing or older than this firmware wants, **UPDATE THE INSTRUMENTS** (every start until they are current, also
when you removed one on purpose). A key
closes it. With none installed, SEL and HOME show *No instruments – Scan to add MuckeFM's five* with the same code, and ALGORITHM
alone does nothing; Fune's built-in engines and other plugins stay on **SEL held + ALGORITHM** (the bin). With ours installed,
ALGORITHM goes round our five, then Fune's engines and other plugins after them (since 0.8.6). The Companion shows a banner too: *Add the instruments*, or *Update* naming which (*Mops 8 → 9*).

## Back to the original (stock) firmware

M-VAVE's Download Center (https://www.m-vave.com/download.html), section *PC Firmware*: FM-1, the file `FM-1.fwsc`, installed with
M-VAVE's updater **M-UPGRADE** (Windows or Mac). If it says "Failed to enter upgrade mode!", keep it open, unplug and replug the
USB cable, then go on. Back up your songs first (Companion, tab 5 Songs: Back up all songs). To return to MuckeFM: the installer page again.

## When something goes wrong (rescue)

The website's *Notausgang* section links the rescue routes: the EXS recovery page
(exsiderurgica.github.io/turing-groovebox-site/mt4/recovery/) and MvaveFM1Unbricker (github.com/Quixotic7/MvaveFM1Unbricker).
Not tried by us; follow their instructions.

## Quick controls people look for

- **Change the track on any page** (FX, SYNTH, ENV ...): hold HOME + turn SELECT; the page stays. OCT+ / OCT- alone does too. (On HOME SELECT alone did before 0.9.5; there it now walks the mixer's panels.)
- **Solo a track to hear it alone**: hold GLO + black key 6–9 (tracks 1–4: the mutes' layout, an octave up); the same again: back as before (solo does not touch the mutes).
  **A track off and on**: GLO + black key 1–4 (since 0.8.35). It switches the track off in the scene that sounds, and on again with the pattern
  it had: the song itself, heard at once, kept when you save. The screen says it: *Track 2 off in scene 3*. With no scene sounding it is a mute.
  To mute without touching the song use the live mode (HOME + GLO, black 1–4); back in the normal mode GLO + the black key lifts such a mute.
  **You see steps but hear nothing?** While it plays, ROLL, STEP and DRUM say why the track in hand is silent and how to bring it back:
  *Off in scene 3: GLO + black 2*, *Muted: GLO + black 2*, *Another track plays solo*; the pill at the top shows the rest sign.
  **A pattern and the scene**: ALGORITHM on SEQ plays any pattern without changing the song; when it is in none of the scenes the screen says
  *Pattern B (in no scene)*. To keep it: GLO + an empty white key (a new scene), or K4 on SONG.
- **Buses (GLO twice: BUS 1 reverb, three times: BUS 2 delay)**: a bus only sounds for a track that sends to it. SELECT goes to the
  page's second row: K1–K4 there are the sends of tracks 1–4 to this bus (the same as B1 / B2 on the mixer). No track sending:
  the page says so. Since 0.8.12 **PRESETS** turns through the bus's presets: BUS 1 *Room, Hall, Plate, Big*, BUS 2 *1/16, 1/8,
  Dotted, Dub* (its return level stays).
- **MASTER (GLO four times)**: since 0.8.13 a compressor on the sum of every track, as a groovebox's master. K1 **DRIV** how hard (0:
  off, nothing runs), K2 **SPD** how fast it lets go, K3 **SC** what it listens to: *Self* (the mix itself: held together, louder) or
  a track *T1 .. T4* (the whole mix pumps on that track, the kick's usually), K4 MIX. The picture draws the curve, or the pump over a beat; since 0.8.15 a bar at its right shows live how far the mix is held down.
  Since 0.8.14 SELECT: a second row, an **EQ** before the compressor: K1 LOW, K2 MID, K3 HIGH, K4 FILT (a DJ filter: under 50
  low-pass, over it high-pass). All at 50: nothing runs. Since 0.8.17 the picture of that row draws the EQ's curve.
- **Evened instruments (0.8.45)**: in a song begun with *New* the instruments are about equally loud at the same LEVEL (Nebel 8 dB up, Fune's synths
  and other plugins 8 dB down), and a Kiesel hit set to *Weak* is really soft (5 to 8 dB under *Normal*). Songs made before, and Song Dice's, sound as
  they did.
- **DUCK** (since 0.8.13; since 0.8.17 it starts as Duck on track 1; since 0.8.44 SRC has *Kick* after T4: the bass drums alone, no hat and no snare), an effect for a track's FX slot: the track gives way while another track sounds. K1 SRC the track it
  listens to, K2 REL how fast it comes back, K3 MODE *Duck* or *Gate* (the track sounds only while the source does: a gate cut by a
  rhythm), K4 how deep. Presets *Pump*, *Soft*, *Gate*. Since 0.8.15 its picture shows live, as a bar, how far the track is held down. On the bass or the pads with SRC on the drums: room for the kick.
- **The FX page (since 0.8.12)**: SELECT walks a slot after the other: FX 1, its second row if its effect has one (named *REV 2*),
  then FX 2 and its second row. ALGORITHM puts an effect into the slot of the row you are on; **PRESETS** turns through that effect's
  presets (3 or 4 each: DIST *Warm, Crunch, Hard*, DLY *Slap, 1/8, Dotted, Dub*, REV *Room, Hall, Plate, Big*, AMP *Clean, Crunch,
  Lead* ...), its values and its MIX set, the name shown.
- **Live mode**: hold HOME + GLO; leave with HOME (or HOME + GLO again, or any page key). Since 0.9.5 it is the **mixer with keys of its own**: SELECT walks *Mix, EQ, Sound, More*, the white keys launch scenes, black 1–4 mute, OCT (blinking) or black 5–8 pick the track. HOME ends the keys' jobs, the mixer stays. A line over the strips comes only when there is something to say: the chords (ARP), the live effects that play, the next song (black 9, 10), the sound marked with REC. While it is on, the sign at the top
  takes the colour of the pitch the track in hand plays (low warm red, high cool violet), and its first tip says how to leave it.
- **Quick save**: hold HOME + SAVE, on any page: the song goes into its own slot (the one it was loaded from or last saved in) under
  its name, without the SAVE screen. Playing, it waits for the stop. A new song that has no slot yet: the SAVE screen opens to pick one.
- **Leaving the SAVE screen**: HOME, or any page key (SEL, SEQ, FX …): nothing is written, a question is let go, and the page
  key opens its page.
- **SONG's knobs** (GLO once): SELECT the entry, K1 its scene, K2 its bars; since 0.8.12 **K3 a track and K4 its pattern** in that
  scene (– a rest, A–H). The scene itself changes, so every entry that plays it follows (choose scene 1 again later: you get what is in
  it); an empty scene starts with every track resting. With GLO held the entry's scene is the brightest white key.
- **Walk through the song to edit it**: hold GLO + OCT+ / OCT-: the song's next or previous step, on any page; the header says
  *Step 3/10  Scene 4*. Stopped, its patterns are in hand at once. PLAY (not on SONG) loops that step: edit it, record into it with REC,
  HOME + SAVE. GLO + OCT while it loops: the next step loops, from the next bar. **GLO + PLAY**: the song goes on from the step you are
  at (looping: at the next bar; stopped: it starts there). A pattern is shared: changed once, it is changed in every step that plays it,
  knob moves recorded with REC too. SONG opens on the step you are at.
- **Only this step, not the others**: hold GLO + SAVE on the step (on the track you are on): the step gets its own pattern, a copy
  of the one it played (notes, drum steps, conditions, knob moves), and *Own pattern E* shows which. If other steps play the same scene,
  the step gets its own copy of the scene first. Edit it after that: the other steps keep the old pattern. A track that rests there:
  *Rests here*; all eight patterns of the track in use: *No free pattern*.
- **Copy a pattern**: hold SEQ + SELECT to *Duplicate*, K1 *TO* the pattern it goes to (the first free one is offered; a used one is
  replaced), SAVE. Since 0.8.18 the whole pattern goes, a drum track's too: notes or every lane, strengths, timing, chances and recorded knob
  moves. The track is on the copy at once, playing too, so what you edit next is the copy and the first one stays; HOME + REC takes the
  copy out and goes back. On a drum track K2 *WHAT* Lane copies the lane in hand onto another instead. The scenes still play the first
  pattern: GLO + an empty white key keeps the copy in a scene.
- **The tools and the tracks** (0.8.18): in the open list OCT+ / OCT- go to the next track, the list stays on the same tool.
- **The next part of the song** (0.8.18): on SONG at the end's column (after the last step) K3 *DUPL Scene* adds the last scene again as a new scene
  with the same patterns; K4 *DUPL + Pat* copies every track's pattern too (A A A A becomes B B B B), so you change the new part and
  the old one stays. A track without an instrument or resting stays as it is. One turn right, one copy; stopped, you are on the new part at once;
  HOME + REC takes it all back. *T2: no free pattern*: that track's eight are in use, nothing was done.
- **Lights that go with the sound** (0.8.34), while it plays: where black 1–4 are the tracks (SONG by its keys, GLO held, the live mode, Song Dice) each shows how loud its track sounds just now; the track in hand on SONG stays half lit at the least. On a drum track black 1–8 flash with each sound's hits, a hard one brighter; the one in hand stays half lit. (A hit left out by its chance flashes too.)
- **SONG by its keys** (0.8.19), instead of the knobs: on SONG press the last black key; the keys are drawn in the knobs' place. White 9–16 pick the
  song's step (the eight around the one in hand; since 0.8.23 **black 9 and 10 go eight steps back and on**, lit where there are steps, drawn as arrows; SELECT goes one by one), since 0.8.24 **black 5 its bars** (1, 2, 4, 8, 16 and round, drawn as *x4*; K1 has the others), **black 6 and 8 its scene** down and up (the knobs there go one to the left: K1 bars, K2 track, K3 pattern, K4 scene; at the end K1 Stop or Loop, K2 and K3 the two duplicates, K4 adds), **black 7 adds a step** at the end (lit on the last step or the end), black 1–4 the track, white 1–8 the pattern A–H it plays there. The lights tell
  the three apart: the track in hand stands still, the step breathes, the pattern blinks; dim: a step there is, a track that plays, a pattern with something in it. The black key of the track in hand again: off (rests) or on in this scene (off: no pattern blinks). So white
  10, black 2, white 3: step 2, track 2 plays C. As with K4 the scene itself changes, so every step with that scene follows. Stopped, the step's patterns
  are in hand; a song playing goes on. The last black key again, REC or another page: the knobs are back.
- **Copy a scene**: launch it (GLO + its white key), wait until it plays, then GLO + an empty white key. Both scenes play the same patterns:
  copy a pattern first to change one of them alone.
- **Eight patterns a track (A–H)**: ALGORITHM on a sequencer page goes A to H. A scene picks one of the eight for each track, or a rest.
  A song with patterns E–H still opens on an older MuckeFM: E–H are not there (their tracks rest in the scenes that used them).
- **The top line while a song plays**: after the track's number the instrument's sign (Kiesel a rock, Stier a bull, Mutter a nut, Mops a pug, Nebel fog; since 0.8.37; Fune's
  engines two letters, *RE* for Retro; an empty track only its running light) stands for play and stop: it moves on the beat while the FM-1 plays and
  stands still when stopped; green when a song (a song chain) is there, grey without one. While the song plays its chain's step stands after
  it (*3*); while one step loops (GLO + OCT, then PLAY) its number pulses. Then a small pill: the scene that sounds with the pattern the
  track in hand plays there, and what comes, *2A › 3B* (a rest sign after the number, the half rest of notation, a little block on a line: the track
  rests there; *3* alone: the scene leaves it as it is; no arrow: nothing changes). The top line has no page name on the sound pages:
  the lit page button says the page. What comes is orange and
  blinking while it waits for the bar, grey where the chain brings it next. Pick another track: the letters are that track's.
- **The line under the top line**: while the FM-1 plays, a thin line in the track's colour runs along the foot of the top line. With the
  song chain playing it fills over every step of the scene that sounds, a small gap at each bar: the empty rest is the time to the next
  scene. Otherwise it shows the steps of the track in hand's pattern (16, or its length), lit up to the step that plays.
- **The sound landscape** (0.9.5): turn a knob and the whole song lies over the four knobs as a relief that swings slowly to and fro, lows at the left in red, highs at the right in blue. Since 0.9.6 it is the whole song: what the track in hand plays in it stands out in colour, the rest is pale;
  under it stand the knobs' names, and at the one you turn its value; the picture above stays free. The bright line in front is the sound now and moves with it, behind it lies the last second. A thin seam on the line says what your turn did: **gold** what it added,
  **blue** what it took away. Two and a half seconds after your last turn the knobs are back. On SEL, EDIT, ENV, LFO, FX,
  and the mixer's panels *Sound* and *More*, in the live mode too. Only while the track sounds.
- **What the top line names**: on SEL, EDIT, ENV and LFO only the track's instrument (*Stier*); elsewhere a short subtitle (FX
  *Insert 1*, SCL *Scale*, a bus *Reverb*, a sequencer page the pattern's letter where the pill does not say it).
  SAVE, the settings, PAGES and the live mode keep their name. A page with two or three presses of its button (SEQ, GLO, ENV, ARP)
  shows them as small stacked bars left of the tempo, the one shown white (not ENV since 0.9.5: its dots at the picture's foot count all its rows). Turn SELECT, and for a moment the page's rows stand over the picture by name.
- **Where the song is** (0.9.5): while the song's chain plays, the line along the very top is the whole song, a piece an entry, as long as its bars; the white piece sounds now. It is there on every page, on all three screens of Song Dice too, and while a part goes round. The line under the title bar is, as before, the scene.
- **The song as a hill** (0.9.5, GLO's page): over the lanes the whole song, the four tracks one on the other, each as thick as much goes on in it: the intro climbs, a break is a valley, a drop a summit. What sounds now is bright, what was is dim; the line under the hill shows which eight steps the lanes have. There a pattern's block is filled as high as much goes on in it.
- **Not saved yet**: the track number at the top left breathes slowly, lighter and back. Only a real change counts: playing a song and
  its chain switching scenes does not. Orange and faster while a SAVE waits for the stop; red when the battery is low (save now). The level is a
  slim upright bar, the battery a slim upright case.
- **White keys as notes instead of steps** (to play the arp, or a scale): hold HOME + SEQ, the screen says *Keys: notes*;
  again: *Keys: steps*. The last black key does the same on a synth track; on ROLL and STEP it
  swaps the two pages. **Its light pulses gently wherever it has a second view of the keys to go to** (0.8.20; SONG too): dimmer in the
  first view, brighter in the second (notes, SONG by its keys). On ROLL they always play, on STEP and a drum track they stay steps. The other black keys play notes (on a drum track 1–8 are the lanes). In the live mode the keys keep their fixed jobs.
  Holding a step shows its note's length as a lit row (step + another step sets it): since 0.8.11 the step and the note's last step
  bright, the steps between dim, so the end reads at a glance (round the pattern's end too).
- **The scale on the keys** (since 0.8.11): ARP twice (SCALE), QNT *Show*: where the keys play notes (ROLL, or *Keys: notes*) the
  scale's keys glow faintly and its root a little brighter, but every key plays its own note (TRN still moves them) and the steps
  play as written: a guide, nothing corrected. Snap, White, Seq and Seq+T light the scale too, and move the notes onto it.
  With the LEDs set to DIM the scale's faint light stays on (before 0.8.11 it went out).
- **HOME held** (0.8.32): a list of what HOME + a key or knob does, keys drawn square, knobs round; at its foot FX + a white key, the punch-in FX (Live FX). Let go of HOME and the list stays, to read it in peace (0.8.33): HOME again opens the settings, any other key or knob closes it and does nothing else.
  **The shortcuts of the page you are on** (0.8.37): let go of HOME, turn SELECT; on SONG for example *GLO + white key: launch a scene*. Turn on for more, back for
  HOME's own list. HOME's light
  breathes softly to say that it can be held, and until you have seen the list a short note says it at the start and on HOME (*HOME held: shortcuts & settings*).
- **OCT+ / OCT-** (since 0.8.12): the next or previous **track**, round. **The octave**: hold the last black key (the one that
  switches steps and notes; it then switches on its release, not when OCT was pressed) + OCT, or HOME + OCT, or HOME + PRESETS; in a
  dialog or the tools OCT alone stays the octave. The octave moves the keys, and where the white keys are steps also the note a
  new step gets (the steps already there stay). **The note of a new step** (0.8.46): what you touched last. Play a black key and the
  steps you tap next get its note; tap, hold or change a step that is there and they get that step's. On STEP or DRUM a step held + ALGORITHM: its ratchet; held a moment: all its values.
- **One step into the reverb** (0.8.31): on STEP or DRUM hold a step and turn PRESETS (0.8.32): the knobs are now the mixer's for this step, K1 level, K2 pan, K3 what it alone sends to the reverb and K4 to the delay; PRESETS the other way: the sound's again. A snare
  thrown into the echo, the rest dry. With *LOWS* on *Dry* a kick on the same step stays out of it. Steps in patterns E–H take their own values too now (they were refused up to 0.8.30).
- **Drum and Kiesel: SEL is the sound, EDIT the mixer** (0.9.5). **Drum's SEL** has three rows (SEL again or SELECT): the **whole kit** first, *All eight drums*: *KTUN* all of them higher or lower, *KDCY* shorter or longer, *CRSH* rougher, *HUMN* a little off the beat, as by hand; then **one drum**, *PIECE TUNE TONE DCAY*; then **its hit**, *CLIK ATK PDEP PTIM*. On the kit's row **black 1–8** takes its drum and turns to that drum's values at once; within three seconds of turning one of the kit's knobs it stays, so the drums can be tried while the kit is set. On a drum's rows the row stays and the drum changes. **Kiesel's SEL**: *TONE DCAY CHAR TUNE*, then *DENS*. Level, pan, EQ, effects and sends are all on EDIT.
- **The drums' mixer** (0.9.5, Kiesel and Drum): EDIT: a strip for each of the eight drums, how loud each one leaves (the meter), its level (the white cap). Black 1-8 or a hit picks the drum, **K1** its level, **K2 K3 K4** its *LOW MID HIGH*: 0 as it is, down to nearly gone, up to some 9 dB more. EDIT again, or SELECT: the panel *FX* on the same strips, K1 the drum's way through the inserts (*1+2*, *2*, *DRY*), K2 its pan (Drum), K3 and K4 what it sends to bus 1 and 2; turned, the middle of its fader shows for a moment what goes through, and the ring of the knob lights up with what goes through. **Black 9** mutes that drum on both panels, a red *M* on its strip (SEQ + black 1-8 does on every page). Saved with the song, for every pattern; an older firmware plays it without.
- **The tracks' mixer** (0.9.5): **HOME** is one desk for the four tracks, in place of the three screens before. A strip a track, its instrument written up along the fader: how loud it is and its level. Four panels for the track in hand, **SELECT** or **HOME** again walks them, the dots at the foot and the small word beside them say which: *Mix* (LEVEL PAN BUS1 BUS2), *EQ* (LEVEL LOW MID HIGH), *Sound* and *More* (eight values of its instrument). While you turn a knob the middle of that track's fader is the knob's and shows what it does to the sound, its edges stay the meter's: the pan how loud left and right are, a bus dim how far it is open and bright how much goes through just now, *LOW MID HIGH* more or less from the middle. On *Sound* and *More* the sound landscape lies over the knobs, as on SEL. The rings of LEVEL, BUS1 and BUS2 light up with what goes through. **OCT** or black 5-8 pick the track, **black 1-4** mute it, on every panel (with the white keys set to notes the black ones of a synth track play notes too).
- **More gain** (0.9.5): a drum's *LVL* (**EDIT**, *EQ*, Drum and Kiesel alike) turns on past 100 %, and from there it says what it adds, up to *+12.0 dB*: that drum alone. A track's *LEVEL* goes to *+12.0 dB* too (it ended at +6). Both are saved with the song; a song sounds as it did until you turn one. A MIDI controller's whole way ends where it always did.
- **More sounds in the newer music** (0.9.5): in Goa Prog, EDM, Industrial and Belgian techno each track has three further sounds beside its own, all set to the same loudness, and other figures; its own come most often.
- **Song Dice balances itself** (0.9.5): of a new song each track is heard for its first bars, and its fader glides to where that kind of music wants it; then it stays. Turn a *LEVEL* yourself and that track is left alone. The basses have more body, and where the kick was thin there is a fuller one.
- **Drum's bass drums** (0.9.5): six of our own beside the four it had, louder and fuller, each for its music: *PUNCH* short and hard (techno, electro), *DEEP* long and low (deep house, dub), *KNOCK*
  with wood in it (house), *DRIVE* driven (hard techno, EBM), *RUMBLE* with a tail under the beat (dark techno), *RAGE* very hard and long (industrial). SEL and the drum's black key, **K1** *PIECE*; *TUNE* its
  note, *TONE* how far it falls (*DEEP*, *DRIVE*: the click), *DCAY* its length, *LOW* on the mixer more or less under it. Ready with matching drums: PRESETS *Club, Deep, Warehouse, Hard*. In all kits the kick leads now, snare
  and hats are under it.
- **A drum lane on its own way** (since 0.8.43, Kiesel and Drum): EDIT twice, *FX*, a row for the lane in hand: K1 *FX* *1+2* through both inserts of the track, *2* through FX 2
  alone, *Dry* past them; K2 *PAN* (Drum); K3 *BUS1* and K4 *BUS2* what this lane alone sends to the reverb and the delay. The picture shows all eight. *FX 1 alone* does not exist: what leaves FX 1 is one signal. So
  the effect for a single lane goes into FX 1 and the others on *Dry* or *2*. The lane's sends leave before the inserts (the track's B1 and B2 after them) and are not touched by *LOWS*, nor is a lane on *2* or *Dry*.
  They are the track's, for every pattern, and saved with the song; an older firmware plays it without them.
- **One hit through the effects, or past them** (0.8.43): on DRUM hold a step and turn PRESETS two clicks: K2 *FX* for this hit of the lane in hand, *1+2*, *2* or *Dry* (Drum: K3 its *PAN*, 0.9.5); HOME + K2: the lane's again.
- **Other effects by the dice** (0.8.31), in any song: the FX page's tools (hold FX + turn SELECT), *Dice*: K1 the style, K2 this track or all of them; ALGORITHM rolls again, heard at once, SAVE keeps
  it, Undo brings the old ones back. The rules are Song Dice's: the genre's effects, drums and bass with *LOWS* on *Dry*, no reverb on the bass, never more than the FM-1 can run.
- **Live FX** (like a performance effect pad): hold FX + a white key 1–16 while it plays; tap twice to lock. Key 16 *Duck* is the pump.
  Locked, it keeps playing after you let go of FX; its key tapped once more turns it off. Also in the live mode.
  The white keys: 1 Low, 2 High, 3 Sweep, 4 Repeat, 5 Roll, 6 Stop, 7 Gate, 8 Crush, 9 Throw, 10 Echo, 11 Drop, 12 Kick,
  13 Half, 14 Fill, 15 Wide, 16 Duck.
  FX held + black keys 1–5: the rate (1/4, 1/8, 1/16, 1/32, triplet); black keys 6–11: the tracks it acts on (all, track 1,
  2, 3, 4, all but the drums). The pump: Duck at 1/4 on all but the drums. FX held + K1–K4: the newest effect's depth, rate,
  colour and mix, as far as it has them: Sweep and Gate all four, Low, High and Crush all but the rate, Echo all but the depth, Throw rate and mix,
  Wide depth and mix, Duck depth rate mix, Repeat the rate; Roll (faster the longer you hold it), Stop, Drop, Kick, Half and Fill none. Fill plays the
  steps whose condition is *Fill*, and leaves out those with *!Fill*. While FX is held, a strip at the bottom of the screen shows the keys as they lie.
  **Keep them**: REC does not record Live FX. Lock them, then keep a scene (GLO held + an empty white key, or SONG's *Store*
  for a used one): whenever the scene plays, from a key or the song, they play with it. Save the song.
- **Snapshot in the live mode**: REC marks the sound of all four tracks; turn what you like; REC again: everything back.
- **Song Dice** (0.8.25): touch the FM-1 and it throws you a whole song. It is there after power-on (0.9.5), and with **HOME + ARP**; **HOME** goes to the FM-1's pages. Three screens in a row, *one sound - the board - the song*: **OCT-** to the left, **OCT+** to the right, the music
  plays on; both say so. **SAVE** puts the song into a slot, on both. **REC** switches between two ways of working, the sign at the top left says which:
  - **LIVE** (red, as it begins): the music never stops. A new song comes over four bars (or 1, 2, 8), a track, a part or what a white key turned on the one.
  - **PRODUCTION** (blue): what you roll is there at once (the dice you hear first are on the song's screen only).
  1. **The board** (0.9.5): the FM-1 from inside, its chip, its tracks, its contacts, live. Whatever you touch sends a current to the chip, and the dice roll. The first key gives you a song. From then on
     **each white key is one thing of it**: *1-4* kick, snare, hats, percussion; *5-8* the bass, its notes, rhythm, brightness, drive; *9-12* the melody, its rhythm, the chords, how bright they are; *13-16* tempo, swing,
     space (reverb and echo), key. Their lights show the fours: bright, dim, bright, dim. **Soft** changes it a little, **hard** goes far. **Several at once**: all of them. **The same key again within two seconds, or held**: further on the same way; later it starts anew from the song as it came. Its name lights up at the left, and the chip's legs turn bright gold, clockwise, the further round the harder you pressed; they dim as the time runs out in which the same key goes on from there. Each contact shows how far its thing is turned. What the keys do is printed beside them. The key glows on after you let go, and in LIVE it stays lit until
     the change comes, on the one. A **new song**: the last black key, or **four white keys at once** (or ALGORITHM); harder is wilder (whole bars fly apart: every fourth, *!*, or three of four, *!!*). **K1-K4** (or black 1-4): only the
     drums, the bass, the voice or the chords anew. The current picks the genre too, until you do: **SELECT** the genre, **PRESETS** the kind of it; the line at the foot names both. **In LIVE a new song or another genre asks first** (*EDM?*): the last black key says yes and it comes, black 6 no; not answered in six seconds, nothing happens. **Black 6**: the one before, or none of what is coming. **Black 10**: out to the four
     tracks and their pages while it plays, and back. The voltage of the battery, your finger's pressure, the knob and the moment itself are in the dice, and you see them: volts, the CPU's load. In the chip the song runs through: a lane a track, every note where its pitch is, as long as it lasts; what you just rolled lights up, and dim between them the ports and the sound as
     bits. (Where the parts lie on the picture is drawn; the values are measured.)
     **How long the way over is** (LIVE), once you said yes: four bars. Again: two. Again: one. Held: eight. The other screen has it too, once the next song is on its way.
     **SAVE** keeps it, **EDIT** goes out to its pages to work on it (it plays on), **HOME** leaves it and goes back to the song before. Switched off without SAVE, the last throw is there again: it is noted a few
     seconds after the music stands still, so press PLAY to stop first. Nothing thrown? After power-on your last song is there, its name at the bottom right: **PLAY** plays it, and in LIVE the first key goes over from it. OCT+ then takes that song to the other screen.
     Who plays is rolled too: beside the drums and the bass a voice, chords, a second drummer (*Perc*, now and then in twelve steps against the sixteen), an acid line that opens over the song, or a drone, as the genre has it; the screen names them over the keys that roll them anew. The drums change too: Kiesel through effects, a drum machine or a break, or Mutter as the kick. One to three surprises a song.
  0. **One sound** (OCT- from the board, 0.9.5): a workshop for one instrument. You hear one track alone while the music plays; standing still, each key lets you hear it. **Each white key is one value** of
     the sound: *1-4* of the wave, *5-8* of the filter, *9-12* of the envelope, *13-16* the two effects, which one and how it is set. On drums two keys a piece: its sound, its pitch and length. **Soft** moves it a little, **hard** far, several at once
     together, the same key again soon: further on. The screen names it. The **last black key** makes a whole new sound of the same instrument: the wave of one of its presets, the filter of another, the envelope of a third, and then moved on;
     soft stays close to the sound you have, hard goes to the extreme. **K1-K4** roll
     only a part, *wave, filter, envelope, effects* (on drums *kick, snares, hats, the rest*); to the left only a little. **Black 1-4** the track, **black 5** alone or with all, **black 6** the one before.
     **SELECT** another instrument (in LIVE it asks first: the last black key, and it comes on the one), **PRESETS** its presets. The bars in the chip are the sound's values, in the colour of their knob. **SAVE** keeps it as a preset of your own, in the next free of the 24 slots: from
     then on PRESETS has it in every song. The sound you made stays in the song: **OCT+** goes back to the board with it, **EDIT** out to its page, **HOME** out, **black 10** out to the four tracks and back. It works on your own songs too: with nothing thrown yet,
     OCT- takes the song that was there.
  2. **The song** (OCT+): over the keys the whole song as a landscape (0.9.5), lows at the left in red, highs at the right in blue, now in front, what was running to the back; it swings slowly to and fro, so you see it from all sides. Roll something anew
     and the old one pales, a white line runs to the back and the new sound comes in from the front; dashed, for a moment, how it was. The whole song plays: layer by layer (beat, bass, chords, voice), a break, a build, a drop, and a second,
     bigger one with another theme; out the way it came. It starts at the voice; white 1 plays it from the top, and it goes on by itself. ALGORITHM or the last black key (*ROLL*) rolls another
     from the same idea. Black 1–4 (or K1–K4) make only one thing new: 1 the drums, 2 the bass, 3 the voice, 4 the chords. While it plays their light shows how loud that track sounds just now, up at each hit, down as it dies away (0.8.34). White 1–7 jump to a part
     (intro, main, voice, break, build, drop, outro), white 8–16 play the same idea in another style. PRESETS another way of the genre (each has four, Techno five).
     Black 6 *BACK* (before 0.8.34 black 5): the roll before this one, again: this one. The button **EDIT** (before 0.8.34 black 6): the song is the one in hand, in no slot yet, and plays on; change what you like, SAVE asks where to when you want to keep it. Black 8 *FX* (before black 7; the button FX too), a short press: only other effects,
     reverb and delay, as the genre wears them; notes, sounds and drums stay and the song plays on.
     Now and then one snare is thrown into the reverb or the delay while the rest stays dry.

  **SAVE keeps it**: in the next free song slot, which is the song in hand from then on, and it plays on. All six full: it asks which one goes (white
  1–6, the same again replaces it; HOME: none). If the song before was not saved, SAVE asks once first. HOME brings that song back as it was. OCT- goes
  a step back. **The lights** (0.8.34): SAVE and EDIT breathe while the song is in no slot; after *EDIT* SAVE goes on breathing until it is saved. A question makes SAVE and HOME blink: SAVE goes on, HOME brings the old song back.
  **Effects for one only** (0.8.34): hold black 8 (or FX) and press black 1–4: only that track's effects; or white 1–7: that part of the song gets another Live FX (an echo, a filter, a gate ...; the build's end is broken up), and plays from there. BACK takes it back.
  **One part or one track alone** (0.8.57): hold the last black key (*ROLL*) and press white 1–7: only that part is rolled anew, all else stays, and it plays from there; or black 1–4: only that track, in the part that sounds.
  A tap on the key alone rolls the whole song, when you let it go; held longer than half a second with nothing chosen it rolls nothing (0.9.0; black 8 *FX* the same). *BACK* takes either back. Parts share patterns (the main part and the voice, say): what they share changes in both. What you rolled
  alone stays when you then roll another track everywhere (black 1–4), and goes with a new song.
  What you rolled alone is named at the bottom right (*NEW BASS*), and you see in the landscape what it did to the song.
  **PRODUCTION and LIVE** (0.9.1; before 0.9.5 *studio mode* and *live mode*, now it begins LIVE): REC switches between them, its light is on in live mode, and the screen says which it is.
  *PRODUCTION*: what you press is heard at once. For finding and building.
  *LIVE*: what you press is **loaded** and nothing stops; the last black key (*FIRE*) brings it in. While it plays:
  - black 1–4 load a new track; the last black key held + white 1–7 (your own song: a scene) a new part, + black 1–4 a track in what sounds; black 8 other effects (held + black 1–4 or white 1–7: of one).
    Up to four at a time, a list on the screen says what (*TRACK LOADED*, *3 LOADED*), the keys blink. The same key again takes it out, *BACK* all of it. *FIRE*: all together on the next bar, the song goes on where it is.
  - white 8–16 load **the next song** in that style, and the part that sounds goes round until you fire. Its name is on the screen (*DUB STEPPERS*, *SONG LOADED*). The style that plays now gives its own kind again (*Detroit* on *Detroit*),
    PRESETS another kind of it, another white key another style. With nothing loaded the last black key loads one of the style that plays. On your own song SELECT picks the style.
    *FIRE*: four bars over to it, counted down (*IN 4* … *IN 1*), the last beat is a breath, and the new song comes in on the one. Its key is the same or a fifth away. So on and on.
    **Where it comes in** (0.9.3): at the part you are in, a drop on a drop, a break on a break; the line under the keys says it (*From: Drop*). While the song is loaded white 1–7 pick another part for it, white 1 its beginning. From an outro, and from your own song, it begins at its beginning.
    **The way over fits it** (0.9.4), always four bars. Into the *drop*: a roll in the last bar, faster and faster, a beat of silence, and it hits. Into the *main* part and the *voice*: the lows go, a breath, the one. Into the *build*: the lows go, no breath, an echo holds it together.
    Into the *break* and the *beginning*: softly; the sound darkens, the drums go, then the bass, the rest runs out in an echo that rings on into the new song. Tracks you muted stay muted until it is there.
    **Not after all?** Black 6 (*BACK*) at any time: loaded, or already on the way over, the song is gone again and this one plays on, tempo and all. When it is there already, *BACK* and the song before comes back.
  - white 1–7, with no song loaded, jump to a part on the next bar (your own song: white 1–16 a scene, again: the whole song); *BACK* takes the last thing fired back, on the bar too.
  **The tempo on the way**, as a DJ does it: of the songs it could be, the one that lies nearest is taken. Up to a sixth apart the tempo slides over; half or twice counts as near (174 to 87: the beat is the same). Farther off, the tempo changes in the breath; into the main part and the voice the drums go first and the rest runs out in the
  echo. HOME still brings your old song back. In PRODUCTION the last black key held + white 8–16 loads the next song as well (0.9.0).
  **Out to the tracks, and back** (0.9.2): **black 10** (*OUT* on the screens, before 0.9.5 *TrX*) goes from Song Dice to the live mode with its four tracks, and black 10 again comes back; the music plays on. Out again, you are on the page, the track and the row you left; **HOME** brings you from there to the four tracks (0.9.5; in any song HOME + GLO does). You land in the mixer: **SELECT** walks its panels, *Mix, EQ, Sound, More* (on a drum track the last is the drum in hand's LVL LOW MID HIGH). OCT+ / OCT-, which blink, and black 5–8 pick the track. There K1–K4, the mutes, the tracks, the scenes and Live FX work as always,
  and FX, SEL, EDIT, ENV, LFO open their pages; black 10 comes back from any of them. While you are out a red *DICE* stands at the top of every page and black 10 blinks. What was loaded stays loaded, what you changed stays in the song (one track rolled anew: only that one is new).
  **Chords over the whole song** (0.9.5): in Song Dice and in the live mode **ARP** turns the white keys into chords and back, its light is on. White 1–7 are the seven chords of the song's key, 1 its home: every track but the drums goes over to it, what is held too. It stays until another one, or the same key again. White 9–12 are the four bars of the part that sounds: a press puts the chord played last there, again takes it out; they go round with the part.
  Nothing in the patterns changes. The chords are saved with the song, a roll keeps them, and the next song takes them over in its own key. On any other page: hold ARP + white 1–7, as long as the key is held.
  **Pick a drum without a sound** (0.9.5): while the music plays, black 1–8 on a drum track only pick the drum for the knobs, in every song; the one in hand, pressed again, sounds. With REC on, or stopped, every press sounds, as ever.
  Fired, or a song on its way over: black 10 waits until it is there. If the song before Song Dice was not saved, it asks once: SAVE or black 10 goes on. **Held for a second** (*Hold: leave Dice*) black 10 leaves Song Dice, from inside or from outside: the song plays on, *DICE* goes, and
  HOME + ARP still brings you back without a stop, until the song is in a slot. Saving it, or loading another one, ends it too. While you are out black 10 plays no note and picks no song of the set (black 9 still does); with FX held it is Live FX's key.
  **A song of your own** (0.8.57): power on, or HOME + ARP, and **OCT+** before anything is rolled: the song you had, on the dice. White 1–16 are its scenes: a press and that one goes round, again: the whole song (a song without scenes:
  its patterns A to H). The last black key held + a scene: only that one anew; + black 1–4: only that track in it; a tap alone: all of it. Black 1–4 alone: that track everywhere. SELECT picks the style, PRESETS a way of it, black 8 other effects. The rolls go by your
  song's key and chords; its sounds, tempo, scenes and empty patterns stay. Each roll takes another way of the style, so the tenth changes as much as the first (0.8.58). HOME: your song as it was, to the last note. SAVE: the rolled one in a free slot, yours stays in its own; EDIT: work on it.
  **Back to the dice** (0.8.34): while the song from *EDIT* is in no slot, HOME + ARP goes back to its screen, and the song as you worked on it plays on. One part, one track or the effects are rolled over the song as you worked on it: all else stays as you made it (0.8.58). A whole new roll takes its place, BACK or HOME brings it back. Without MuckeFM's instruments it uses Fune's engines.
- **Clear and Groove at once** (0.8.12): hold SEQ + REC: the pattern in hand is cleared (a drum track: every lane). Hold SEQ + turn
  PRESETS: Groove writes the pattern anew in the style it had last, a new one each detent (since 0.8.25 by Song Dice's rules: soft and hard hits, three ways a style). HOME + REC takes either back.
- **Roll one track anew, or a whole part, in a finished song** (0.8.56). *One track*: hold SEQ + turn PRESETS, as before, but the new pattern now fits the song: it goes by the notes that are
  there (key, scale, the chord the other tracks play just now), and the track keeps its job (a bass stays a bass, a kick a kick, an acid line one). *The part*: hold **SEQ + ARP**: the
  pattern of every track that plays now, all at once; ARP again: another roll. What is sparse stays sparse, an empty pattern stays empty. Sounds, effects, mixer, scenes and all other patterns stay as
  they are; another part that uses the same patterns changes with it. A value that moves from step to step (a filter opening) goes on over the new notes (0.8.57); a step's single extra goes. While the song runs it rolls what sounds at that moment: stop, or stay on one scene, to choose.
  **HOME + REC brings back all of it** (notes, strengths, step values, timing, chances) as it was before the first roll, however often you rolled; before 0.8.56 step values, strengths and timing were lost, and only the
  last roll came back. The style is Groove's (SEQ + SELECT, *Groove*, K1); K2 *Part* there is the same tool, to try and let go.
- **Scenes onto the song in a row** (0.8.12): on SONG press REC (lit, a red dot at the top), then white keys: each adds an entry of
  that scene, 4 bars, at the song's end, in the order pressed (3 3 4 4 2 3 16). REC again, or another page: done. (REC on SONG
  no longer arms recording there.) A key whose scene is still empty adds a hole: the tracks play on as they were until you fill the
  scene (K3/K4, or GLO + that key while it plays). Before 0.8.12 an empty scene in the song made every track rest.
- **Track length** (1–16 steps): hold SEQ + white key N. On STEP and DRUM K3 (*LEN*) turns it too; K1 is the tempo (BPM), K2 the swing
  (SWG), K4 the step's condition (PROB).
- **A note's length**: hold the step and press another step – the note lasts up to there (also shorter); since 0.8.11 an earlier
  step makes it last over the pattern's end, round to there, and the note's own last step pressed again makes it one step long. The same step
  twice quickly: a copy there instead. This works on every page whose keys are steps (all but ROLL), not only on STEP. On ROLL:
  K3 (LEN), 1–16 steps. A step key switches when you let go of it (a tap); a step that plays, held a moment to see its
  length, stays on when let go. A note can last 16 steps from any step: over the pattern's end it goes on from its start. It stops where
  the same note comes again (in a chord only that note; the others go on).
- **The arpeggiator** (ARP): K1 MODE, K2 RATE, K3 OCT, K4 GATE. Since 0.8.12 **OCT goes down too**: -3 .. +3 (0 the notes you hold,
  +n so many octaves above, -n below), and SELECT goes to a **second row**: K1 HOLD (the keys let go keep sounding), K2 PROB (each
  note sounds with that chance), K3 VEL (*Played*, *Fixed*, *Accent*: the first note of each beat louder), K4 SWG (every second note
  later, up to a triplet's swing at 100 %).
- **A clean low end under effects** (0.8.30): ARP twice (SCALE), second row, K3 *LOWS*: *Dry* keeps what is under some 160 Hz out of the track's effects and out of the
  reverb and the delay, so the kick or the bass stays clean and strong while the rest gets the dirt; *FX* (the start) sends all of it through, as before. Song Dice sets *Dry* on the drums and the bass.
- **The lights of the steps** (0.8.53): what is now is the brightest. Playing, the step whose turn it is lights in full if it is set, so the rhythm flashes along the keys, and at half if it is empty. The steps set stand still, dim (dimmer since 0.8.54, so the light that runs is plain with every step set too); of the empty ones only the quarters (1, 5, 9, 13) have a trace of light, to count by (fainter since 0.8.55), the others are dark.
- **The whole track higher or lower** (0.8.46): **SEQ held + OCT+ / OCT-**: every note of the track in hand, in all its patterns, a semitone up or down a press; the
  screen says how far (*Notes +3*), HOME + REC takes all of it back. One pattern alone: SEQ + SELECT to *Transpose*. Not on a drum track.
- **A track's speed**: ARP twice (SCALE), second row, K2 *SPD*: 1x, 1/2, 1/4, 1/8; since 0.8.12 also **SEQ held + ALGORITHM** (the speed shown). At 1/4 sixteen steps last four bars: a pad over four
  bars while the drums play on. The notes, locks and ratchets stretch with it; a slowed pattern starts at step 1 in the bar it begins in.
  *LEN* beside it is the number of steps. Repeat, Roll and Half (Live FX) leave a slowed track as it is.
- **The octave goes to the notes** (0.8.50): SEQ opened, another track or pattern, the white keys turned to notes on any page: the keys' octave is where most of its notes are, so they show and play them; the screen says it for a moment (*Oct -1*). OCT with the
  last black key turns it as before, until you change the track or the pattern or open ROLL again.
- **The keys show the pattern** (0.8.51): on ROLL, and on every other page once the last black key has turned the white keys to notes (0.8.52), every note of the pattern is on its key, the brighter the sooner its turn comes. Full: the step in the box; playing, what sounds now. The others spread from half light (the next one) to faint (the last), by how many there are (0.8.53).
  The box is on the step selected last (STEP, or any page whose keys are steps); each track has its own.
- **The line under the header** (0.8.51), on every page: the steps of the pattern, those set in the track's colour, the step in hand white. Playing it fills up to the step that plays;
  a song's chain playing, up to the next scene.
- **One note of a chord** (0.8.49): on ROLL, not recording, the key of a note on the step in the box selects that note (SELECT walks through them too). K2 its
  pitch, K3 its length, K4 its velocity; the others stay. Any other key only plays.
- **Enter notes step by step**: stopped, on ROLL, press REC; each key (or keys held together: a chord) writes its note on the
  step in the box and the box moves on. SELECT moves the box (a rest), OCT- / OCT+ the octave. REC again ends it.
  Since 0.8.8: a note's key again on its step takes it away (on a chord only that note). Held, the note is as long as the key was held
  at the song's tempo; held + SELECT: a step longer or shorter a detent. The box goes on past the note. LEN and VEL turned while
  entering stay for the next notes. **PRESETS on ROLL** switches what the keys give, and it is kept (settings, Metro tab, *Step
  entry*): *Knobs* (LEN and VEL as turned), *Length* (the time held, the default), *Velocity* (how hard the key is pressed, read even
  with the setting *Velocity* on Fixed), *Both*.
- **A new song / erasing / power-on** (0.8.8): erasing the slot of the song you are working on leaves a blank song. An empty slot's
  menu has *New*: a blank song for that slot (asked first if the song in hand has changes not saved); HOME + SAVE then writes it there.
  **Since 0.8.12 blank means blank**: every track *Empty* (no instrument, silent, the screen says *Empty* and *ALGORITHM*), no preset, no effect (not even the KANAL strip),
  no notes; ALGORITHM picks a track's instrument (SEL + ALGORITHM Fune's engines). Notes entered on an Empty track sound once it has one.
  Power-on brings back the song you were working on (the slot it was loaded from or saved in), as last saved; a new one comes back
  blank. What was not saved is gone: HOME + SAVE before switching off.
- **Another instrument in a scene** (since 0.8.37): a scene sounds, hold GLO and turn ALGORITHM. The first click only shows what plays here; the next ones
  choose: any instrument that plays notes, ours and Fune's. *Scene 3: Nebel, else Stier*: Nebel in this scene, Stier in the others. Turned back to
  the track's own: *Scene 3: Stier, its own*. It comes in right on the bar. The sign at the top then stands in white corners, and on SONG the scene's
  cell carries the other instrument's sign.
  **An instrument is on a track once**: shape Nebel in scene 3 and it changes in every scene and pattern where that track plays Nebel. On another track
  it is another one (the same sound there: save it as a preset, load it there). Up to eight such instruments in a song, saved with it. The inserts,
  level and sends stay the track's. Not on drum tracks (Kiesel, Drum: their steps are lanes, not notes).
  **Turned live?** What you change belongs to the instrument that plays: it is there again when that one comes back (SAVE keeps it for good). A knob you
  are still turning as the scene changes does nothing until it has rested a moment, so your hand never bends the new one by accident.
  An older firmware plays such a song with the track's own instrument in every scene.
  **Step by step, with notes of its own**: HOME + SELECT to the track; SEQ, ALGORITHM to an empty pattern; GLO + an empty white key keeps that as a new scene;
  GLO held + ALGORITHM picks the instrument; SEL + PRESETS its sound, SEQ its notes; then GLO (SONG), SELECT the entry, K1 the new scene; HOME + SAVE.
  It belongs to the scene, not to the pattern: the same pattern in another scene plays with the track's own instrument.
- **A sound of its own for a pattern** (since 0.8.41): on the pattern hold GLO and turn PRESETS. The first click only shows what plays (*B: Kiesel, the
  track's*), the next gives the pattern a copy (*B: Kiesel 2, a copy*): shape it, the other patterns stay as they are. The sound comes with the pattern,
  on the bar: by hand, in scenes, in the song. A small 2 on the sign in the top line says so, on SONG the cell reads *B2*. The same again on another
  pattern picks one the track has already, or past the last a new one; turned back to the first: the track's own.
  It holds all of the sound, ENV and LFO, on a drum track every lane; the inserts, level and sends stay the track's. Up to eight in a song, together with
  the scenes' other instruments; a scene's other instrument goes before it. Duplicate and GLO + SAVE take the sound along (the same one: for another, GLO +
  PRESETS on the copy). An older firmware plays such a song with the track's sound in every pattern.
  Without it a knob turned on SEL changes the track's sound in all of its patterns. For a few values only: hold a step and turn a knob, or turn it with REC
  on while it plays; those stay with the pattern too.
- **A rest in a scene**: GLO + black key 1–4 while the scene sounds (since 0.8.35). A track muted in the live mode when you keep a scene
  (GLO + an empty white key, or SONG's *Store*) rests in it too, and its mute becomes that rest.
- **A step held shows alone**: the step bright, its length lit behind it, the other steps dark until you let go or shut its menu.
- **Four rules for steps and notes** (0.8.50): a tap switches, a hold edits, the last black key deletes, playing writes only with REC on.
- **Tap a step**: an empty step goes on, with the note played last or that of the step touched last. A step that is on is *selected*: its key breathes, on every page
  whose keys are steps. Tap it again and it is off: it blinks, dim, once a second. Once more and it is back, all of it: its notes, a chord whole, its sound values, reverb,
  timing, chance (since 0.8.50, whatever you played in between; REC on or not). On a drum track a hit switched off blinks when it has values of its own; a plain one has nothing to keep.
  Kept until the FM-1 is switched off or another song is loaded, 32 notes at most (the oldest go first). While off its values are not heard.
- **Delete** (0.8.50): hold the last black key and tap a step: empty at once, nothing kept (a drum track: the hit of the drum in hand). On ROLL the last black key held + a key: that note of the
  step in the box, the others stay. HOME + REC has the notes back.
- **Delete a knob's moves** (0.9.5): what you turned with REC on comes back with the pattern. Hold the last black key and turn that knob a little: its moves in this pattern are gone
  (*PITCH: moves gone*); its value, the notes and the other knobs' moves stay. On a drum track: of the drum in hand. HOME + REC has them back. A song of several parts keeps
  them pattern by pattern: delete them in the part where you hear them. The same goes for values locked on steps by hand or by Song Dice.
- **The values of a step** (0.8.47; the step menu): hold its key a moment, on every page whose keys are steps (not ROLL).
  A box opens and stays. SELECT shows the next four values; HOME + K: that value as on every other step (0.8.50: PROB, VEL, LEN, RTCH and TIME too);
  HOME + the step's own key: the whole step so, its notes stay (0.8.50). HOME, SAVE or any step's key: done.
  First *PROB* its condition (75 %, 50 %, 25 %, 1:2 = every other pass, 1:4 … 4:4, 1st, !1st, Fill), *VEL* its velocity (drums: the strength), *LEN* its length
  (the longest of a chord; *max*: none of its notes can be longer), *RTCH* its ratchet (2x–4x); then *TIME*, a little earlier or later; then every value of the
  instrument for this step alone, and its level, pan, reverb and delay. Bright: the step's own; dim: the track's.
- **Lock a value on one step**: on STEP or DRUM, hold the step + turn K1–K4 (the last SYNTH / EDIT row seen); HOME + K takes it off.
  The step's menu opens to show them (since 0.8.48; the row at the foot stays BPM, SWG, LEN, PROB).
- **The tracker** (SEQ, its third page; a drum track: the second): all four tracks as a table, a row per step. SELECT moves the row,
  **PRESETS picks the column** (the track; since 0.8.5, before it was K1), K1–K4 are what the band says: BPM, SWG, LEN, PROB.
- **Undo**: hold HOME + REC (held 0.6 s: redo).
- **Settings**: hold HOME until its list shows, let go, press HOME again (0.8.33; before: HOME held 2 s).

## The screen: one frame on every page (0.8.5)

Since 0.8.5 every page of the FM-1 is built the same way, top to bottom (the guide has a picture with each part marked):

1. **The top line**, one line: the track's number in its colour, the instrument's sign (play and stop, the song's step), the scene pill
   (*2A › 3B*), then the page's words: on SEL, EDIT, ENV and LFO **only the instrument** (*Stier*; the lit page button says which page),
   elsewhere a short subtitle (*Insert 1*, *Scale*, *Reverb*, a pattern's letter); SAVE, the settings, PAGES and the live
   mode keep their name. Left of the tempo, small **stacked bars** where a page button has two or three pages (SEQ: ROLL, STEP, the
   tracker; GLO: SONG, BUS 1, BUS 2; ENV 1 and 2; ARP and SCL), the one shown white. Then the tempo, a slim **level meter** and the
   battery.
2. **The picture**: the page's own (the filter curve, the envelope, the LFO's wave, the steps, the roll, the scenes, the organ's
   drawbars …). On the sound pages (SEL, EDIT, ENV, LFO):
   - the **signal chain** as small icons in a column at the right edge, top to bottom (the oscillators with their wave, the filter,
     the envelopes, the amp …); the stage the knobs set now is lit in the track's colour;
   - bottom left the **preset**: its name, *INIT* when there is none (a fresh instrument), a `*` after it when it was changed;
   - bottom right the **lit stage's name** (*FILTER*, *DRIVE*, *FILTER + ENV*) with **row dots**: one a row of four values, the
     filled one the row in hand, rings the others. SELECT goes to the next row; so does the page's own button pressed
     again (SEL, EDIT, ENV, LFO, FX; after the last row the first, since 0.8.42). ENV's dots count all its rows, ENV 2's too.
   ENV shows where the envelope goes at the foot, right (*PITCH*, *FILTER*, no arrow), and the segments' times inside the graph.
   Oscillator waves are drawn without frames. Pages without a chain keep pills over the picture for their rows (a bus: *Reverb* and
   *Sends*; SCL: *Scale* and *Length*; Kiesel's lanes *BD … RS*); Mutter's five rows are a small **map** (a line a row, a bar a value).
   On MuckeFM's own instruments **every knob of the row changes the picture** (since 0.8.6): bars stand over their knobs (Mops'
   mixer *2 3 N M* over LV2 LV3 NOIS MOD), a **dotted curve** shows how far an envelope opens the filter (CAMT, CONT, FENV, VEG), a
   **faint second wave** a detune or beat (BEAT, DTUN, DET3), and what has no shape is a **word with its value** at the top right
   (*GLIDE 40%*, *VEL 39%*, *KEY FULL*, *DET2 +6ct*), shown only when it is not 0.
3. **The knob band**: four knobs for K1–K4, left to right, each with its name, a ring in the track's colour and the value. A knob
   that does nothing on this page is grey with *-*. **A knob you turn glows**: its name and value light in the track's colour for a
   second, then fade. While it plays, a knob whose value a step lock, a recorded knob move or a recall changes glows softer (half as
   bright), and the band shows the value the playing step locks. A step held long: its values stand in its own menu,
   the locked ones bright, the others dim.

There is **no footer**. Short statuses show for a moment just above the knob band, over the picture's foot: *Saved*, errors,
*Preset: FAT SAW*, the instrument and where it comes from (*Mops · MuckeFM*, *Retro · Fune*, *… · Plugin*), the octave (*Oct +1*),
the tempo, *Pattern B*, *Undo*. **Questions stay** until you answer them (*Erase song 3?* HOME Cancel / SAVE OK). What SELECT and
PRESETS do on a page: the cheatsheet; or switch on Tips (below).

Lime is only for play and Live FX; everything else is drawn in the track's colour.

## Tips on the screen

**Off out of the box** (also after the update). To have them: settings (hold HOME, then HOME again) → Display → **Tips: On**. Then:

- each page you open shows one of its hidden key combinations for four seconds (SYNTH: *SEL + ALGORITHM* Fune's engines; STEP:
  *step + other step* the note's length, *a step held* its values; HOME: *GLO + black key* mute and solo ...), the next one each
  time, round, so you learn them one by one. Opened again within 20 s: none; a knob turned: it fades away. The keys are drawn as
  what they are: a **button** square, a **knob** round, a **piano key** white or black (a step is a white key);
- the pages' key hints show as a status: FX *ALGORITHM picks the effect*, the tracker *PRESETS picks the column*, a held step
  *SELECT step · ALGORITHM pattern*, and the drum lanes' hint.

With Tips Off none of these show; statuses and questions always do. Every tip says at its foot how to switch them off again
(*Tips off: HOME held > Tips*).

## "INIT" after picking another instrument

INIT is no fault: the new engine starts from its plain default sound (no preset loaded yet), and it plays. Then either:
- turn **PRESETS**: the presets of this instrument (since 0.8.6 only its own: Mutter, Stier, Mops, Nebel have their own sounds,
  Kiesel its kits, Fune's engines their factory sounds), then the ones you saved from it, round, or
- shape it with K1–K4 (EDIT for the rest), or let the dice make one: hold SEL + turn SELECT → *Style*, ALGORITHM rolls again, SAVE keeps.
A changed sound shows a `*` after the preset's name (bottom left of the picture). To keep it: *Your own presets*, below.
Each track remembers its sound per engine: turning ALGORITHM back brings the earlier one again.

## Your own presets: a sound for every song

A sound you like goes into one of 24 slots of the FM-1 itself, so every song can use it. It holds the instrument with all its values
(SEL, EDIT, ENV, LFO, FX; Kiesel: the whole kit), not the steps and not the mixer.

- **Keep it**: on SEL, EDIT, ENV, LFO or FX press SAVE (the slots open on *Sound*), SELECT an empty slot, SAVE, SAVE. It gets the
  instrument's name and the slot's number. On a used slot it asks first: SAVE overwrites, HOME keeps what is there.
- **Use it in another song, on any track**: on SEL press SAVE, SELECT the slot, SAVE, SELECT up to *Load*, SAVE. The track takes the
  preset's instrument too. (SAVE asks to overwrite: one of your presets is on this track; see *Change it*.) Or, on the preset's instrument, turn PRESETS: yours come after its own.
- **Name it**: SAVE, the slot, SAVE, *Name*; K1 moves the cursor, K2 the letter, SAVE.
- **Change it**: with your preset on the track, SAVE on its page asks; SAVE again overwrites it. Into another slot instead: HOME, then
  SAVE on a SEQ page, ALGORITHM to *Sound*, the slot, SAVE, *Save*, SAVE.

**The sounds of a song, without the song**: SAVE (on a SEQ page it opens on *Song*), SELECT the song, SAVE, SELECT to *Sounds*, SAVE. Then:

- *All tracks*: each of your four tracks takes the sound of the song's track of the same number. Where your song has changes not saved,
  it asks first.
- one of the song's tracks by name: its sound goes onto the track you are on. HOME + REC brings the old sound back.

A sound is the instrument, its values and its effects. Your notes, scenes, tempo, key and mixer stay as they are. To keep one for good,
save it as a preset (above).

SEL and EDIT are two pages of the same sound: it does not matter on which one you press SAVE. A song keeps its own copy of its sounds:
changing a preset later does not change songs saved before. The Archiv backs your presets up.

## Effects: NO ROOM

The effects share one store in the FM-1 (80 KB since 14 Dec; it was 44 KB). The two buses take about 35 KB of it while a track
sends to them (BUS 1's room 10.5 KB, BUS 2's delay 24 KB); an insert DLY takes 24 KB, a REV 10.5, a PITCH 8, the others little.
An insert that finds no room, or would take a track past its share of the FM-1's time, is left out: its FX page says so,
NO ROOM in red under its name (before, it was left out silently). Take another effect, or one out elsewhere. **NO CPU** there: the inserts
of all four tracks together take too much of the FM-1's time; take one out. Since 0.8.5 a KANAL at rest (as in a new song) counts
only a little, so a reverb, a filter and a distortion fit in a new song; a second reverb room then shows NO CPU, and turning a
KANAL band next to those three can show NO CPU for that KANAL (set it back and it returns). Inserts get their place track by track,
slot by slot.

Since 0.8.17 **NO CPU shows what takes the time**: the picture becomes a bar of the inserts' shared time, each running insert a
piece in its track's colour, and how much this one would need. The four knobs are then the four dearest inserts (name, track, their
share as the arc): **turn one left and that insert goes to MIX 0**, its values kept (turn its MIX up again, or HOME + REC, to bring it
back). An insert at MIX 0 runs nothing and counts nothing, so the one left out comes in.

## ALGORITHM and PRESETS

ALGORITHM picks the **instrument** (the engine) of the track: MuckeFM's five first, then the bin (Fune's engines, other
plugins), round; SEL held + ALGORITHM goes through the bin only. PRESETS picks a **sound of that instrument** (since 0.8.6 it never
changes the instrument): its factory presets, then your saved presets (24 slots, SAVE) of the same instrument, round. Kiesel's presets
are kits (since 0.8.7), one for each of Groove's styles.
Since 0.8.8 Fune's engines (Retro, Phase, Trio, Lofi, Organ, Digital, Drum) draw their pictures as ours do: every knob moves the picture
(a dim copy shows what a soft note, a high key or the detuned oscillator would draw). Organ's and Drum's ENV and LFO, which they do
without, show what they have instead (Organ: on while the key is held; Drum: the lane's hit, set on SEL).

## ENV 1 in real time, and the pictures that move (0.8.10)

**ENV 1** (Fune's engines, Mops, Nebel) draws the envelope in real time: as the sound really runs, over whole beats at the song's
tempo, with a faint line at each 16th (each beat brighter; a long envelope gets beats or bars instead). Its times stand in a line at
the top (A, D, R), the sustain at its level. Play a note and a beam draws what that note's envelope did – a key let go early falls
early, a small mark on the foot line where the key went up; the note before stays beside it. Since 0.8.11 the traces fade by their age as a scope's trace does (the newest bright, the older dimmer, in the track's colour), and the picture holds still: its time axis only grows while you play (a knob turned or another track sets it anew), the filled shape takes the hold of the last note let go, and a new note keeps the old trace until its own begins. Turn a knob afterwards and the
shape changes while the note's trace stays, to compare. Mops' contour runs by its own laws: its ENV 1 shows the notes' traces only
(the shape as before until you play). Nebel's ENV 1 sets its filter and says *Filter*. **ENV 2**: its first row is DLY HOLD AMT LVL since 0.9.5, CRV the second. AMT sets how high the curve
reaches (-100 to +100 %, 0 none; under 0 it pulls down, the curve hung from the top); until it does something the page says what is missing (*no effect yet: turn AMT*, *no target yet: SELECT*); on a drum track the level it moves stands at the top right.

**Our instruments' pictures move with the sound**: the filter shows where the contour has it now (a dashed upright line and a dot,
the moments before as small dots; Mops, Stier, Nebel, Mutter); the contours a dot where the note is, its trail fainter; the mixers
(Mops, Mutter) each bar's setting dim and inside it how loud that source sounds now, a white mark at the last peak; Mutter's
picture marks the step playing along its foot; Kiesel's lane pills (BD SD CH …) light as they are struck and fade. Their curves are
smooth now (round peaks, a light glow, as the firmware's own pictures). The screen draws again only while something moves (about
ten times a second), never ahead of the sound. Mops' mixer says *pink* or *white* under N and *pitch* or *filter* under M; OSC 3's
detune (DET3) runs its faint wave ahead (up) or behind (down); Nebel's PWM shows the pulse faint behind a saw.

## The LFO page and the oscilloscope

The LFO page draws the LFO as a scope does (since 0.8.9): a bright beam runs over its cycles (as many as RATE puts on the screen,
from PHASE) as the LFO runs, drawing what it really does – faded in over FADE where a note began it – as tall as the deepest of
PITCH FILTER SHAPE AMP. Ahead of the beam the pass before stays, fading from its oldest end (since 0.8.11 by its age, so it fades away before the beam comes round, and the beam fades out at the right edge and in again at the left): turn RATE or WAVE and the new wave
is drawn over the old one to compare. The LFO runs with no note too; a note begins it again at PHASE (the beam jumps back).
At depth 0 it is drawn full height, in the track's colour.

**An LFO goes nowhere until you send it somewhere** (since 0.8.35 the page says so: *no target yet*). SELECT walks its rows:

- **Wave**: RATE WAVE PHS FADE.
- **Dest**: how far it moves the pitch, the filter, the shape and the level, + or −, all at once if you like. The knobs say what the
  instrument does with it: PITCH FILTER SHAPE LEVEL; Kiesel TONE and DECAY, Nebel WIDTH, Mutter FM. What an instrument does not read has
  no knob.
- **More** (0.8.35): one more target, and the song's time. **TO** picks it: *Pan*, *Reverb* or *Delay* (the track's send), or any value of the instrument by
  its name (*EMPH*, *DRV* …; no lists and switches; on Kiesel, whose values are its lanes', the first three). **AMT** is how far, + or −:
  at 100 % half the value's range either way from where its knob stands. A value an instrument reads as a note begins (GLID) moves from
  note to note. Fune's Organ and Drum have none, Formant has targets of its own.
  **SYNC** on: RATE is a length of the song, 8 bars to 1/32, and the LFO stays on the song's place, swung or not. PHS (where it begins) needs
  SYNC on our instruments: without it their LFO runs free across the notes.

The oscilloscope on an instrument's page (SEL)
shows about 12 ms of the track; settings > Display > **Scope**: Normal
(~12 ms), Long (~23 ms), Short (~6 ms, as before). A quiet sound is drawn larger, up to 4 times (it was 16: everything filled the box).

## Settings: Hold

How long a hold takes, SEQ to its tools and a step to its menu: *Normal* 0.8 s, *Long* 1.2 s, *Short* 0.5 s.

## Finding and opening the Companion

The FM-1 shows the Companion's QR code for two seconds after the boot logo: scan it with an Android phone; on a computer open
the address under it in Chrome or Edge. Any key or knob skips it. **To switch it off** (a faster start): settings (hold HOME, then HOME again) →
Display → **Boot QR: Off**. **To see it again at any time**: Display → **Companion**; a key closes it.

**Connecting**: the first time tap Connect and pick MuckeFM (the browser asks once). From then on the open Companion connects by
itself when the cable is plugged in, and says so when it is pulled (firmware 0.3.0 on: the FM-1 has a USB serial number of its
own; before, Android and Mac forgot the permission at each unplug). After the update from an older firmware pick MuckeFM once
more. Not on an iPhone: its browsers have no USB.

## Recording (the Companion)

The Companion (https://marcvannuffel.github.io/MuckeFM/companion/) records what the FM-1 plays, over the USB cable. Its tab 3
(Rec) has the same explanation under *How recording works*.

**Opening it:** the QR code on the FM-1 (see *Finding and opening the Companion*). A computer's Chrome may also show a notice when
the FM-1 is plugged in ("Go to marcvannuffel.github.io/…"); do not count on it, on Windows it has not been seen. Quickest from
then on: add the Companion to the home screen (Chrome menu → Add to home screen, or Install) and open it from there.

### Which way, by device

| Device | FM-1 setting *USB audio* | In the Companion, tab 3 | What you get |
|---|---|---|---|
| Android phone | **Companion** | *Straight from the FM-1 over USB* ticked | stereo, every sample, no microphone permission |
| Computer (Chrome, Edge) | **Standard** | *Allow audio*, then the FM-1 under *Audio input* | the FM-1 as a USB sound card, any program can record it too |
| iPhone, iPad | **Standard** | the FM-1 under *Audio input* | as the system hands it over |

Set *USB audio* on the FM-1 (hold HOME, HOME again → System → USB audio) or in the Companion's tab 3 (*Switch to Companion* / *Back to
Standard*). A switch makes the FM-1 drop off USB for a second; the Companion connects again by itself (if not: Connect, tab 1).

### A take

1. Connect (tab 1).
2. With *Record while the FM-1 plays* ticked, PLAY on the FM-1 starts a take and stop ends it, while tab 3 is open. Or ● Rec and
   ■ Stop by hand. Up to 20 minutes.
3. Tab 4: ▶ Listen, tap RAW (no mastering) or CLUB / WARM / CLEAR while it plays to compare at the same spot; MP3 320, MP3 192 or
   WAV; Share or Download. Takes stay in this browser and appear in the Archiv under their song.
4. **MATCH** goes by a song you like: tap it, pick a song from your device (MP3, WAV ...). The Companion measures its tone, loudness, density and
   width and takes your take most of the way there, gently: 6 dB at most in any part of the sound, and never louder than stays clean. The song is
   not uploaded and not kept, only what was measured. *Other song* picks another; the last one is there for the next take. A song in the same
   style works best.

After each take a line says which way it recorded and whether anything was lost (holes, the FM-1's USB counters).

### Why two modes

Android's own USB audio path takes the FM-1's sound in mono and with a few samples missing every few milliseconds: crackle. And
Chrome may not read a USB sound card directly. So the FM-1 has a second mode, **Companion**: it sends its sound as a plain data
stream (bulk, like the console) that only the Companion reads, stereo and every sample once. Other apps then do not see the FM-1 as
a sound card; **Standard** makes it one again (USB Audio Class 2.0, 44.1 kHz), for computers, iPhones and other apps.

**Allow audio** asks the browser for the microphone permission: only the Standard way needs it (to list and record the audio
inputs); the Companion stream does not.

### Technical notes

- The FM-1's audio clock runs at 44,117.6 Hz. Standard (UAC 2.0, firmware from 14 Dec 2026) names a clock source, so a host
  follows it; UAC 1.0 named a bare 44,100 Hz and a phone's converter slipped. Windows needs 10 version 1703 or later. MIDI stays a
  USB-MIDI 1.0 function of its own.
- 48 kHz was tried: the FM-1's converter took 15 % of the CPU, and heavy songs stopped while a phone recorded. Not built.
- Companion stream: vendor interface (class 0xFF), EP4 IN bulk, 64-byte packets of 16 frames (16-bit stereo), served from the
  10 kHz timer. Firmware before 14 Dec 2026 (evening) sent it isochronous, and Chrome on Android closed at the first transfer:
  the Companion names such a firmware and asks for the update.

## Songs in the Companion (tab 5)

The Companion's tab 5 lists the FM-1's six song slots: Pull keeps one in this browser, Load plays it on the FM-1. Songs kept here
go back with "→ FM-1" into a slot of your choice (asks before replacing one); Share, Delete; "Back up all songs" downloads a zip;
"Add the demo sets" brings Licht, Rost, Brecher, Spirale, Beton, Nachtzug, Mucke Acid, Vier Mütter, Keller and Rauch. On connecting, the Companion says in one box whether the firmware
and the five instruments are current (with the way to the installer when not); a big banner when the instruments are missing
(*Add the instruments*) or old (*Update*, naming which and from what to what, *Mops 8 → 9*).

## Claude in the Companion (tab 6)

The MCP server (mcp/) runs on your computer next to Claude Desktop or Claude Code. With the Companion open in Chrome on the same
computer and "Let Claude use the FM-1 through this page" switched on (tab 6), Claude reaches the FM-1 through the Companion: no cable
conflict, the help and the recording go on. Without the Companion the server uses the cable itself. Chrome may ask once whether the
page may reach this computer (the server listens on 127.0.0.1:7466 only, and lets in only the MuckeFM site).

## Archiv (presets, and everything at once)

https://marcvannuffel.github.io/MuckeFM/archiv/: the FM-1's six song slots and 24 preset slots; pull, push (also while it plays:
written at the stop), back up all as a zip, the demo sets (Licht, Rost, Brecher, Spirale, Beton, Nachtzug, Mucke Acid, Vier Mütter, Keller, Rauch). Everything stays in this browser;
Share or Download to keep it elsewhere (Drive, OneDrive ...). On connecting it says when a newer firmware or instrument is out.

Only one page or program can use the FM-1's console at a time: close the Archiv, Companion or installer tab before another. Claude
is the exception: switched on in the Companion, it goes through it.

## Instruments

| Instrument | What | Version |
| --- | --- | --- |
| Mutter | percussion voice after a semi-modular analog drum synth (two VCOs, ladder filter); 1 to 16 steps (8 as the original) | 15 |
| Stier | bass voice after a 1970s bass-pedal synth | 10 |
| Kiesel | drum kit (8 lanes: BD B2 SD S2 CH OH LT RS) after Plaits' drum models | 6 |
| Mops | three-oscillator mono synth with a ladder filter; also the acid line of Mucke Acid | 9 |
| Nebel | polyphonic pad: string machine and ensemble (6 voices) | 9 |

Their rows of four (SELECT walks them; the most used first):

| Instrument | SEL | EDIT |
| --- | --- | --- |
| Mutter | Osc (FRQ1 EG1 FRQ2 EG2), Tone (VDCY FM SYNC SEQP), Mix (WAVE LV1 LV2 NOIS), Filter (CUT RES VEG FDCY), Env (MODE NMOD ATK ADCY): all twenty, the map over the picture | – |
| Mops | Filter (CUT EMPH CONT KTRK), Contour (FATK FDCY FSUS GLID), Mixer (LV2 LV3 NOIS MOD) | Osc 1+2 (OCT1 WAV1 OCT2 WAV2), Osc 3 (DET2 OCT3 WAV3 DET3) |
| Stier | Filter (CUT EMPH CAMT KTRK), Filt Env (FATK FDCY FSUS REL), VCO (OCT INTV BEAT BAL) | Drive (WAVE DRV GLID LVL), Amp Env (LATK LDCY LSUS VEL) |
| Nebel | Filter (BRIT LOW FENV KTRK), Env (ATK DCY SUS REL), Ensemble (ENS RATE MODE VEL) | Osc (OCT WAV2 INTV DTUN), Mix (LV2 SUB PWM DRFT) |
| Kiesel | the lanes as pills, then the hit (TONE DCAY CHAR TUNE), the density (DENS) | the lanes' mixer (LVL LOW MID HIGH), then FX BUS1 BUS2 |

Since 0.8.5 (this order): songs, presets and step locks keep their values (they find a value by its name); a track's own MIDI
CCs set before 0.8.5 on Mutter, Mops, Nebel or Stier point elsewhere: set them again (MIDI learn or `fm1_midi_setup`).

Since 0.8.5 Mutter, Stier, Mops and Nebel glide a turned knob over about 120 ms instead of stepping (no zipper noise on a filter
sweep; a fast flick glides too); a jump larger than 24 (a stored value, a lock, a preset) lands at once. Their ladder filters round correctly at a low
cutoff: no faint tail or DC left hanging after a note.

Presets (PRESETS on the SYNTH page): Mutter 28, Stier 26, Mops 26, Nebel 22, Kiesel 13 kits. Besides the originals' own sounds, sounds for
the genres MuckeFM is for: Mutter *Rumble Kick, Rim, Cowbell, Shaker, Snap, Dub Tom, Goa Zap, Industrial*, and four hard techno
kicks *Hard Kick, Berlin Kick, Distorted Kick, Punch Kick* (their pitch fixed: a kick on any note); Stier *Rumble, Dub Sub, Reese, Goa Roll, Electro, Blip, House, Techno
Bass, Trance Bass, Jungle Sub*, and four fat basses *Fat Saw, Fat Octave, Thick Square, Drive Bass*; Mops *Acid Line, Goa Lead, Dub Stab, Hoover, Sunset, Drone, Acid Squelch, Techno Stab, Rave Stab,
Trance Lead*; Nebel *Dub Chord, Trance Pad, Weite, Balearic, Rave Strings, Grau, Techno Chord, Deep Chord, Ambient Wash*. Kiesel
(since 0.8.7) nine kits, each setting its eight lanes: *Classic*, then one for each of Groove's styles in Groove's order, *Techno,
DnB, Prog, Goa, Dub, Jungle, Ambient, Balearic*: Groove writes the beat, PRESETS the kit that goes with it.

New in 0.9.5, for goa prog, EDM, industrial and body music, hard on purpose: Stier *Psy Gallop, Main Stage, Body Punch, Iron Works,
Acid Pedal, Neuro*; Mutter *Stage Kick, Gabber, Anvil, Body Snare, Steam, Body Seq, Laser Tom, Steel*; Kiesel the kits *Trip Hop, EDM,
Factory, Electro*. Song Dice plays them too: in these genres one roll in six or so has its bass on Stier, its metal on Mutter or its
drums on Kiesel.

**About the instruments (legal):** MuckeFM's five instruments are our own software. Each is modelled on the sound and the way of
working of a kind of classic instrument (a semi-modular analog drum synthesizer, a 1970s bass-pedal synthesizer, a three-oscillator
mono synth with a ladder filter, a string machine with an ensemble, a drum module) and is named after none of them. MuckeFM is an independent project:
it is not affiliated with, endorsed or sponsored by the makers of those instruments or of the FM-1, and apart from what follows it uses none of their code,
samples or artwork. Kiesel's drum models are integer ports of the open-source Mutable Instruments Plaits code (Emilie Gillet, MIT
licence, see `plugins/plaits/LICENSE`). Product names that appear anywhere only describe what a sound is modelled on; they are
trademarks of their owners.

Pick one on a track: SYNTH page (SEL), turn ALGORITHM: it goes round MuckeFM's five (a status names each with where it comes
from, *Mops · MuckeFM*), after Nebel
Mutter again. **The bin** (Fune's built-in engines, other plugins; *· Fune* / *· Plugin*): hold SEL + turn ALGORITHM, round too.
From the bin, ALGORITHM alone brings you back to ours. Each track keeps its own engine.

**What the LFO and the envelopes do on our instruments** (from the instruments' December versions):

| | ENV 1 page | LFO: PIT | FLT | SHP | AMP | ENV 2 |
| --- | --- | --- | --- | --- | --- | --- |
| Mutter | none: its own three envelopes (pitch EG1/EG2 VDCY, filter VEG FDCY, VCA ATK ADCY) | the VCOs SEQP reaches | cutoff | FM amount | level | the level only (LVL) |
| Stier | none: its own two contours (FATK FDCY FSUS, LATK LDCY LSUS) | pitch | cutoff | – | level | the level only (LVL) |
| Kiesel | none: each lane's own decay | – (the lanes keep their tune) | each hit's TONE | each hit's DECAY | level | the level only (LVL) |
| Mops | the loudness contour (A D S; R = the DECAY switch) | pitch | cutoff | – | level | LVL, and pitch and cutoff as far as ENV 1's PIT FLT say |
| Nebel | the filter contour | pitch | cutoff | pulse width | level | LVL, and pitch, cutoff, pulse width as far as ENV 1's PIT FLT SHP say |

A destination an instrument does not read has no knob (since 0.8.35; before it looked like the others and changed nothing). Neither the
LFO nor the envelopes reach the effects themselves (inserts, buses); the LFO's *More* row moves how much of the track is sent to them.

On all five the LFO runs free across the notes: a sequence of short notes or drum hits gets a new LFO value on every step, so a
filter sweep moves across the whole pattern (Fune's own engines restart it at PHS when a note comes after silence). Where an
instrument has no ENV 1, the ENV key (and SELECT) goes through its own envelopes, then ENV 2's two rows, and the screen says which:
Stier the filter's (SEL's second row), the loudness (EDIT's second row); Mutter the loudness (SEL's row *Env*), the filter's decay FDCY
(*Filter*), the pitch's decay VDCY (*Tone*). They are the same rows SEL and EDIT show; the light stays on ENV. Kiesel: ENV 2 directly, each
sound's length is its DCAY. ENV 2 is an extra on top, and does nothing until AMT and LVL are turned.

**The filter's row** (since 0.8.36): K3 is how far the envelope opens the filter, on all four (Stier CAMT, Mops CONT, Nebel FENV, Mutter VEG).
Nebel is BRIT LOW FENV KTRK now, Mutter CUT RES VEG FDCY with MODE in its last row. Songs, presets, step values, the LFO's target and your own
MIDI CCs find their values as before. Nebel's ENV 1 has no FILTER of its own any more (FENV does the same), but where a song uses it or ENV 2 is on.

**The note itself in the envelope's picture** (since 0.8.36): the thin grey line is the track's sound as it swings now, 23 ms of it, as high as it is
loud: it grows and dies away with the curve, and gets rounder as a filter closes. The white dot is where the note is on the curve.

**Values that need another** (measured over every knob, 0.8.35): turn one that is not heard as things stand and the screen says what it
needs: Nebel's PWM and the LFO's WIDTH *WAV2 Puls*, its ENV 1 *more FENV* (since 0.8.36, while FENV is under a fifth); Mops' MOD *OCT3 Lo*, its WAV3 and DET3 *LV3*, OCT2 WAV2 DET2 *LV2*; Mutter's FRQ2 EG2 FM
SYNC *LV2*; MASTER's SPD SC MIX *DRIV*; the LFO's PHS *SYNC*. A drum track has no arpeggiator and no scale: ARP opens SCL's second row (LEN SPD LOWS).

## The demo songs

- **Licht** (the installer's first song): melodic techno, D minor, 124 BPM. Kiesel the drums (a fat synthetic kick, the clap on two
  and four, double kicks now and then), Stier a full offbeat bass and a dark D1 rumble, Mops a singing lead and an acid line, Nebel
  the chords, dull, opening up in the break and the drop. Its scenes carry Live FX: the pump on the rumble, the roller and the drop,
  a high-pass fading in over the build, a bar of stutter before the drop.
- **Rost**: slow, dark and dusty, F minor, 74 BPM, swung. Kiesel a worn-out kit (crushed), Stier a warm dub bass with holes in it, Mops a thin
  sliding voice, Nebel a tired string machine. The record's crackle is a NOISE insert on Mops' track: the track's level is locked up step
  by step where the voice sings or the dust is alone, so it stays far back under the beat.
- **Brecher**: drum and bass, E minor, 174 BPM. Kiesel a two-step break with ghost snares, Stier the bass whose filter is locked step by
  step (it talks), Mops the growl and a siren, Nebel stabs and pads. Two builds (a high-pass, the last bar a roll), two drops.
- **Spirale**: modular, progressive goa, E (Phrygian with the major third), 142 BPM. Kiesel the drums, Stier the bass rolling between the
  kicks, Mops the line (its filter locked step by step, a slow LFO over it), Mutter a sequence of twelve steps against the sixteen of the
  others: they meet again every three bars. A break, a build, the drop.
- **Beton** (written anew, 16 Dec): hard industrial techno, F, 146 BPM. Kiesel a driven kick with a long tail, a wall of rides and hats, the
  snare in a big room; Stier the rumble running through under it, pushed away by every kick (Duck, kept in the scenes); Mops no melody but a
  resonance screaming on one note; Mutter metal in sixteenths, swelling and falling. A break, a build, two drops.
- **Nachtzug**: techno, F minor, 130 BPM: Kiesel, Stier (rolling bass), Mutter (7-step metal), Nebel (pad). Intro, groove, main, a 4-bar
  break (no kick, by design), a build with a snare roll, back to main; it loops.
- **Keller** (27 Dec): techno from the cellar, E minor, 125 BPM. Kiesel the kick, a soft hat, a shaker and tuned wood and skin in the bass's gaps,
  Stier the dub bass, Mutter a struck pipe in twelve steps against the sixteen, Nebel a wide pad at a quarter of the speed that gives way to the
  kick (DUCK). A break with a chord a bar, a build, the drop. The film How-to 02 (Play live) is played on it.
- **Rauch** (27 Dec): smoky trip hop, D minor, 80 BPM, swung. Kiesel a dusty break with the snare a touch late, Stier the bass, Mops a rough
  reed voice, breath and all, Nebel slow strings under a record's crackle. Eight scenes. The film How-to 03 (Loop to song) is made of it.
- **Mucke Acid**: A minor, 128 BPM: Kiesel, Mops (the acid line), Mutter, Stier.
- **Vier Mütter** (written anew, 16 Dec; 4 MUETTER on the FM-1): four friends with their djembes at the lake, 112 BPM, swung. Four times Mutter:
  the deep drum, its strokes left to ring or damped, two djembes that answer each other (one in twelve steps against the sixteen), and a solo
  that leaves strokes out by chance, so it is never the same twice.

## MIDI

The FM-1 follows MIDI clock from USB or the TRS jack, or leads and sends clock with start and stop (on the FM-1: settings, tab *MIDI*, *Clock: Follow* takes the clock over USB; USB, TRS
or leading from a computer: the MCP server's `fm1_midi_clock`). **The tempo at the top right tells whose clock it is** (0.8.53): white the FM-1's own, green an outside clock leads,
grey it waits for one and none comes. Control change on
the FM-1: CC 100 opens page N, CC 102 plays and stops; the other CCs onto the values (below).

**The channels** (settings: hold HOME, HOME again, tab *MIDI*; they belong to the FM-1 and stay when another song is loaded):
- **Notes in**: *In hand* (every channel plays the track in hand, as before) or *By channel*: each track hears its own channel, so a
  computer can play all four tracks at once, and two tracks on one channel play together. Pitch bend follows the same way. Played
  in by channel, a note is recorded only on the track in hand.
- **Track 1–4 in**: the channel each track hears (By channel). Standard: track 1 on channel 1, track 2 on 2 ...
- **Track 1–4 out**: the channel each track's notes go out on, or *Off*. Standard: 1 to 4. Drum lanes as General MIDI notes.
- From a computer: the MCP server's `fm1_midi_setup` sets the channels, the clock and each track's instrument and preset in one go and
  keeps it all as a template (`save_as`); `fm1_templates` *use* brings it back, channels included. The console: `midi notes channel in 1 10 out 2 off`.

**Control change** goes to the same track as the notes (the track in hand, or by channel), onto the values after the MIDI standard,
where the track's instrument has the value: 1 mod wheel (the first macro), 5 glide, 7 level, 10 pan, 16–19 the four macros (HOME's
knobs), 71 resonance (RES, EMPH), 72 release, 73 attack, 74 cutoff (CUT, BRIT, TONE), 75 decay, 76 LFO rate, 77 LFO to pitch
(vibrato), 91 send to BUS 1 (the room), 93 send to BUS 2 (the delay). Attack, decay and release are the instrument's own where it has
them, else ENV 1's. A track can have up to eight CCs of its own onto any of its values, before the standard ones (they are kept in the
song): `fm1_midi_setup` with `cc`, e.g. CC 20 onto Mops' EMPH; it also lists what every CC does on each track.

## Versions

MuckeFM firmware 0.8.10 Alpha (the console's `ver` shows Fune's 0.0.3 and `muckefm=0.8.10-<date>-<commit>`; About shows MuckeFM's).
Instruments have their own numbers (above). See docs/VERSIONS.md.

## Asking Claude (MCP)

On a computer, the MCP server (github.com/marcvannuffel/MuckeFM, folder mcp) lets Claude read and change songs, sounds, drum lanes,
scenes, slots and the MIDI clock, keep templates and back up, and answer these questions from this documentation.

### Changing the live song by talking to Claude (cues)

While a song plays, tell Claude what should happen, and when: the FM-1 makes the change itself on the beat (a white dot at the instrument's
sign while something waits). Examples:

- *"Make the bass duller and the drums harder at the next bar, for two bars"*: both change together at the next bar and go back two
  bars later.
- *"A drop at the next scene, one bar long"*: the Live FX Drop for a bar when the next scene begins.
- *"Let the reverb ring out over two bars, then short"*: the reverb glides up over two bars; then a second change brings it back.
- *"After the last bar, the next song"*: when the chain ends, the next slot loads and plays on.
- *"Live mode on"*, *"What is waiting?"*, *"Forget it"* (the waiting changes cleared).

Cues are never saved with the song; loading another song clears them, and at the stop whatever a cue holds for some bars goes back
(so a save then keeps the song's own values). Up to 16 changes wait at once. "Play" can only be a cue for now.
