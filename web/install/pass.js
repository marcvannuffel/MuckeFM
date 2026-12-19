// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// Step 2's logic without the page: one pass over a connected FM-1 (tidy, ours, extras) and the passes with restarts between them.
// No DOM: instruments.js hands it the page's messages and bar, tools/check/plugin_room.mjs a simulated FM-1.
//   ctx = { io, P (Fune's fm1_plugins.js), say(text), bar(0..100) }; ours and extras: [{ m: { name }, data, k: parseKpl(data) }]

// (MuckeFM) what a pass does, in this order:
//  1. tidy up: older versions of ours, and anything broken or left over (older, bad, refused, skipped), erased (none live is touched);
//  2. ours, each at its latest version, beside the one still live (it replaces it at the next start); where there is no room, room is
//     made from what is not ours (not live: erased; live: switched off, a restart first);
//  3. the extras, only where there is room left and a gap for our largest stays free after them: none is pushed out for them;
//  4. (installAll) a restart between passes when one would free room.
// Room is one unbroken run: the FM-1 puts an image in the first gap of free sectors long enough for it (k_image_place) and its RAM
// in the first gap of the pool (k_image_ram_place). Fune's fits() adds up the free sectors and the RAM wherever they are, so a yes
// from it is only "probably": the flash is checked here against the longest gap (hole), and a "no room"/"no RAM" from the FM-1 itself
// (the RAM's places are not listed) makes room the same way and tries again.
const LEFTOVER = new Set(["older", "bad", "refused", "skipped"]);
const NOROOM = new Set(["noroom", "noram", "full"]);
export const PL_LO = 0x97000, SECTOR = 4096;   // fm1_plugins.c: the plugins' region starts there, whole sectors

// the images' places in the region from `plugs` (at=, bytes=), in sectors: k_image_scan gives one its size in whole sectors, one
// sector when the size is not sound
function spans(dev) {
  return dev.plugs.map((p) => ({ off: Math.floor((p.at - PL_LO) / SECTOR), len: p.bytes >= 64 ? Math.ceil(p.bytes / SECTOR) : 1 }))
    .sort((a, b) => a.off - b.off);
}
const areaOf = (dev, sp) => Math.floor(dev.free / SECTOR) + sp.reduce((a, s) => a + s.len, 0);
function longest(sp, area) {
  let at = 0, best = 0;
  for (const s of sp) { best = Math.max(best, s.off - at); at = Math.max(at, s.off + s.len); }
  return Math.max(best, area - at);
}
// the longest run of free sectors: the largest image the FM-1 can take now
export function hole(dev) {
  const sp = spans(dev);
  if (sp.some((s) => s.off < 0)) return Math.floor(dev.free / SECTOR);   // (places not listed: only the sum is known)
  return longest(sp, areaOf(dev, sp));
}
// the longest run left after an image of `sectors` went into the first gap that takes it (k_image_place); -1: it does not go in
export function holeAfter(dev, sectors) {
  const sp = spans(dev), area = areaOf(dev, sp);
  if (sp.some((s) => s.off < 0)) return Math.floor(dev.free / SECTOR) - sectors;
  let at = 0;
  for (const s of sp) { if (s.off >= at + sectors) break; at = Math.max(at, s.off + s.len); }
  if (at + sectors > area) return -1;
  return longest([...sp, { off: at, len: sectors }].sort((a, b) => a.off - b.off), area);
}
// the longest run of free sectors once image p is gone (erased)
export function holeWithout(dev, p) {
  const len = p.bytes >= 64 ? Math.ceil(p.bytes / SECTOR) : 1;
  return hole({ ...dev, free: dev.free + len * SECTOR, plugs: dev.plugs.filter((q) => q !== p) });
}
// whether k goes in now: Fune's fits() (the sums, the list's places) and one unbroken run of flash for it
export const fitsNow = (P, k, dev) => P.fits(k, dev).ok && hole(dev) >= k.sectors;

