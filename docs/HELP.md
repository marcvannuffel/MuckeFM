# MuckeFM: questions people ask

## Install MuckeFM (firmware, instruments, a first song)

Open https://marcvannuffel.github.io/MuckeFM/install/ in Chrome or Edge, on a computer or an Android phone, with a USB data
cable (not a charging-only one). Four steps on one page:

1. **The firmware.** Connect, tick "At my own risk", Install. Do not unplug while it writes.
2. **The instruments**: Mutter, Stier, Kiesel, Mops, Nebel, all at once, about a minute. Older versions go out first; ours have
   priority (where room is short, other plugins are switched off and erased). Where room is left, three from Fune's catalog that suit
   MuckeFM: Acid (a 303), Macro (eight models after Plaits: stabs, chords, FM, noise), Vector (moving wavetable pads). The installer restarts the FM-1 itself when it needs to (firmware 0.1.0 from 13 Dec on;
   an older one asks you to switch it off and on, then Install again).
3. **A first song**: Beton (dark rumble techno, 143 BPM, only MuckeFM's instruments) goes into a free song slot and is loaded: press PLAY.
4. **The Companion** opens and connects by itself.

On Android a list of devices opens at the top of the screen: tap **MuckeFM** in it, only then does *Verbinden / Connect* light
up. Android may also ask which app should handle "MuckeFM" (for example an audio app): Cancel.

The installer supports the old and the new FM-1 (both hardware versions).

## Back to the original (stock) firmware

M-VAVE's Download Center (https://www.m-vave.com/download.html), section *PC Firmware*: FM-1, the file `FM-1.fwsc`, installed with
M-VAVE's updater **M-UPGRADE** (Windows or Mac). If it says "Failed to enter upgrade mode!", keep it open, unplug and replug the
USB cable, then go on. Back up your songs first (Companion, tab 5 Songs: Back up all songs). To return to MuckeFM: the installer page again.

## When something goes wrong (rescue)

The website's *Notausgang* section links the rescue routes: the EXS recovery page
(exsiderurgica.github.io/turing-groovebox-site/mt4/recovery/) and MvaveFM1Unbricker (github.com/Quixotic7/MvaveFM1Unbricker).
Not tried by us; follow their instructions.

## Quick controls people look for

- **Change the track on any page** (FX, SYNTH, ENV ...): hold HOME + turn SELECT; the page stays. On HOME and the mixer SELECT alone.
- **Solo a track to hear it alone**: hold GLO + black key 5–8 (tracks 1–4); the same again: back as before (solo does not touch the mutes).
  **Mute**: GLO + black key 1–4.
- **Live mode**: hold HOME + GLO; leave with HOME (or HOME + GLO again, or any page key).
- **Live FX** (like a performance effect pad): hold FX + a white key 1–16 while it plays; tap twice to lock. Key 16 *Duck* is the pump.
  Black keys and K1–K4: rate, tracks, depth, colour, mix. Also in the live mode. Never saved.
- **Snapshot in the live mode**: REC marks the sound of all four tracks; turn what you like; REC again: everything back.
- **Track length** (1–16 steps): hold SEQ + white key N.
- **A note's length**: on STEP hold the step and press a later step – the note lasts up to there (also shorter). The same
  later step twice quickly: a copy there instead. On ROLL: K3 (LEN), 1–16 steps.
- **Lock a value on one step**: hold the step + turn K1–K4 (the last SYNTH / EDIT row seen); HOME + K takes it off.
- **Undo**: hold HOME + REC (held 0.6 s: redo).
- **Settings**: hold HOME (2 s, see *Hold*); its strip of combinations shows first.

## Tips on the screen

Each page you open shows one of its hidden key combinations at the top of the screen (under the header) for four seconds (SYNTH: *SEL +
PRESETS* Fune's factory sounds; STEP: *step + later step* the note's length; HOME: *GLO + black key* mute and solo ...),
the next one each time you open it, round, so you learn them one by one. Opened again within 20 s: none; a knob turned: it
drops away. **To switch them off**: settings (hold HOME) → Display → **Help: Off**.

## "INIT" after picking another instrument

INIT is no fault: the new engine starts from its plain default sound (no preset loaded yet), and it plays. Then either:
- turn **PRESETS**: the presets of MuckeFM's five instruments (Mutter, Stier, Mops, Nebel have their own sounds; Kiesel's are its
  lanes), then your own saved ones, round. **SEL held + PRESETS**: Fune's factory sounds (the bin, as SEL + ALGORITHM), or
