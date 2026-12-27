# MuckeFM – Übergabe (Stand 18.12.2026, Release 0.7.0)

Dieses Dokument ist der Einstieg für die Weiterarbeit, lokal am eigenen Computer mit dem FM-1 am Kabel. Es beschreibt, wo was
liegt, wie gebaut und veröffentlicht wird, was zuletzt passiert ist und was offen ist. Alles hier Beschriebene ist auf `main`
committet und gepusht. Die Website (gh-pages) entspricht diesem Stand.

## 1. Schnellstart lokal

```sh
git clone --recurse-submodules https://github.com/marcvannuffel/MuckeFM.git
cd MuckeFM
tools/fune-src.sh            # baut build/fune-src neu: extern/Fune + patches/fune/*.patch
tools/check-plugins.sh       # baut den Container muckefm/dev und die Plugins (die Skripte bauen ihre Container selbst)
docker run --rm -v "$PWD:/work" -w /work/build/fune-src muckefm/dev cmake -S . -B build/native   # einmalig, für die Tests
```

- **JieLi-Toolchain** für den FM-1-Build nach `~/.jieli/toolchain` legen (README.md, «Build it yourself»).
- **Windows:** geht auch ohne WSL, in Git Bash mit Docker Desktop (`tools/docker-env.sh` gibt Docker die Pfade passend,
  `tools/fune-src.sh` checkt Fune mit LF aus). Die Toolchain mit aufgelösten Links entpacken (Windows legt keine Symlinks an):
  im Container entpacken und mit `cp -rL` nach `~/.jieli/toolchain`. Die drei SDK-Dateien fürs `.fwsc` (`uboot.boot`,
  `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`) lassen sich aus dem eigenen veröffentlichten `.fwsc` zurückholen (mit `fm1pkg.py`s
  `enc`/`sfc`; nachgebaut byte-gleich, 14.12.). Das offizielle SDK-Repo von JieLi ist auf GitHub nicht mehr da.
- **Emulator** (optional): `tools/build-emu.sh`, dann die Erweiterungen anwenden:
  `git -C tools/fm1-emu apply ../../patches/fm1-emu/*.patch` und `cargo build --release -p fm1-live` in `tools/fm1-emu`.
  Das Submodul danach nicht committen. Die Änderungen leben nur im Patch.
- **Bedienungs-Check** (seit 0.2.1): `EMU=1 tools/build-fm1.sh`, das Image nach `build/check/muckefm-emu.fwsc` kopieren und
  danach das normale Image neu bauen. Dann `FW=build/check/muckefm-emu.fwsc tools/check.sh`: Das Skript `tools/check/run.py`
  spielt die echte Firmware im Emulator (fm1-live headless, Fernsteuerung) und prüft LEDs und Bilder. Bericht und Bilder
  landen in `build/check/run`. Von Hand: `tools/check/serve.sh start fresh` (mit unseren Instrumenten im Flash), das Display
  unter http://localhost:8137, Befehle über `tools/check/serve.sh cli press:SEQ shot:x …`.
  Dazu: `tools/check.sh tools/check/qr.py build/check/qr` (QR-Code beim Start und in den Einstellungen, mit zbarimg gelesen) und
  `tools/check.sh tools/check/hold.py build/check/hold` (ein gehaltener Step auf jeder Seite, gestoppt und laufend) und
  `tools/check/companion_plug.sh` (Companion verbindet beim Einstecken; FM-1 simuliert, nach `tools/build-web.sh`) und
  `tools/check/plugin_room.sh` (Installer Schritt 2, `web/install/pass.js`, auf einem simulierten Plugin-Flash mit First-Fit:
  jede Installations-Geschichte der veröffentlichten Sets, kein „no room“, solange Platz gemacht werden kann; nach `tools/build-kpl.sh`) und
  `tools/check/install_all.sh` (Installer „Install everything“, `web/install/all.js`: Schritte 1–3 nacheinander, Schritt 1 übersprungen
  wenn die Firmware schon drauf ist, Stopp mit Schritt und Grund, erneut drücken macht weiter; Schritte als Stand-ins).

