# Announcing MUCKE FM 0.1.0

Drafts for the portals, 2026-12-15. Release: https://github.com/marcvannuffel/MuckeFM/releases/tag/v0.1.0 (pre-release, the
`.fwsc` attached). Each portal's own rules are the authority; post as yourself, from your own accounts.

| Where | How | Status |
| --- | --- | --- |
| The Firmware Hub (thefirmwarehub.com) | form, then e-mail; see HUB-SUBMISSION.md | live 2026-12-15; text "firmware only, then the instruments" 2026-12-19 |
| FM-1 resource hub (github.com/aroum/fm1-custom-fw) | an issue, template "Add New Entry" (text below) | listed 2026-12-15 (issues/59, entry 83); update to 0.5.4: issues/63 (2026-12-17), comments for 0.5.5, 0.5.6 and 0.6.0 the same day, one for 0.6.1 + 0.6.2 on 2026-12-18, one for 0.7.0 the same day, one for 0.8.5 on 2026-12-19, one for 0.8.6 + 0.8.7 on 2026-12-20 (issuecomment-7884412166) |
| awesome-fm-1 (github.com/cicloid/awesome-fm-1) | a pull request, one line under Custom firmware / Open source | opened 2026-12-15: pull/56, line updated to 0.5.4 on 2026-12-17 |
| r/MVaveFM1 (Reddit) | a video post (docs/hub/tour.mp4) | draft for 0.6.0 below; posted by Marc himself |
| Elektronauts, thread "M-vave fm-1" | a reply in the thread | draft for 0.6.0 below; posted by Marc himself |
| Synthtopia, Synth Anatomy, MatrixSynth | a news tip by e-mail / their tip forms | after the first community posts |
| Hacker News (Show HN), Product Hunt | a post | last: once a video and the first feedback are there |

## Short text (any portal)

**MUCKE FM** is a free, open-source live groovebox firmware for the M-VAVE FM-1, built on Fune. Four tracks, each with its own
instrument: Mutter (an analog-style drum voice), Stier (bass pedals), Kiesel (a synthesised drum kit with lanes), Mops (a mono
synth with a ladder filter) and Nebel (string-machine pads), plus Fune's engines. Up to 16 steps a track, scenes and a song
chain, a live mode, 16 punch-in Live FX (the pump, stutter, filter sweeps ...) you can lock and keep in a scene, and a style
dice from techno to dub. Installs from the browser (Chrome / Edge).

- Try it in the browser (no FM-1 needed): https://marcvannuffel.github.io/MuckeFM/app/#demo
- Install: https://marcvannuffel.github.io/MuckeFM/install/
- User guide: https://marcvannuffel.github.io/MuckeFM/guide/
- Source (MPL-2.0): https://github.com/marcvannuffel/MuckeFM

## FM-1 resource hub: the issue

Title: `[Add]: MUCKE FM by Marc Van Nuffel`

- Target category: Custom Firmware - Felucca Ecosystem (README 1.1.1) – built on Fune, Hügelton's successor to Felucca
- Name & Author: MUCKE FM by Marc Van Nuffel
- GitHub: https://github.com/marcvannuffel/MuckeFM
- Website / Web Installer: https://marcvannuffel.github.io/MuckeFM/install/
- Web Emulator / Studio: https://marcvannuffel.github.io/MuckeFM/app/#demo
- Releases / Direct `.fwsc`: https://github.com/marcvannuffel/MuckeFM/releases/tag/v0.1.0
- License & Base: MPL-2.0; built on Fune by Leo Kuroshita / Hügelton Instruments (MPL-2.0), Felucca's update loader
- Firmware identity: FM-1_6633000100; installed on a real FM-1 (from Android Chrome); Status: Alpha
- Concept & Features: the short text above, plus: a user guide with every page and key combination, a browser version of
  the firmware with five demo songs, a Companion that records the FM-1 over USB (USB Audio 2.0, or bulk on Android), and an
  MCP server so an AI assistant can read and write songs on the device.