- shape it with K1–K4 (EDIT for the rest), or let the dice make one: hold SEL + turn SELECT → *Style*, ALGORITHM rolls again, SAVE keeps.
To keep a sound: on the synth page SAVE, then SAVE again (a new user preset: from the SAVE page). A changed sound shows a `*` after its name.
Each track remembers its sound per engine: turning ALGORITHM back brings the earlier one again.

## Effects: NO ROOM

The effects share one store in the FM-1 (80 KB since 14 Dec; it was 44 KB). The two buses take about 35 KB of it while a track
sends to them (BUS 1's room 10.5 KB, BUS 2's delay 24 KB); an insert DLY takes 24 KB, a REV 10.5, a PITCH 8, the others little.
An insert that finds no room, or would take a track past its share of the FM-1's time, is left out: its FX page says so,
NO ROOM in red under its name (before, it was left out silently). Take another effect, or one out elsewhere.

## ALGORITHM and PRESETS

ALGORITHM picks the **instrument** (the engine) of the track; PRESETS picks a **sound** (a preset: an instrument with its settings,
so PRESETS can change the instrument too). Both start with MuckeFM's own; SEL held reaches the bin (Fune's engines and their
77 factory sounds, other plugins). Your saved presets (24 slots, SAVE) are in PRESETS' plain list.

## The LFO page and the oscilloscope

The LFO page draws the LFO as it acts: its cycles by RATE, from PHASE, faded in over FADE, as tall as the deepest of PITCH
FILTER SHAPE AMP (a faint full-height wave behind it: the shape alone; *depth 0* when all four are at 0 %), and a dot where it
is now. The oscilloscope on an instrument's page (SEL) shows about 12 ms of the track; settings > Display > **Scope**: Normal
(~12 ms), Long (~23 ms), Short (~6 ms, as before). A quiet sound is drawn larger, up to 4 times (it was 16: everything filled the box).

## Settings: Hold

How long a hold takes: *Normal* (HOME 2 s to the settings, SEQ 0.8 s to its tools), *Long* (3 s, 1.2 s), *Short* (1.2 s, 0.5 s).
HOME held and let go before the settings open does nothing: the page stays.

## Recording (the Companion)