## 2. Wo was liegt

| Pfad | Inhalt |
|---|---|
| `extern/Fune` | Fune, unverändert (Submodul) |
| `patches/fune/*.patch` | **alle** unsere Änderungen an Fune (Kern, UI, FM-1-Plattform, USB, Effekte) |
| `build/fune-src` | Arbeitskopie: Fune + Patches, eigenes git. **Hier ändern und committen**, dann `tools/fune-src.sh export` |
| `plugins/` | unsere Instrumente: Mutter (dfam), Stier (taurus), Kiesel (plaits), Mops (mops), Nebel (nebel) |
| `web/` | Quellen der Website: `companion/`, `archiv/`, `install/instruments.js`, `index.html`, `demo/` |
| `site/` | gebaute Website (aus `tools/build-web.sh`), wird nach gh-pages kopiert |
| `mcp/` | MCP-Server (Claude steuert das FM-1 über die Konsole), siehe `mcp/README.md` |
| `tools/demo/*.c` | die Demo-Songs (Licht, Rost, Brecher, Spirale, Beton, Nachtzug, Mucke Acid, Vier Mütter, Keller, Rauch) als Code; `tools/make-demo.sh` |
| `tools/fm1-emu` + `patches/fm1-emu/` | Emulator; unser Patch: Host nimmt UAC 1/2, Vendor-Bulk-Stream auf, liest BOS + WebUSB-URL |
| `docs/HELP.md` | Benutzerhilfe (Companion), `docs/RELEASE-0.7.0.md` Release-Text, `docs/VERSIONS.md` |
| `build/fune-src/docs/MANUAL.md` | Handbuch der Firmware |

## 3. Bauen, prüfen, veröffentlichen