## awesome-fm-1: the line

Under `## Custom firmware` / `### Open source`:

```
- [MUCKE FM](https://github.com/marcvannuffel/MuckeFM) - Live groovebox firmware built on Fune: four tracks with their own instruments (drum voice, bass, drum kit, mono synth, pads), scenes and song chain, live mode, 16 punch-in Live FX kept in scenes, style dice. [Web installer](https://marcvannuffel.github.io/MuckeFM/install/), [browser version](https://marcvannuffel.github.io/MuckeFM/app/#demo), [user guide](https://marcvannuffel.github.io/MuckeFM/guide/). MPL-2.0.
```

## r/MVaveFM1: the post

As a video post with `docs/hub/tour.mp4` (59 s). Current draft (0.6.0, 2026-12-17):

Title: `MUCKE FM 0.6.0 – MIDI per track, eight patterns, and five classic synths rebuilt for the FM-1 (open source, try it in the browser)`

> MUCKE FM is a free, open-source live groovebox firmware for the FM-1, built on Fune. Five classics rebuilt in software, no
> samples: percussion after the DFAM, basses after the Taurus and the Minimoog, Plaits drums and a late-70s string machine. Any
> instrument on any track, up to 16 steps each with its own length and speed, 16 scenes, a song chain, a live mode and 16
> punch-in Live FX you can lock and keep in a scene.
>
> New in 0.6.0: each track its own MIDI channel in and out, so a DAW can play all four at once, and standard MIDI CCs land on
> the sounds (74 cutoff, 71 resonance, 73 attack ...). Eight patterns a track instead of four. And a way to work through a song:
> GLO + OCT walks its steps and loops the one you are on to edit or record into, GLO + PLAY carries on with the song, GLO + SAVE
> gives a step its own pattern, HOME + SAVE saves from any page.
>
> Eight demo songs (techno, drum and bass, goa, dub, industrial, acid, a djembe choir) come with it. You can play each one in
> the browser with one click, no FM-1 needed: https://marcvannuffel.github.io/MuckeFM/app/
>
> Install (firmware, instruments and songs in one go): https://marcvannuffel.github.io/MuckeFM/install/
> Guide: https://marcvannuffel.github.io/MuckeFM/guide/ · Source: https://github.com/marcvannuffel/MuckeFM
>
> Alpha, so feedback is very welcome, here or as a GitHub issue.

## Elektronauts: the reply

In the thread "M-vave fm-1". Current draft (0.6.0, 2026-12-17):

> For those who use the FM-1 as a groovebox: MUCKE FM is at 0.6.0 now, an open-source firmware built on Fune. Five classic
> synths rebuilt in software (DFAM-style percussion, Taurus and Minimoog-style basses, Plaits drums, a string machine), scenes,
> a song chain, a live mode and 16 punch-in effects. New: each track on its own MIDI channel in and out, standard CCs onto the
> sounds, eight patterns a track, and a song you can walk through step by step, each one looping while you edit it. Eight demo
> songs play in the browser with one click: https://marcvannuffel.github.io/MuckeFM/app/ – installer and guide on
> https://marcvannuffel.github.io/MuckeFM/. Alpha, feedback welcome.

## News tip (Synthtopia, Synth Anatomy, MatrixSynth)

Subject: `MUCKE FM – free live groovebox firmware for the M-VAVE FM-1`

Body: the short text above, a screenshot or a video, and one line: "Independent project, not affiliated with M-VAVE."

## 0.8.5 (2026-12-19)