The Companion (https://marcvannuffel.github.io/MuckeFM/companion/) records what the FM-1 sends over USB: press PLAY on the FM-1
and it records (auto), or ● Rec. Then ▶ Listen; tap RAW (no mastering) or CLEAR / WARM / CLUB while it plays to compare at the same
spot; MP3 320, MP3 192 or WAV; Share or Download. Takes stay in this browser and appear in the Archiv under their song.

The FM-1 sends 44.1 kHz, as a USB Audio Class 2.0 device (firmware from 14 Dec on): its rate is a clock source's, which a phone
or computer converting it to its own rate follows. With 1.0 the FM-1 said a bare 44,100 Hz while its clock runs at 44,117.6 Hz,
and a phone's converter slipped: crackle. Needs Windows 10 version 1703 or later (macOS, Linux, Android, iOS: any recent one); MIDI
stays a USB-MIDI 1.0 function of its own. (48 kHz was tried on 13 Dec: its converter in the FM-1 took 15 % of the CPU, and a heavy
song stopped playing while a phone recorded; back to 44.1 kHz the same night.) The automatic recording (PLAY starts it) runs only
while the Companion's Rec tab is open.

The Companion takes the recording straight from the FM-1's USB track (MediaRecorder, PCM where the browser has it), on the FM-1's
own clock: before 13 Dec (night) it went through the phone's audio graph, which runs on the speaker's clock and filled the gap
between the two clocks with silence every few milliseconds. Its message after a take says which way it took (direct / worklet).

After a take the Companion says if it has holes or crackle, and the FM-1's own USB audio counters: "underruns" mean the FM-1 could
not keep up (a heavy song); none mean the phone cut it. Android may mix the FM-1 down to mono and process the input; to compare,
record the same on a computer (Chrome, or any recording program: the FM-1 is a USB audio device there).

**Android: the FM-1's USB audio as the Companion's stream.** Chrome may not take an audio device's sound over WebUSB (a protected
class), and Android's own way gives the FM-1 in mono with crackle. So the FM-1 can send its sound as a stream only the Companion
reads: settings (hold HOME) → System → **USB audio: Companion**, or in the Companion tab 3 the button *Switch to Companion* (the
FM-1 drops off USB for a second; tap Connect again). Then the take is the FM-1's own: stereo, every sample. Other apps no longer
see the FM-1 as an audio device then; *Back to Standard* (or the setting) makes it USB audio again, for computers and other apps.
The stream goes as bulk transfers (as the console does): every frame once, as fast as the phone takes it. (Firmware before
14 Dec 2026 sent it isochronous, and Chrome on Android closed at the first transfer: update the firmware.)

**Android: straight from the FM-1 over USB** (tab 3, on by default): the Companion takes the FM-1's audio packets itself over the
cable (WebUSB), past the phone's audio system, which gave the FM-1 in mono with a few samples of silence every 4 ms (crackle):
stereo, every sample as the FM-1 sent it. Where the phone will not let go of the FM-1's audio, it says so and records the usual
way. **Allow audio** asks the browser for the microphone permission: only the usual way needs it (to list the audio inputs and
record one); straight over USB does not.

## Songs in the Companion (tab 5)

The Companion's tab 5 lists the FM-1's six song slots: Pull keeps one in this browser, Load plays it on the FM-1. Songs kept here
go back with "→ FM-1" into a slot of your choice (asks before replacing one); Share, Delete; "Back up all songs" downloads a zip;
"Add the demo sets" brings Beton, Nachtzug, Mucke Acid and Vier Mütter. On connecting, the Companion says in one box whether the firmware
and the five instruments are current (with the way to the installer when not).

## Claude in the Companion (tab 6)

The MCP server (mcp/) runs on your computer next to Claude Desktop or Claude Code. With the Companion open in Chrome on the same
computer and "Let Claude use the FM-1 through this page" switched on (tab 6), Claude reaches the FM-1 through the Companion: no cable
conflict, the help and the recording go on. Without the Companion the server uses the cable itself. Chrome may ask once whether the
page may reach this computer (the server listens on 127.0.0.1:7466 only, and lets in only the MuckeFM site).

## Archiv (presets, and everything at once)

https://marcvannuffel.github.io/MuckeFM/archiv/: the FM-1's six song slots and 24 preset slots; pull, push (also while it plays:
written at the stop), back up all as a zip, the demo sets (Beton, Nachtzug, Mucke Acid, Vier Mütter). Everything stays in this browser;
Share or Download to keep it elsewhere (Drive, OneDrive ...). On connecting it says when a newer firmware or instrument is out.

Only one page or program can use the FM-1's console at a time: close the Archiv, Companion or installer tab before another. Claude
is the exception: switched on in the Companion, it goes through it.

## Instruments

| Instrument | What | Version |
| --- | --- | --- |
| Mutter | percussion voice after a semi-modular analog drum synth (two VCOs, ladder filter); 8 or 16 steps | 10 |
| Stier | bass voice after a 1970s bass-pedal synth | 5 |
| Kiesel | drum kit (8 lanes: BD B2 SD S2 CH OH LT RS) after Plaits' drum models | 4 |
| Mops | three-oscillator mono synth with a ladder filter; also the acid line of Mucke Acid | 4 |
| Nebel | polyphonic pad: string machine and ensemble (6 voices) | 4 |

