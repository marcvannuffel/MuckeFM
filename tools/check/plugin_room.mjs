// Step 2 of the installer (web/install/pass.js, the code the page runs) against a simulated FM-1 whose plugin flash and RAM pool are
// placed as the firmware places them: first fit, one unbroken run each (kreisel_plugin_image.c k_image_place, k_image_ram_place;
// fm1_plugins.c: 73 sectors from 0x97000, 16 images, a 4 KB pool). Fune's own fits() (fm1_plugins.js) decides as on the page.
// Every install history of the published sets (plugin_room_sets.txt: version, size and RAM of each .kpl on gh-pages, main and /dev)
// that ends in the target set is played: each step a full install run, the FM-1 restarted after it (or once not), the target last.
// A history fails when the last run stops with noroom/noram/full or leaves one of ours out.
//   tools/check/plugin_room.sh        (needs build/fune-src; the "now" target also build/kpl from tools/build-kpl.sh)
import { readFileSync, existsSync } from "node:fs";
import { join } from "node:path";
const ROOT = process.argv[2] || "/m";
const P = await import(join(ROOT, "build/fune-src/platforms/web/fm1_plugins.js"));
const { installAll, hole } = await import(join(ROOT, "web/install/pass.js"));

const REGION = 73, PL_MAX = 16, POOL = 4096, PL_LO = 0x97000, SECTOR = 4096;
const ORDER = ["dfam", "taurus", "plaits", "mops", "nebel"], EXTRAS = ["extra/acid", "extra/macro", "extra/vector"];
const sect = (b) => Math.max(1, Math.ceil(b / SECTOR)), ram4 = (n) => (n + 3) & ~3;
const err = (code) => Object.assign(new Error(code), { code });

class Dev {
  constructor() { this.imgs = []; }
  sorted() { return this.imgs.sort((a, b) => a.off - b.off); }
  place(need) {           // k_image_place
    let at = 0, moved = true;
    while (moved) {
      moved = false;
      for (const i of this.imgs) if (i.off < at + need && at < i.off + i.len) { at = i.off + i.len; moved = true; }
      if (at > REGION - need) return null;
    }
    return at;
  }
  rplace(need) {          // k_image_ram_place (every image that names its RAM keeps it, switched off or older too)
    let at = 0, moved = true;
    while (moved) {
      moved = false;
      for (const i of this.imgs) {
        const m = ram4(i.ram);
        if (i.state === "bad" || !m) continue;
        if (i.ramAt < at + need && at < i.ramAt + m) { at = i.ramAt + m; moved = true; }
      }
      if (at > POOL - need) return null;
    }
    return at;
  }
  list() {                // con_plugs, as parsePlugs gives it
    const s = this.sorted();
    return { n: s.length, live: s.filter((i) => i.state === "live").length, free: (REGION - s.reduce((a, i) => a + i.len, 0)) * SECTOR,
             ram: s.reduce((a, i) => a + (i.state === "bad" ? 0 : ram4(i.ram)), 0), pool: POOL, boot: "loaded", xip: 1,
             plugs: s.map((i, j) => ({ n: j + 1, at: PL_LO + i.off * SECTOR, bytes: i.bytes, uid: i.uid, v: i.v, kind: 0, ram: i.ram,
                                       state: i.state, on: i.on, err: i.err ?? null, engine: null, name: i.state === "live" ? i.uid : null })) };
  }
  put(k) {                // plugput: refused before anything is written
    if (this.imgs.length >= PL_MAX) throw err("full");
    const len = sect(k.size), off = this.place(len);
    if (off === null) throw err("noroom");
    const ramAt = k.ramNeed ? this.rplace(ram4(k.ramNeed)) : 0;
    if (ramAt === null) throw err("noram");
    // plugend -> pl_take: loaded at once; an id already live waits for the next start, listed refused err=-4 (K_PLUG_E_TAKEN)
    const taken = this.imgs.some((j) => j.uid === k.uidText && j.state === "live");
    this.imgs.push({ uid: k.uidText, v: k.version, bytes: k.size, len, ram: k.ramNeed, off, ramAt, state: taken ? "refused" : "live", err: taken ? -4 : null, on: true });
  }
  cmd(verb, n) {
    const i = this.sorted()[n - 1];
    if (!i) throw err("refused");
    if (verb === "erase") { if (i.state === "live") throw err("live"); this.imgs.splice(this.imgs.indexOf(i), 1); }
    else if (verb === "off") i.on = false;
    else throw err("refused");
  }
  boot() {                // pl_boot: the highest version switched on goes live, the others of its uid are older
    for (const i of this.imgs) {
      i.err = null;
      if (!i.on) { i.state = "off"; continue; }
      const best = Math.max(...this.imgs.filter((j) => j.uid === i.uid && j.on).map((j) => j.v));
      i.state = i.v === best ? "live" : "older";
    }
  }
  map() {
    const m = Array(REGION).fill("."), L = { dfam: "m", taurus: "s", plaits: "k", mops: "o", nebel: "n", "extra/acid": "a", "extra/macro": "x", "extra/vector": "v" };
    for (const i of this.imgs) for (let x = i.off; x < i.off + i.len; x++) m[x] = i.state === "live" ? L[i.uid].toUpperCase() : L[i.uid];
    return m.join("");
  }
}
// the page's P on the simulated FM-1 (fits() is Fune's own)
let ownOff = 0, maxRestarts = 0, sumRestarts = 0, runs = 0;   // (runs in which one of ours had to be switched off: the last resort)
const SP = { fits: P.fits, listPlugs: async (io) => io.list(),
             plugCmd: async (io, verb, n) => { if (verb === "off" && ORDER.includes(io.sorted()[n - 1]?.uid)) ownOff++; io.cmd(verb, n); return "ok"; },
             install: async (io, k, progress) => {   // (a refusal from the FM-1 carries its reply, as fm1_plugins.js refusal() gives it)
               progress(0);
               try { io.put(k); } catch (e) { e.reply = `err plugput ${e.code}`; throw e; }
               progress(1); return {}; } };

