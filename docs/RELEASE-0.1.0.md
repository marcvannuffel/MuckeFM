MUCKE FM 0.1.0 Alpha – a live groovebox firmware for the M-VAVE FM-1 (old and new hardware), built on [Fune](https://github.com/hugelton/Fune) (MPL-2.0).

**Install:** in Chrome or Edge, https://marcvannuffel.github.io/MuckeFM/install/ – or flash `muckefm-fm1.fwsc` with any FM-1 installer. Steps 2 to 4 on the same page: all instruments at once, the demo song Beton, the Companion (computer or Android).

**What's in it**
- Four tracks, each with its own engine: FM, Mutter (DFAM-style drum voice, up to 16 steps), Stier (bass), Kiesel (percussion), Mops (mono synth), Nebel (pad)
- Up to 16 steps a track, step probability, scenes
- Live mode (HOME + GLO): scenes, mutes, macros, song sets; REC = snapshot, REC again = everything back
- 16 Live FX (FX held + key; Duck = the pump), also in live mode
- Style dice: Techno, DnB, Prog, Goa, Dub, Jungle, Ambient, Balearic – roll again with ALGORITHM, keep with SAVE
- Groove: song templates with intro, main, break, build
- ALGORITHM goes round MuckeFM's five instruments; SEL + ALGORITHM opens the bin (Fune's engines); every engine marked MuckeFM / Fune
- Settings → Hold: how long HOME / SEQ must be held (Normal, Long, Short); a hold let go early changes nothing
- Recording in the Companion: on Android set *USB audio: Companion* and the take comes straight over the cable (stereo, every sample); on a computer the FM-1 is a USB sound card (USB Audio 2.0, 44.1 kHz). The Companion's tab 3 explains it (*How recording works*)
- 27 genre presets (Techno, Acid, Dub, Goa, Trance, Electro, House, Ambient) on Stier, Mutter, Mops and Nebel
- Tips: each page opened shows one of its hidden key combinations (Settings → Help to switch off)
- FX: twice the room for inserts (a reverb, a delay and KANAL on the tracks beside the two buses); an insert that finds no room says NO ROOM instead of staying silent
- Both of the FM-1's cores at work, at the chip's specified 320 MHz: the second renders the buses and the tracks that cost most, so a full song keeps all its voices (if the second core does not start, the first does it all at 360 MHz as before). Inserts past the CPU's time together say NO CPU
- Steps the same on every page: let go to switch, hold + a later step for the length, twice for a copy; hold a step long for its menu (condition such as 50 % or 1:2, velocity, length, ratchet), on the FM-1 and in the web app
- GLO + black keys: 1–4 mute, 6–9 solo (the same layout an octave up)
- Instrument updates in one go: room for 16 plugins (was 8), so new versions go in beside the old ones and the FM-1 restarts once at the end
- New presets: four hard techno kicks on Mutter (a kick on any note), Techno Bass, Trance Bass, Jungle Sub and four fat basses on Stier, Acid Squelch, Techno Stab, Rave Stab, Trance Lead on Mops, Techno Chord, Deep Chord, Ambient Wash on Nebel. A modulation an instrument does not read is drawn dim (Kiesel's PIT)
- Live FX switch on and off without clicks
- The LFO page draws the wave as it moves; the oscilloscope's window is a setting (Normal, Long, Short)
- Plugged into a computer, Chrome offers to open the Companion
- Demo songs: Licht (the installer's first: melodic techno with a rumble, a roller, a fade and a drop), Beton and Nachtzug (new versions: the hard kicks, the fat basses, the pump, a fade and a stutter), Mucke Acid, Vier Mütter
- Scenes keep Live FX: lock one (FX held, its key tapped twice), store the scene, and it plays whenever the scene does; Low and High fade in over the scene (a riser)
- The firmware build name follows the last firmware change, so a new website alone no longer offers an update
- User guide on the website (guide/): every page, key and combination, with the FM-1 drawn and real screens
- BUS 1, BUS 2: SELECT to a second row, the sends of tracks 1–4 to the bus on K1–K4; a bus no track sends to says so

**Package:** identity `FM-1_6633000100`, Felucca's update loader, size 612223 B,
SHA-256 `3f0b89c5a3fc11785bbedac5ce55ed4025f086e7e081b978bc5ead69781d6895`.

**Sounds:** none – all synthesised.

**The instruments** are our own software, modelled on the sound of classic instruments (Kiesel: ports of the open-source Mutable Instruments Plaits drum models, MIT). MuckeFM is not affiliated with, endorsed or sponsored by the makers of those instruments, of the FM-1 (M-VAVE) or of Fune (Hügelton Instruments); product names are trademarks of their owners.

**Alpha.** Back up your songs first (Archiv: "Back up all"). Back to the official firmware: M-VAVE's updater; if anything goes wrong, see "Notausgang" on the website.

Cheatsheet: https://marcvannuffel.github.io/MuckeFM/cheatsheet.html · Companion: https://marcvannuffel.github.io/MuckeFM/companion/
