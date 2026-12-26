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

### Techno: Berlin
- 142 to 148 BPM, SWG 10, scale SCL Phry; chords, one a bar: I I I I, or I I VII VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":"x...x...x...x...","OH":"..x...x...x...x.","RS":"...x......x....."}`; now and then a few of the steps BD 4 12, S2 16, CH 2 4 6 8 10 12 14 16, RS 2 7 14 16
- Bass: steps 2 3 6 7 10 11 14 15, perhaps 4 12; up to 1 step long; on the root. Stier, with LEVEL: Rumble (78), Techno Bass (92), Bass (92)
- Chords: steps 4 7, perhaps 12 15; 1 step long, 3 voices. Nebel, with LEVEL: Techno Chord (100), Stich (100), Rave Strings (98). Lead: Mops Techno Stab (98), Mutter Metal (93), Mops Dub Stab (100)
- Chords' sends: SEND1 25, SEND2 40; delay TIME 40 (1/8), FB 45, TONE 50; reverb SIZE 42, DCY 41. One chord shape moved in parallel; the bass stays on the root under changing chords; no bass on the kick's steps; everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

### Techno: Acid
- 130 to 138 BPM, SWG 12, scale SCL Min; chords, one a bar: I I I I, or I I VII VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"............x...","CH":"..x...x.......x.","OH":"..........x....."}`; now and then a few of the steps BD 15, S2 5, CH 2 4 6 8 10 12 14 16, OH 3 15, RS 8 10 16
- Bass: steps 3 7 11 15, perhaps 4 12; up to 1 step long; root and octave. Stier, with LEVEL: Blip (92), Electro (78), Techno Bass (92)
- Chords: steps 5, perhaps 8 13; 1 step long, 3 voices. Nebel, with LEVEL: Stich (100), Techno Chord (100), Grau (100). Lead: Mops Acid Squelch (88), Mops Acid Line (85), Mops Acid Squelch (88)
- Chords' sends: SEND1 20, SEND2 40; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 40, DCY 38. The bass stays on the root under changing chords; the filter moves step by step

### Techno: Detroit
- 124 to 132 BPM, SWG 22, scale SCL Dor; chords, one a bar: I I VII VII, or I VII VI VII, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":"x...x...x...x...","OH":"..x...x...x...x.","RS":"...x............"}`; now and then a few of the steps BD 8, CH 2 4 6 8 10 12 14 16, RS 7 10 15
- Bass: steps 1 4 8 11, perhaps 7 15 16; up to 2 steps long; a small melody around the root. Stier, with LEVEL: House (78), Bass (92), Electro (78)
- Chords: steps 1 4 7, perhaps 11 14; 2 steps long, 4 voices. Nebel, with LEVEL: Deep Chord (100), Techno Chord (100), Rave Strings (98). Lead: Mops Techno Stab (98), Mops Lead (91), Mops Pluck (97)
- Chords' sends: SEND1 40, SEND2 35; delay TIME 50 (1/8D), FB 40, TONE 50; reverb SIZE 50, DCY 51. One chord shape moved in parallel

### Techno: Broken
- 130 to 140 BPM, SWG 18, scale SCL Dor; chords, one a bar: I I VII VII, or I VII VI VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.....X...X.....","SD":"..o....o.o.....o","S2":"....x.......x...","CH":".x.x.x.x.x.x.x.x","OH":"..............x.","RS":"...........x...."}`; now and then a few of the steps BD 4 14, S2 16, CH 1 3 5 7 9 11 13 15, OH 7, RS 4 6 14
- Bass: steps 1 7 11, perhaps 4 14; up to 3 steps long; a small melody around the root. Stier, with LEVEL: Jungle Sub (78), Dub Sub (78), Variabel (78)
- Chords: steps 1, perhaps 11; 10 steps long, 5 voices. Nebel, with LEVEL: Weite (100), Morgen (95), Ambient Wash (95). Lead: Mops Drone (90), Mops Sunset (89), Mops Pluck (97)
- Chords' sends: SEND1 65, SEND2 45; delay TIME 59 (1/4), FB 45, TONE 50; reverb SIZE 62, DCY 68. One chord shape moved in parallel

## DnB

Fast drums, slow music. The snare stands on 2 and 4 always; the kick on 1 and on the "and" after 3 (step 11). Over that the harmony moves at half the speed.
- Kick short and high enough to leave the sub to the bass. The bass long, with its filter moving (Reese), or short and answering the snare.
- Ghost snares (o) just before and after the real ones make it roll; swing only those and the hats, a little.
- **Liquid**: seventh chords, long pads, a melody that sings. **Jump-Up**: few notes, a bass that talks. **Stadium**: the lead in front, a big break.
- Phrases of 8 and 16 bars. Halftime (the snare on 3 only) for eight bars makes the return feel twice as fast.
- 64 steps of 16ths go by in five and a half seconds at 174: patterns can be plain, the fourth bar needs a fill.

