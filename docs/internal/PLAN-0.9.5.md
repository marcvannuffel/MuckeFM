# Plan for the release 0.9.5 Beta

State 2027-01-01. Nothing of it goes out before the user's word. Lead message: the **Song Factory**, whole songs on the board; then: all features are there, record it, save it.

## Before

| | What | State |
| --- | --- | --- |
| 1 | More sounds for Goa Prog, EDM, Industrial, Belgian | built; the user's verdict on the 13 listening files |
| 2 | Kick and bass fuller; the reverb stays at half its rate | the user's word |
| 3 | SEL the sound, EDIT the mixer (Drum, Kiesel); a black key goes to its drum | built, checked |
| 4 | Test image on /dev with 1 to 3, tried on the FM-1 | open (pub.sh 128) |
| 5 | The user says "release" | open |

## The release, in this order

1. `VERSION` 0.9.5; `docs/VERSIONS.md`: the head, the instruments' numbers (Mutter 24, Stier 20, Kiesel 13, Mops 17, Nebel 17), the history's line.
2. Tests, strict checks, the real image (never an EMU=1 one), its checksum into `docs/RELEASE-0.9.5.md`.
3. `mcp/build-songtool.sh`, `mcp/sync-docs.mjs`, the MCP's tests: the song tool is of the same firmware (ENV 2's order, 41 pieces, gain, the drum pages).
4. `tools/build-web.sh`; the guide's pictures looked at once more; the site opened on a phone's width.
5. `main`, tag and GitHub release, `gh-pages`. Online: installer, version.json, packages.json, guide, cheatsheet, compared with the build.
6. Step 2 of the installer on a real FM-1: the five instruments replaced, an old song loaded.
7. Channels, each text shown first: Firmware Hub (card and comment), FM-1 Resource Hub, awesome-fm-1, r/MVaveFM1, Elektronauts. The comments stand at 0.9.1: one text covers 0.9.2 to 0.9.5.
8. `fmhub.error` for muckefm in the hub's catalog.

## Website, guide, cheatsheet, manual

Rewritten for 0.9.5 on the branch: home page (Song Factory first), guide (mixer, drums, Song Dice), cheatsheet (HOME, SEL, EDIT, E, Kiesel, Drum), manual, HELP. They go live with the release, not before.

## Films

| Film | Why | What |
| --- | --- | --- |
| **01 Song Dice** | shows tapping and whistling, which are gone | new: *The Song Factory*, script below |
| **22 Load and fire** | old screens, old names of the modes | new pictures, same story: LIVE, yes, over in four bars |
| **04 First steps** | HOME's old mixer | the mixer's part anew |
| **00 The big picture** | the mixer's stop | that stop anew |
| **11 Kiesel** | LVL was on SEL | LVL on EDIT, the lane's strip |
| **02, 06, 08, 17** | the mixer is seen for a moment | look at them once, redo only where a key or a page is wrong |
| **23 The mixer** | new | level, EQ, sends, one drum louder, +12 dB |
| **24 One sound** | new | the workshop: throw a sound, keep it as a preset |

They are made once the image is settled: another sound in the dice is another song in the film.

### 01 The Song Factory (60 s, 1080 x 1920, sound on, one action a card)

| Bars | The FM-1 | The card |
| --- | --- | --- |
| 1-2 | the song already plays, the board live | **M-VAVE FM-1 · The Song Factory** / a whole song from one touch |
| 3-4 | power on, the board at rest | It is there when you switch on. Later: HOME + ARP |
| 5-8 | one white key: DICE, the song starts | **Press a key.** A whole song |
| 9-12 | white 1, hard: another kick | **Each white key is one thing.** 1 the kick |
| 13-16 | white 5, then 9 | 5 the bass · 9 the melody. Soft: a little. Hard: a lot |
| 17-18 | K2 turned | K1-K4: one track all new |
| 19-22 | OCT+: the landscape, white 6, the drop | **OCT+: the whole song.** White 6: the drop |
| 23-26 | SELECT: EDM, the last black key: yes, four bars over | SELECT: another genre. It comes over like a DJ |
| 27-28 | SAVE; then the four tracks | **SAVE.** It is yours: four tracks, play, change, record |
| 29-30 | the recap stays | key = song · white 1-16 = one thing each · OCT+ = the song · SAVE |

### 23 The mixer (60 s)

HOME, the desk · K1 louder, the meter · SELECT: EQ, lows off, lows on · a drum track, EDIT: one strip a drum · black 1, K1: the kick up to +12 dB · EDIT again: the snare alone into the echo · HOME: all of it · recap.