- Firmware Hub: reads fmhub.json itself (the "firmware only – then install the instruments" text since d70e53d); the card and the tour film are new.
- GitHub release v0.8.5 (pre-release), README on main.
- Resource hub: comment on issues/63 (2026-12-19).
- awesome-fm-1: the line names no version, unchanged.
- r/MVaveFM1 (posted by Marc himself, video docs/hub/tour.mp4):

  Title: `MUCKE FM 0.8.5 – a new screen for the FM-1: the signal chain at a glance, knobs that glow, one-click install (open source)`

  > MUCKE FM is a free, open-source live groovebox firmware for the FM-1, built on Fune. Five classics rebuilt in software, no samples. 0.8.5 redraws every page: one calm top line, the instrument's signal chain as icons with the stage you edit lit, the preset at the foot, four big knobs that glow when you turn them. The filters glide now, and the installer puts firmware, instruments and songs on in one click.
  > Install: https://marcvannuffel.github.io/MuckeFM/install/ · Try it in the browser: https://marcvannuffel.github.io/MuckeFM/app/#demo

- Elektronauts: the same text as a reply in the thread (posted by Marc himself).

## 0.8.6 and 0.8.7 (2026-12-20)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub releases v0.8.6 and v0.8.7 (pre-release).
- Resource hub: one comment on issues/63 for both (issuecomment-7884412166).
- awesome-fm-1: unchanged.

## 0.8.8 (2026-12-20)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.8 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: comment on issues/63 (issuecomment-7892222711): ROLL step entry, *New* on an empty slot, a blank song after erasing, power-on brings back the song in hand, Fune's engines drawn as ours.
- awesome-fm-1: unchanged.
- r/MVaveFM1, Elektronauts: no post for this release.

## 0.8.9 and 0.8.10 (2026-12-21)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub releases v0.8.9 and v0.8.10 (pre-release), each with muckefm-fm1.fwsc.
- Resource hub: one comment on issues/63 for both (issuecomment-7897644559): the LFO as a scope, ENV 1 in real time, the instruments' pictures moving with the sound, smooth curves.
- awesome-fm-1: unchanged.
- r/MVaveFM1, Elektronauts: no post.

## 0.8.11 (2026-12-21)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.11 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: comment on issues/63 drafted (QNT Show, notes over the pattern's end, LFO and ENV traces fading by age, a steady ENV picture).
- awesome-fm-1: unchanged.
- r/MVaveFM1, Elektronauts: no post.

## 0.8.12 (2026-12-21)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.12 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: one comment on issues/63 for 0.8.11 and 0.8.12 (issuecomment-7927903492).
- awesome-fm-1: unchanged.
- r/MVaveFM1, Elektronauts: not posted.

## 0.8.13 (2026-12-21)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.13 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: comment on issues/63 (issuecomment-7929611042).
- awesome-fm-1: unchanged.
- r/MVaveFM1, Elektronauts: not posted.

## 0.8.14 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.14 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: comment on issues/63 (issuecomment-7930600187).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.15 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.15 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: comment on issues/63 (issuecomment-7931018002).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.16 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.16 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: no comment (nothing new to play with: flash room only).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.17 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.17 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: in the one comment for 0.8.17 to 0.8.19 (issuecomment-7950180597).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.18 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.18 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: in the one comment for 0.8.17 to 0.8.19 (issuecomment-7950180597).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.19 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.19 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: one comment on issues/63 for 0.8.17, 0.8.18 and 0.8.19 (issuecomment-7950180597).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.20 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.20 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: no comment posted.
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.21 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.21 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: no comment posted (0.8.20 neither).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.22 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.22 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: no comment posted (0.8.20 and 0.8.21 neither).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.23 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.23 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: no comment posted (see 0.8.24).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.24 (2026-12-22)

- Firmware Hub: reads fmhub.json itself, nothing to do.
- GitHub release v0.8.24 (pre-release), with muckefm-fm1.fwsc.
- Resource hub: one comment on issues/63 for 0.8.20 to 0.8.24 (issuecomment-7964997421).
- awesome-fm-1: unchanged. r/MVaveFM1, Elektronauts: not posted.