### DnB: Two-Step
- 172 to 176 BPM, SWG 0, scale SCL Min; chords, one a bar: I I I I, or I I VII VII, or I VII VI VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"...oX..o.o..X..o","CH":"x.x.x.x.x.x.x.x."}`; now and then a few of the steps BD 3 8, CH 2 4 6 8 10 12 14 16, OH 7 15, RS 7 12
- Bass: steps 1 11, perhaps 7 15; up to 6 steps long; a small melody around the root. Stier, with LEVEL: Reese (78), Fat Saw (78), Drive Bass (78)
- Chords: steps 1; 14 steps long, 4 voices. Nebel, with LEVEL: Trance Pad (92), Nebelbank (95), Dunkel (100). Lead: Mops Hoover (91), Mops Lead (91), Mops Wobble (79)
- Chords' sends: SEND1 50, SEND2 25; delay TIME 50 (1/8D), FB 40, TONE 50; reverb SIZE 55, DCY 58. The filter moves step by step

### DnB: Liquid
- 172 to 176 BPM, SWG 14, scale SCL Dor; chords, one a bar: I VII VI VII, or I VI III VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"....X..o.o..X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x.","RS":"...x............"}`; now and then a few of the steps BD 3 12, CH 2 4 6 8 10 12 14 16, OH 7, RS 7 12 14
- Bass: steps 1 7 11, perhaps 4 14; up to 3 steps long; a small melody around the root. Stier, with LEVEL: Jungle Sub (78), Dub Sub (78), Reese (78)
- Chords: steps 1 7, perhaps 12; 4 steps long, 5 voices. Nebel, with LEVEL: Deep Chord (100), Morgen (95), Weite (100). Lead: Mops Pluck (97), Mops Sunset (89), Mops Lead (91)
- Chords' sends: SEND1 60, SEND2 40; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 60, DCY 65

### DnB: Jump-Up
- 174 to 176 BPM, SWG 0, scale SCL Phry; chords, one a bar: I I I I, or I II I II
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"....X..o.o..X...","CH":"x.x.x.x.x.x.x.x."}`; now and then a few of the steps BD 4, CH 2 4 6 8 10 12 14 16, OH 15, RS 14
- Bass: steps 1 4 7 9, perhaps 11 13 15 16; up to 2 steps long; root, octave, third, flat seventh, flat second. Stier, with LEVEL: Drive Bass (78), Reese (78), Fat Octave (78)
- Chords: steps 4, perhaps 12; 1 step long, 3 voices. Nebel, with LEVEL: Stich (100), Techno Chord (100), Rave Strings (98). Lead: Mops Wobble (79), Mops Hoover (91), Mops Rave Stab (98)
- Chords' sends: SEND1 25, SEND2 20; delay TIME 40 (1/8), FB 30, TONE 50; reverb SIZE 42, DCY 41. The bass stays on the root under changing chords; the filter moves step by step

### DnB: Stadium
- 173 to 176 BPM, SWG 0, scale SCL Min; chords, one a bar: I VI III VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"....X..o....X..o","S2":"....x.......x...","CH":"x...x...x...x...","OH":"..x...x...x...x."}`; now and then a few of the steps BD 3, CH 2 4 6 8 10 12 14 16, RS 4 12
- Bass: steps 1 4 7 9 12 15, perhaps 14; up to 2 steps long; root and octave. Stier, with LEVEL: Reese (78), Fat Saw (78), Drive Bass (78)
- Chords: steps 1 4 7 11, perhaps 14; 2 steps long, 4 voices. Nebel, with LEVEL: Rave Strings (98), Trance Pad (92), Saiten (96). Lead: Mops Trance Lead (90), Mops Lead (91), Mops Hoover (91)
- Chords' sends: SEND1 45, SEND2 30; delay TIME 50 (1/8D), FB 40, TONE 50; reverb SIZE 52, DCY 55. Everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

## Prog

