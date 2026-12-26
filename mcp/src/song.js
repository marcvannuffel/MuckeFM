// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// A song file read and changed through Fune's own core (mcp/dist/songtool.mjs, WebAssembly): the same code the FM-1 runs, so
// what is written here loads there. One working copy at a time (the module holds one app): load, change, save.
import SongTool from "../dist/songtool.mjs";

let M = null, fn = null;
async function tool() {
  if (fn) return fn;
  M = await SongTool();
  const w = (n, r, a) => M.cwrap(n, r, a);
  fn = {
    init: w("st_init", "number", []), load: w("st_load", "number", ["number"]), save: w("st_save", "number", []),
    io: w("st_io", "number", []), cap: w("st_io_cap", "number", []),
    engines: w("st_engines", "string", []), describe: w("st_describe", "string", ["number"]),
    params: w("st_params", "string", ["number", "string", "number"]), set: w("st_set", "number", ["number", "string", "number", "string", "number"]),
    setEngine: w("st_set_engine", "number", ["number", "number"]), tempo: w("st_set_tempo", null, ["number", "number"]),
    name: w("st_set_name", null, ["number", "string"]), clear: w("st_clear", null, ["number", "number"]),
    note: w("st_note", "number", ["number", "number", "number", "number", "number", "number"]),
    lane: w("st_lane", "number", ["number", "number", "number", "string"]), scene: w("st_scene", "number", ["number", "string"]),
    chain: w("st_chain", "number", ["number", "number"]), pattern: w("st_pattern", null, ["number", "number"]),
    presets: w("st_presets", "string", ["number"]), preset: w("st_preset", "number", ["number", "number"]),
    cc: w("st_cc", "string", ["number"]), ccSet: w("st_cc_set", "number", ["number", "number", "string", "string"]),
  };
  fn.init();
  return fn;
}

export const PAGES = ["sound", "edit", "env1", "env2", "lfo", "arp", "scale", "fx", "mixer", "clock", "bus1", "bus2"];
const LOAD_ERR = { 1: "not a song file", 2: "damaged (checksum)", 3: "a newer format", 4: "too short" };
const err = (msg) => Object.assign(new Error(msg), { user: true });