## 0.8.25 (2026-12-22)

Song Dice (tap, whistle, roll a whole song), synth tracks heard in patterns E-H, Groove's tempo and Trip Hop.
- GitHub release v0.8.25 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `8295367f4bc2841ca126f97e99ef789fe58c40fdb17ef5a5d0381b7e0f18577e`.
- Not yet tried on the FM-1 itself (said so in the notes).

## 0.8.26 (2026-12-22)

Song Dice: songs built layer by layer, a second and bigger drop, the white keys 1-7 always go to their part.
- GitHub release v0.8.26 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `8d857c0fbd61124d0f8e03486e510b70cbfdf98f7c81168d410c34989d73308d`.
- Resource hub: comment for 0.8.25 and 0.8.26 posted 2026-12-23, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-7971248526

## 0.8.27 (2026-12-23)

Song Dice: a free cast, sounds and drums by genre, input that keeps what was played. Stier 16, Kiesel 10, Mops 15: the same sound for less time.
- GitHub release v0.8.27 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `a168d90822cf7b869f30bba94dd755c2f4bb1d8f8868b07851bbb8950b59237c`.
- Resource hub: no comment posted.

## 0.8.28 (2026-12-23)

Song Dice's whistle sounds whistled with the mouth.
- GitHub release v0.8.28 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `40a2b619371e67df3cb4d7fd68d9c3dcbff31081152148803804f8acf78722c5`.
- Resource hub: no comment posted (0.8.27 neither).

## 0.8.29 (2026-12-23)

Song Dice: other drums with every roll, bent sounds, an acid sweep, surprises.
- GitHub release v0.8.29 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `f93f24dea88f98de25f2dea0cf62c5abe0f5163a539650ac113770de0da393ac`.
- Resource hub: no comment posted (0.8.27 and 0.8.28 neither).

## 0.8.30 (2026-12-23)

LOWS: a clean low end under effects; Song Dice's drum effects set anew.
- GitHub release v0.8.30 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `a031718541eca1ac72ecec94c684b62f0613e8e152771d85a3b8fd000cf454df`.
- Resource hub: no comment posted (0.8.27 to 0.8.29 neither).

## 0.8.31 (2026-12-23)

Song Dice: own timing, longer melodies, BACK, EDIT, FX; other effects in any song; single hits into the reverb; locks in E-H fixed.
- GitHub release v0.8.31 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `a89eea6d744398f295a37860e0e193583811a952338fa0c7252c82432ae97c02`.
- Resource hub: comment for 0.8.27 to 0.8.31 posted (issuecomment-7985375766).

## 0.8.32 (2026-12-23)

HOME held: a list in words; Song Dice's keys and ways out named on its screen; a held step + PRESETS: its own level, pan, sends.
- GitHub release v0.8.32 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `613a583b6ea5fbb8151ac0422a3b7aa7814e5ef9c53523310128cd3b5d4265d2`.
- Resource hub: comment for 0.8.32 posted (issuecomment-7990827247).

## 0.8.33 (2026-12-23)

HOME held: the list stays once HOME is let go; HOME again: the settings, any other control closes it.
- GitHub release v0.8.33 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `801584905437af470e5be162e81ef976db1d16d8ca871132ec93752a6d63bd92`.
- Resource hub: comment for 0.8.33 posted (issuecomment-7995986595).

## 0.8.34 (2026-12-23)

Lights that go with the sound; Song Dice: SAVE and EDIT breathe, EDIT its button, effects for one track or part, back to an unsaved song.
- GitHub release v0.8.34 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `15329a6cc3b425746cd33efd3b3bd1b39e53055c7991fea2eab2043dbbb70ce8`.
- Resource hub: comment posted 2026-12-23, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8002693008

## 0.8.35 (2026-12-23)