Progressive house and its neighbours: long lines, layers that come and go in phrases of 4, 8 and 16 bars, no hard cuts.
- The bass sits between the kicks (step 3 of each beat, or rolling 16ths without the kick's step). DUCK on bass and pads gives the breathing.
- An arpeggio over two or four slow chords carries **Melodic** and **Epic**; **Deep** lives on parallel chords and swing.
- One layer every eight bars. The break is long and has the melody alone; the build brings the beat back before the melody.
- Filters move slower than you think: a sweep over 16 bars.

### Prog: Rolling
- 122 to 126 BPM, SWG 6, scale SCL Min; chords, one a bar: I I VII VII, or I VII VI VII, or I VI III VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":".x.x.x.x.x.x.x.x","OH":"..x...x...x...x."}`; now and then a few of the steps RS 4 8 16
- Bass: steps 3 4 7 11 12 15, perhaps 8 16; up to 1 step long; on the root. Stier, with LEVEL: House (78), Trance Bass (92), Bass (92)
- Chords: steps 3 7 11 15, perhaps 2 10; 2 steps long, 3 voices. Nebel, with LEVEL: Techno Chord (100), Trance Pad (92), Deep Chord (100). Lead: Mops Pluck (97), Mops Techno Stab (98), Mops Trance Lead (90)
- Chords' sends: SEND1 45, SEND2 40; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 52, DCY 55. The bass stays on the root under changing chords; no bass on the kick's steps; everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

### Prog: Melodic
- 123 to 128 BPM, SWG 8, scale SCL Min; chords, one a bar: I I VII VII, or I VII VI VII, or I VI III VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","OH":"..x...x...x...x."}`; now and then a few of the steps CH 2 4 6 8 10 12 14 16, RS 7 15
- Bass: steps 3 7 11 15, perhaps 8 16; up to 2 steps long; root and octave. Stier, with LEVEL: Trance Bass (92), Thick Square (92), House (78)
- Chords: steps 1 3 4 5 7 9 11 12 13 15, perhaps 8 16; 1 step long, 4 voices. Nebel, with LEVEL: Glas (98), Stich (100), Saiten (96). Lead: Mops Trance Lead (90), Mops Lead (91), Mops Pluck (97)
- Chords' sends: SEND1 55, SEND2 55; delay TIME 50 (1/8D), FB 55, TONE 50; reverb SIZE 57, DCY 61. No bass on the kick's steps; the chords as an arpeggio; everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

### Prog: Deep
- 118 to 123 BPM, SWG 24, scale SCL Dor; chords, one a bar: I I VII VII, or I VII VI VII, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":"x...x...x...x...","OH":"..x...x...x...x.","RS":"...x............"}`; now and then a few of the steps CH 2 4 6 8 10 12 14 16, RS 7 10 15
- Bass: steps 1 4 11, perhaps 7 15; up to 2 steps long; root and octave. Stier, with LEVEL: House (78), Bass (92), Dub Sub (78)
- Chords: steps 4 7, perhaps 12 16; 2 steps long, 4 voices. Nebel, with LEVEL: Deep Chord (100), Dub Chord (100), Weite (100). Lead: Mops Sunset (89), Mops Pluck (97), Mops Dub Stab (100)
- Chords' sends: SEND1 50, SEND2 50; delay TIME 50 (1/8D), FB 50, TONE 50; reverb SIZE 55, DCY 58. One chord shape moved in parallel; the bass stays on the root under changing chords

### Prog: Epic
- 125 to 131 BPM, SWG 0, scale SCL Min; chords, one a bar: I VI III VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":".x.x.x.x.x.x.x.x","OH":"..x...x...x...x."}`; now and then a few of the steps RS 4 7 12
- Bass: steps 3 7 8 11 15, perhaps 4 16; up to 1 step long; root and octave. Stier, with LEVEL: Trance Bass (92), House (78), Thick Square (92)
- Chords: steps 1 4 7 9 12, perhaps 15; 1 step long, 3 voices. Nebel, with LEVEL: Rave Strings (98), Saiten (96), Trance Pad (92). Lead: Mops Pluck (97), Mops Trance Lead (90), Mops Techno Stab (98)
- Chords' sends: SEND1 60, SEND2 45; delay TIME 50 (1/8D), FB 50, TONE 50; reverb SIZE 60, DCY 65. No bass on the kick's steps; everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

## Goa

Goa and psytrance. The kick on every beat, and right behind it three short bass notes on the same pitch: that is the engine of it.
- Bass notes a 16th or shorter, the first one after the kick a little softer: then it rolls. Never a bass note on the kick. The variant for the calmer parts: one note in the middle of the beat.
- Kick short, no longer than an eighth, with a fast fall in pitch.
- Leads: a saw through a resonant filter that moves all the time, 16ths on three or four notes of the Phrygian dominant (flat second, major third).
- Every eight bars something changes, every four to eight a layer comes in, up to a climax; then a break of 16 to 32 bars over the same key and the climb begins again.
- Most of it lies between 138 and 148 BPM; old Goa starts around 130.

### Goa: Gallop
- 142 to 148 BPM, SWG 0, scale Phrygian dominant (1 b2 3 4 5 b6 b7: SCL Chr, choose the notes yourself); chords, one a bar: I I I I, or I I VII VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"............x...","CH":"xx.xxx.xxx.xxx.x","OH":"..x...x...x...x."}`; now and then a few of the steps S2 5, RS 4 7 12
- Bass: steps 2 3 4 6 7 8 10 11 12 14 15 16; up to 1 step long; on the root. Stier, with LEVEL: Goa Roll (92), Electro (78), Trance Bass (92)
- Chords: steps 1 9; 7 steps long, 3 voices. Nebel, with LEVEL: Trance Pad (92), Rave Strings (98), Nebelbank (95). Lead: Mops Goa Lead (76), Mops Acid Squelch (88), Mops Acid Line (85)
- Chords' sends: SEND1 35, SEND2 35; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 47, DCY 48. The bass stays on the root under changing chords; no bass on the kick's steps; the filter moves step by step

### Goa: Full On
- 144 to 148 BPM, SWG 0, scale SCL Phry; chords, one a bar: I I I I, or I II I II
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","OH":"..x...x...x...x."}`; now and then a few of the steps CH 2 4 6 8 10 12 14 16, RS 8 11 16
- Bass: steps 3 4 7 8 11 12 15 16, perhaps 4 6 8 10 12 14 16; up to 1 step long; root and octave. Stier, with LEVEL: Goa Roll (92), Blip (92), Trance Bass (92)
- Chords: steps 4 7, perhaps 12 15; 1 step long, 3 voices. Nebel, with LEVEL: Rave Strings (98), Stich (100), Trance Pad (92). Lead: Mops Acid Squelch (88), Mops Goa Lead (76), Mutter Seq Bass (80)
- Chords' sends: SEND1 25, SEND2 45; delay TIME 40 (1/8), FB 50, TONE 50; reverb SIZE 42, DCY 41. The bass stays on the root under changing chords; no bass on the kick's steps; the filter moves step by step