// the sets: "<commit> main/|dev/ <file> <version> <size> <ram>"; "now": build/kpl and Fune's catalog, as tools/build-web.sh puts them on
const sets = {};
for (const line of readFileSync(join(ROOT, "tools/check/plugin_room_sets.txt"), "utf8").split("\n")) {
  if (!line.trim()) continue;
  const [c, pre, f, v, size, ram] = line.trim().split(/\s+/), key = c + (pre === "main/" ? "" : "-dev");
  (sets[key] ||= {})[f] = { uidText: f, version: +v, size: +size, ramNeed: +ram, sectors: sect(+size), name: f };
}
const kplAt = (f, path) => { const k = P.parseKpl(readFileSync(path)); return { uidText: f, version: k.version, size: k.size, ramNeed: k.ramNeed, sectors: k.sectors, name: f }; };
if (ORDER.every((f) => existsSync(join(ROOT, "build/kpl", f + ".kpl")))) {
  sets.now = {};
  for (const f of ORDER) sets.now[f] = kplAt(f, join(ROOT, "build/kpl", f + ".kpl"));
  for (const [f, file] of [["extra/acid", "acid-2"], ["extra/macro", "macro-3"], ["extra/vector", "vector-3"]])
    sets.now[f] = kplAt(f, join(ROOT, "build/fune-src/extern/fune-plugins/catalog/kpl", file + ".kpl"));
}
const asList = (st, names) => names.filter((f) => st[f]).map((f) => ({ m: { name: f }, data: st[f], k: st[f] }));

// one install run (installAll, with its restarts), then the restart the page gives at the end (rebootOnly), unless `reboot` is off
async function run(dev, st, reboot) {
  const ctx = { io: dev, P: SP, say() {}, bar() {} };
  let n = 0;
  const { r, manual } = await installAll(ctx, asList(st, ORDER), asList(st, EXTRAS), async (io) => { io.boot(); n++; return io; });
  maxRestarts = Math.max(maxRestarts, n); sumRestarts += n; runs++;
  if (r.blocked) throw err("blocked " + r.blocked);
  if (r.restart && reboot && !manual) dev.boot();
  if (reboot && !manual) for (const f of ORDER) if (st[f] && !dev.imgs.some((i) => i.uid === f && i.v >= st[f].version && i.state === "live"))
    throw err(`${f} not live at v${st[f].version}`);
}
async function history(steps, noreboot) {
  const dev = new Dev();
  for (let n = 0; n < steps.length; n++) {
    try { await run(dev, sets[steps[n]], n !== noreboot); }
    catch (e) { return { at: n, code: e.code || e.message, map: dev.map(), free: hole ? hole(dev.list()) : null }; }
  }
  return null;
}
function* subsets(a) { for (let b = 1; b < 1 << a.length; b++) yield a.filter((_, i) => b & (1 << i)); }