```sh
# Tests (61, alle grün)
docker run --rm -v "$PWD:/work" -w /work/build/fune-src muckefm/dev sh -c 'cmake --build build/native -j3; cd build/native && ctest'

tools/build-fm1.sh                 # Geräte-Image  -> build/fune-src/build/fm1/kreisel.fwsc (zwei Kerne, 320 MHz)
MUCKEFM_DUAL=0 tools/build-fm1.sh  # ein Kern, 360 MHz, wie bis 0.1.0
MUCKEFM_AUDIO_PROF=1 tools/build-fm1.sh   # Testimage: stat zeigt p_* (Zeit pro Spur, Busse, Mix, Warten, p_split)
EMU=1 tools/build-fm1.sh           # nur für den Emulator (Boot-Check aus) – NIE auf ein Gerät; danach wieder ohne EMU bauen

tools/build-web.sh                 # baut Firmware + Website nach site/
tools/seo.mjs                      # (von build-web.sh) Titel, Beschreibung, Canonical, Vorschau je Seite; sitemap.xml, llms.txt, llms-full.txt (= docs/HELP.md)
tools/og-image.sh                  # Vorschaubild web/og.png aus web/og.html
tools/guide-shots.sh               # die Bilder der Anleitung (web/guide/img, 33): Web-App (tools/build-webapp.sh vorher) + Startbildschirme nativ (tools/guide/boot.c)
tools/hub/card.sh                  # das Bild des Firmware Hub, docs/hub/card.png, aus tools/hub/card.html und drei Bildern der Anleitung
rm -f site/plugins/kanal.kpl       # (KANAL ist eingebaut, die .kpl gehört nicht auf die Seite)
# Prüfsumme im Release-Text nachführen:
OLD=$(grep -o 'SHA-256 `[0-9a-f]*' docs/RELEASE-0.7.0.md | cut -c10-); NEW=$(sha256sum site/install/muckefm-fm1.fwsc|cut -d' ' -f1)
sed -i "s/$OLD/$NEW/" docs/RELEASE-0.7.0.md
git add -A && git commit && git push origin HEAD:main
```

**Website (gh-pages):** ein zweiter Checkout des Branches `gh-pages` (z. B. `git worktree add ../muckefm-pages gh-pages`), dort alles
ausser `.git` löschen, `site/.` hineinkopieren, `touch .nojekyll`, committen, `git push origin HEAD:gh-pages`.
Nach Änderungen am Companion den Cache-Namen in `web/companion/sw.js` hochzählen (zurzeit `muckefm-companion-34`).

**Alle Verbreitungskanäle mitziehen (Regel seit 17.12.2026):** Nach jedem Release, und wenn sich das Angebot ändert (Songs,
Instrumente, Film), jeden Kanal auf denselben Stand bringen wie den Firmware Hub. Die Liste mit Stand und Texten steht in
`docs/internal/ANNOUNCE.md`. Kanäle: Firmware Hub (`fmhub.json`, liest selbst), GitHub-Release und README, FM-1 Resource Hub
(aroum/fm1-custom-fw, ein Issue «[Fix]: Update entry 83 …»), awesome-fm-1 (cicloid/awesome-fm-1, die Zeile), r/MVaveFM1 und
Elektronauts (ein Update im eigenen Post bzw. eine Antwort im Thread), später die News-Seiten. Posten geschieht mit dem
Konto des Benutzers: jeden Text vorher zeigen und erst nach seinem Ja senden.

**MCP:** `cd mcp && ./build-songtool.sh && npm test` (im Container, siehe §7).
Claude-Desktop-Erweiterung: `tools/build-mcpb.sh` → `build/mcpb/muckefm.mcpb` (Docker, Packer `@anthropic-ai/mcpb` gepinnt);
`tools/build-web.sh` legt sie nach `site/mcp/`, der Companion (Tab 6) verlinkt sie. Für Claude Code: `mcp/Dockerfile`
(`docker build -t muckefm-mcp https://github.com/marcvannuffel/MuckeFM.git#main:mcp`).
**Web-App als Claude-Artifact:** `tools/build-artifact.sh` → `build/webapp-artifact/`. Das Artifact
(Slug `880354b7-1ea0-4eec-a40c-ccf3c593368e`) lässt sich nur aus einer Claude-Sitzung mit Artifact-Werkzeugen veröffentlichen.

**Demo-Songs:** `tools/make-demo.sh` schreibt `web/demo/*.krs` und `build/demo/*.wav`. MP3 mit
`ffmpeg -i build/demo/X.wav -b:a 192k web/demo/X.mp3`. Pegel pro Spur: `SOLO=n build/demo/techno_demo …`.

## 4. Feste Regeln

- Keine Markennamen in Plugin-Namen oder der Oberfläche (Kiesel, nicht «Plaits», usw.). Fune-Logo nicht verwenden. Keine Clubs nennen.
- Sample-Packs nicht committen. Alle Klänge sind synthetisiert.
- Nie ein `EMU=1`-Image ausliefern.
- FM-1-Code: keine 64-bit-Multiplikation inline neben 16-bit-Loads (CPU-Erratum). Über `kreisel_mul.h` (`k_mulsh` usw.) oder 32-bit rechnen.
  Der Build weist es zurück.
- Commits: Autor «Claude» bzw. du selbst. Lizenz MPL-2.0 (Kiesel: MIT).

## 5. Was in den letzten Tagen dazukam (alles auf main)

**Aufnahme (Companion)**
- FM-1 als USB Audio Class 2.0 (Clock Source 44,1 kHz). Die echte Taktrate des FM-1 ist 44'117,6 Hz.
- Einstellung **USB audio: Standard / Companion** (FM-1: HOME halten → System; Konsole `usbaudio companion|standard`).
- Companion-Modus: ein Vendor-Interface (Klasse 0xFF) mit **Bulk**-Endpoint EP4 IN, 64-Byte-Pakete à 16 Frames, aus dem
  10-kHz-Timer bedient (`ub_service` in `third_party/felucca-bsp/chip/usb.c`). Der Companion liest es per WebUSB `transferIn`
  (`web/companion/usbrec.js`). Isochron hat Chrome auf Android abstürzen lassen. Bulk läuft beim Benutzer «perfekt».