### Goa: Sunrise
- 138 to 143 BPM, SWG 0, scale SCL Min; chords, one a bar: I I VII VII, or I VII VI VII, or I VI III VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":".x.x.x.x.x.x.x.x","OH":"..x...x...x...x."}`; now and then a few of the steps CH 1 3 5 7 9 11 13 15, RS 4 12
- Bass: steps 2 3 4 6 7 8 10 11 12 14 15 16; up to 1 step long; root and octave. Stier, with LEVEL: Trance Bass (92), Goa Roll (92), Blip (92)
- Chords: steps 1 3 4 5 7 8 9 11 13 15, perhaps 12 16; 1 step long, 4 voices. Nebel, with LEVEL: Saiten (96), Trance Pad (92), Morgen (95). Lead: Mops Goa Lead (76), Mops Trance Lead (90), Mops Lead (91)
- Chords' sends: SEND1 45, SEND2 50; delay TIME 50 (1/8D), FB 50, TONE 50; reverb SIZE 52, DCY 55. No bass on the kick's steps; the chords as an arpeggio

### Goa: Hypno
- 135 to 140 BPM, SWG 0, scale SCL Phry; chords, one a bar: I I I I, or I II I II
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"............x...","CH":".x.x.x.x.x.x.x.x","OH":"..x...x...x...x.","RS":".......x........"}`; now and then a few of the steps S2 5, CH 1 3 5 7 9 11 13 15, RS 4 11 14
- Bass: steps 3 4 7 8 11 12 15 16, perhaps 6 14; up to 1 step long; on the root. Stier, with LEVEL: Trance Bass (92), Goa Roll (92), Techno Bass (92)
- Chords: steps 4 12, perhaps 7 15; 1 step long, 3 voices. Nebel, with LEVEL: Techno Chord (100), Dub Chord (100), Stich (100). Lead: Mops Pluck (97), Mops Acid Squelch (88), Mops Goa Lead (76)
- Chords' sends: SEND1 35, SEND2 55; delay TIME 50 (1/8D), FB 58, TONE 50; reverb SIZE 47, DCY 48. The bass stays on the root under changing chords; no bass on the kick's steps; the filter moves step by step

## Dub

Two families: dub techno (four to the floor, one chord in the echo) and reggae's dub (one drop, steppers, rockers). In both the mixing desk is the instrument.
- **Dubtechno**: one minor chord, short, off the beat, into a dotted delay and a long reverb. The groove comes from the delay, so keep swing small. Its filter opens and closes over many bars. Usually 110 to 125 BPM, some of the classics much faster.
- **One Drop**: the first beat is empty; kick and rim together on the third. **Rockers**: the kick on 1 and 3. **Steppers**: the kick on every beat.
- Bass: the lead instrument here. Round, low, few notes, with rests; it often leaves the one out.
- The offbeat chord (skank) short and dry, sent into the delay now and then.
- No drop: the arrangement is parts taken away. Chords out for eight bars, drums and bass alone; a single rim or snare thrown into the echo, then silence behind it.
- For throws: one lane's BUS2 up, or `fm1_cue` with effect throw. FB up to 65, TONE of the delay lower so each repeat gets darker.

### Dub: Dubtechno
- 116 to 124 BPM, SWG 6, scale SCL Min; chords, one a bar: I I I I, or I I VII VII, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","CH":"...x.x.x.x.x.x.x","OH":"..........x.....","RS":"...x.......x...."}`; now and then a few of the steps S2 13, CH 1 3 5 7 9 11 13 15, OH 3, RS 7 15
- Bass: steps 4 7 12, perhaps 9 15; up to 2 steps long; on the root. Stier, with LEVEL: Dub Sub (78), Rumble (78), Stier (78)
- Chords: steps 4, perhaps 7 12 15; 1 step long, 4 voices. Nebel, with LEVEL: Dub Chord (100), Deep Chord (100), Dunkel (100). Lead: Mops Dub Stab (100), Mops Drone (90), Mops Pluck (97)
- Chords' sends: SEND1 60, SEND2 80; delay TIME 50 (1/8D), FB 70, TONE 35; reverb SIZE 60, DCY 65. One chord shape moved in parallel; the bass stays on the root under changing chords; the breaks echo; no rolls, no risers

### Dub: Steppers
- 136 to 144 BPM, SWG 16, scale SCL Min; chords, one a bar: I I I I, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","CH":"..x...x...x.....","OH":"..............x.","RS":"........x......."}`; now and then a few of the steps CH 2 4 6 8 10 12 14 16, OH 7, RS 4 12 14 16
- Bass: steps 4 7 9 12, perhaps 13 15; up to 2 steps long; a small melody around the root. Stier, with LEVEL: Dub Sub (78), Stier (78), Tuba (78)
- Chords: steps 5 13, perhaps 7 15; 1 step long, 3 voices. Nebel, with LEVEL: Dub Chord (100), Stich (100), Techno Chord (100). Lead: Mops Dub Stab (100), Mops Whistle (98), Mops Brass (89)
- Chords' sends: SEND1 45, SEND2 65; delay TIME 50 (1/8D), FB 65, TONE 35; reverb SIZE 52, DCY 55. The breaks echo; no rolls, no risers

