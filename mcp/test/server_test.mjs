// The MCP server against a pretend FM-1 (its console's replies, as fm1_console.c gives them), called through an MCP client as an
// assistant would: status, read, change and save, the slot guard, templates, backup, MIDI clock, errors.
import { Client } from "@modelcontextprotocol/sdk/client/index.js";
import { InMemoryTransport } from "@modelcontextprotocol/sdk/inMemory.js";
import { readFileSync, mkdtempSync, readdirSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { makeServer, isEntry } from "../src/server.js";
import { fileURLToPath } from "node:url";
import { FM1 } from "../src/fm1.js";
import { crc32 } from "../vendor/transfer/transfer.js";
import * as S from "../src/song.js";

process.env.MUCKEFM_HOME = mkdtempSync(join(tmpdir(), "muckefm-"));
let fails = 0;
const check = (ok, what) => { console.log(`${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const hex = (b) => Array.from(b, (x) => x.toString(16).padStart(2, "0").toUpperCase()).join("");

// ---- the pretend FM-1
const nacht = new Uint8Array(readFileSync(new URL("../../web/demo/mucke-techno.krs", import.meta.url)));
const acid = new Uint8Array(readFileSync(new URL("../../web/demo/mucke-acid.krs", import.meta.url)));
const dev = { current: nacht, slots: [acid, null, null, null, null, null], playing: 0, buf: null, up: null, log: [], midi: { notes: "hand", in: [1, 2, 3, 4], out: [1, 2, 3, 4] } };
const nameOf = (b) => { const s = Buffer.from(b).toString("latin1"), i = s.indexOf("NAME"); if (i < 0) return ""; const n = b[i + 4] | b[i + 5] << 8; return s.slice(i + 6, i + 6 + n).replace(/\0.*$/, "").trim(); };
function answer(cmd) {
  dev.log.push(cmd);
  const w = cmd.split(" ");
  switch (w[0]) {
    case "ver": return "ver 0.0.3 Alpha muckefm=2026.12.13-test";
    case "stat": return `stat stage=9 page=0:HOME track=1 playing=${dev.playing} step=-1 bpm=130 live=0 rec=0 tools=0 eng=kies slot=1 song=${(nameOf(dev.current) || "-").replace(/ /g, "_")}`;
    case "slots": return "ok " + dev.slots.map((s, i) => `s${i + 1}=${s ? (nameOf(s) || "*").replace(/ /g, "_") : "-"}`).join(" ") + " " + Array.from({ length: 24 }, (_, i) => `p${i + 1}=-`).join(" ");
    case "songget": dev.buf = dev.current; return `ok bytes=${dev.buf.length} crc=0x${crc32(dev.buf).toString(16).toUpperCase().padStart(8, "0")}`;
    case "slotget": { const s = dev.slots[+w[2] - 1]; if (!s) return "err slotget empty"; dev.buf = s; return `ok bytes=${s.length} crc=0x${crc32(s).toString(16).toUpperCase().padStart(8, "0")}`; }
    case "slotdata": { const o = +w[1]; return `ok ${o} ${hex(dev.buf.subarray(o, o + 64))}`; }
    case "songput": dev.up = { len: +w[1], b: [] }; return "ok";
    case "songdata": for (let i = 0; i < w[1].length; i += 2) dev.up.b.push(parseInt(w[1].slice(i, i + 2), 16)); return `ok n=${dev.up.b.length}`;
    case "songload": if (dev.up.b.length !== dev.up.len) return "err songload short"; dev.current = Uint8Array.from(dev.up.b); return "ok";
    case "save": dev.slots[+w[1] - 1] = dev.current; return `ok slot=${w[1]}`;
    case "load": { const s = dev.slots[+w[1] - 1]; if (!s) return "err load 2"; dev.current = s; return `ok slot=${w[1]}`; }
    case "play": dev.playing ^= 1; return "ok";
    case "prof": dev.prof = (dev.prof || 0) + 1; return "ok";
    case "cue": if (w[1] === "add") { dev.cues = (dev.cues || 0) + 1; return `ok id=${dev.cues}`; } if (w[1] === "list") return dev.held ? "ok id=4 when=bar left=2 bars=2 fired=1 kinds=mute" : dev.cues ? "ok id=1 when=bar left=1 bars=2 fired=0 kinds=param" : "ok "; if (w[1] === "clear") { const n = dev.cues ? 1 : 0; dev.cues = 0; return `ok n=${n}`; } return "err cue bad";
    case "live": return w[1] === "on" || w[1] === "off" ? "ok" : "err live on|off";
    case "uac": return "uac alt=1 r48=0 go=1 flowing=1 feed=0 starts=1 pkts=900 frames=14400 underruns=2 overruns=0 missed=0 stalls=0 rate_sets=1";
    case "plugs": return "plugs n=0 live=0 free=299008 ram=0 pool=40960 boot=none";
    case "midi": {   // (as fm1_console.c's midi: notes hand|channel, in T CH, out T CH|off; then the state)
      const m = dev.midi;
      for (let i = 1; i < w.length;) {
        if (w[i] === "notes") { m.notes = w[i + 1]; i += 2; }
        else if (w[i] === "in") { m.in[+w[i + 1] - 1] = +w[i + 2]; i += 3; }
        else if (w[i] === "out") { m.out[+w[i + 1] - 1] = w[i + 2] === "off" ? 0 : +w[i + 2]; i += 3; }
        else return "err midi notes|in|out";
      }
      return `midi notes=${m.notes} in=${m.in.join(",")} out=${m.out.join(",")}`;
    }
    default: return "err ?";
  }
}
function simPort() {
  let ctl;
  const readable = new ReadableStream({ start(c) { ctl = c; } }), enc = new TextEncoder();
  let line = "";
  const writable = new WritableStream({ write(chunk) {
    line += new TextDecoder().decode(chunk);
    let i;
    while ((i = line.indexOf("\r")) >= 0) { const c = line.slice(0, i); line = line.slice(i + 1); const r = answer(c); setTimeout(() => ctl.enqueue(enc.encode(r + "\r\n")), 1); }
  } });
  return { readable, writable, open: async () => {}, close: async () => { try { ctl.close(); } catch (_) {} }, setSignals: async () => {} };
}

// ---- the server, a client
const server = makeServer(new FM1({ path: "sim", portFactory: simPort }));
const [a, b] = InMemoryTransport.createLinkedPair();
await server.connect(a);
const client = new Client({ name: "test", version: "1" });
await client.connect(b);
const call = async (name, args = {}) => { const r = await client.callTool({ name, arguments: args }); return { err: !!r.isError, t: r.content.map((c) => c.text).join("\n") }; };

const tools = (await client.listTools()).tools.map((t) => t.name);
check(tools.length >= 13 && tools.includes("fm1_edit_song"), `tools: ${tools.join(" ")}`);
let r = await call("fm1_status");
check(!r.err && /"song": "NACHTZUG"/.test(r.t) && /muckefm=2026/.test(r.t), "status: Nachtzug, the firmware");
r = await call("fm1_read_song");
check(!r.err && /NACHTZUG – 130 BPM/.test(r.t) && /2: Stier/.test(r.t) && /chain: 1×4/.test(r.t), "read the current song");
r = await call("fm1_read_song", { source: 1, patterns: true });
check(!r.err && /"MUCKE ACID"/.test(r.t) && /"engine": "Mops"/.test(r.t), "read slot 1 with patterns");
r = await call("fm1_get_sound", { track: 2, page: "sound" });
check(!r.err && /"label": "CUT"/.test(r.t) && /"names": \[\s*"Saw"/.test(r.t), "Stier's sound values");
r = await call("fm1_instruments");
check(!r.err && /"Kiesel"/.test(r.t) && /"BD"/.test(r.t) && /installed_on_fm1/.test(r.t), "the instruments");

// change: tempo, bass cutoff, a lead on track 4, a drum pattern
r = await call("fm1_edit_song", { changes: [
  { op: "tempo", bpm: 134 }, { op: "set", track: 2, page: "sound", label: "CUT", value: 75 },
  { op: "engine", track: 4, engine: "Mops" }, { op: "notes", track: 4, pattern: "A", notes: [{ step: 1, note: "F3", len: 3 }, { step: 9, note: "Ab3", len: 2 }] },
  { op: "drums", track: 1, pattern: "B", lanes: { BD: "X...X...X...X..x", SD: "....X.......X..." } }] });
check(!r.err && /Loaded into the FM-1/.test(r.t) && /134 BPM/.test(r.t) && /4: Mops/.test(r.t), "edit: loaded " + r.t.slice(0, 300));
let back = (await S.open(dev.current)).describe(true);
check(back.bpm === 134 && back.tracks[3].engine === "Mops" && back.tracks[3].patterns.A.length === 2 && back.tracks[0].patterns.B[0] === "X...X...X...X..x", "the FM-1 has the change");
check(dev.slots[1] === null, "nothing saved without save_to");
check(/not installed on this FM-1: .*Mops/.test(r.t), "a warning: Mops not installed there");

// a failing change changes nothing
const before = hex(dev.current);
r = await call("fm1_edit_song", { changes: [{ op: "tempo", bpm: 90 }, { op: "set", track: 2, page: "sound", label: "WOBBLE", value: 1 }] });
check(r.err && /change 2 \(set\): no WOBBLE/.test(r.t) && hex(dev.current) === before, "a failing change: nothing changed");

// the slot guard
r = await call("fm1_edit_song", { changes: [{ op: "name", name: "nachtzug 2" }], save_to: 1 });
check(r.err && /Slot 1 holds "MUCKE ACID"/.test(r.t) && nameOf(dev.slots[0]) === "MUCKE ACID", "a used slot is not overwritten unasked");
r = await call("fm1_edit_song", { changes: [{ op: "name", name: "nachtzug 2" }], save_to: 2 });
check(!r.err && /Saved to slot 2/.test(r.t) && nameOf(dev.slots[1]) === "NACHTZUG 2", "saved into the free slot 2");
r = await call("fm1_save_slot", { slot: 1 });
check(r.err && /Ask the user/.test(r.t), "save_slot guard");

// templates, new song, backup, clock, play
r = await call("fm1_templates", { action: "keep", name: "My Techno Setup" });
check(!r.err && /Kept as template/.test(r.t), "kept as a template");
r = await call("fm1_templates", { action: "list" });
check(/My Techno Setup/.test(r.t), "the template listed");

// (0.6.0) the MIDI setup: channels on the FM-1, instrument and preset into the song, kept as a template with its channels
r = await call("fm1_midi_setup");
check(!r.err && /to the track in hand/.test(r.t) && /track 3: sends on channel 3/.test(r.t), "midi setup: as it is");
r = await call("fm1_midi_setup", { notes_in: "channel", clock: "usb", tracks: [{ track: 1, in_channel: 10, out_channel: "off" }, { track: 3, instrument: "Mops", preset: "acid", in_channel: 3, out_channel: 5 }], save_as: "Studio" });
back = (await S.open(dev.current)).describe();
check(!r.err && dev.midi.notes === "channel" && dev.midi.in[0] === 10 && dev.midi.out[0] === 0 && dev.midi.out[2] === 5 && back.tracks[2].engine === "Mops" && /preset/.test(r.t), "midi setup: channels, Mops with a preset " + r.t.slice(0, 200));
check(/track 1: hears channel 10, sends nothing/.test(r.t) && /Kept as template "Studio" with its MIDI channels/.test(r.t), "midi setup: told, and kept");
r = await call("fm1_midi_setup", { tracks: [{ track: 2, preset: "no such preset" }] });
check(r.err && /track 2: no preset/.test(r.t), "midi setup: an unknown preset refused");
r = await call("fm1_midi_setup", { tracks: [{ track: 3, cc: [{ cc: 20, value: "EMPH" }, { cc: 21, value: "SEND2", page: "mixer" }] }] });
check(!r.err && /track 3: [^\n]*20 EMPH\*/.test(r.t) && /21 SEND2\*/.test(r.t) && /74 CUT/.test(r.t), "midi setup: own CCs on Mops, the standard ones listed " + (r.t.match(/track 3: [^\n]*/) || [""])[0]);
back = await S.open(dev.current);
check(back.ccMap(3).some((c) => c.cc === 20 && c.label === "EMPH" && c.own), "the own CC is in the song on the FM-1");
r = await call("fm1_midi_setup", { tracks: [{ track: 3, cc: [{ cc: 20, value: "WOBBLE" }] }] });
check(r.err && /track 3: no value WOBBLE/.test(r.t), "an unknown value refused");
r = await call("fm1_midi_setup", { tracks: [{ track: 3, cc: [{ cc: 20, value: null }] }] });
check(!r.err && !/20 EMPH\*/.test(r.t), "an own CC taken away");
dev.midi = { notes: "hand", in: [1, 2, 3, 4], out: [1, 2, 3, 4] };
r = await call("fm1_templates", { action: "use", name: "Studio" });
check(!r.err && dev.midi.notes === "channel" && dev.midi.in[0] === 10 && dev.midi.out[2] === 5 && /hears channel 10/.test(r.t), "the template brings the channels back");
r = await call("fm1_templates", { action: "show", name: "Studio" });
check(!r.err && /by channel/.test(r.t), "the template shows its channels");
r = await call("fm1_new_song", { template: "My Techno Setup", changes: [{ op: "name", name: "neu" }, { op: "clear", track: 1, pattern: "A" }] });
check(!r.err && /NEU/.test(r.t) && (await S.open(dev.current)).describe(true).tracks[0].patterns.A.every((l) => l === "................"), "a new song from the template");
r = await call("fm1_new_song", { changes: [{ op: "engine", track: 1, engine: "Kiesel" }, { op: "drums", track: 1, pattern: "A", lanes: { BD: "X...X...X...X..." } }, { op: "tempo", bpm: 126 }] });
check(!r.err && /126 BPM/.test(r.t) && /1: Kiesel/.test(r.t), "a new song from empty");
r = await call("fm1_backup");
const bdir = join(process.env.MUCKEFM_HOME, "backups");
check(!r.err && /2 songs/.test(r.t) && readdirSync(join(bdir, readdirSync(bdir)[0])).length === 2, "backup: two files");
r = await call("fm1_midi_clock", { clock: "usb" });
check(!r.err && (await S.open(dev.current)).params(1, "clock").find((p) => p.label === "CLK").value === 1, "clock follows USB");
r = await call("fm1_play", { play: true });
check(r.t === "Playing." && dev.playing === 1, "play");
r = await call("fm1_install_instruments");
check(r.err && /playing/.test(r.t), "no install while playing");
r = await call("fm1_load_slot", { slot: 1 });
check(!r.err && /MUCKE ACID/.test(r.t), "load slot 1");
r = await call("fm1_load_slot", { slot: 5 });
check(r.err && /load 5/.test(r.t), "load an empty slot: an error");
r = await call("fm1_help", { question: "wie kann ich einen track solo hören" });
check(!r.err && /GLO \+ black key 6–9/.test(r.t), "help: solo, from our docs");
r = await call("fm1_help", { question: "back to the original firmware" });
check(!r.err && /M-UPGRADE/.test(r.t), "help: the stock firmware");
// the styles: every genre and way in the guide, every drum row one the song tool takes, every preset named one there is
const guide = readFileSync(new URL("../docs/production.md", import.meta.url), "utf8"), ways = [...guide.matchAll(/^### (.+?): (.+)$/gm)];
check(ways.length === 36 && !/undefined|NaN|<!--/.test(guide), `styles: ${ways.length} ways`);
{
  const t = await S.open(null); t.setEngine(1, "Kiesel"); let rows = 0, bad = [];
  for (const m of guide.matchAll(/always\): `(\{.*?\})`/g)) { const l = JSON.parse(m[1]); t.lanes(1, "A", l); rows++; const got = t.describe(true).tracks[0].patterns.A, names = ["BD", "B2", "SD", "S2", "CH", "OH", "LT", "RS"]; for (const [k, v] of Object.entries(l)) if (got[names.indexOf(k)] !== v) bad.push(`${k} ${v} ${got[names.indexOf(k)]}`); }
  check(rows === 36 && !bad.length, `styles: ${rows} drum patterns go in and come back ${bad.slice(0, 2)}`);
}
for (const [q, want] of [["dub techno", "Dub"], ["Drum & Bass", "DnB"], ["psytrance", "Goa"], ["trip-hop", "Trip Hop"], ["a dark Berlin techno track", "Techno"], ["one drop", "Dub"], ["liquid", "DnB"], ["lofi hip hop", "Trip Hop"], ["deep house", "Prog"], ["minimal techno", "Techno"], ["jungle", "Jungle"]]) {
  r = await call("fm1_style", { style: q });
  check(!r.err && r.t.startsWith(`## ${want}\n`) && /Building a song/.test(r.t), `style: ${q} is ${want}'s`);
}
r = await call("fm1_style", { style: "polka" });
check(!r.err && /No style "polka"/.test(r.t) && /Techno \(Berlin, Acid, Detroit, Broken\)/.test(r.t), "style: an unknown one, said so with the list");
r = await call("fm1_new_song", { changes: [{ op: "engine", track: 1, engine: "Kiesel" }, { op: "preset", track: 1, preset: "Techno" }, { op: "engine", track: 2, engine: "Stier" }, { op: "preset", track: 2, preset: "Rumble" }, { op: "set", track: 1, page: "edit", label: "FX", value: "Dry", lane: "BD" }] });
check(!r.err && /Stier "RUMBLE"/i.test(r.t), "a factory preset in a new song");
r = await call("fm1_help", { question: "qqqzzz xxyywv" });
check(!r.err && /Nothing in MuckeFM's docs matches/.test(r.t), "help: nothing found, said so");
r = await call("fm1_help");
check(!r.err && /The FM-1 shows: HOME/.test(r.t) && /mixer/i.test(r.t), "help without a question: the page in view");
r = await call("fm1_diag", { commands: ["stat", "uac"], measure_s: 1 });
check(!r.err && dev.prof === 1 && /measured over 1 s/.test(r.t) && /"underruns":2/.test(r.t) && /"bpm":130/.test(r.t), "diag: prof, then stat and uac parsed");
r = await call("fm1_diag", { commands: ["save"] });
check(r.err, "diag: no command that changes anything");
const srv = new URL("../src/server.js", import.meta.url);
check(isEntry(srv.href, fileURLToPath(srv)) && isEntry(srv.href, "src/../src/server.js") && !isEntry(srv.href, fileURLToPath(import.meta.url)) && !isEntry(srv.href, undefined), "run as a program: the paths compared as files");
const res = (await client.listResources()).resources.map((x) => x.uri);
check(res.includes("muckefm://docs/help.md") && res.includes("muckefm://docs/manual.md"), `resources: ${res.length}`);
// ---- live cues (src/cues.js; the console's cue and live, kreisel_cue.h)
{
  const C = await import("../src/cues.js");
  const fake = { readCurrent: async () => nacht };
  const lvl = (await S.open(nacht)).params(2, "mixer").find((p) => p.label === "LEVEL");
  const line = await C.cueLine(fake, { when: "bar", bars_from_now: 1, for_bars: 2, changes: [{ track: 2, page: "mixer", card: "level", value: 30 }, { mute: 3, on: true }] });
  check(line === "cue add bar 1 2 param 2 10 0 30 ; mute 3 1", `cue: a group as one line (${line})`);
  const rel = await C.cueLine(fake, { when: "now", changes: [{ track: 2, page: "mixer", card: "LEVEL", value: "+5", glide_bars: 2 }] });
  check(rel === `cue add now 0 0 param 2 10 0 ${Math.min(lvl.max, lvl.value + 5)} 2`, `cue: a value relative to the current one, gliding (${rel})`);
  const fx = await C.cueLine(fake, { when: "scene", changes: [{ effect: "drop", rate: "1/8", target: "all", depth: 90 }, { scene: 3 }, { next_song: 2 }, { play: false }, { live: true }] });
  check(fx === "cue add scene 0 0 lfx 10 1 0 90 ; scene 3 ; song 2 ; stop ; live 1", `cue: effect, scene, song, stop, live (${fx})`);
  let thrown = "";
  try { await C.cueLine(fake, { when: "bar", changes: [{ track: 2, page: "mixer", card: "WOBBLE", value: 1 }] }); } catch (e) { thrown = e.message; }
  check(/WOBBLE/.test(thrown) && /LEVEL/.test(thrown), `cue: an unknown card names the ones there (${thrown})`);
  const r1 = await call("fm1_cue", { when: "bar", bars_from_now: 1, for_bars: 2, changes: [{ track: 2, page: "mixer", card: "LEVEL", value: 30 }] });
  check(!r1.err && /id 1/.test(r1.t) && dev.log.includes("cue add bar 1 2 param 2 10 0 30"), `fm1_cue sends the line and says its id (${r1.t})`);
  const r2 = await call("fm1_cues", { action: "list" });
  check(!r2.err && /"id": 1/.test(r2.t) && /"bars": 2/.test(r2.t), `fm1_cues list (${r2.t})`);
  const r3 = await call("fm1_cues", { action: "clear" });
  check(!r3.err && /1/.test(r3.t) && dev.log.includes("cue clear 0"), `fm1_cues clear (${r3.t})`);
  const r4 = await call("fm1_live", { on: true });
  check(!r4.err && dev.log.includes("live on"), "fm1_live on");
  // (review) refused: the fx page (its items differ on the FM-1), a drum track's sound pages (a lane's), a glide on a list or on/off card,
  // the clock page; an edit of the song while a cue holds a value for some bars
  const drumT = (await S.open(nacht)).describe().tracks.findIndex((t) => t.drum) + 1;
  const refused = async (req) => { try { await C.cueLine(fake, req); return ""; } catch (e) { return e.message; } };
  check(/fx/.test(await refused({ when: "bar", changes: [{ track: 2, page: "fx", card: "P1", value: 3 }] })), "cue: the fx page refused");
  check(drumT > 0 && /drum/.test(await refused({ when: "bar", changes: [{ track: drumT, page: "sound", card: "x", value: 3 }] })), "cue: a drum track's sound refused");
  check(/clock/.test(await refused({ when: "bar", changes: [{ track: 2, page: "clock", card: "BPM", value: 3 }] })), "cue: the clock page refused");
  const lst = (await S.open(nacht)).params(2, "sound").find((p) => p.names || p.onoff);
  check(!lst || /glide/.test(await refused({ when: "bar", changes: [{ track: 2, page: "sound", card: lst.label, value: 0, glide_bars: 1 }] })), "cue: no glide on a list or on/off card");
  dev.held = true;
  const r5 = await call("fm1_edit_song", { changes: [{ op: "tempo", bpm: 125 }] });
  check(r5.err && /cue/i.test(r5.t), `a song edit while a cue holds values is refused (${r5.t.slice(0, 80)})`);
  dev.held = false;
  // (minors) play waits for nothing: only now; a save while a cue holds values refused
  check(/now/.test(await refused({ when: "bar", changes: [{ play: true }] })), "cue: play only now");
  dev.held = true;
  const r6 = await call("fm1_save_slot", { slot: 3, overwrite: true });
  check(r6.err && /cue/i.test(r6.t), `a save while a cue holds values is refused (${r6.t.slice(0, 60)})`);
  dev.held = false;
}
const man = await client.readResource({ uri: "muckefm://docs/manual.md" });
check(!/## Ableton Link|## On the Cardputer/.test(man.contents[0].text) && /## Live mode/.test(man.contents[0].text), "the manual: only the FM-1's sections");
// the install tool runs the installer page's step 2: its copy (node mcp/sync-docs.mjs) is the same as web/install/pass.js
const passCopy = readFileSync(new URL("../src/install_pass.js", import.meta.url), "utf8");
check(passCopy.slice(passCopy.indexOf("\n") + 1) === readFileSync(new URL("../../web/install/pass.js", import.meta.url), "utf8"), "install_pass.js is web/install/pass.js (else: node mcp/sync-docs.mjs)");
await client.close();
console.log(fails ? `${fails} failed` : "all passed");
process.exit(fails ? 1 : 0);
