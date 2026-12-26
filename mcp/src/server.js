#!/usr/bin/env node
// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// MuckeFM's MCP server: an assistant reads and changes what the FM-1 plays (songs, sounds, drum lanes, scenes, slots, the MIDI
// clock), keeps your own setups as templates on this computer, backs the songs up and installs the instruments. Over the FM-1's
// USB serial console (src/fm1.js); every song change goes through Fune's own core (src/song.js), so the FM-1 loads what it gets.
//   node src/server.js          (stdio; Claude Desktop / Claude Code start it: README.md)
import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { StdioServerTransport } from "@modelcontextprotocol/sdk/server/stdio.js";
import { z } from "zod";
import { mkdirSync, readFileSync, writeFileSync, readdirSync, existsSync, realpathSync } from "node:fs";
import { homedir } from "node:os";
import { join, basename, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import * as S from "./song.js";
import { FM1 } from "./fm1.js";
import { Bridge } from "./bridge.js";
import * as H from "./help.js";
import * as C from "./cues.js";
import { installAll } from "./install_pass.js";

export const SITE = process.env.MUCKEFM_SITE || "https://marcvannuffel.github.io/MuckeFM/";
export const INSTRUMENTS = [["Mutter", "dfam"], ["Stier", "taurus"], ["Kiesel", "plaits"], ["Mops", "mops"], ["Nebel", "nebel"]];
const home = () => process.env.MUCKEFM_HOME || join(homedir(), "MuckeFM");
const dir = (d) => { const p = join(home(), d); mkdirSync(p, { recursive: true }); return p; };
const safe = (n) => String(n).trim().replace(/[^\w .-]/g, "-").replace(/^[.\s]+/, "").slice(0, 60) || "song";
const stamp = () => new Date().toISOString().slice(0, 16).replace(/[T:]/g, "-");

const track = z.number().int().min(1).max(4).describe("track 1..4");
const pattern = z.enum(["A", "B", "C", "D", "E", "F", "G", "H"]).describe("pattern A..H");
const slot = z.number().int().min(1).max(6).describe("song slot 1..6");
const source = z.union([z.literal("current"), slot]).default("current").describe('"current" (what the FM-1 has in memory now, unsaved changes too) or a song slot 1..6');

const CHANGE = z.discriminatedUnion("op", [
  z.object({ op: z.literal("tempo"), bpm: z.number().int().min(40).max(240).optional(), swing: z.number().int().min(0).max(100).optional() }),
  z.object({ op: z.literal("name"), name: z.string().describe("the song's name: A-Z 0-9 space - . , 10 at most") }),
  z.object({ op: z.literal("engine"), track, engine: z.string().describe("an engine's name from fm1_instruments (Kiesel, Stier, Mutter, Mops, Nebel, or one of Fune's)") }),
  z.object({ op: z.literal("preset"), track, preset: z.string().describe("a factory preset of the track's engine, by name (a part of it will do)") }),
  z.object({ op: z.literal("set"), track, page: z.enum(S.PAGES), label: z.string().describe("the value's card name as fm1_get_sound lists it (CUT, EMPH, LEVEL, FX1 ...)"),
    value: z.union([z.number(), z.string()]).describe("a number in its range, or one of its names (Saw, DLY, On ...)"),
    lane: z.union([z.number(), z.string()]).optional().describe("a drum track's lane (BD, SD, CH ... or 1..8): its own sound values, and on page edit its way out: FX (1+2, 2, Dry), BUS1, BUS2") }),
  z.object({ op: z.literal("track_name"), track, name: z.string() }),
  z.object({ op: z.literal("notes"), track, pattern, replace: z.boolean().default(true),
    notes: z.array(z.object({ step: z.number().int().min(1).max(16), note: z.union([z.string(), z.number()]).describe('"C3", "F#2", or MIDI (C4 = 60)'),
      len: z.number().int().min(1).max(16).default(1).describe("steps; over the pattern's end it goes on from its start"), vel: z.number().int().min(1).max(127).default(100) })) }),
  z.object({ op: z.literal("drums"), track, pattern, replace: z.boolean().default(true),
    lanes: z.record(z.string()).describe('lane name (or 1..8) to 16 characters, one a step: "x" a hit, "X" accented, "o" soft, "." none. E.g. {"BD":"X...x...X...x..."}') }),
  z.object({ op: z.literal("clear"), track, pattern }),
  z.object({ op: z.literal("length"), track, steps: z.number().int().min(1).max(16) }),
  z.object({ op: z.literal("scene"), scene: z.number().int().min(1).max(16), cells: z.string().nullable().describe('four characters, one a track: A-H its pattern, "-" a rest ("AAB-"); null frees the scene') }),
  z.object({ op: z.literal("chain"), loop: z.boolean().default(true), entries: z.array(z.object({ scene: z.number().int().min(1).max(16), bars: z.number().int().min(1).max(16) })).max(64) }),
  z.object({ op: z.literal("start_pattern"), track, pattern }),
]);

function apply(song, changes) {
  changes.forEach((c, i) => {
    try {
      switch (c.op) {
        case "tempo": song.setTempo(c.bpm, c.swing); break;
        case "name": song.setName(c.name); break;
        case "engine": song.setEngine(c.track, c.engine); break;
        case "preset": song.setPreset(c.track, c.preset); break;
        case "set": song.set(c.track, c.page, c.label, c.value, c.lane); break;
        case "track_name": song.setTrackName(c.track, c.name); break;
        case "notes": song.notes(c.track, c.pattern, c.notes, c.replace); break;
        case "drums": song.lanes(c.track, c.pattern, c.lanes, c.replace); break;
        case "clear": song.clear(c.track, c.pattern); break;
        case "length": song.setLength(c.track, c.steps); break;
        case "scene": song.scene(c.scene, c.cells); break;
        case "chain": song.chain(c.entries, c.loop); break;
        case "start_pattern": song.startPattern(c.track, c.pattern); break;
      }
    } catch (e) { throw Object.assign(new Error(`change ${i + 1} (${c.op}): ${e.message}`), { user: true }); }
  });
}
function summary(d) {
  return `${d.name || "(no name)"} – ${d.bpm} BPM, swing ${d.swing}\n` +
    d.tracks.map((t) => `  ${t.track}: ${t.engine}${t.preset ? ` "${t.preset}"` : ""}${t.drum ? " (drums)" : ""}, ${t.length} steps${t.missing === "none" ? ", Empty (no instrument yet: ALGORITHM or fm1_edit_song picks one)" : t.missing ? `, MISSING instrument ${t.missing}` : ""}`).join("\n") +
    (d.scenes.length ? `\n  scenes: ${d.scenes.map((s) => `${s.scene}=${s.tracks}`).join(" ")}` : "") +
    (d.chain.length ? `\n  chain: ${d.chain.map((c) => `${c.scene}×${c.bars}`).join(" ")}${d.chain_loop ? " (loops)" : ""}` : "");
}
const text = (t) => ({ content: [{ type: "text", text: typeof t === "string" ? t : JSON.stringify(t, null, 1) }] });
const fail = (e) => ({ isError: true, content: [{ type: "text", text: e.user ? e.message : `Error: ${e.message}` }] });
const tool = (fn) => async (a) => { try { return await fn(a); } catch (e) { return fail(e); } };

export function makeServer(fm1 = new FM1()) {
  const server = new McpServer({ name: "muckefm", version: "0.1.0" }, {
    instructions: "Controls an M-VAVE FM-1 running the MuckeFM firmware over USB. A song has 4 tracks, each plays one engine (instrument) " +
      "with 8 patterns A-H of 16 steps (or fewer: length), at its own speed (set page scale, label SPD: 1x, 1/2, 1/4, 1/8; at 1/4 a pattern lasts four bars). Drum tracks (Kiesel, Drum) play lanes (BD, SD, CH, ...), the others notes (C4 = 60). " +
      "Scenes say which pattern each track plays; the chain plays scenes for some bars. Read before you change: fm1_read_song, fm1_get_sound. " +
      "fm1_edit_song changes what the FM-1 plays now; it is kept only when saved to a slot (save_to). Never overwrite a used slot unless the user said so. " +
      "MuckeFM's own instruments: Mutter (DFAM-style drum voice), Stier (bass), Kiesel (drum kit), Mops (mono synth, the ladder filter), Nebel (pads). " +
      "For any question about using the FM-1 with MuckeFM (keys, combinations, pages, installing, recording, the Companion, the Archiv, MIDI, versions) " +
      "call fm1_help first and answer from it, in the user's language; do not guess controls from other firmwares or from Fune's computer version. " +
      "Before you write or rework a song, beat, bass line or arrangement, call fm1_style with the genre: tempos, drum lanes ready to use, bass, chords, sounds, form, mix.",
  });

  server.registerTool("fm1_help", { title: "How do I …? (MuckeFM's docs)", description: "Answers from MuckeFM's own documentation (help, cheatsheet, manual, instruments, versions): the sections that match the question. Without a question: what the page the FM-1 shows now does. Use it for every how-to question.",
    inputSchema: { question: z.string().optional().describe("the user's question or its key words (German or English)") } },
    tool(async ({ question }) => {
      const fmt = (ss) => ss.map((x) => `### ${x.title}  (${H.DOCS[x.doc] || x.doc})\n${x.text.length > 2500 ? x.text.slice(0, 2500) + " …" : x.text}`).join("\n\n");
      if (question && question.trim()) {
        const ss = H.search(question);
        return text(ss.length ? fmt(ss) : "Nothing in MuckeFM's docs matches. Say so rather than guess; the docs: " + Object.values(H.DOCS).join(", ") + ".");
      }
      let st;
      try { st = await fm1.status(); } catch (e) { return text("No question, and the FM-1 is not connected (" + e.message + "). Ask a question, e.g. \"how do I solo a track\"."); }
      const a = H.aboutPage(st);
      return text(`The FM-1 shows: ${a.page} (track ${st.track}${st.song ? `, song ${st.song}` : ""}).\n\n` + fmt(a.sections));
    }));
  server.registerTool("fm1_style", { title: "How a style is made", description: "MuckeFM's guide to making music on the FM-1: how to build a song (drums, bass, harmony, form, mix) and, for a genre, its tempos, swing, scale, drum lanes as fm1_edit_song takes them, bass and chord steps, fitting factory presets, sends. Call it before writing or reworking a song, a beat or an arrangement. Without a style: the general part and the list. Needs no FM-1.",
    inputSchema: { style: z.string().optional().describe("a genre or one of its ways, in the user's words: techno, acid, DnB, liquid, prog, goa, psytrance, dub techno, one drop, jungle, ambient, balearic, trip hop ...") } },
    tool(async ({ style }) => {
      const g = H.style(style);
      if (g.genre) return text(`${g.genre.text}\n\n${g.base}`);
      return text(`${style && style.trim() ? `No style "${style}" in the guide: take the nearest of these, or build it from the general part and say so.\n` : ""}Styles: ${g.list}.\n\n${g.base}`);
    }));
  for (const [name, title] of Object.entries(H.DOCS))
    server.registerResource(name.replace(".md", ""), `muckefm://docs/${name}`, { title, mimeType: "text/markdown" }, async (uri) => ({ contents: [{ uri: uri.href, text: H.docText(name) }] }));

  server.registerTool("fm1_status", { title: "FM-1 status", description: "Is the FM-1 connected; its firmware, what it plays (song, slot, playing, tempo), the page and track in hand, live mode.", inputSchema: {} },
    tool(async () => text(await fm1.status())));

  server.registerTool("fm1_instruments", { title: "Instruments", description: "The engines a song can use (Fune's built-in ones and MuckeFM's five, with a drum kit's lane names), and which MuckeFM instruments are installed on the FM-1.", inputSchema: {} },
    tool(async () => {
      const eng = await S.engines();
      let installed = null, latest = null;
      try { installed = (await fm1.instruments()).plugs.map((p) => ({ uid: p.uid, version: p.v, state: p.state, name: p.name })); } catch (e) { installed = `not read: ${e.message}`; }
      try { latest = await (await fetch(new URL("plugins/versions.json", SITE))).json(); } catch (_) {}
      const muckefm = latest && Array.isArray(installed) ? latest.map((l) => {   // (each of ours: on the FM-1 at which version, and the website's)
        const mine = installed.filter((p) => p.uid === l.uid).sort((a, b) => b.version - a.version)[0];
        return { name: l.name, latest: l.version, on_fm1: mine ? mine.version : null, status: !mine ? "not installed" : mine.version < l.version ? "update available (fm1_install_instruments)" : mine.state === "off" || mine.state === "bad" ? mine.state : "up to date" };
      }) : undefined;
      return text({ muckefm_instruments: muckefm, engines: eng.map((e) => ({ name: e.name, uid: e.uid, drum: e.drum, muckefm: e.muckefm, ...(e.lanes ? { lanes: e.lanes } : {}) })), installed_on_fm1: installed });
    }));

  const readBytes = async (src) => (src === "current" ? fm1.readCurrent() : fm1.readSlot(src));
  server.registerTool("fm1_read_song", { title: "Read a song", description: "A song from the FM-1: its name, tempo, the tracks' engines and lengths, the scenes and the chain; with patterns: every pattern's notes or drum lanes.",
    inputSchema: { source, patterns: z.boolean().default(false).describe("include every pattern's notes and lanes") } },
    tool(async ({ source, patterns }) => { const s = await S.open(await readBytes(source)); const d = s.describe(patterns); return text(patterns ? d : summary(d)); }));

  server.registerTool("fm1_get_sound", { title: "A track's values", description: "The values of one page of a track (sound, edit, env1, env2, lfo, arp, scale, fx, mixer, clock; bus1 the reverb, bus2 the delay, the song's): each card name, value, range and names. Use these names with fm1_edit_song's set.",
    inputSchema: { track, page: z.enum(S.PAGES), lane: z.union([z.number(), z.string()]).optional().describe("a drum track's lane (BD, SD ...): its sound"), source } },
    tool(async ({ track, page, lane, source }) => text((await S.open(await readBytes(source))).params(track, page, lane))));

  async function deliver(song, save_to, overwrite, startedFrom) {
    if (await C.holding(fm1)) throw Object.assign(new Error("A cue holds values on the FM-1 for some bars: sending the song now would keep them for good. Wait for them to go back, or fm1_cues clear (it puts them back), then again."), { user: true });
    const bytes = song.bytes(), out = [];
    await fm1.writeCurrent(bytes);
    out.push("Loaded into the FM-1 (it plays the change now; not saved yet).");
    if (save_to) {
      const used = (await fm1.slots()).song[save_to - 1];
      if (used !== null && !overwrite && startedFrom !== save_to) throw Object.assign(new Error(`Slot ${save_to} holds "${used || "unnamed"}". Not saved: ask the user, then again with overwrite: true.`), { user: true });
      await fm1.save(save_to);
      out.push(`Saved to slot ${save_to}.`);
    }
    try {   // (an instrument the song uses that the FM-1 does not have: that track stays silent there)
      const eng = await S.engines(), have = (await fm1.instruments()).plugs.filter((p) => p.state === "live" || p.state === "older").map((p) => p.uid);
      const lack = [...new Set(song.describe().tracks.map((t) => eng.find((e) => e.name === t.engine)).filter((e) => e && e.muckefm && !have.includes(e.uid)).map((e) => e.name))];
      if (lack.length) out.push(`NOTE: not installed on this FM-1: ${lack.join(", ")} – those tracks stay silent until fm1_install_instruments (then restart the FM-1).`);
    } catch (_) {}
    return out.join(" ") + "\n" + summary(song.describe());
  }

  server.registerTool("fm1_edit_song", { title: "Change the song", description: "Changes to a song, in order (tempo, name, engine, a factory preset, set a value by its card name, notes, drum lanes, clear, length, scene, chain, start_pattern), then loaded into the FM-1. Starts from what the FM-1 has now (or a slot). save_to keeps it in a slot. Nothing changes when a change fails.",
    inputSchema: { changes: z.array(CHANGE).min(1), source, save_to: slot.optional(), overwrite: z.boolean().default(false).describe("save over a used slot (only when the user said so)") } },
    tool(async ({ changes, source, save_to, overwrite }) => {
      const song = await S.open(await readBytes(source));
      apply(song, changes);
      return text(await deliver(song, save_to, overwrite, source === "current" ? null : source));
    }));

  server.registerTool("fm1_new_song", { title: "A new song", description: "A new song from empty (or from a template), with the changes given, loaded into the FM-1; save_to keeps it in a slot.",
    inputSchema: { template: z.string().optional().describe("a template's name (fm1_templates)"), changes: z.array(CHANGE).default([]), save_to: slot.optional(), overwrite: z.boolean().default(false) } },
    tool(async ({ template, changes, save_to, overwrite }) => {
      const song = await S.open(template ? readTemplate(template) : null);
      apply(song, changes);
      return text(await deliver(song, save_to, overwrite, null));
    }));

  server.registerTool("fm1_slots", { title: "Song slots", description: "The six song slots and the 24 preset slots: their names (null empty).", inputSchema: {} },
    tool(async () => text(await fm1.slots())));
  server.registerTool("fm1_load_slot", { title: "Load a slot", description: "Load song slot N into the FM-1 (what it has now and did not save is gone).", inputSchema: { slot } },
    tool(async ({ slot }) => text(`${await fm1.load(slot)}\n${summary((await S.open(await fm1.readCurrent())).describe())}`)));
  server.registerTool("fm1_save_slot", { title: "Save to a slot", description: "Save what the FM-1 has now into song slot N. A used slot only with overwrite (ask the user first).", inputSchema: { slot, overwrite: z.boolean().default(false) } },
    tool(async ({ slot, overwrite }) => {
      if (await C.holding(fm1)) return fail({ user: true, message: "A cue holds values on the FM-1 for some bars: saving now would keep them in the song. Wait for them to go back (or stop: they go back at the stop), or fm1_cues clear, then save." });
      const used = (await fm1.slots()).song[slot - 1];
      if (used !== null && !overwrite) return fail({ user: true, message: `Slot ${slot} holds "${used || "unnamed"}". Ask the user; then again with overwrite: true.` });
      return text(await fm1.save(slot));
    }));
  // diagnosis: the console's read-only counters, never a command that changes the song or the device (prof only resets the measurement)
  server.registerTool("fm1_diag", { title: "Diagnosis (CPU, audio, USB)", description: "The FM-1's own counters, as its console gives them, each line also as key=value pairs. stat: the audio's load (audio_max_us of a 725 µs block, audio_over and audio_offs: the times it ran late or paused, vcap: the voices a track may take now) and the UI's. uac: USB audio (underruns, overruns, missed). usb: USB counters. inp: the key scan. crash: the last crash record. ver: the firmware. measure_s: first prof (resets the measurement), then that many seconds of playing, then the commands. Changes nothing on the FM-1.",
    inputSchema: { commands: z.array(z.enum(["stat", "uac", "usb", "inp", "crash", "ver"])).min(1).default(["stat", "uac"]),
      measure_s: z.number().int().min(1).max(60).optional().describe("reset the measurement (prof), wait this long, then read") } },
    tool(async ({ commands, measure_s }) => {
      const out = [];
      if (measure_s) {
        const r = await fm1.ask("prof", 2000);
        if (!r.startsWith("ok")) throw Object.assign(new Error(`prof: ${r}`), { user: true });
        await new Promise((ok) => setTimeout(ok, measure_s * 1000));
        out.push(`(measured over ${measure_s} s since prof)`);
      }
      for (const c of commands) {
        const r = await fm1.ask(c, 3000), kv = {};
        for (const m of r.matchAll(/(\w+(?:\([^)]*\))?)=(\S+)/g)) kv[m[1]] = /^-?\d+$/.test(m[2]) ? Number(m[2]) : m[2];
        out.push(Object.keys(kv).length ? `${c}: ${r}\n${JSON.stringify(kv)}` : `${c}: ${r}`);
      }
      return text(out.join("\n\n"));
    }));
  server.registerTool("fm1_play", { title: "Play or stop", description: "Start or stop the FM-1's sequencer.", inputSchema: { play: z.boolean() } },
    tool(async ({ play }) => text((await fm1.play(play)) ? "Playing." : "Stopped.")));

  const change = z.object({
    track: track.optional(), page: z.enum(Object.keys({ sound: 1, edit: 1, env1: 1, env2: 1, lfo: 1, arp: 1, scale: 1, fx: 1, mixer: 1, clock: 1 })).optional(),
    card: z.string().optional().describe("a card name on that page (fm1_get_sound lists them), with track, page and value"),
    value: z.union([z.number(), z.string()]).optional().describe('the new value: a number is the value itself (a negative one too); a string "+10" / "-10" is that much more / less than now; or a name of its list, on/off'),
    glide_bars: z.number().int().min(0).max(64).optional().describe("move there over this many bars instead of jumping"),
    mute: track.optional().describe("mute (or with on: false unmute) this track"), on: z.boolean().optional(),
    effect: z.enum(C.EFFECTS).optional().describe("a Live FX effect on (drop: the drums and bass out; stop: a tape stop; repeat, roll: stutters; echo, throw: echoes; sweep, low, high: filters; crush, gate, wide, duck, kick, half, fill)"),
    rate: z.enum(C.RATES).optional(), target: z.enum(C.TARGETS).optional(), depth: z.number().int().min(1).max(100).optional(),
    scene: z.number().int().min(1).max(16).optional().describe("launch this scene (it starts at the next bar)"),
    next_song: slot.optional().describe("load this song slot and play on"),
    play: z.boolean().optional().describe("play (true) or stop (false)"), live: z.boolean().optional().describe("the live mode on or off"),
  });
  server.registerTool("fm1_cue", { title: "Change the live song on the beat",
    description: "Changes the FM-1 makes itself at a musical moment, so they land on the beat although you answer seconds later. One call = one group: " +
      "every change of a sentence ('the bass duller, the drums harder, the pad wider') goes in one call and fires together. " +
      "when: 'bar' (bars_from_now 1 = the next bar), 'scene' (when the next scene begins, 'the next drop': only while the song's chain plays or a scene launch waits, else use 'bar'), " +
      "'end' (the chain's end, while the song plays: 'after the last bar', 'when the song is over'), 'now'. for_bars: put everything back after that many bars " +
      "('a drop for 2 bars', 'punch in for a bar'); 0 keeps it. glide_bars on a value: 'let the reverb ring out over 2 bars' (then a second call for 'then short'). " +
      "Read the song first (fm1_read_song, fm1_get_sound) to know which track is the bass or the drums and what the cards are called. A scene launch already waits for the next bar: send it with when 'now'.",
    inputSchema: { when: z.enum(["now", "bar", "scene", "end"]).default("bar"), bars_from_now: z.number().int().min(1).max(64).default(1),
      for_bars: z.number().int().min(0).max(64).default(0), changes: z.array(change).min(1).max(16) } },
    tool(async (a) => { const r = await C.addCue(fm1, a); return text(`Cue id ${r.id} waits on the FM-1 (${r.line.replace(/^cue add /, "")}).`); }));
  server.registerTool("fm1_cues", { title: "The waiting cues", description: "The cues waiting on the FM-1 (list), or take them away (clear: all, or the one with id; what already fired for some bars goes back at once).",
    inputSchema: { action: z.enum(["list", "clear"]), id: z.number().int().min(1).optional() } },
    tool(async ({ action, id }) => action === "list" ? text((await C.listCues(fm1)) || []) : text(`${await C.clearCues(fm1, id || 0)} change(s) taken away.`)));
  server.registerTool("fm1_live", { title: "Live mode", description: "The FM-1's live mode on or off (as HOME held + GLO).", inputSchema: { on: z.boolean() } },
    tool(async ({ on }) => { await C.live(fm1, on); return text(`Live mode ${on ? "on" : "off"}.`); }));

  server.registerTool("fm1_midi_clock", { title: "MIDI clock", description: "Where the song's tempo comes from: internal (the FM-1 leads and sends MIDI clock with start/stop), usb or trs (it follows that MIDI clock). Notes in: USB and TRS, to the track in hand or by channel; out: a channel a track, drums as General MIDI notes (fm1_midi_setup sets the channels). CC on the FM-1: 100 opens page N, 102 play/stop.",
    inputSchema: { clock: z.enum(["internal", "usb", "trs"]), save_to: slot.optional(), overwrite: z.boolean().default(false) } },
    tool(async ({ clock, save_to, overwrite }) => {
      const song = await S.open(await fm1.readCurrent());
      song.set(1, "clock", "CLK", { internal: "INT", usb: "USB", trs: "TRS" }[clock]);
      return text(await deliver(song, save_to, overwrite, null));
    }));

  // (MuckeFM 0.6.0) the MIDI channels: a setting of the FM-1 (Settings > MIDI), over its console's `midi`
  const parseMidi = (r) => {
    const m = /^midi notes=(\w+) in=([\d,]+) out=([\d,]+)/.exec(r || "");
    if (!m) throw Object.assign(new Error(`The FM-1 does not know the MIDI channels (its answer: ${String(r).trim()}). Update its firmware to MuckeFM 0.6.0 or later.`), { user: true });
    return { notes: m[1], in: m[2].split(",").map(Number), out: m[3].split(",").map(Number) };
  };
  const midiAsk = async (args) => parseMidi(await fm1.ask(("midi " + (args || "")).trim(), 3000));
  const midiArgs = (st) => [`notes ${st.notes === "channel" ? "channel" : "hand"}`, ...st.in.map((c, i) => `in ${i + 1} ${c}`), ...st.out.map((c, i) => `out ${i + 1} ${c || "off"}`)].join(" ");
  const midiText = (st) => `MIDI notes in: ${st.notes === "channel" ? "by channel" : "to the track in hand (every channel)"}\n` +
    st.in.map((c, i) => `  track ${i + 1}: ${st.notes === "channel" ? `hears channel ${c}, ` : ""}sends ${st.out[i] ? `on channel ${st.out[i]}` : "nothing (off)"}`).join("\n");
  const midiFile = (name) => join(dir("templates"), safe(name) + ".midi.json");

  server.registerTool("fm1_midi_setup", { title: "MIDI setup", description: "The FM-1's MIDI in one go: how notes come in (hand: every channel plays the track in hand; channel: each track hears its own channel, " +
      "so a computer can play all four), each track's channel in and out (out 0 or \"off\": it sends nothing), the clock, and each track's instrument and factory preset. " +
      "Without arguments: the setup as it is. save_as keeps it all (song and channels) as a template on this computer; fm1_templates use brings it back. " +
      "MIDI CC: each track takes the standard ones (1 the first macro, 5 glide, 7 level, 10 pan, 16-19 the macros, 71 resonance, 72 release, 73 attack, 74 cutoff, 75 decay, 76 LFO rate, 77 LFO to pitch, 91 send 1, 93 send 2) where its instrument has the value; " +
      "cc puts a CC of its own onto any value by its card name (fm1_get_sound lists them), up to eight a track, before the standard ones; the result lists what each CC does. " +
      "Channels are a setting of the FM-1 (they stay when another song is loaded); instruments, presets, the clock and the own CCs belong to the song (save_to keeps them in a slot).",
    inputSchema: {
      notes_in: z.enum(["hand", "channel"]).optional(),
      clock: z.enum(["internal", "usb", "trs"]).optional(),
      tracks: z.array(z.object({ track, in_channel: z.number().int().min(1).max(16).optional(),
        out_channel: z.union([z.number().int().min(0).max(16), z.literal("off")]).optional().describe('1..16, or 0 / "off": nothing sent'),
        instrument: z.string().optional().describe("an engine's name (fm1_instruments): Mutter, Stier, Kiesel, Mops, Nebel, or one of Fune's"),
        preset: z.string().optional().describe("a factory preset of the track's instrument, by name (a part of it will do) or number"),
        cc: z.array(z.object({ cc: z.number().int().min(1).max(127), value: z.string().nullable().describe("the card name (CUT, EMPH, LEVEL, SEND1 ...); null takes this CC of its own away"),
          page: z.enum(S.PAGES).optional().describe("where the value is; left out: the instrument's own (sound, edit)") })).max(8).optional() })).max(4).optional(),
      save_as: z.string().optional().describe("keep the whole setup as a template of this name (on this computer)"),
      save_to: slot.optional(), overwrite: z.boolean().default(false) } },
    tool(async ({ notes_in, clock, tracks = [], save_as, save_to, overwrite }) => {
      const out = [];
      const songChange = clock || tracks.some((t) => t.instrument || t.preset || (t.cc && t.cc.length));
      let song = null;
      if (songChange || save_as) song = await S.open(await fm1.readCurrent());
      if (songChange) {
        if (clock) song.set(1, "clock", "CLK", { internal: "INT", usb: "USB", trs: "TRS" }[clock]);
        for (const t of tracks) {
          try {
            if (t.instrument) song.setEngine(t.track, t.instrument);
            if (t.preset) out.push(`track ${t.track}: preset ${song.setPreset(t.track, t.preset)}`);
            for (const c of t.cc || []) song.setCC(t.track, c.cc, c.page, c.value);
          } catch (e) { throw Object.assign(new Error(`track ${t.track}: ${e.message}`), { user: true }); }
        }
        out.push(await deliver(song, save_to, overwrite, null));
      }
      const args = [notes_in ? `notes ${notes_in}` : "", ...tracks.flatMap((t) => [t.in_channel ? `in ${t.track} ${t.in_channel}` : "",
        t.out_channel !== undefined ? `out ${t.track} ${t.out_channel === "off" || t.out_channel === 0 ? "off" : t.out_channel}` : ""])].filter(Boolean).join(" ");
      const st = await midiAsk(args);
      out.push(midiText(st));
      if (!song) song = await S.open(await fm1.readCurrent());
      out.push("MIDI CC, each track (* its own):\n" + [1, 2, 3, 4].map((t) => `  track ${t}: ` + song.ccMap(t).map((c) => `${c.cc} ${c.label}${c.own ? "*" : ""}`).join(", ")).join("\n"));
      if (!songChange) out.push(summary(song.describe()));
      if (save_as) {
        const p = join(dir("templates"), safe(save_as) + ".krs");
        writeFileSync(p, song.bytes()); writeFileSync(midiFile(save_as), JSON.stringify(st, null, 1));
        out.push(`Kept as template "${safe(save_as)}" with its MIDI channels (${p}).`);
      }
      return text(out.join("\n"));
    }));

  function readTemplate(name) {
    const p = join(dir("templates"), safe(name) + ".krs");
    if (!existsSync(p)) throw Object.assign(new Error(`No template "${name}" (there: ${listTemplates().join(", ") || "none"})`), { user: true });
    return new Uint8Array(readFileSync(p));
  }
  const listTemplates = () => readdirSync(dir("templates")).filter((f) => f.endsWith(".krs")).map((f) => f.slice(0, -4));
  server.registerTool("fm1_templates", { title: "Your templates", description: `Your own setups kept on this computer (${join("~", "MuckeFM", "templates")}): list them, keep what the FM-1 has (or a slot) as one, or put one on the FM-1. A template keeps the FM-1's MIDI channels too (firmware 0.6.0 on), and use sets them again.`,
    inputSchema: { action: z.enum(["list", "keep", "use", "show"]), name: z.string().optional(), source, save_to: slot.optional(), overwrite: z.boolean().default(false) } },
    tool(async ({ action, name, source, save_to, overwrite }) => {
      if (action === "list") return text(listTemplates().length ? listTemplates() : "No templates yet: keep one with action keep.");
      if (!name) return fail({ user: true, message: "a name, please" });
      if (action === "keep") {
        const bytes = await readBytes(source); await S.open(bytes);
        const p = join(dir("templates"), safe(name) + ".krs"); writeFileSync(p, bytes);
        let midi = "";
        try { writeFileSync(midiFile(name), JSON.stringify(await midiAsk(""), null, 1)); midi = " with its MIDI channels"; } catch (_) {}   // (an older firmware: the song alone)
        return text(`Kept as template "${safe(name)}"${midi} (${p}).`);
      }
      const song = await S.open(readTemplate(name));
      const midi = existsSync(midiFile(name)) ? JSON.parse(readFileSync(midiFile(name), "utf8")) : null;
      if (action === "show") return text(summary(song.describe()) + (midi ? "\n" + midiText(midi) : ""));
      const done = await deliver(song, save_to, overwrite, null);
      return text(midi ? done + "\n" + midiText(await midiAsk(midiArgs(midi))) : done);
    }));

  server.registerTool("fm1_backup", { title: "Back up the songs", description: `Every song slot of the FM-1 as files on this computer (${join("~", "MuckeFM", "backups")}/<date>/).`, inputSchema: {} },
    tool(async () => {
      const sl = await fm1.slots(), out = join(dir("backups"), stamp());
      mkdirSync(out, { recursive: true });
      const done = [];
      for (let n = 1; n <= 6; n++) if (sl.song[n - 1] !== null) { const b = await fm1.readSlot(n); const f = `song${n}-${safe(sl.song[n - 1] || "unnamed")}.krs`; writeFileSync(join(out, f), b); done.push(f); }
      return text(done.length ? `${done.length} songs in ${out}:\n${done.join("\n")}` : "No songs in the slots.");
    }));

  server.registerTool("fm1_song_file", { title: "A song file", description: "Bring a song file (.krs / .fune) from this computer onto the FM-1 (loaded, or into a slot), or write what the FM-1 has into a file.",
    inputSchema: { action: z.enum(["import", "export"]), path: z.string(), save_to: slot.optional(), overwrite: z.boolean().default(false) } },
    tool(async ({ action, path, save_to, overwrite }) => {
      if (action === "export") { const b = await fm1.readCurrent(); writeFileSync(path, b); return text(`${b.length} bytes to ${path}`); }
      const song = await S.open(new Uint8Array(readFileSync(path)));
      return text(await deliver(song, save_to, overwrite, null));
    }));

  server.registerTool("fm1_install_instruments", { title: "Install the instruments", description: "Install MuckeFM's five instruments (Mutter, Stier, Kiesel, Mops, Nebel) from the website, as the installer page does: ones already there at their version are kept, older versions erased, and where there is no room, plugins not from MuckeFM are erased or switched off (a restart of the FM-1 then frees them). The FM-1 must not be playing.", inputSchema: {} },
    tool(async () => {
      if ((await fm1.status()).playing) return fail({ user: true, message: "The FM-1 is playing: stop it first (fm1_play)." });
      const P = await import("../vendor/fm1_plugins.js"), ours = [];
      for (const [name, file] of INSTRUMENTS) {
        const r = await fetch(new URL(`plugins/${file}.kpl`, SITE));
        if (!r.ok) throw Object.assign(new Error(`${name}: download failed (${r.status})`), { user: true });
        const data = new Uint8Array(await r.arrayBuffer());
        ours.push({ m: { name }, data, k: P.parseKpl(data) });
      }
      // the installer page's step 2 (install_pass.js, from web/install/pass.js): older versions out, ours in, room made from plugins
      // that are not MuckeFM's; no extras, and no restart from here (the user restarts the FM-1, then runs this again)
      const said = [], ctx = { io: await fm1.connect(), P, say: (t) => { if (/^Making room/.test(t)) said.push(t); }, bar: () => {} };
      const { r, tot } = await installAll(ctx, ours, [], async () => 0);
      const out = [`${tot.fresh} installed, ${tot.had} already there${tot.erased ? `, ${tot.erased} old or not ours erased` : ""}.`, ...said];
      if (r.blocked && !r.restart && !r.waiting) return fail({ user: true, message: out.join("\n") + `\nNo room left on the FM-1 for ${r.blocked}, and nothing more can be made free.` });
      if (r.blocked) out.push(`Not all in yet (${r.blocked} is missing): restart the FM-1 (off, on), then run fm1_install_instruments again.`);
      else if (r.restart) out.push("Restart the FM-1 once (off, on): then the new versions are live.");
      return text(out.join("\n"));
    }));

  return server;
}

// run as a program (node src/server.js, Claude Desktop's extension, the muckefm-mcp bin), not imported by the tests: the paths
// compared as files (on Windows import.meta.url is file:///C:/..., argv[1] C:\...; a link or another letter case the same file)
export function isEntry(url = import.meta.url, arg = process.argv[1]) {
  if (!arg) return false;
  if (basename(arg) === "muckefm-mcp") return true;
  const real = (p) => { try { return realpathSync(p); } catch (_) { return resolve(p); } };
  const a = real(fileURLToPath(url)), b = real(resolve(arg));
  return process.platform === "win32" ? a.toLowerCase() === b.toLowerCase() : a === b;
}
if (isEntry()) {
  const bridge = new Bridge();   // (the Companion, when open with Claude on: the way to the FM-1)
  await bridge.start();
  const server = makeServer(new FM1({ bridge }));
  await server.connect(new StdioServerTransport());
}