### Dub: One Drop
- 142 to 152 BPM, SWG 26, scale SCL Dor; chords, one a bar: I I I I, or I I VII VII, or I IV I IV
- Drums (Kiesel, always): `{"BD":"........X.......","CH":"....x.......x...","OH":"..............x.","RS":"........x......."}`; now and then a few of the steps BD 15, CH 2 3 4 6 7 8 10 11 12 14 15 16, RS 4 7 12 14
- Bass: steps 3 5 7 12, perhaps 10 15; up to 2 steps long; a small melody around the root. Stier, with LEVEL: Dub Sub (78), Tuba (78), Bass (92)
- Chords: steps 5 13, perhaps 15; 1 step long, 3 voices. Nebel, with LEVEL: Stich (100), Dub Chord (100), Deep Chord (100). Lead: Mops Whistle (98), Mops Dub Stab (100), Mops Sunset (89)
- Chords' sends: SEND1 45, SEND2 60; delay TIME 59 (1/4), FB 65, TONE 35; reverb SIZE 52, DCY 55. The breaks echo; no rolls, no risers

### Dub: Rockers
- 74 to 84 BPM, SWG 22, scale SCL Dor; chords, one a bar: I I I I, or I I VII VII, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X.......X.......","SD":"....X..o....X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 7 11, CH 2 4 6 8 10 12 14 16, OH 7, RS 4 12 14
- Bass: steps 1 4 7 11, perhaps 8 14; up to 2 steps long; a small melody around the root. Stier, with LEVEL: Dub Sub (78), Tuba (78), Stier (78)
- Chords: steps 3 7 11 15, perhaps 16; 1 step long, 3 voices. Nebel, with LEVEL: Dub Chord (100), Stich (100), Deep Chord (100). Lead: Mops Whistle (98), Mops Brass (89), Mops Sunset (89)
- Chords' sends: SEND1 50, SEND2 65; delay TIME 50 (1/8D), FB 66, TONE 35; reverb SIZE 55, DCY 58. The breaks echo; no rolls, no risers

## Jungle

DnB's older, wilder sibling: a chopped drum break against a slow, deep bass from reggae.
- The break: kicks early in the bar, ghost snares around the backbeat, and in the last bar of four a snare that comes late and an empty first beat. Write four different bars (A B A C) rather than one perfect one.
- Snare on 2 and 4 as the anchor, everything else may move. Crush and a little drive on the snares, the kick clean.
- Bass: long low notes, few of them, at half the drums' speed. A sub that falls in pitch at the end of a phrase.
- **Ragga**: offbeat stabs in the delay. **Atmos**: pads with long reverb over the busy drums. **Rave**: short minor chords moved in parallel, 144 to 154 BPM.

### Jungle: Amen
- 162 to 168 BPM, SWG 0, scale SCL Min; chords, one a bar: I I I I, or I I VII VII, or I VII VI VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X.X.......X.....","SD":"....X..o.o..X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 8 12, CH 2 4 6 8 10 12 14 16, OH 7, RS 7 14
- Bass: steps 1 9, perhaps 7 12; up to 6 steps long; a small melody around the root. Stier, with LEVEL: Jungle Sub (78), Dub Sub (78), Reese (78)
- Chords: steps 1, perhaps 11; 12 steps long, 4 voices. Nebel, with LEVEL: Rave Strings (98), Morgen (95), Trance Pad (92). Lead: Mops Rave Stab (98), Mops Hoover (91), Mops Lead (91)
- Chords' sends: SEND1 60, SEND2 35; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 60, DCY 65

### Jungle: Ragga
- 160 to 166 BPM, SWG 8, scale SCL Min; chords, one a bar: I I I I, or I IV I IV
- Drums (Kiesel, always): `{"BD":"X.....X...X.....","SD":".o..X..o.o..X...","CH":"x.x.x.x.x.x.x.x.","RS":"...x............"}`; now and then a few of the steps BD 3 12, SD 16, CH 2 4 6 8 10 12 14 16, OH 15, RS 12 15
- Bass: steps 4 7 11, perhaps 1 14; up to 3 steps long; a small melody around the root. Stier, with LEVEL: Dub Sub (78), Jungle Sub (78), Tuba (78)
- Chords: steps 7 15, perhaps 4; 1 step long, 3 voices. Nebel, with LEVEL: Dub Chord (100), Stich (100), Techno Chord (100). Lead: Mops Dub Stab (100), Mops Rave Stab (98), Mops Whistle (98)
- Chords' sends: SEND1 40, SEND2 60; delay TIME 50 (1/8D), FB 60, TONE 35; reverb SIZE 50, DCY 51. The breaks echo

