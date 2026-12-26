# Making music: how the styles are built

For the assistant behind MuckeFM's MCP server (`fm1_style`), and for anyone who likes to read it. The steps, tempos, scales and sounds of each
style come from Song Dice's own table (`kreisel_dice.c`), put in here by `mcp/sync-docs.mjs`; the words are ours. What was read for it is at the end.
These are starting points, not laws: what the user asks for goes first, and a song of theirs is never made "correct" unasked.

## Building a song on the FM-1

**What there is.** Four tracks, eight patterns A-H each, 16 steps at most. A synth track holds 64 notes over all its patterns together: a line of
16ths in four patterns uses them up. A pattern lasts longer with SPD (page scale): at 1/4 its 16 steps last four bars, right for pads and slow chords.
Tracks of different lengths (LEN 12 or 7 against 16) keep a loop from repeating for a long time without another note.

**The order that works.**
1. Tempo, key and scale, then drums and bass together. If those two do not carry the song alone, nothing on top will.
2. One idea on track 3 (a chord, a line, percussion), then one answer to it on track 4. Two leads at once fight.
3. Make the fullest pattern first. The rest is taking away: intro, break and outro are the full pattern with parts missing.
4. Patterns: A full, B full with a change, C thinned, D a fill. Then scenes, then the chain.
5. Level, low end, sends. Last of all the inserts.

**Rhythm.**
- The hits that make the style stay in every pattern; the ones that come and go make it live. Below they are listed apart.
- Loudness is groove: X on what carries, x on the rest, o for ghost notes and the hats that fall on the kick.
- Swing: SWG 0 is straight, 100 a full triplet. Other makers count from 50 %: 54 % there is about SWG 25 here, 58 % about 50, 62 % about 70.
- A fill belongs in the last bar of four or eight, and often it is a gap: the kick away for half a bar says more than eight extra snares.

**Bass and kick.** They share the low end, so one of them gives way: in time (no bass on the kick's steps), or in level (DUCK on the bass, its source
the drum track), or in pitch (a short kick over a long low bass, or a long kick and a higher bass). Keep the bass under C3, one note at a time, and leave it out of the reverb (SEND1 0).

**Harmony.** A note on a strong step or a long note belongs to the chord; the others to the scale. Two chords are plenty for club music; one chord shape
moved up and down in parallel sounds like house and techno, chords that stay inside the scale sound like songs. Three voices, close together, between C3 and C5.