- Erklärung im Companion (Tab 3, «How recording works»), in `docs/HELP.md` und im Handbuch.

**WebUSB-Landing-Page:** Die Firmware meldet `https://marcvannuffel.github.io/MuckeFM/companion/` (BOS + GET_URL). Desktop-Chrome
soll beim Einstecken einen Hinweis zeigen (unter Windows nie gesehen). Android-Chrome hat diese Funktion nicht. Abschalten: `MUCKEFM_WEBUSB_URL= tools/build-fm1.sh`.
**Noch nicht am echten Gerät bestätigt.**

**Effekte**
- FX-Pool 80 KB (`platforms/targets/fm1.toml`). Seit heute Abend ist auch das Budget in `fm1_main.c` (KDeviceCaps.ram) =
  `K_FX_POOL_BYTES`. Vorher stand es auf 40 KB, und Reverb, Delay und sogar KANAL als Track-Insert bekamen «NO ROOM».
  **Am Gerät prüfen.**
- Platz (FM-1): die Busse ~35 KB (Delay 24, Room 10,5). Insert-Delay 24 KB, Insert-Room 10,5, Pitch 8, der Rest unter 2.
- Gemessene Kosten pro Block (725 µs) in `kreisel_fx.c` `cost_us`. Budget pro Spur 120 µs. Dazu die Gesamtgrenze für Inserts (`K_FX_INSERT_COST`, unten).
- Live FX: Rechenzeit 15–38 µs je Effekt. Knackser beim Ein- und Ausschalten behoben (Rampen pro Sample, Filter starten auf dem
  Eingangspegel) – `src/kreisel_live_dsp.c`.

**Weiteres**
- 27 Genre-Presets (Stier, Mutter, Mops, Nebel).
- Tipps pro Seite (Einstellungen → Display → Tips; seit 0.8.5 ab Werk aus; keine Fusszeile mehr: mit Tips On zeigen die Seiten ihre Tasten als kurzen Status über dem Knopfband, z. B. FX «ALGORITHM picks the effect»).
- Die LFO-Seite zeigt die echte Kurve; Scope-Fenster als Einstellung.
- Zehn Demo-Songs (`tools/demo/`, `lane()` in `demo_common.h` setzt Kiesel-Lanes): Licht, Rost, Brecher, Spirale, Beton (vierte Fassung), Nachtzug (dritte), Mucke Acid (zweite), Vier Mütter (zweite), Keller (dritte) und Rauch (27.12.; im Installer angeboten, nicht vorausgewählt; nicht in der App im Browser).
- Die App im Browser (`app/`, die Play-Taste auf dem Firmware Hub) hat oben acht Demo-Songs (ohne Keller und Rauch) als Knöpfe, unten die Links zu Installer, Companion und MCP; Prüfung `tools/check/webapp_songs.sh`.
- Navigation oben in Companion, Archiv und Installer (Website, Installer, Companion, Archiv, Cheatsheet, GitHub).

## 6. Offen / nächste Schritte