The screen says why a track is silent and what a value needs; GLO + black 1-4 switches a track in the scene; the LFO in time and on the pan, a send or any value.
- GitHub release v0.8.35 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `3bd78e8b4f74faa699d97c0714c8d0ae1caaea389e1edfabd7ea81204eab3fc2`.
- Resource hub: comment posted 2026-12-23, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8009982755

## 0.8.36 (2026-12-24)

ENV opens an instrument's own envelopes; the sound itself in the envelope pictures; the filter envelope's depth on K3 everywhere (Mutter 21, Nebel 16).
- GitHub release v0.8.36 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `e38f450b611cd7860bf673c04642147a1315ce3fe5e335bfd256ffa606675f89`.
- Resource hub: comment posted 2026-12-24, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8027866155

## 0.8.37 (2026-12-24)

A sign for every instrument, moving on the beat; another instrument on a track in a scene; HOME's list shows the page's shortcuts; step values on held notes are saved.
- GitHub release v0.8.37 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `097ff9165debadb076979f66b4dac9dc966ec57f7037c8b0e9d8e227ae223024`.
- Resource hub: comment posted 2026-12-24, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8031472725

## 0.8.38 (2026-12-24)

Letters that can be read on the device: HOME's list, the settings, pink and violet text.
- GitHub release v0.8.38 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `95f2afa19215883a784227fb617a646c8edf8d9c39c13701619a805610d885b2`.
- Resource hub: no comment (a small one; goes into the next).

## 0.8.39 (2026-12-24)

The Companion's and the Archiv's masters no longer break up on loud songs; the firmware as 0.8.38.
- GitHub release v0.8.39 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `141ce12acd0fb7d82b10c7136cc1ddc09b50d280b1f15496afd6ead912706efd`.
- Resource hub: comment for 0.8.38 to 0.8.40 and the films posted 2026-12-24, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8033246090

## 0.8.40 (2026-12-24)

The Companion's Match: a master towards a song you like; the firmware as 0.8.38.
- GitHub release v0.8.40 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `4fddd9611aef31e1fd4eba6bfbe02ef29d1c486704f73d79bc3652b443f84746`.
- Resource hub: comment for 0.8.38 to 0.8.40 and the films posted 2026-12-24, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8033246090

## 0.8.41 (2026-12-24)

A sound of its own for a pattern (GLO + PRESETS).
- GitHub release v0.8.41 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `5e8bd8a82a2456deba229c0c832832692fcfb3b75bfef78c3ec8376771db29fb`.
- Resource hub: comment posted 2026-12-24, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8040995457

## 0.8.42 (2026-12-24)

The page buttons turn the rows; ENV is one line of rows.
- GitHub release v0.8.42 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `396f21ab9e53c66ada4da2435e46bbb1f2139e38e52201d1e7956113510a5c9a`.
- Resource hub: one comment for 0.8.42 and 0.8.43 posted 2026-12-25, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8060244303

## 0.8.43 (2026-12-25)

A drum lane on its own way: FX, BUS1, BUS2 a lane; FX for one hit.
- GitHub release v0.8.43 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `603d081dca005d173a4ed229e3afa6652d1b847471109a9e5edaf6da9cf81792`.
- Resource hub: one comment for 0.8.42 and 0.8.43 posted 2026-12-25, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8060244303

## 0.8.44 (2026-12-28)

What the how-to films taught: DUCK on the kick alone, PRESETS keeps the effects, steady swing, Stier's levels, two new sounds.
- GitHub release v0.8.44 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `354bbce322edc117ab3cf9c6218b6152179a62d09311f514ced6acbe5f934fed`.
- Resource hub: no comment posted yet.

## 0.8.45 (2026-12-28)

Even levels in new songs; Kiesel's Weak really soft there.
- GitHub release v0.8.45 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `8d648a0bb999ca2fa478281400e5e1006ec13e0aa90f47302dd14118bf1f0e8a`.
- Resource hub: one comment for 0.8.44 and 0.8.45, the how-to films first, posted 2026-12-28, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8134177844