// "C4" = 60 (Fune's names), "F#2", "Eb3", or a number
export function noteNumber(n) {
  if (typeof n === "number") return n;
  const m = /^([A-Ga-g])([#b]?)(-?\d)$/.exec(String(n).trim());
  if (!m) throw err(`not a note: ${n} (C4 is 60)`);
  const base = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 }[m[1].toUpperCase()];
  return base + (m[2] === "#" ? 1 : m[2] === "b" ? -1 : 0) + (Number(m[3]) + 1) * 12;
}
export function noteName(n) { return ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"][n % 12] + (Math.floor(n / 12) - 1); }

export async function engines() { const f = await tool(); return JSON.parse(f.engines()); }   // (the list only: the working copy untouched)

// a working copy: from a song file's bytes, or the empty song
export async function open(bytes) {
  const f = await tool();
  f.init();
  if (bytes) {
    if (bytes.length > f.cap()) throw err("not a song file (too big)");
    M.HEAPU8.set(bytes, f.io());
    const r = f.load(bytes.length);
    if (r) throw err(`the song does not load: ${LOAD_ERR[r] || "error " + r}`);
  }
  return new Song(f);
}

class Song {
  constructor(f) { this.f = f; this._eng = null; }
  bytes() { const n = this.f.save(); if (!n) throw err("the song does not fit a slot"); return M.HEAPU8.slice(this.f.io(), this.f.io() + n); }
  describe(withPatterns = false) {
    const d = JSON.parse(this.f.describe(withPatterns ? 1 : 0));
    if (withPatterns) for (const t of d.tracks) if (!t.drum) for (const p of Object.values(t.patterns)) for (const n of p) n.name = noteName(n.note);
    return d;
  }
  engineList() { return this._eng || (this._eng = JSON.parse(this.f.engines())); }
  track(t) { if (!(t >= 1 && t <= 4)) throw err("track is 1..4"); return t - 1; }
  laneIndex(t, lane) {
    if (lane === undefined || lane === null) return -1;
    if (typeof lane === "number") { if (lane < 1 || lane > 8) throw err("lane is 1..8"); return lane - 1; }
    const e = this.engineList()[this.engineIndexOf(t)];
    const i = e && e.lanes ? e.lanes.findIndex((x) => x.toUpperCase() === String(lane).toUpperCase()) : -1;
    if (i < 0) throw err(`no lane ${lane}${e && e.lanes ? ` (this kit: ${e.lanes.join(" ")})` : " (not a drum track)"}`);
    return i;
  }
  engineIndexOf(t) { const name = this.describe().tracks[t].engine; return this.engineList().findIndex((e) => e.name === name); }
  params(track, page, lane) {
    const t = this.track(track);
    if (!PAGES.includes(page)) throw err(`page is one of ${PAGES.join(", ")}`);
    const r = JSON.parse(this.f.params(t, page, this.laneIndex(t, lane)));
    if (r.error) throw err(r.error);
    return r;
  }
  // a value by its card name; for a list of names (an enum, an effect) the name may be given instead of its number
  set(track, page, label, value, lane) {
    const ps = this.params(track, page, lane), p = ps.find((x) => x.label.toUpperCase() === String(label).toUpperCase());
    if (!p) throw err(`no ${label} on ${page} of track ${track} (there: ${ps.map((x) => x.label).join(" ")})`);
    let v = value;
    if (typeof v === "string" && !/^-?\d+$/.test(v)) {
      if (p.onoff) v = /^(on|yes|true)$/i.test(v) ? 1 : 0;
      else {
        const i = (p.names || []).findIndex((n) => n.toUpperCase() === v.toUpperCase());
        if (i < 0) throw err(`${label}: no ${v}${p.names ? ` (one of ${p.names.join(" ")})` : ""}`);
        v = i;
      }
    }
    v = Number(v);
    if (!this.f.set(this.track(track), page, this.laneIndex(this.track(track), lane), p.label, v)) throw err(`${label} not set`);
    return this.params(track, page, lane).find((x) => x.label === p.label);
  }
  setEngine(track, name) {
    const i = this.engineList().findIndex((e) => e.name.toUpperCase() === String(name).toUpperCase() || e.uid === name);
    if (i < 0) throw err(`no engine ${name} (here: ${this.engineList().map((e) => e.name).join(" ")})`);
    this.f.setEngine(this.track(track), i);
    return this.engineList()[i];
  }
  presets(track) { return JSON.parse(this.f.presets(this.track(track))); }   // the factory presets of the track's engine
  setPreset(track, name) {   // a factory preset by its name (or its number from 1), onto the track
    const list = this.presets(track), want = String(name).trim().toUpperCase();
    let i = list.findIndex((p) => p.toUpperCase() === want);
    if (i < 0) i = list.findIndex((p) => p.toUpperCase().includes(want));
    if (i < 0 && /^\d+$/.test(want)) i = Number(want) - 1;
    if (i < 0 || i >= list.length) throw err(`no preset ${name} on this engine (here: ${list.join(", ") || "none"})`);
    if (this.f.preset(this.track(track), i) !== 0) throw err(`preset ${list[i]} not set`);
    return list[i];
  }
  ccMap(track) { return JSON.parse(this.f.cc(this.track(track))); }   // what each MIDI CC does on the track: its own, then the standard ones
  setCC(track, cc, page, label) {   // a MIDI CC onto a value (its card name, on page or the engine's own pages); no label: the CC's own taken away
    const r = this.f.ccSet(this.track(track), cc, page ? String(page).toLowerCase() : "", label ? String(label).toUpperCase() : "");
    if (r === -2) throw err(`track ${track} has eight CCs of its own already: take one away first`);
    if (r !== 0) throw err(`no value ${label}${page ? ` on ${page}` : ""} on track ${track} (fm1_get_sound lists them)`);
  }
  setTempo(bpm, swing) { this.f.tempo(bpm ?? -1, swing ?? -1); }
  setName(name) { this.f.name(-1, name); }
  setTrackName(track, name) { this.f.name(this.track(track), name); }
  pattern(p) { const i = "ABCDEFGH".indexOf(String(p).toUpperCase()); if (i < 0 || String(p).length !== 1) throw err("pattern is A .. H"); return i; }
  clear(track, p) { this.f.clear(this.track(track), this.pattern(p)); }
  // notes: [{step 1..16, note "C3" or 48, len steps, vel 1..127}]
  notes(track, p, notes, replace = true) {
    const t = this.track(track), pi = this.pattern(p);
    if (this.describe().tracks[t].drum) throw err(`track ${track} is a drum track: use drum lanes`);
    const ns = notes.map((x) => {   // (all checked before anything changes)
      if (!(x.step >= 1 && x.step <= 16)) throw err(`step is 1..16, not ${x.step}`);
      return [x.step, noteNumber(x.note), x.len ?? 1, x.vel ?? 100];
    });
    if (replace) this.f.clear(t, pi);
    for (const [st, nn, len, vel] of ns) if (this.f.note(t, pi, st, nn, len, vel) < 0) throw err("no room for more notes on this track");
    return ns.length;
  }
  // drum lanes: { BD: "X...x...", CH: "..x." } 16 characters each: x a hit, X strong, o weak, . none
  lanes(track, p, rows, replace = true) {
    const t = this.track(track), pi = this.pattern(p);
    if (!this.describe().tracks[t].drum) throw err(`track ${track} plays notes, not lanes`);
    const ls = Object.entries(rows).map(([lane, row]) => {   // (all checked before anything changes)
      const r = String(row).replace(/\s|\|/g, "");
      if (!/^[.xXo-]{16}$/.test(r)) throw err(`${lane}: 16 characters of . x X o, not "${row}"`);
      return [this.laneIndex(t, /^\d+$/.test(lane) ? Number(lane) : lane), r];
    });
    if (replace) this.f.clear(t, pi);
    for (const [k, r] of ls) this.f.lane(t, pi, k, r);
  }
  setLength(track, steps) { if (!(steps >= 1 && steps <= 16)) throw err("length is 1..16"); this.set(track, "scale", "LEN", steps - 1); }
  // scene n (1..16): "ABA-" a pattern a track, - a rest; null frees it
  scene(n, cells) { if (!this.f.scene(n, cells ? String(cells).toUpperCase() : "")) throw err("scene is 1..16 and four cells: A-H or -"); }
  // the chain: [{scene, bars}], looping
  chain(entries, loop = true) {
    entries.forEach((e, i) => { M.HEAPU8[this.f.io() + 2 * i] = e.scene; M.HEAPU8[this.f.io() + 2 * i + 1] = e.bars; });
    if (!this.f.chain(entries.length, loop ? 1 : 0)) throw err("a chain entry: scene 1..16, bars 1..16; 64 entries at most");
  }
  startPattern(track, p) { this.f.pattern(this.track(track), this.pattern(p)); }
}
