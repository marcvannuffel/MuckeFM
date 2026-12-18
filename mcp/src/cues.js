// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// Live cues: changes the FM-1 makes itself at a musical moment (the next bar, n bars on, the next scene, the chain's end), for
// n bars or for good, a value jumping or gliding there. One request is one group, sent as one console line (fm1_console.c's
// `cue add WHEN N BARS CHANGE ; CHANGE ...`, kreisel_cue.h); card names are found in the song the FM-1 has now.
import * as S from "./song.js";

export const EFFECTS = ["low", "high", "sweep", "repeat", "roll", "stop", "gate", "crush", "throw", "echo", "drop", "kick", "half", "fill", "wide", "duck"];
export const RATES = ["1/4", "1/8", "1/16", "1/32", "3"];
export const TARGETS = ["all", "1", "2", "3", "4", "nodrum"];
const KPAGE = { sound: 5, env1: 6, env2: 7, mixer: 10, lfo: 13, arp: 14, scale: 15, edit: 18 };   // (KPage, kreisel.h; not fx: the FM-1 numbers its cards
// otherwise than this copy of the core; not clock: a tempo moving under the bars the cues count)
const LANE_PAGES = ["sound", "edit", "env1", "env2", "lfo"];   // a drum track's: the lane's sound, not the track's
const WHENS = ["now", "bar", "scene", "end"];
const err = (msg) => Object.assign(new Error(msg), { user: true });
const pick = (list, v, what) => {
  if (v === undefined || v === null) return -1;
  const i = list.indexOf(String(v).toLowerCase());
  if (i < 0) throw err(`${what}: no ${v} (one of ${list.join(" ")})`);
  return i;
};

// a card's value: a number, "+N" / "-N" from the value it has now, a name of its list, on / off
function valueOf(p, v) {
  let x;
  if (typeof v === "number") x = v;
  else if (/^[+-]\d+$/.test(String(v))) x = p.value + Number(v);
  else if (/^-?\d+$/.test(String(v))) x = Number(v);
  else if (p.onoff) x = /^(on|yes|true)$/i.test(String(v)) ? 1 : 0;
  else {
    x = (p.names || []).findIndex((n) => n.toUpperCase() === String(v).toUpperCase());
    if (x < 0) throw err(`${p.label}: no ${v}${p.names ? ` (one of ${p.names.join(" ")})` : ""}`);
  }
  return Math.max(p.min, Math.min(p.max, Math.round(x)));
}

export async function cueLine(fm1, { when = "bar", bars_from_now = 1, for_bars = 0, changes = [] }) {
  if (!WHENS.includes(when)) throw err(`when is one of ${WHENS.join(", ")}`);
  if (!changes.length) throw err("no changes");
  let song = null;
  const parts = [];
  for (const c of changes) {
    if (c.card !== undefined) {
      if (c.page === "fx") throw err("the fx page cannot be a cue yet (its cards are numbered otherwise on the FM-1): use the mixer's sends, or fm1_edit_song");
      if (c.page === "clock") throw err("the tempo and the clock cannot be a cue (the bars would move under it): use fm1_edit_song");
      if (!KPAGE[c.page]) throw err(`page is one of ${Object.keys(KPAGE).join(", ")}`);
      song ??= await S.open(await fm1.readCurrent());
      if (song.describe().tracks[c.track - 1]?.drum && LANE_PAGES.includes(c.page)) throw err(`track ${c.track} is a drum track: its ${c.page} page is a lane's sound, which a cue cannot change yet (its mixer can)`);
      const ps = song.params(c.track, c.page), p = ps.find((x) => x.label.toUpperCase() === String(c.card).toUpperCase());
      if (!p) throw err(`no ${c.card} on ${c.page} of track ${c.track} (there: ${ps.map((x) => x.label).join(" ")})`);
      if (c.glide_bars && (p.names || p.onoff)) throw err(`no glide on ${p.label}: it is a list or on/off, it can only jump`);
      parts.push(`param ${c.track} ${KPAGE[c.page]} ${p.i} ${valueOf(p, c.value)}${c.glide_bars ? ` ${c.glide_bars}` : ""}`);
    } else if (c.mute !== undefined) parts.push(`mute ${c.mute} ${c.on === false ? 0 : 1}`);
    else if (c.effect !== undefined) parts.push(`lfx ${pick(EFFECTS, c.effect, "effect")} ${pick(RATES, c.rate, "rate")} ${pick(TARGETS, c.target, "target")} ${c.depth ?? 80}`);
    else if (c.scene !== undefined) parts.push(`scene ${c.scene}`);
    else if (c.next_song !== undefined) parts.push(`song ${c.next_song}`);
    else if (c.play !== undefined) {
      if (c.play && when !== "now") throw err("play can only be a cue with when 'now': stopped, no bars come to wait for");
      parts.push(c.play ? "play" : "stop");
    }
    else if (c.live !== undefined) parts.push(`live ${c.live ? 1 : 0}`);
    else throw err(`a change needs card (with track, page, value), mute, effect, scene, next_song, play or live: ${JSON.stringify(c)}`);
  }
  const line = `cue add ${when} ${when === "bar" ? Math.max(1, bars_from_now) : 0} ${for_bars} ${parts.join(" ; ")}`;
  if (line.length > 500) throw err("too many changes for one cue: split them into two");
  return line;
}

export async function addCue(fm1, req) {
  const line = await cueLine(fm1, req), r = await fm1.ask(line, 3000), m = r.match(/^ok id=(\d+)/);
  if (!m) throw err(r === "err cue full" ? "The FM-1's cue list is full (16 changes): wait, or clear some." : `The FM-1 refused the cue: ${r}`);
  return { id: Number(m[1]), line };
}
export async function listCues(fm1) {
  const r = await fm1.ask("cue list", 2000);
  if (!r.startsWith("ok")) throw err(`cue list: ${r}`);
  return r.slice(2).split("|").map((g) => g.trim()).filter(Boolean).map((g) => Object.fromEntries([...g.matchAll(/(\w+)=(\S+)/g)].map((m) => [m[1], /^\d+$/.test(m[2]) ? Number(m[2]) : m[2]])));
}
export async function clearCues(fm1, id = 0) {
  const r = await fm1.ask(`cue clear ${id}`, 2000), m = r.match(/^ok n=(\d+)/);
  if (!m) throw err(`cue clear: ${r}`);
  return Number(m[1]);
}
export async function live(fm1, on) {
  const r = await fm1.ask(`live ${on ? "on" : "off"}`, 2000);
  if (!r.startsWith("ok")) throw err(`live: ${r} (this firmware has no live command yet)`);
}
// a cue that has fired and still holds something for some bars (a song sent now would keep its passing values for good); an older
// firmware without cues: none
export async function holding(fm1) {
  try { return (await listCues(fm1)).some((g) => g.fired === 1 && g.bars > 0); } catch (_) { return false; }
}
