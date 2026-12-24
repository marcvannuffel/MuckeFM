# Listing MUCKE FM on the firmware hubs

Checked 2026-12-13. Each hub's own pages are the authority.

## Where

| Hub | How | Status |
| --- | --- | --- |
| The Firmware Hub (thefirmwarehub.com) | the form at thefirmwarehub.com/submit/, then a confirmation e-mail; reviewed by hand | live 2026-12-15 (every line of the check green; new releases follow by themselves) |
| fm1-emu web demo | follows the Firmware Hub's catalog: listed there, in the demo too | follows the Hub |
| awesome-fm-1 (github.com/cicloid/awesome-fm-1) | a pull request, one line: `- [Name](url) - Description.` with the licence | pull request opened 2026-12-15: github.com/cicloid/awesome-fm-1/pull/56 |
| fm1-editor.com/firmware | no submission channel found | — |

## Before submitting (the Hub's requirements)

1. **The source public: done** (2026-12-13), with a LICENSE (MPL-2.0); a fresh clone rebuilds the same source (Fune + patches).
2. **A GitHub release with the .fwsc attached: done** (first v0.1.0, 2026-12-15; currently v0.7.0, `site/install/muckefm-fm1.fwsc`). The Hub picks newer releases up by itself.
3. **Its own identity: done.** `FM-1_6633000100` at the submission, `FM-1_6633000505` now (FM-1_6633 + the version, from the file VERSION), checked against the Hub's catalog; `FM-1_1300` (Fune's) is taken by another firmware there. It follows VERSION by itself (0.1.0 = 000100, 0.1.1 = 000101; `tools/build-fm1.sh`).
4. **The update loader: done.** Every package carries Felucca's loader (felucca-bsp), as Fune's does.
5. **Tested on a real FM-1: done.** Installed from an Android phone on 2026-12-13: firmware, instruments and the demo song work. Back to the stock firmware: tried on 2026-12-15, works.
6. **fmhub.json: done.** In the repository's root, with `docs/hub/card.png` (768 x 768: the logo, three screens, the instruments and features) and `docs/hub/tour.mp4` (59 s, on the card until 2026-12-24, since then `docs/hub/hochofen.mp4`, 92 s; `patina.mp4` beside it: an excerpt of all eight demo songs, then the installer, the Companion and the MCP server; `tools/hub/film.sh`, what plays: `tools/hub/songs.txt`). `editor` is the Companion. The Hub reads the file every three hours; it has no field for audio. Its `verify` code (hub-564c5dd0, from the submission's status page) is in it.
   **One bad field drops the whole file** (picture, video, links): `what` takes no web address and at most 300 characters. After every change, and after a release, look at `fmhub.error` for `muckefm` in thefirmwarehub.com/catalog.json, or use "Check your file" at thefirmwarehub.com/kb/#fmhub (2026-12-19 to 23 the card was bare because of an address in `what`).

## The form's answers (draft)

- Device: M-VAVE FM-1
- Open source: yes, MPL-2.0 (Fune), engines MIT/MPL-2.0 as in each file
- Repository: https://github.com/marcvannuffel/MuckeFM
- Firmware name: MUCKE FM
- Your name as shown: (your choice)
- Private contact: (your e-mail, never public)
- What it is (one line): A live groovebox firmware on Fune: four tracks, five engines, scenes, a live mode and live effects.
- Price: free
- Where players get it: the GitHub release; the installer at https://marcvannuffel.github.io/MuckeFM/install/
- Installed on a real FM-1 and leaving it works: yes (tried 2026-12-15)
- How tested: (your words: install, play the demo set, Live mode, back to the official firmware)
- Sounds: none – all synthesised