Presets (PRESETS on the SYNTH page): Mutter 16, Stier 12, Mops 14, Nebel 14. Besides the originals' own sounds, sounds for
the genres MuckeFM is for: Mutter *Rumble Kick, Rim, Cowbell, Shaker, Snap, Dub Tom, Goa Zap, Industrial*; Stier *Rumble,
Dub Sub, Reese, Goa Roll, Electro, Blip, House*; Mops *Acid Line, Goa Lead, Dub Stab, Hoover, Sunset, Drone*; Nebel *Dub
Chord, Trance Pad, Weite, Balearic, Rave Strings, Grau*.

Pick one on a track: SYNTH page (SEL), turn ALGORITHM: it goes round MuckeFM's five (marked *MuckeFM* in green), after Nebel
Mutter again. **The bin** (Fune's built-in engines, other plugins; marked *Fune* / *Plugin*): hold SEL + turn ALGORITHM, round too.
From the bin, ALGORITHM alone brings you back to ours. Each track keeps its own engine.

**What the LFO and the envelopes do on our instruments** (from the instruments' December versions):

| | ENV 1 page | LFO / ENV 2: PIT | FLT | SHP | AMP |
| --- | --- | --- | --- | --- | --- |
| Mutter | none: its own three envelopes (pitch EG1/EG2 VDCY, filter VEG FDCY, VCA ATK ADCY) | the VCOs SEQP reaches | cutoff | FM amount | level |
| Stier | none: its own two contours (FATK FDCY FSUS, LATK LDCY LSUS) | pitch | cutoff | – (dim) | level |
| Kiesel | none: each lane's own decay | – | each hit's TONE | each hit's DECAY | level |
| Mops | the loudness contour (A D S; R = the DECAY switch) | pitch | cutoff | – (dim) | level |
| Nebel | the filter contour | pitch | cutoff | pulse width | level |

On all five the LFO runs free across the notes: a sequence of short notes or drum hits gets a new LFO value on every step, so a
filter sweep moves across the whole pattern (Fune's own engines restart it at PHS when a note comes after silence). Where an
instrument has no ENV 1, the ENV key opens ENV 2 directly.

## The demo songs

- **Beton** (the installer's first song): dark rumble techno, G minor, 143 BPM. Mutter is the whole drum machine, as a DFAM in such a
  set: the kick on the quarters and pitched percussion between them, pitch and velocity a step. Stier rolls the rumble under it,
  Mops plays an acid line whose filter opens over the bars (a slow LFO), Nebel a dark pad in the intro and the breaks. Intro,
  kick and rumble, acid, main, break without the kick, build, main, outro; the chain loops.
- **Nachtzug**: techno, F minor, 130 BPM: Kiesel, Stier (rolling bass), Mutter (7-step metal), Nebel (pad). Intro, groove, main, a 4-bar
  break (no kick, by design), a build with a snare roll, back to main; it loops.
- **Mucke Acid**: A minor, 128 BPM: Kiesel, Mops (the acid line), Mutter, Stier.
- **Vier Mütter**: four times Mutter at 8, 7, 6 and 5 steps.

## MIDI

The FM-1 follows MIDI clock from USB or the TRS jack, or leads and sends clock with start and stop (SEQ card *Clk*). Notes in over USB
and TRS go to the track in hand; notes out: one channel a track, drum lanes as General MIDI notes. Control change on the FM-1: only
CC 100 (opens page N) and CC 102 (play / stop).

## Versions

MuckeFM firmware 0.1.0 Alpha (the console's `ver` shows Fune's 0.0.3 and `muckefm=0.1.0-<date>-<commit>`; About shows MuckeFM's).
Instruments have their own numbers (above). See docs/VERSIONS.md.

## Asking Claude (MCP)

On a computer, the MCP server (github.com/marcvannuffel/MuckeFM, folder mcp) lets Claude read and change songs, sounds, drum lanes,
scenes, slots and the MIDI clock, keep templates and back up, and answer these questions from this documentation.