## 0.8.46 (2026-12-28)

A new step gets the note touched last; SEQ + OCT moves the track; calmer lights; the Companion's help in plain words.
- GitHub release v0.8.46 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `74b550e1c81dbdf41ef6bafae5d6d04d7ada4083bb2b1d63386ef9417d44b0a9`.
- Resource hub: no comment yet.

## 0.8.47 (2026-12-28)

A tap selects a step; SELECT walks through all its values; calmer breathing lights.
- GitHub release v0.8.47 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `53c2de6a75551465f4743ff471f9526f2562ddbba66bb1b5678eb7c692ab2a11`.
- Resource hub: no comment yet (0.8.46 neither).

## 0.8.48 (2026-12-28)

The step menu opens by a long press everywhere again; SELECT walks through it; the foot keeps the page's values.
- GitHub release v0.8.48 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `f8cef5e23f904a5c1282c1226afa8c68eaacc2471ed5443c5e28a3a50f28df0a`.
- Resource hub: no comment yet (0.8.46 and 0.8.47 neither).

## 0.8.49 (2026-12-28)

A chord step switched off and on comes back whole; on ROLL a note's key selects it.
- GitHub release v0.8.49 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `db23f83bc60facc53ac73edfabf400a3db1008ec76f998e15c7f3c1526c2bea0`.
- Resource hub: no comment yet (0.8.46 to 0.8.48 neither).

## 0.8.50 (2026-12-28)

Steps and notes, one behaviour: a tap switches, a hold edits, the last black key deletes, playing writes only with REC. How-to film 21, Steps and notes.
- GitHub release v0.8.50 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `dc3a43bd9d7a2d93e347db125c06998073c9504ce9e535d0cd61285d67ef8ff3`.
- Resource hub: comment posted 2026-12-28 (covers 0.8.46 to 0.8.50).

## 0.8.51 (2026-12-28)

The piano roll's keys show the pattern; the line under the header shows the steps on every page; copied patterns fixed.
- GitHub release v0.8.51 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `180fcd1ed4b324a28cf0666afa47493d29065199e54e9239322760b619725590`.
- Resource hub: no comment yet.

## 0.8.52 (2026-12-28)

The pattern's notes on the keys on every page whose white keys are notes.
- GitHub release v0.8.52 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `b4c76e1d810d8b5e545b3e32b1d81c4812e616c5b96ba8e80e12907a338881cf`.
- Resource hub: no comment yet (0.8.51 neither).

## 0.8.53 (2026-12-28)

What is now is the brightest key; the tempo's colour says whose clock it is.
- GitHub release v0.8.53 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `2c56ccb0c6c426c99d42f0ff3f9b04357cd49a3ac9bb7bc72e030658e009dc2c`.
- Resource hub: no comment yet (0.8.51 and 0.8.52 neither).

## 0.8.54 (2026-12-28)

The steps set are dimmer, so the step playing is plain.
- GitHub release v0.8.54 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `a9096fce99c4b7b4f30bdddb58b8e81e1326eb30765c5a81cc627236cbe8f968`.
- Resource hub: no comment yet (0.8.51 to 0.8.53 neither).

## 0.8.55 (2026-12-28)

Empty steps are dark, so the steps set stand out.
- GitHub release v0.8.55 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `603d58ff69cb36071f843a3ebf0750a7f1d2afa85bfc7f09979a50a7411b3feb`.
- Resource hub: no comment yet (0.8.51 to 0.8.54 neither).

## 0.8.56 (2026-12-29)

One track's pattern, or the part that sounds, rolled anew to fit the song; HOME + REC brings back all of it.
- GitHub release v0.8.56 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `8559d13676e6dc607e04b7142d9dcf1e8f478c4b203db786ce7fdd6c327a03fc`.
- Resource hub: no comment yet (0.8.51 to 0.8.55 neither).