### Jungle: Atmos
- 164 to 168 BPM, SWG 10, scale SCL Dor; chords, one a bar: I VII VI VII, or I VI III VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"....X.oo.o..X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 3 12, CH 2 4 6 8 10 12 14 16, RS 4 14
- Bass: steps 1 11, perhaps 7; up to 5 steps long; on the root. Stier, with LEVEL: Jungle Sub (78), Variabel (78), Dub Sub (78)
- Chords: steps 1; 16 steps long, 5 voices. Nebel, with LEVEL: Weite (100), Morgen (95), Schwebe (89). Lead: Mops Sunset (89), Mops Soft Pad (97), Mops Whistle (98)
- Chords' sends: SEND1 75, SEND2 45; delay TIME 59 (1/4), FB 45, TONE 50; reverb SIZE 67, DCY 75. One chord shape moved in parallel

### Jungle: Rave
- 144 to 154 BPM, SWG 4, scale SCL Min; chords, one a bar: I I VII VII, or I VI III VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.X.......X.....","SD":"....X..o.o..X..o","S2":"............x...","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 7 12, CH 2 4 6 8 10 12 14 16, OH 7, RS 4 14
- Bass: steps 1 4 7 9 12, perhaps 15; up to 2 steps long; root and octave. Stier, with LEVEL: Fat Saw (78), Drive Bass (78), Reese (78)
- Chords: steps 1 4 7, perhaps 11 13; 1 step long, 4 voices. Nebel, with LEVEL: Rave Strings (98), Techno Chord (100), Stich (100). Lead: Mops Rave Stab (98), Mops Hoover (91), Mops Goa Lead (76)
- Chords' sends: SEND1 35, SEND2 30; delay TIME 40 (1/8), FB 35, TONE 50; reverb SIZE 47, DCY 48

## Ambient

Tone and space instead of beat. Little happens, but nothing stands still.
- Loops of different length: a pad at SPD 1/4, a line of 7 steps, one of 12. They meet differently every time.
- Attack and release long, notes overlapping. Lydian or major with the seventh is light; Dorian is open; a held root under all of it keeps it together.
- Movement from slow LFOs (8 or 4 bars) on filter and pan rather than from notes.
- If there are drums, one soft kick and a brush of a hat; loud drums end it.
- Reverb large and long, but only two of the four tracks deep in it.
- Form: one sound at a time in, each stays at least eight bars, and one at a time out.

### Ambient: Drone
- 72 to 86 BPM, SWG 0, scale SCL Lyd; chords, one a bar: I I I I, or I IV I IV
- Drums (Kiesel, always): `{}`; now and then a few of the steps BD 1, CH 7 15, OH 13, RS 8 12
- Bass: steps 1; up to 16 steps long; on the root. Stier, with LEVEL: Stier (78), Variabel (78), Dub Sub (78)
- Chords: steps 1; 16 steps long, 5 voices. Nebel, with LEVEL: Ambient Wash (95), Weite (100), Schwebe (89). Lead: Mops Drone (90), Mops Soft Pad (97), Mops Whistle (98)
- Chords' sends: SEND1 90, SEND2 55; delay TIME 59 (1/4), FB 65, TONE 50; reverb SIZE 75, DCY 85. The bass stays on the root under changing chords; no rolls, no risers

### Ambient: Pulse
- 84 to 100 BPM, SWG 0, scale SCL Dor; chords, one a bar: I VII VI VII, or I VI III VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X..............."}`; now and then a few of the steps BD 9 11, CH 2 3 4 6 7 8 10 11 12 14 15 16, RS 7 13
- Bass: steps 1 9; up to 7 steps long; on the root. Stier, with LEVEL: Dub Sub (78), Posaune (78), Stier (78)
- Chords: steps 1 4 7 9 12, perhaps 6 15; 2 steps long, 5 voices. Nebel, with LEVEL: Glas (98), Schwebe (89), Deep Chord (100). Lead: Mops Whistle (98), Mops Sunset (89), Mops Soft Pad (97)
- Chords' sends: SEND1 80, SEND2 65; delay TIME 50 (1/8D), FB 65, TONE 50; reverb SIZE 70, DCY 78. The chords as an arpeggio; no rolls, no risers

### Ambient: Drift
- 76 to 88 BPM, SWG 18, scale SCL Lyd; chords, one a bar: I I I I, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X...............","SD":"........X......."}`; now and then a few of the steps BD 11, CH 1 3 5 7 9 11 13 15, OH 15, RS 6 12 15
- Bass: steps 1 11; up to 8 steps long; a small melody around the root. Stier, with LEVEL: Dub Sub (78), Tuba (78), Stier (78)
- Chords: steps 1 11; 7 steps long, 5 voices. Nebel, with LEVEL: Morgen (95), Ambient Wash (95), Balearic (94). Lead: Mops Sunset (89), Mops Whistle (98), Mops Pluck (97)
- Chords' sends: SEND1 80, SEND2 45; delay TIME 59 (1/4), FB 55, TONE 50; reverb SIZE 70, DCY 78. No rolls, no risers