0. **Last am echten FM-1, Stand 16.12.2026 (Testimage `MUCKEFM_AUDIO_PROF=1`, `tools/device/scenes.sh`).** Der Emulator zeigt im normalen Lauf keine
   Überlast: jeder neue Song muss ans Gerät.
   - BETON blieb in Szene 7/8 hängen: über 90 % der Zeit, eine Stimme half nicht (Mono-Instrumente), der alte Lastwächter stellte den Ton 2 s
     ab, und weil der Takt am Ton hängt, begann dieselbe Stelle neu. Jetzt `kreisel_guard.h`: ab 95 % stufenweise sparen (Stimmen bis 3,
     Busse, zweite Inserts, dann erst 2, 1 Stimme und alle Inserts), Ton aus nur als letzte Stufe. `stat`: `vcap`, `lean`, `audio_offs`.
   - **Gelöst: der meistbenutzte Klang-Code läuft aus dem RAM** (36 Funktionen, 14 KB, Liste `platforms/fm1hw/hot.txt`). Aus dem Flash kostet jede
     64-Byte-Zeile, die nicht im Cache (32 KB für beide Kerne) liegt, rund 1,2 µs. Fehlgriffe pro Block in BETON: 194 → 70, auch die Instrumente
     treffen öfter, obwohl ihr Code im Flash bleibt. Am FM-1, dichteste Szene: BETON 5,47 ms ausgedünnt → 5,01 ms voll (Halbblock 5,8 ms,
     Wächter ab 95 %); ROST 5,03, SPIRALE 4,85, LICHT 4,66, BRECHER 4,57, MUCKE ACID 4,40, NACHTZUG 4,23, VIER MÜTTER 3,63 ms. Alle mit 6 Stimmen,
     Hall und allen Inserts (`vcap=6 lean=0`), vorher nur Nachtzug.
   - `tools/fm1_hot.py` setzt an jeden Aufruf über die Grenze Flash ↔ RAM (zu weit für 23 Bit) ein Sprungstück, direkt in den Objektdateien; die
     Befehle bleiben die des Compilers. Nicht über Assembler-Text gehen: clang übersetzt seine eigene Ausgabe anders. `MUCKEFM_HOT=0` schaltet es ab.
   - `tools/profile/profile.sh SONG SZENE` zeigt im Emulator (gemessene Takte, Cache-Modell) Zeit und Fehlgriffe pro Funktion.
   - Reserve, falls es wieder eng wird: die Rechenkerne der Instrumente (zusammen rund 21 KB) ebenfalls ins RAM; dafür müssten die Plugins ihren
     heissen Teil kennzeichnen. Frei sind im Codefenster noch 6 KB, am RAM-Ende 18 KB.
1. **Am echten FM-1 geprüft (14.12., Firmware 414e3df, Song BETON, `fm1_diag`, je 15 s Spitze pro Halbblock 5,8 ms, Lastwächter ab 5,22 ms):**
   - Track-Inserts Reverb, Delay und KANAL bekommen Platz (2 Reverb + Delay + 4× KANAL liefen alle).
   - **Die CPU ist das Problem, nicht der Platz.** BETON ohne Inserts 5,09 ms (98 %); 4× KANAL 5,36 (Stimmen auf 3); 1 Delay
     5,25; 1 Reverb 5,46 (eine Stimme pro Spur); 2 Reverb + Delay + 4× KANAL 7,07 ms und 8 Aussetzer.
   - Aufteilung: Grundlast ohne Noten und Inserts 1,12 ms, 4× KANAL auch bei Stille +0,39 (KANAL ist ein Plugin und schläft
     nie), Mutter +1,32, Mops +1,16, Nebel +1,09, Stier +0,81. Busse und eingebaute Inserts schlafen schon bei Stille.
   - `cost_us` in `kreisel_fx.c` stimmt mit dem Gerät (Reverb 0,42 geschätzt / 0,37 gemessen pro Halbblock, Delay 0,18 / 0,16),
     aber 120 µs pro Spur erlauben zusammen bis 3,8 ms. Darum gibt es jetzt eine **Gesamtgrenze für Inserts**
     (`K_FX_INSERT_COST` in `platforms/targets/fm1.toml`, FM-1 seit 0.8.5 104 µs pro Block, vorher 120; was nicht mehr passt, zeigt «NO CPU»; Platzierung nach Spur und Slot wie in 0.7.0). Ein KANAL in Ruhe zählt 4 µs, gedreht 14: in einem neuen Song passen Reverb + Filter + Distortion (101), ein zweiter Reverb-Raum zeigt NO CPU, ein KANAL-Band daneben gedreht kann für diesen KANAL NO CPU zeigen (zurück auf 50: er kommt wieder).
   - **`-O2` statt `-Os` geprüft und verworfen:** am Gerät langsamer (ganzer Song 5,71 ms mit Aussetzern). Der Code läuft aus dem
     Flash; grösserer Code heisst mehr Cache-Fehlgriffe. Bleibt `-Os`.
   - **Takt:** Der M-VAVE-Bootloader stellt 360 MHz ein (PLL1 540 × 2/3), m-bootloader 1.2 320 MHz (PLL0 480 × 2/3). Der Chip ist
     für 320 MHz spezifiziert (AC7911B-Datenblatt: DC–320 MHz). Ein Kern allein bei 320 MHz reicht für BETON nicht (6,5 ms, Aussetzer).
   - **Zweiter Kern** (BSP `fm1_cpu1.h`, aus Melodee): bei 360 MHz stürzte das Testimage ab, bei 320 MHz lief er über eine Million
     Audio-Blöcke ohne Fehllesung oder Fehler.