let bad = 0;
// hole(): the longest run of free sectors, read from `plugs`
if (hole) {
  const d = new Dev(), k = (uid, size, v = 1) => ({ uidText: uid, version: v, size, ramNeed: 0 });
  const eq = (a, b, what) => { if (a !== b) { console.log(`FAIL hole: ${what}: ${a}, not ${b}`); bad++; } };
  eq(hole(d.list()), REGION, "empty");
  d.put(k("a", 3 * SECTOR)); d.put(k("a", 2 * SECTOR + 1, 2)); d.put(k("c", 100));   // (a v2 waits beside the live a: refused)
  eq(d.list().plugs[1].state + d.list().plugs[1].err, "refused-4", "a new version beside the live one is refused, err -4");
  eq(hole(d.list()), REGION - 7, "three in a row");
  d.cmd("erase", 2);
  eq(hole(d.list()), REGION - 7, "a gap of 3 in front of the free end");
  d.put(k("d", (REGION - 7) * SECTOR));
  eq(hole(d.list()), 3, "only the gap left");
}
// a "no RAM" that is not the FM-1's (linkKpl's, a broken .kpl: no reply) is an error, nothing is erased for it
{
  const d = new Dev(), x = { uidText: "extra/acid", version: 1, size: SECTOR, ramNeed: 0, sectors: 1, name: "x" };
  d.put(x);
  const k = { uidText: "dfam", version: 1, size: SECTOR, ramNeed: 0, sectors: 1, name: "dfam" };
  const P2 = { ...SP, install: async () => { throw Object.assign(new Error("noram"), { code: "noram" }); } };
  let code = null;
  try { await installAll({ io: d, P: P2, say() {}, bar() {} }, [{ m: { name: "dfam" }, data: k, k }], [], async (io) => io); } catch (e) { code = e.code; }
  if (code !== "noram" || d.imgs.length !== 1) { console.log(`FAIL a broken .kpl's noram: ${code}, ${d.imgs.length} images left`); bad++; }
}
const CHAIN = ["bbe5d32", "37e78b2", "fd1f066", "ae98b7e", "1478ffe", "f4550d0", "4305170", "0586c8d-dev", "15196cc-dev", "555d044-dev"];
for (const target of ["555d044-dev", "now"]) {
  if (!sets[target]) { console.log(`${target}: no set (build/kpl missing: tools/build-kpl.sh)`); bad++; continue; }
  const mid = CHAIN.filter((c) => c !== target), fails = {}, first = {};
  let total = 0, early = 0;
  ownOff = 0; maxRestarts = 0; sumRestarts = 0; runs = 0;
  for (const sub of subsets(mid))
    for (const nr of [-1, ...sub.keys()]) {
      total++;
      const res = await history([...sub, target], nr);
      if (res && res.at < sub.length) early++;
      if (res && res.at === sub.length) { fails[res.code] = (fails[res.code] || 0) + 1; first[res.code] ||= `${sub.join(" > ")} > ${target}${nr >= 0 ? ` (no restart after ${sub[nr]})` : ""}: ${res.map}`; }
    }
  const n = Object.values(fails).reduce((a, b) => a + b, 0);
  bad += n;
  console.log(`${target}: ${total} histories, ${n} fail at the last run` + (n ? " " + JSON.stringify(fails) : "") +
              ` (one of ours switched off to make room: ${ownOff} times; stopped at an earlier step: ${early}; restarts per run: max ${maxRestarts}, mean ${(sumRestarts / Math.max(1, runs)).toFixed(3)} over ${runs} runs)`);
  for (const c in first) console.log(`  e.g. ${c}: ${first[c]}`);
  if (target === "now") console.log(`  (now: ${ORDER.map((f) => `${f} v${sets.now[f].version} ${sets.now[f].sectors} sectors`).join(", ")})`);
}
console.log(bad ? `plugin_room: ${bad} FAILED` : "plugin_room: ok");
process.exit(bad ? 1 : 0);