### Ambient: Lunar
- 80 to 92 BPM, SWG 16, scale SCL Maj; chords, one a bar: I IV I IV, or I IV VI V, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.........X.....","SD":"....X.......X...","CH":"x.x.x.x.x.x.x.x."}`; now and then a few of the steps BD 8, CH 2 4 6 8 10 12 14 16, OH 15, RS 4 14
- Bass: steps 1 4 7 11, perhaps 13 15; up to 3 steps long; a small melody around the root. Stier, with LEVEL: Bass (92), House (78), Tuba (78)
- Chords: steps 1, perhaps 9; 8 steps long, 5 voices. Nebel, with LEVEL: Saiten (96), Balearic (94), Nebelbank (95). Lead: Mops Whistle (98), Mops Sunset (89), Mops Soft Pad (97)
- Chords' sends: SEND1 65, SEND2 40; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 62, DCY 68. No rolls, no risers

## Balearic

Sun, sea, no hurry: mostly under 119 BPM, with soul, Latin, dub and house in it.
- Major sevenths and ninths, a bass that plays octaves or a small melody, congas or rims between the beats.
- Swing on the lazy side, the snare or clap a bit soft.
- A melody one can whistle, played once, then left out for eight bars.
- **Disco** and **Filter**: open hat between the kicks, octave bass; the filter over everything is the arrangement. **Slow-Mo**: under 105 BPM, heavy swing.

### Balearic: Sunset
- 102 to 110 BPM, SWG 20, scale SCL Maj; chords, one a bar: I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.......X.......","CH":"x.x.x.x.x...x.x.","OH":"..........x.....","RS":"....x.......x..."}`; now and then a few of the steps BD 4 11, S2 5 13, CH 2 4 6 8 10 12 14 16, OH 15, RS 8 16
- Bass: steps 1 4 9, perhaps 7 12 15; up to 3 steps long; a small melody around the root. Stier, with LEVEL: Bass (92), House (78), Posaune (78)
- Chords: steps 1 11, perhaps 7; 5 steps long, 5 voices. Nebel, with LEVEL: Balearic (94), Morgen (95), Deep Chord (100). Lead: Mops Sunset (89), Mops Whistle (98), Mops Lead (91)
- Chords' sends: SEND1 65, SEND2 45; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 62, DCY 68. No rolls, no risers

### Balearic: Disco
- 112 to 118 BPM, SWG 10, scale SCL Dor; chords, one a bar: I I VII VII, or I VII VI VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","OH":"..x...x...x...x."}`; now and then a few of the steps CH 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16, RS 4 12 15
- Bass: steps 1 3 5 7 9 11 13 15, perhaps 4 8 16; up to 1 step long; root and octave. Stier, with LEVEL: Fat Octave (78), House (78), Posaune (78)
- Chords: steps 4 7, perhaps 11 15; 2 steps long, 5 voices. Nebel, with LEVEL: Balearic (94), Rave Strings (98), Saiten (96). Lead: Mops Pluck (97), Mops Brass (89), Mops Sunset (89)
- Chords' sends: SEND1 40, SEND2 35; delay TIME 40 (1/8), FB 40, TONE 50; reverb SIZE 50, DCY 51. Everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

### Balearic: Slow-Mo
- 94 to 102 BPM, SWG 30, scale SCL Mix; chords, one a bar: I I VII VII, or I IV I IV, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.......X.......","SD":"....X..o....X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 7 12, CH 2 4 6 8 10 12 14 16, RS 4 14
- Bass: steps 1 4 11, perhaps 8 15; up to 2 steps long; a small melody around the root. Stier, with LEVEL: Thick Square (92), Bass (92), House (78)
- Chords: steps 1 7, perhaps 11; 4 steps long, 4 voices. Nebel, with LEVEL: Balearic (94), Nebelbank (95), Morgen (95). Lead: Mops Brass (89), Mops Sunset (89), Mops Dub Stab (100)
- Chords' sends: SEND1 55, SEND2 45; delay TIME 50 (1/8D), FB 50, TONE 50; reverb SIZE 57, DCY 61. No rolls, no risers

### Balearic: Filter
- 120 to 127 BPM, SWG 12, scale SCL Dor; chords, one a bar: I IV I IV, or I IV VI V, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X...X...X...X...","S2":"....x.......x...","CH":"x...x...x...x...","OH":"..x...x...x...x."}`; now and then a few of the steps CH 2 4 6 8 10 12 14 16, RS 4 12 16
- Bass: steps 1 4 7 9 12, perhaps 15 16; up to 2 steps long; root and octave. Stier, with LEVEL: House (78), Bass (92), Fat Octave (78)
- Chords: steps 1 4 7 11, perhaps 14; 2 steps long, 5 voices. Nebel, with LEVEL: Balearic (94), Deep Chord (100), Techno Chord (100). Lead: Mops Pluck (97), Mops Techno Stab (98), Mops Lead (91)
- Chords' sends: SEND1 35, SEND2 25; delay TIME 40 (1/8), FB 35, TONE 50; reverb SIZE 47, DCY 48. Everything ducks under the drums (DUCK on bass and pads, SRC the drum track)

## Trip Hop