**A form, in bars** (a club track; the FM-1's chain repeats it): beat 4, one thing more 4, bass and chords 4, the voice 8, break 8, build 4, drop 8,
back 2, a shorter break 4, build 4, second drop with the most there is 8, then out the way it came 8. Longer sets of eight and sixteen bars suit a DJ;
halve everything for a sketch. Something should change every four or eight bars, often one small thing. An event that happens only once is remembered.
A drop is as big as the break before it is empty: take the kick and the bass away, not just the hats.

**Mix.**
- Levels (page mixer, LEVEL; a step is about 0.6 dB): the drums 85, then each sound at the LEVEL written behind its name below. They are measured: presets
  differ by up to 20 dB, and a pad or a short chord needs 90 to 100 where a lead needs 80. A voice stands 3 to 6 steps under its number, so kick and bass carry the song.
- Short chords (one step long) want a velocity of 120 and more, or they vanish behind the drums.
- A bass of one or two steps' length on a pure low sound (Dub Sub) is much quieter than the same sound held: LEVEL 90 to 95 there.
- If it is not loud enough, turn others down.
- Reverb and delay are the song's (bus1, bus2): one room for all. Chords and percussion go in, kick and bass do not.
- One drum lane can go its own way (page edit with its lane: FX 1+2, 2 or Dry, BUS1, BUS2): dirt on the snare and a clean kick, or one rim into the delay.
- LOWS on Dry (page scale) keeps a track's low end out of its effects.
- Delay TIME is a note value. A dotted eighth (50) dances around the beat, a quarter (59) is calm, an eighth (40) drives. Song Dice keeps FB at 70 or less; more is for a moment, not for the song.
- Percussion and chords to the sides, kick, snare, bass and voice in the middle.

**Live.** While the song plays, use `fm1_cue`: a filter that opens over eight bars, a drop for two, a throw on the last snare. It does not touch the song.

**Taste.** Few notes, well placed. If a pattern is dull, move a note, change its length or its loudness before adding another. If all is busy, take the busiest part out for eight bars.
Say to the user in one sentence what you chose and why, so they can say "less" or "darker".

## Techno

Repetition is the point: a motif of one bar, and the sound of it moves instead of the notes. The kick is the loudest thing, on every beat.
- **Berlin**: hard and dark. The low end between the kicks is a rumble, not a tune: a second low hit or a low note after each kick, its reverb short and dark. A little swing on the hats only.
- **Acid**: one line of 16ths with octaves, slides and accents; its filter and resonance do the arranging. Open it slowly over 16 bars and close it at once.
- **Detroit**: chords of the seventh moved in parallel, soft and warm, against a machine beat with swing.
- **Broken**: the kick leaves the four beats; the claps hold the bar together.
- Slower and heavier (105 to 115 BPM) works too: two kicks close together at the end of every second bar, clap on 2 and 4, a few hats left out.
- Hats: the open one between the kicks, the closed ones softer where the kick falls. A ride in eighths for the peak.
- Take away: the kick for four bars before a drop, with the reverb left ringing.

<!-- ways Techno -->

## DnB

Fast drums, slow music. The snare stands on 2 and 4 always; the kick on 1 and on the "and" after 3 (step 11). Over that the harmony moves at half the speed.
- Kick short and high enough to leave the sub to the bass. The bass long, with its filter moving (Reese), or short and answering the snare.
- Ghost snares (o) just before and after the real ones make it roll; swing only those and the hats, a little.
- **Liquid**: seventh chords, long pads, a melody that sings. **Jump-Up**: few notes, a bass that talks. **Stadium**: the lead in front, a big break.
- Phrases of 8 and 16 bars. Halftime (the snare on 3 only) for eight bars makes the return feel twice as fast.
- 64 steps of 16ths go by in five and a half seconds at 174: patterns can be plain, the fourth bar needs a fill.

<!-- ways DnB -->

## Prog

Progressive house and its neighbours: long lines, layers that come and go in phrases of 4, 8 and 16 bars, no hard cuts.
- The bass sits between the kicks (step 3 of each beat, or rolling 16ths without the kick's step). DUCK on bass and pads gives the breathing.
- An arpeggio over two or four slow chords carries **Melodic** and **Epic**; **Deep** lives on parallel chords and swing.
- One layer every eight bars. The break is long and has the melody alone; the build brings the beat back before the melody.
- Filters move slower than you think: a sweep over 16 bars.

<!-- ways Prog -->

## Goa

Goa and psytrance. The kick on every beat, and right behind it three short bass notes on the same pitch: that is the engine of it.
- Bass notes a 16th or shorter, the first one after the kick a little softer: then it rolls. Never a bass note on the kick. The variant for the calmer parts: one note in the middle of the beat.
- Kick short, no longer than an eighth, with a fast fall in pitch.
- Leads: a saw through a resonant filter that moves all the time, 16ths on three or four notes of the Phrygian dominant (flat second, major third).
- Every eight bars something changes, every four to eight a layer comes in, up to a climax; then a break of 16 to 32 bars over the same key and the climb begins again.
- Most of it lies between 138 and 148 BPM; old Goa starts around 130.

<!-- ways Goa -->

## Dub

Two families: dub techno (four to the floor, one chord in the echo) and reggae's dub (one drop, steppers, rockers). In both the mixing desk is the instrument.
- **Dubtechno**: one minor chord, short, off the beat, into a dotted delay and a long reverb. The groove comes from the delay, so keep swing small. Its filter opens and closes over many bars. Usually 110 to 125 BPM, some of the classics much faster.
- **One Drop**: the first beat is empty; kick and rim together on the third. **Rockers**: the kick on 1 and 3. **Steppers**: the kick on every beat.
- Bass: the lead instrument here. Round, low, few notes, with rests; it often leaves the one out.
- The offbeat chord (skank) short and dry, sent into the delay now and then.
- No drop: the arrangement is parts taken away. Chords out for eight bars, drums and bass alone; a single rim or snare thrown into the echo, then silence behind it.
- For throws: one lane's BUS2 up, or `fm1_cue` with effect throw. FB up to 65, TONE of the delay lower so each repeat gets darker.

<!-- ways Dub -->

## Jungle

DnB's older, wilder sibling: a chopped drum break against a slow, deep bass from reggae.
- The break: kicks early in the bar, ghost snares around the backbeat, and in the last bar of four a snare that comes late and an empty first beat. Write four different bars (A B A C) rather than one perfect one.
- Snare on 2 and 4 as the anchor, everything else may move. Crush and a little drive on the snares, the kick clean.
- Bass: long low notes, few of them, at half the drums' speed. A sub that falls in pitch at the end of a phrase.
- **Ragga**: offbeat stabs in the delay. **Atmos**: pads with long reverb over the busy drums. **Rave**: short minor chords moved in parallel, 144 to 154 BPM.

<!-- ways Jungle -->

## Ambient

Tone and space instead of beat. Little happens, but nothing stands still.
- Loops of different length: a pad at SPD 1/4, a line of 7 steps, one of 12. They meet differently every time.
- Attack and release long, notes overlapping. Lydian or major with the seventh is light; Dorian is open; a held root under all of it keeps it together.
- Movement from slow LFOs (8 or 4 bars) on filter and pan rather than from notes.
- If there are drums, one soft kick and a brush of a hat; loud drums end it.
- Reverb large and long, but only two of the four tracks deep in it.
- Form: one sound at a time in, each stays at least eight bars, and one at a time out.

<!-- ways Ambient -->

## Balearic

Sun, sea, no hurry: mostly under 119 BPM, with soul, Latin, dub and house in it.
- Major sevenths and ninths, a bass that plays octaves or a small melody, congas or rims between the beats.
- Swing on the lazy side, the snare or clap a bit soft.
- A melody one can whistle, played once, then left out for eight bars.
- **Disco** and **Filter**: open hat between the kicks, octave bass; the filter over everything is the arrangement. **Slow-Mo**: under 105 BPM, heavy swing.

<!-- ways Balearic -->

## Trip Hop

A slow, heavy break, worn and dusty, under a bass borrowed from dub.
- 70 to 95 BPM, swing clear to hear. Kick and snare loud and a bit dirty (CRUSH or DIST at a low mix), hats soft.
- The kick's second hit is late or missing: the gap makes the head nod.
- Minor, few chords, one of them unexpected. Strings or an electric piano sound held long, a single line on top, often only every second bar.
- Holes: the drums drop out for a bar, the echo of the last snare fills it.
- Form: a loop with things taken away and given back; no build and drop. **Cinema** is the exception, it swells.

<!-- ways Trip Hop -->

## Sources

Read for facts and habits of the craft, retold in our words; nothing copied, no samples, no rebuilt tracks. The steps are Song Dice's.
- Free to read: Attack Magazine's *Beat Dissected* (dub techno, slow analogue techno, dark techno, progressive techno, drum & bass, deep house); Ableton's *Making Music*
  (the chapters online: subtractive arranging, song forms, events that happen once); the thread *Simple Tips in Techno Structure* on Elektronauts (opinions, treated as such);
  MusicRadar on the one drop; bonedo's psytrance workshop (German).
- Open licence (CC BY-SA 4.0): Wikipedia on drum and bass, jungle, the Amen break, Goa trance, psychedelic trance, one drop, dub, dub techno, trip hop, downtempo, Balearic beat, ambient, progressive house.
