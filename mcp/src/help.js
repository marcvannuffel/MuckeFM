// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// MuckeFM's documentation (mcp/docs, gathered by sync-docs.mjs) in sections, and a plain search over them: the sections whose
// words match a question best (German words mapped to the manual's English ones), so an assistant answers from our own docs.
import { readFileSync, readdirSync } from "node:fs";

export const DOCS = { "help.md": "MuckeFM help (questions people ask)", "cheatsheet.md": "Cheatsheet: every key and combination",
  "manual.md": "The manual (FM-1)", "instruments.md": "The instruments' notes (German)", "versions.md": "Versions",
  "production.md": "Making music: how the styles are built (fm1_style)" };
const dir = new URL("../docs/", import.meta.url);
export const docText = (name) => readFileSync(new URL(name, dir), "utf8");

let SECTIONS = null;
export function sections() {
  if (SECTIONS) return SECTIONS;
  SECTIONS = [];
  for (const f of readdirSync(dir).filter((f) => f.endsWith(".md") && f !== "production.md")) {   // (keys and pages only; the styles: style())
    let title = DOCS[f] || f, body = [];
    const push = () => { const t = body.join("\n").trim(); if (t.length > 40) SECTIONS.push({ doc: f, title, text: t }); };
    for (const line of docText(f).split("\n")) {
      if (/^#{1,3} /.test(line)) { push(); title = line.replace(/^#+ /, ""); body = [line]; } else body.push(line);
    }
    push();
  }
  return SECTIONS;
}

// German (and loose) words to the manual's
const SYN = { spur: "track", spuren: "track", stumm: "mute", stummschalten: "mute", allein: "solo", aufnahme: "record recording", aufnehmen: "record recording",
  aufzeichnen: "record", speichern: "save", laden: "load", tempo: "bpm tempo", takt: "bar", schritt: "step", schritte: "step steps", länge: "length len",
  laenge: "length len", szene: "scene", szenen: "scene scenes", lied: "song", effekt: "fx effect", effekte: "fx effects", hall: "reverb bus", echo: "delay",
  rückgängig: "undo", rueckgaengig: "undo", einstellungen: "settings", halten: "hold held", gedrückt: "hold held", gedrueckt: "hold held", taste: "key", tasten: "keys",
  knopf: "button key", drehen: "turn", wechseln: "change", instrument: "engine instrument", instrumente: "engine instruments", klang: "sound", klänge: "sound",
  original: "stock original", zurück: "back stock", zurueck: "back stock", rettung: "rescue", kaputt: "rescue wrong", installieren: "install", update: "update install",
  version: "version", lautstärke: "level volume", lautstaerke: "level volume", knistert: "crackle recording", knackt: "crackle recording", pumpen: "duck pump",
  würfel: "dice style", wuerfel: "dice style", zufall: "random dice", muster: "pattern", noten: "notes", schlagzeug: "drum drums", bass: "bass stier", fläche: "pad nebel",
  flaeche: "pad nebel", handy: "android phone", synchronisieren: "sync clock midi", sync: "clock midi sync" };
const STOP = new Set("the a an to of and or in on is it how do i can what does with for my me wie kann man ich mit den die das der und oder ein eine auf im in zu was wo geht".split(" "));
const words = (s) => s.toLowerCase().normalize("NFC").split(/[^a-z0-9äöüß+-]+/).filter((w) => w.length > 1 && !STOP.has(w));

export function search(question, n = 4) {
  const q = [...new Set(words(question).flatMap((w) => [w, ...(SYN[w] || "").split(" ").filter(Boolean)]))];
  if (!q.length) return [];
  const scored = sections().map((s) => {
    const t = s.text.toLowerCase(), ti = s.title.toLowerCase();
    let score = 0;
    for (const w of q) {
      const hits = t.split(w).length - 1;
      if (hits) score += Math.min(hits, 6) + (ti.includes(w) ? 5 : 0);
    }
    if (s.doc === "help.md" || s.doc === "cheatsheet.md") score *= 1.4;   // (ours first: short and MuckeFM's)
    return { ...s, score };
  }).filter((s) => s.score > 0).sort((a, b) => b.score - a.score);
  return scored.slice(0, n);
}

// the styles' guide (docs/PRODUCTION.md): what holds for every song, and the genre asked for by its name, a way's, or a word people use for it
const ALIAS = { "Techno": "industrial minimal hypnotic rave-techno", "DnB": "d&b dnb drum&bass drumnbass neurofunk liquid", "Prog": "progressive house trance deephouse melodic", "Goa": "psy psytrance goatrance fullon trance-goa",
  "Dub": "dubtechno reggae steppers skank", "Jungle": "breakbeat amen breakcore", "Ambient": "drone chillout downtempo", "Balearic": "disco nudisco lounge", "Trip Hop": "triphop hiphop lofi downbeat" };
let GUIDE = null;
export function style(asked) {
  if (!GUIDE) {
    const parts = docText("production.md").replace(/\r\n/g, "\n").split(/\n(?=## )/).slice(1).map((t) => ({ name: /^## (.*)/.exec(t)[1].trim(), text: t.trim() }));
    GUIDE = { base: parts[0].text, genres: parts.filter((p) => ALIAS[p.name]).map((p) => ({ ...p, ways: [...p.text.matchAll(/^### .*?: (.*)$/gm)].map((m) => m[1]) })) };
  }
  const list = GUIDE.genres.map((g) => `${g.name} (${g.ways.join(", ")})`).join("; ");
  const flat = (s) => s.toLowerCase().replace(/drum\s*(and|n|'n'|&|und)\s*bass/g, "dnb").replace(/[^a-z0-9&]/g, ""), q = flat(asked || "");
  if (!q) return { base: GUIDE.base, list, genre: null };
  // a genre's own name first, then a way's, then the other words; the longest that is in what was asked wins ("dub techno" is Dub's)
  const cand = GUIDE.genres.flatMap((g) => [flat(g.name), ...g.ways.map(flat), ...ALIAS[g.name].split(" ").map(flat)].map((w) => ({ g, w })));
  const hit = cand.filter((c) => q.includes(c.w)).sort((a, b) => b.w.length - a.w.length)[0] || (q.length > 2 && cand.find((c) => c.w.startsWith(q)));
  return { base: GUIDE.base, list, genre: hit ? hit.g : null };
}

// what the FM-1 shows (stat's page=N:NAME, live) to the sections about it
const PAGE_Q = { HOME: "mixer tracks home", MIXER: "mixer tracks level pan", STEP: "sequencer step steps", DRUM: "sequencer drum lanes", ROLL: "roll notes sequencer",
  SONG: "scenes song chain glo", SYNTH: "sounds engine algorithm presets", SOUND: "sounds engine algorithm presets", EDIT: "sounds edit engine", ENV1: "envelope env",
  ENV2: "envelope env", FX: "effects insert fx", LFO: "lfo", ARP: "arp", SCL: "scale key len", BUS1: "bus reverb delay", BUS2: "bus reverb delay", TRACKS: "tracks" };
export function aboutPage(st) {
  const name = String(st.page || "").split(":")[1] || "";
  const q = st.live ? "live mode scenes mutes" : st.tools ? "tools" : PAGE_Q[name.toUpperCase().replace(/\s/g, "")] || name;
  return { page: st.live ? "live mode" : name || "?", sections: search(q, 3) };
}