A slow, heavy break, worn and dusty, under a bass borrowed from dub.
- 70 to 95 BPM, swing clear to hear. Kick and snare loud and a bit dirty (CRUSH or DIST at a low mix), hats soft.
- The kick's second hit is late or missing: the gap makes the head nod.
- Minor, few chords, one of them unexpected. Strings or an electric piano sound held long, a single line on top, often only every second bar.
- Holes: the drums drop out for a bar, the echo of the last snare fills it.
- Form: a loop with things taken away and given back; no build and drop. **Cinema** is the exception, it swells.

### Trip Hop: Noir
- 70 to 82 BPM, SWG 28, scale SCL Min; chords, one a bar: I I VII VII, or I VII VI VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X......X..X.....","SD":"....X....o..X..o","CH":"x.x.x.x.x.x.x.x."}`; now and then a few of the steps BD 3, CH 2 4 6 8 10 12 14 16, OH 15, RS 4 12
- Bass: steps 1 8 11, perhaps 4 14; up to 3 steps long; on the root. Stier, with LEVEL: Dub Sub (78), Tuba (78), Jungle Sub (78)
- Chords: steps 1, perhaps 11; 8 steps long, 4 voices. Nebel, with LEVEL: Deep Chord (100), Dunkel (100), Saiten (96). Lead: Mops Whistle (98), Mops Soft Pad (97), Mops Sunset (89)
- Chords' sends: SEND1 45, SEND2 35; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 52, DCY 55. No rolls, no risers

### Trip Hop: Smoke
- 84 to 94 BPM, SWG 24, scale SCL Dor; chords, one a bar: I IV I IV, or I IV VI V
- Drums (Kiesel, always): `{"BD":"X..X......X.....","SD":"....X..o....X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 8 14, CH 2 4 6 8 10 12 14 16, RS 7 12
- Bass: steps 1 4 7 12, perhaps 11 15; up to 2 steps long; a small melody around the root. Stier, with LEVEL: Bass (92), House (78), Tuba (78)
- Chords: steps 3 7, perhaps 12 15; 2 steps long, 5 voices. Nebel, with LEVEL: Balearic (94), Deep Chord (100), Nebelbank (95). Lead: Mops Sunset (89), Mops Soft Pad (97), Mops Brass (89)
- Chords' sends: SEND1 45, SEND2 35; delay TIME 50 (1/8D), FB 45, TONE 50; reverb SIZE 52, DCY 55. No rolls, no risers

### Trip Hop: Heavy
- 76 to 88 BPM, SWG 12, scale SCL Phry; chords, one a bar: I I I I, or I I VII VII, or I II I II
- Drums (Kiesel, always): `{"BD":"X.....X...X.....","SD":"....X....o..X...","CH":".x.x.x.x.x.x.x.x","OH":"..............x.","RS":"...x............"}`; now and then a few of the steps BD 14, CH 1 3 5 7 9 11 13 15, RS 8 12
- Bass: steps 1 4 7 11, perhaps 9 14; up to 2 steps long; root, octave, third, flat seventh, flat second. Stier, with LEVEL: Reese (78), Dub Sub (78), Drive Bass (78)
- Chords: steps 1, perhaps 7; 10 steps long, 4 voices. Nebel, with LEVEL: Grau (100), Dunkel (100), Kathedrale (91). Lead: Mops Drone (90), Mops Dub Stab (100), Mops Soft Pad (97)
- Chords' sends: SEND1 55, SEND2 50; delay TIME 59 (1/4), FB 55, TONE 35; reverb SIZE 57, DCY 61. The bass stays on the root under changing chords; the breaks echo; no rolls, no risers

### Trip Hop: Cinema
- 86 to 98 BPM, SWG 8, scale SCL Min; chords, one a bar: I VI III VII, or I VI IV VII
- Drums (Kiesel, always): `{"BD":"X.......X.X.....","SD":"....X..o....X..o","CH":"x.x.x.x.x.x.x...","OH":"..............x."}`; now and then a few of the steps BD 4, CH 2 4 6 8 10 12 14 16, OH 7, RS 4 12
- Bass: steps 1 7 9, perhaps 12 15; up to 3 steps long; root and octave. Stier, with LEVEL: Jungle Sub (78), Dub Sub (78), Fat Saw (78)
- Chords: steps 1 9; 8 steps long, 4 voices. Nebel, with LEVEL: Saiten (96), Kathedrale (91), Rave Strings (98). Lead: Mops Lead (91), Mops Soft Pad (97), Mops Sunset (89)
- Chords' sends: SEND1 70, SEND2 40; delay TIME 50 (1/8D), FB 50, TONE 50; reverb SIZE 65, DCY 71

## Sources

Read for facts and habits of the craft, retold in our words; nothing copied, no samples, no rebuilt tracks. The steps are Song Dice's.
- Free to read: Attack Magazine's *Beat Dissected* (dub techno, slow analogue techno, dark techno, progressive techno, drum & bass, deep house); Ableton's *Making Music*
  (the chapters online: subtractive arranging, song forms, events that happen once); the thread *Simple Tips in Techno Structure* on Elektronauts (opinions, treated as such);
  MusicRadar on the one drop; bonedo's psytrance workshop (German).
- Open licence (CC BY-SA 4.0): Wikipedia on drum and bass, jungle, the Amen break, Goa trance, psychedelic trance, one drop, dub, dub techno, trip hop, downtempo, Balearic beat, ambient, progressive house.