// one pass over a connected FM-1. -> counts, whether one of ours is blocked, and whether a restart would free more or make new ones live
export async function pass(ctx, ours, extras = []) {
  const { P, say, bar } = ctx, io = ctx.io;
  const ourUid = new Set(ours.map((o) => o.k.uidText)), latest = Object.fromEntries(ours.map((o) => [o.k.uidText, o.k.version]));
  let dev = await P.listPlugs(io);
  const r = { fresh: 0, had: 0, erased: 0, extra: [], blocked: null, restart: false, waiting: false };
  const erase = async (p) => { say(`Making room: ${p.name || p.uid} v${p.v} out…`); await P.plugCmd(io, "erase", p.n); r.erased++; dev = await P.listPlugs(io); };
  const off = async (p) => { say(`Making room: ${p.name || p.uid} off (gone after a restart)…`); await P.plugCmd(io, "off", p.n); dev = await P.listPlugs(io); };
  // a new version written beside the live one of its id: the FM-1 loads it from the next start (plugend: refused, err -4 K_PLUG_E_TAKEN)
  const waits = (p) => p.state === "new" || (p.state === "refused" && p.err === -4 &&
    dev.plugs.some((q) => q.uid === p.uid && q.state === "live" && q.v < p.v));
  // a restart frees room: a live one switched off goes (off, then erased), a live one with a newer copy waiting becomes older (erased)
  const restartFrees = () => dev.plugs.some((p) => p.state === "live" && (!p.on || dev.plugs.some((q) => q !== p && q.uid === p.uid && q.v > p.v && q.on && waits(q))));
  // room for k: from what is not ours, one not live erased (-> true: try again), else a live one switched off (gone after a restart)
  // and the pass ends blocked: a restart frees room then (restartFrees). When none would: k's own older version, still live, is
  // switched off (k is missing from the next start until it goes in, right after it), if its flash then leaves k a gap
  const makeRoom = async (k, name) => {
    const other = dev.plugs.filter((p) => !ourUid.has(p.uid));
    const idle = other.find((p) => p.state !== "live");
    if (idle) { await erase(idle); return true; }
    const live = other.find((p) => p.state === "live" && p.on);
    if (live) await off(live);
    r.blocked = name;
    r.restart = restartFrees();
    if (!r.restart) {
      const own = dev.plugs.find((p) => p.uid === k.uidText && p.state === "live" && p.on && p.v < k.version);
      if (own && holeWithout(dev, own) >= k.sectors) { await off(own); r.restart = true; }
    }
    r.waiting = dev.plugs.some(waits);
    return false;
  };
  // 1. tidy up (one at a time: the numbers move after an erase); a new version waiting for the restart stays
  for (;;) {
    const keep = (q) => waits(q) && (!ourUid.has(q.uid) || q.v >= latest[q.uid]);
    const p = dev.plugs.find((q) => q.state !== "live" && !keep(q) && (LEFTOVER.has(q.state) || (ourUid.has(q.uid) && q.v < latest[q.uid])));
    if (!p) break;
    await erase(p);
  }
  // 2. ours
  for (let i = 0; i < ours.length; i++) {
    const { m, data, k } = ours[i];
    if (dev.plugs.some((p) => p.uid === k.uidText && p.v >= k.version && p.state !== "bad")) { r.had++; continue; }
    for (;;) {
      if (!fitsNow(P, k, dev)) { if (await makeRoom(k, m.name)) continue; return r; }
      try {
        await P.install(io, data, (p) => { say(`${m.name} (${i + 1}/${ours.length})… ${Math.round(p * 100)}%`); bar(Math.round((i + p) / ours.length * 80)); });
        break;
      } catch (e) {   // (refused before anything is written: the RAM's gaps, or an older firmware's eight places)
        if (!NOROOM.has(e.code) || e.reply === undefined) throw e;   // (the FM-1 said so: not linkKpl on a broken .kpl)
        dev = await P.listPlugs(io);
        if (await makeRoom(k, m.name)) continue;
        return r;
      }
    }
    r.fresh++; dev = await P.listPlugs(io);
  }
  // 3. the extras, where there is room, and only when a gap for the largest of ours stays free after them (the next update goes in)
  const big = Math.max(0, ...ours.map((o) => o.k.sectors)), bigRam = Math.max(0, ...ours.map((o) => (o.k.ramNeed + 3) & ~3));
  for (let i = 0; i < extras.length; i++) {
    const x = extras[i];
    if (dev.plugs.some((p) => p.uid === x.k.uidText && p.v >= x.k.version && p.state !== "bad")) continue;
    if (!fitsNow(P, x.k, dev) || holeAfter(dev, x.k.sectors) < big || dev.ram + ((x.k.ramNeed + 3) & ~3) + bigRam > dev.pool) continue;
    try {
      await P.install(io, x.data, (p) => { say(`Extra: ${x.m.name}… ${Math.round(p * 100)}%`); bar(80 + Math.round((i + p) / extras.length * 20)); });
      r.extra.push(x.m.name); dev = await P.listPlugs(io);
    } catch (e) { if (!NOROOM.has(e.code) || e.reply === undefined) throw e; dev = await P.listPlugs(io); }
  }
  r.waiting = dev.plugs.some(waits);
  r.restart = r.waiting || restartFrees();
  return r;
}

// the passes: check everything, install what is missing or older; when a pass is blocked and a restart would free room, the FM-1
// restarts (restart(io) -> the console again, or 0: this firmware cannot restart from here) and the pass goes on. Each restart frees
// something (one plugin not ours switched off at a time, so the others stay where room allows): at most MAX_RESTARTS.
// -> { r: the last pass, tot, manual }; ctx.io is the console in use afterwards
const MAX_RESTARTS = 8;
export async function installAll(ctx, ours, extras, restart) {
  const tot = { fresh: 0, had: 0, erased: 0, extra: [] };
  let r, restarts = 0, manual = false;
  for (;;) {
    r = await pass(ctx, ours, extras);
    tot.fresh += r.fresh; tot.erased += r.erased; tot.extra.push(...r.extra); tot.had = r.had;
    if (!r.blocked || !r.restart || restarts >= MAX_RESTARTS) break;
    const nio = await restart(ctx.io);
    if (nio === 0) { manual = true; break; }        // (an older firmware: no `reboot`)
    ctx.io = nio; restarts++;
  }
  return { r, tot, manual };
}