2. **Zwei Kerne sind der Standard (`MUCKEFM_DUAL=1`, fune 0079–0082), veröffentlicht am 14.12. abends.**
   - Jede Spur rechnet in eigene Puffer (`render_tracks`), dann wird gemischt. Die Busse (Hall, Delay) laufen einen Block
     hinter den Sends (0,7 ms, nur der Send-Anteil), also parallel zu den Spuren. Kern 1 nimmt die Busse und die Spuren, die
     `k_audio_par_pick` nach den gemessenen Kosten wählt. Klang auf einem und zwei Kernen bit-gleich (`tests/par_test.c`).
   - Startet Kern 1 nicht oder steigt er aus (`c1_gave`), rechnet Kern 0 alles und der Takt geht zurück auf 360 MHz.
   - Gemessen (µs pro 32-Frame-Block, Budget 725; Testimage mit Zeitmarken): BETON 538 → **461**, Spitze 5,02 → 4,48 ms;
     NACHTZUG 532 → **486**, Spitze 5,78 → 5,39 ms, behält jetzt 6 statt 1 Stimme pro Spur; keine Aussetzer; Bildschirm
     69 → 44 ms pro Bild. Davor (1 Kern, 360 MHz): BETON 5,09 ms Spitze.
   - **Vor dem Veröffentlichen:** das Release-Image (ohne Zeitmarken) länger am Gerät spielen (`c1_gave` 0, `audio_offs` 0),
     TRS-MIDI-Eingang bei 320 MHz prüfen (der UART läuft am 48-MHz-PLL, sollte gleich sein), USB-Audio-Aufnahme prüfen.
   - Dauertest Release-Kandidat (14.12., ohne Zeitmarken), je 3 min: BETON Spitze 4,49–4,53 ms, NACHTZUG 5,22–5,41 ms;
     Stimmen 6, keine Aussetzer, `c1_gave` 0, keine Fehler, 540'000 Blöcke auf Kern 1, Stack 1,5 KB.
   - USB-Aufnahme (Standard, Windows, Companion Tab 3) mit dem Kandidaten: sauber, 0 underruns/overruns/missed.
     **Noch offen: TRS-MIDI-Eingang** (braucht ein MIDI-Gerät am TRS-Eingang).
   - Behoben (Companion 18): Steht das FM-1 auf *USB audio: Companion*, zeigt der Companion auch auf dem Computer «Back to
     Standard» (vorher nur auf dem Handy; dann sah Windows keine Soundkarte und es ging nur am FM-1 zurück).
