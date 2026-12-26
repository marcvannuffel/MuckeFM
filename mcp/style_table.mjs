// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// Song Dice's table of styles (WAY in build/fune-src/src/kreisel_dice.c) as text for docs/PRODUCTION.md: each way's tempo, scale, drum
// lanes as fm1_edit_song takes them, bass and chord steps, sounds and sends. Read from the C source, so the guide says what the firmware does.
import { open } from "./src/song.js";

const table = (src, name) => {   // the initializer of `name`, as text without comments
  const at = src.indexOf(name), from = src.indexOf("{", src.indexOf("=", at)), clean = (s) => s.replace(/\/\*[\s\S]*?\*\//g, "");
  if (at < 0) throw new Error(`no ${name} in kreisel_dice.c`);
  let d = 0, i = from;
  do { d += src[i] === "{" ? 1 : src[i] === "}" ? -1 : 0; i++; } while (d);
  return clean(src.slice(from, i));
};
export async function styles(src) {
  const env = { b: (n) => 1 << n, FOUR: 0x1111, BACK: 0x1010, OFF8: 0x4444, EV8: 0x5555, ODD: 0xAAAA, ALL: 0xFFFF, MIN: "Min", DOR: "Dor", PHR: "Phry", PHD: "PhD", MAJ: "Maj", MIX: "Mix", LYD: "Lyd" };
  for (const m of src.matchAll(/^#define ((?:F_[A-Z]+)|CLUB|DUB_|COLD|LOOP|TWO) (0x[0-9A-Fa-f]+|\d+)u?/gm)) env[m[1]] = Number(m[2]);
  const eva = (t) => new Function(...Object.keys(env), `return ${t.replace(/\{/g, "[").replace(/\}/g, "]").replace(/LFX_\w+/g, "0")}`)(...Object.values(env));
  const ways = eva(table(src, "Way WAY[K_DICE_GENRES][K_DICE_WAYS]")), prog = eva(table(src, "PROG[8][4]")), genre = eva(table(src, "*const GENRE[K_DICE_GENRES]"));
  const song = await open(null), names = {};
  for (const e of ["Stier", "Mops", "Nebel", "Mutter"]) { song.setEngine(2, e); names[e] = song.presets(2); }
  // the levels as measured (mix(): a mixer value for each preset of Mutter, Mops, Nebel; Stier's quieter ones louder)
  const LV = eva(table(src, "LV[3][20]")), low = /\? 80 : \(b\(a->factory\[1\] & 31\) & \(([b()\d| ]+)\) \? (\d+) : (\d+)\)/.exec(src);
  if (!low) throw new Error("kreisel_dice.c: the bass's levels have moved");
  const soft = eva(low[1]), at = (e, i) => `${names[e][i]} (${e === "Stier" ? (soft >> i & 1 ? low[2] : low[3]) : LV[["Mutter", "Mops", "Nebel"].indexOf(e)][i]})`;
  const DIV = ["1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/1T", "1/2D", "1/1"];
  const steps = (m) => [...Array(16).keys()].filter((s) => m >> s & 1).map((s) => s + 1).join(" ");
  const row = (hit, ghost, strong) => [...Array(16).keys()].map((s) => (hit >> s & 1 ? (strong ? "X" : "x") : ghost >> s & 1 ? "o" : ".")).join("");
  const out = {};
  ways.forEach((ws, g) => {
    out[genre[g]] = ws.map((w) => {
      const [name, bpm, span, swing, scale, pr, flags, , k, ko, s, so, gh, c, co, h, ho, op, oo, r, ro, ba, bo, blen, bpol, q, qo, qlen, qn, dly, dtime, dfb, verb, bs, ld, pd] = w;
      const lanes = {}, maybe = [];
      const lane = (n, on, soft, strong, may) => { if (on || soft) lanes[n] = row(on, soft, strong); if (may) maybe.push(`${n} ${steps(may)}`); };
      lane("BD", k, 0, 1, ko); lane("SD", s, gh & ~s, 1, so); lane("S2", c, 0, 0, co); lane("CH", h & ~op, 0, 0, ho); lane("OH", op, 0, 0, oo); lane("RS", r, 0, 0, ro);
      const f = (n) => flags & env[n], degrees = (n) => prog[n].map((x) => ["I", "II", "III", "IV", "V", "VI", "VII"][x]).join(" ");
      const moves = ["on the root", "root and octave", "a small melody around the root", "root, octave, third, flat seventh, flat second"][bpol];
      const lead = ld.map((i) => (i >= 32 ? `Mutter ${at("Mutter", i - 32)}` : `Mops ${at("Mops", i)}`));
      const sayings = [f("F_PAR") && "one chord shape moved in parallel", f("F_PED") && "the bass stays on the root under changing chords", f("F_FREE") && "no bass on the kick's steps", f("F_ARP") && "the chords as an arpeggio",
        f("F_WOB") && "the filter moves step by step", f("F_PUMP") && "everything ducks under the drums (DUCK on bass and pads, SRC the drum track)", f("F_ECHO") && "the breaks echo", f("F_CALM") && "no rolls, no risers"].filter(Boolean);
      return [`### ${genre[g]}: ${name}`,
        `- ${bpm} to ${bpm + span - 1} BPM, SWG ${swing}, scale ${scale === "PhD" ? "Phrygian dominant (1 b2 3 4 5 b6 b7: SCL Chr, choose the notes yourself)" : `SCL ${scale}`}; chords, one a bar: ${[...Array(8).keys()].filter((n) => pr >> n & 1).map(degrees).join(", or ")}`,
        `- Drums (Kiesel, always): \`${JSON.stringify(lanes)}\`` + (maybe.length ? `; now and then a few of the steps ${maybe.join(", ")}` : ""),
        `- Bass: steps ${steps(ba)}${bo ? `, perhaps ${steps(bo)}` : ""}; up to ${blen} step${blen > 1 ? "s" : ""} long; ${moves}. Stier, with LEVEL: ${bs.map((i) => at("Stier", i)).join(", ")}`,
        `- Chords: steps ${steps(q)}${qo ? `, perhaps ${steps(qo)}` : ""}; ${qlen} step${qlen > 1 ? "s" : ""} long, ${qn} voices. Nebel, with LEVEL: ${pd.map((i) => at("Nebel", i)).join(", ")}. Lead: ${lead.join(", ")}`,
        `- Chords' sends: SEND1 ${verb}, SEND2 ${dly}; delay TIME ${dtime} (${DIV[Math.floor(Math.floor((dtime * 32767 + 50) / 100) * 16 / 32768)]}), FB ${dfb}, TONE ${f("F_ECHO") ? 35 : 50}; reverb SIZE ${30 + (verb >> 1)}, DCY ${25 + Math.floor(verb * 2 / 3)}` + (sayings.length ? `. ${sayings.join("; ")}`.replace(/\. (\w)/, (_, x) => ". " + x.toUpperCase()) : "")].join("\n");
    }).join("\n\n");
  });
  return out;
}