## 0.8.57 (2026-12-29)

Song Dice rolls one part or one track alone, and songs of one's own; the kick lost by SEQ + ARP in 0.8.56 fixed.
- GitHub release v0.8.57 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `0093cbc9d4adeba2d7daf048f00695029bdefbf4adf413dff3dae108acbd6915`.
- Resource hub: comment for 0.8.51 to 0.8.57, https://github.com/aroum/fm1-custom-fw/issues/63#issuecomment-8184491556

## 0.8.58 (2026-12-29)

Song Dice on one's own songs: every roll as new as the first; after EDIT one part or track rolled keeps the hand's work.
- GitHub release v0.8.58 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `a8c4ac27cd5cdb27ae5a827b5928312fa27c33280fe1aaa25cfabe4c2c1c0df0`.
- Resource hub: comment posted 2026-12-30 (issuecomment-8214202926).

## 0.9.0 (2026-12-30)

Song Dice: from one song to the next without a stop; the name of what was rolled; the roll key held long rolls nothing.
- GitHub release v0.9.0 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `f382a472012178b5eec1a494bc32e104a1ec3a303d90892a144f63a4890efdb7`.
- Resource hub: no comment yet (stands at 0.8.58).

## 0.9.1 (2026-12-30)

Song Dice: studio mode and live mode, load and fire; the tempo on the way to the next song.
- GitHub release v0.9.1 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `0884e2334290d7619a12c46d1f2d375322349fc006f982ab1e17e5bbfe9c4aa9`.
- Resource hub: comment for 0.9.0 and 0.9.1 posted 2026-12-30 (issuecomment-8221100556).

## 0.9.2 (2026-12-30)

Song Dice: black 10 goes out to the live mode's four tracks and their pages, and back.
- GitHub release v0.9.2 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `2b1914ce2981af8a297d3492148547fa26c1b1e040b89f21f4f90895c97ca2e9`.
- Resource hub: no comment yet (stands at 0.9.1).

## 0.9.3 (2026-12-31)

Song Dice: the next song comes in at the part this one is in, or at the one picked; BACK cancels.
- GitHub release v0.9.3 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `2e1c77461d94afcd75213c04f19a7a4604bda933b74a03c75b925d4f9a11d4df`.
- Resource hub: no comment yet (stands at 0.9.1).

## 0.9.4 (2026-12-31)

Song Dice: the way over to the next song fits the part it comes in at.
- GitHub release v0.9.4 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `1c9fd8528bec85627abc543c97e71759b2ab82ab1ce183cd8f5f1206d00a0977`.
- Resource hub: no comment yet (stands at 0.9.1).

## 0.9.5 (2027-01-01)

The Song Factory: Song Dice on the board, one sound, the song; new genres; the mixers; landscapes.
- GitHub release v0.9.5 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `1aecb092bfa6c959c1831d6edc498226928035b2a02b21e3bcae9d66082e6bf2`.
- Resource hub: no comment yet (stands at 0.9.1).

## 0.9.6 (2027-01-02)

The landscape is the whole song, the track in colour; Song Dice in tune; films 01 and 22 new, 00, 02, 05, 11, 14 brought up to date.
- GitHub release v0.9.6 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `8cded546e4a4641d5acc17bc6062ecf288385f8d02c33c2d88e547e7194f3e17`.
- Resource hub: comment posted 2027-01-02, covers 0.9.2 to 0.9.6 (issuecomment-8295294177).

## 0.9.7 (2027-01-02)

Song Dice balanced from the first bar; round, clear knobs with the sound as a low wave behind them, the landscape only on Song Dice's third page.
- GitHub release v0.9.7 (pre-release), with muckefm-fm1.fwsc.
- SHA-256 `38aa2750ceb4193ca877d3b6b862e1c443f31f6e32811ae0b5d46285d60167da`.
- Resource hub: no comment yet (stands at 0.9.6).