3. **Erledigt 14.12. (fune 0083–0085), am Gerät noch nicht ausprobiert:** Step-Griffe auf jeder Seite gleich (Loslassen schaltet,
   halten + späterer Step = Länge, zweimal = Kopie), Step lange halten = Step-Menü (K1 Bedingung, K2 Velocity, K3 Länge,
   K4 Ratchet; SAVE/HOME/Step-Taste schliesst); Solo auf GLO + schwarz 6–9; harte Kicks und Genre-Presets (Mutter 11, Stier 6,
   Mops 5, Nebel 5); Kiesel 5 mit abgedunkeltem PIT (`K_NOMOD_PITCH`).
   **Plugins (fune 0086):** 16 Plätze statt 8, 4 KB Plugin-RAM statt 2 (Kiesel allein 1 KB). Vorher fand eine neue Version keinen
   Platz neben der laufenden alten, und der Installer brauchte pro Instrument einen Neustart (beim Benutzer am Handy hängengeblieben).
   Jetzt: alles prüfen, Nötiges installieren, am Schluss ein Neustart; ältere Versionen löscht der nächste Besuch. Gegen ein
   Modell geprüft; am 14.12. abends beim Benutzer (Android) bestätigt: Firmware und alle Instrumente in einem Durchgang.
   **Wunsch des Benutzers:** im SAVE-Menü eines leeren Song-Slots zusätzlich *New* (leerer Song, gleich in diesen Slot).
   Heute geht das nur über Einstellungen → System → *Clear all* (leert nur den geladenen Song) und dann Save.
   - Die MCP-Bridge über den Companion bricht ab, wenn ein Installer-Tab offen ist (er fordert das FM-1 für sich an).
   - Die Desktop-Erweiterung erreicht das FM-1 unter Windows nicht direkt über das Kabel («GetOverlappedResult: Invalid handle»
     in `mcp/src/fm1.js`). Zwei Versuche liegen uncommittet im Arbeitsverzeichnis; über den Companion geht es.
1. **Noch am Gerät prüfen:**
   - Der Chrome-Hinweis beim Einstecken (Desktop).
   - Live FX ohne Knackser, die neuen Demo-Songs anhören.
2. Wenn ein Delay pro Spur zu wenig ist: Insert-Delay kürzer machen (`PD_DLY_MAX_SAMPLES` in `fm1.toml`, zurzeit 12000 = 0,54 s
   bei halber Rate). 6000 halbiert den Platz auf 12 KB, dann passen zwei. RAM: .data+.bss 410 von 442 KB.
3. Am echten FM-1 zu testen: 0.4.0 bis 0.5.4 (Step halten, Länge im Menü, SPD, die neuen Demo-Songs).
4. Vorgemerkt: Nachfrage vor dem Überschreiben eines belegten Platzes; Transponieren pro Szene;
   Attack/Release und LFO auf den Lichtern; mehr Step-Extras; Live-FX aufnehmen; Tape.

## 7. Mit dem Gerät arbeiten (Konsole)

Die Konsole läuft über USB-Seriell (CDC, die Baudrate ist egal). Am Computer: Chrome → Companion → Connect, oder ein serielles Terminal (Zeilenende CR).
Der MCP-Server spricht dieselbe Konsole (`mcp/README.md`). Auf diesem Computer läuft er in Docker (kein Node auf dem Host):
eingetragen in `.mcp.json` (lokal, nicht in git), erreicht das FM-1 über den Companion (Tab 6, «Let Claude use the FM-1»).
CPU-Last und Zähler liest das Werkzeug `fm1_diag` (`stat`, `uac`, `usb`, … ; `measure_s` setzt vorher mit `prof` zurück).
Befehle (`help`): `stat page track play key knob btn note save load slots slotget slotdata slotput songget seqput seqload act ev
ping link songinfo songclear plugs plugput plugdata plugend plugoff plugon plugerase ledx prof usb crash memr uboot`, dazu
`ver`, `uac` (USB-Audio-Zähler), `usbaudio`, `live on|off` (Live-Modus) und `cue` (Aufträge im Takt: `cue add WHEN N BARS CHANGE ; CHANGE …`, `cue list`, `cue clear [G]`; Grammatik in `fm1_console.c` und `kreisel_cue.h`, MCP-Werkzeuge `fm1_cue`, `fm1_cues`, `fm1_live`).
