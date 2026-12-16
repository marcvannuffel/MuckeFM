// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The installer's steps 2 to 4, on the same page and in the same look as step 1: all of MuckeFM's instruments (window.MFM_PLUGINS,
// ../app/mfm_plugins.js) into the FM-1 over its console (Fune's fm1_plugins.js), Web Serial on a computer, WebUSB on Android;
// then the demo songs picked into free song slots, the first loaded; then the Companion (which finds the allowed FM-1 by itself).
import * as P from "../app/fm1_plugins.js";
import { pickPort, preferUsb, knownPort } from "../app/transfer/usbserial.js";
import { Console, listSlots, push } from "../app/transfer/transfer.js";
import { want, free } from "../lib/handoff.js";

// (the Companion or the Archiv open in another tab holds the FM-1: asked to let go now, and before every button here; told when we leave)
want("installer");
document.addEventListener("pointerdown", (e) => { if (e.target.closest("button")) want("installer"); }, true);
addEventListener("pagehide", () => free("installer"));

const $ = (id) => document.getElementById(id);
const say = (t, c = "") => { $("status2").textContent = t; $("status2").className = c; };
const say3 = (t, c = "") => { $("status3").textContent = t; $("status3").className = c; };
const light = (id) => { ["s3", "s4", "s5"].forEach((x) => $(x).classList.toggle("now", x === id)); $(id).scrollIntoView({ behavior: "smooth", block: "center" }); };
const WHY = { playing: "The FM-1 is playing: press STOP, then again.", noroom: "No room left on the FM-1 for this one.",
  full: "The FM-1 holds no more plugins (an older firmware: eight; install the firmware first, step 1).", garbled: "The line was garbled: try again.", noreply: "No answer from the FM-1: unplug, plug in, try again.",
  fetch: "Could not download it: are you online?" };
let busy = false;

// (MuckeFM) what step 2 does, in this order:
//  1. tidy up: older versions of ours, and anything broken or left over (older, bad, refused, skipped), erased (none live is touched);
//  2. ours, each at its latest version, beside the one still live (it replaces it at the next start); where there is no room, room is
//     made from what is not ours (not live: erased; live: switched
//     off, a restart first);
//  3. the extras (EXTRAS), only where there is room left: none is pushed out for them;
//  4. one restart at the end when a new version waits for it (no picking the FM-1 again: the page is done).
const EXTRAS = [{ name: "Acid (303)", url: "../plugins/extra/acid.kpl" }, { name: "Macro", url: "../plugins/extra/macro.kpl" },
                { name: "Vector", url: "../plugins/extra/vector.kpl" }];
const LEFTOVER = new Set(["older", "bad", "refused", "skipped"]);
async function fetchKpl(m) {
  const r = await fetch(m.url); if (!r.ok) throw Object.assign(new Error(m.name), { code: "fetch" });
  const data = new Uint8Array(await r.arrayBuffer());
  return { m, data, k: P.parseKpl(data) };
}
// one pass over a connected FM-1: tidy, ours, extras. -> counts, and whether a restart would free more (old versions live, one switched off)
async function pass(io, ours) {
  const ourUid = new Set(ours.map((o) => o.k.uidText)), latest = Object.fromEntries(ours.map((o) => [o.k.uidText, o.k.version]));
  let dev = await P.listPlugs(io);
  const r = { fresh: 0, had: 0, erased: 0, extra: [], blocked: null, restart: false };
  const erase = async (p) => { say(`Making room: ${p.name || p.uid} v${p.v} out…`); await P.plugCmd(io, "erase", p.n); r.erased++; dev = await P.listPlugs(io); };
  // 1. tidy up (one at a time: the numbers move after an erase)
  for (;;) {
    const p = dev.plugs.find((q) => q.state !== "live" && (LEFTOVER.has(q.state) || (ourUid.has(q.uid) && q.v < latest[q.uid])));
    if (!p) break;
    await erase(p);
  }
  // 2. ours
  for (let i = 0; i < ours.length; i++) {
    const { m, data, k } = ours[i];
    if (dev.plugs.some((p) => p.uid === k.uidText && p.v >= k.version && p.state !== "bad")) { r.had++; continue; }
    while (!P.fits(k, dev).ok) {   // room from what is not ours: not live first (erased), then a live one (off: gone after a restart)
      const other = dev.plugs.filter((p) => !ourUid.has(p.uid));
      const idle = other.find((p) => p.state !== "live");
      if (idle) { await erase(idle); continue; }
      const live = other.find((p) => p.state === "live" && p.on);
      if (live) { say(`Making room: ${live.name || live.uid} off (gone after a restart)…`); await P.plugCmd(io, "off", live.n); dev = await P.listPlugs(io); }
      r.blocked = m.name;
      r.restart = !!live || dev.plugs.some((p) => ourUid.has(p.uid) && p.state === "live" && p.v < latest[p.uid]);
      return r;
    }
    await P.install(io, data, (p) => { say(`${m.name} (${i + 1}/${ours.length})… ${Math.round(p * 100)}%`); $("bar2").value = Math.round((i + p) / ours.length * 80); });
    r.fresh++; dev = await P.listPlugs(io);
  }
  // 3. the extras, where there is room (none is pushed out for them)
  for (let i = 0; i < EXTRAS.length; i++) {
    let x;
    try { x = await fetchKpl(EXTRAS[i]); } catch (_) { continue; }
    if (dev.plugs.some((p) => p.uid === x.k.uidText && p.v >= x.k.version && p.state !== "bad")) continue;
    if (!P.fits(x.k, dev).ok) continue;
    try {
      await P.install(io, x.data, (p) => { say(`Extra: ${x.m.name}… ${Math.round(p * 100)}%`); $("bar2").value = 80 + Math.round((i + p) / EXTRAS.length * 20); });
      r.extra.push(x.m.name); dev = await P.listPlugs(io);
    } catch (e) { if (e.code !== "noroom" && e.code !== "full" && e.code !== "noram") throw e; }
  }
  r.restart = dev.plugs.some((p) => p.state === "new") || dev.plugs.some((p) => ourUid.has(p.uid) && p.state === "live" && p.v < latest[p.uid]);
  return r;
}
// `reboot`, asked again while the FM-1 still writes a file (busy, right after the firmware's first start). 1 it restarts
async function askReboot(io) {
  let r = "";
  for (let t = 0; t < 10; t++) {
    try { r = await io.ask("reboot", 3000); } catch (_) { r = ""; }
    if (!/busy/.test(r)) break;
    say("The FM-1 is still writing a file: restarting it in a moment…");
    await new Promise((res) => setTimeout(res, 1000));
  }
  return /^ok/.test(r);
}
// the last restart: asked, the port let go, nothing to find again (the plugins go live as it starts)
async function rebootOnly(io) {
  const ok = await askReboot(io);
  try { await io.close(); } catch (_) {}
  return ok;
}
// the FM-1 restarted from here (its console's `reboot`, MuckeFM 0.1.0 on): the port closed, the FM-1 found again. 0: it does not know it
async function restart(io) {
  if (!(await askReboot(io))) return 0;
  try { await io.close(); } catch (_) {}
  say("Restarting the FM-1… (it comes back by itself, ~10 s)");
  await new Promise((res) => setTimeout(res, 4000));
  for (let t = 0; t < (preferUsb() ? 12 : 30); t++) {   // (it comes back on USB after its boot: the same allowed device)
    const port = await knownPort();
    if (port) try { const nio = await P.consoleIo(port); await nio.ask("ver", 1500); return nio; } catch (_) {}
    await new Promise((res) => setTimeout(res, 1000));
  }
  // Android: the FM-1 back after its restart is a new device to Chrome (no serial number: the permission went with the old one),
  // and only a tap may open the list again: a button for it, the installation goes on from there
  if (preferUsb()) for (let t = 0; t < 3; t++) {
    const port = await tapToPick();
    if (!port) break;
    try { const nio = await P.consoleIo(port); await nio.ask("ver", 1500); return nio; }
    catch (_) { say("That was not the FM-1 as it is now (Android may list it twice): tap Continue again, and the other MuckeFM.", "bad"); }
  }
  return null;
}
// a button under the bar: tapped, the device list opens (a tap is what Chrome asks for). -> the port, or null (cancelled)
function tapToPick() {
  return new Promise((done) => {
    const b = document.createElement("button");
    b.className = $("ins").className; b.textContent = "Continue: pick MuckeFM";
    $("bar2").after(b);
    say("The FM-1 restarted. Tap Continue, then in the list at the top MuckeFM (listed twice? try the last one) and Verbinden / Connect: the installation goes on.");
    b.onclick = async () => { b.remove(); try { done(await pickPort()); } catch (_) { done(null); } };
  });
}
async function go() {
  if (busy) return;
  const list = window.MFM_PLUGINS || [];
  let io = null, port;
  say("");   // (an older message goes)
  await want("installer");
  port = await knownPort();
  if (!port) say(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");   // (allowed before: no list)
  if (!port) try { port = await pickPort(); } catch (_) { say("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up. Not in the list: unplug, plug in, wait for the MUCKE FM logo, then again.", "bad"); return; }
  busy = true; $("ins").disabled = true; $("bar2").hidden = false; $("bar2").value = 0;
  try {
    say("Connecting…");
    io = await P.consoleIo(port);
    if (await P.isPlaying(io)) throw Object.assign(new Error("playing"), { code: "playing" });
    const ours = [];
    for (const m of list) ours.push(await fetchKpl(m));
    const tot = { fresh: 0, had: 0, erased: 0, extra: [] };
    // check everything, install what is missing or older, and restart once at the end when something waits for it: the new versions
    // went in beside the live ones (firmware from 14 Dec on: 16 places, 4 KB), so nothing has to go first. Only when the FM-1 is
    // truly full does a restart come first (a live plugin that is not ours switched off), then the pass goes on once more
    let r, restarts = 0, manual = false;
    for (;;) {
      r = await pass(io, ours);
      tot.fresh += r.fresh; tot.erased += r.erased; tot.extra.push(...r.extra); tot.had = r.had;
      if (!r.blocked || !r.restart || restarts >= 2) break;
      const nio = await restart(io);
      if (nio === 0) { manual = true; break; }        // (an older firmware: no `reboot`)
      if (!nio) { io = null; throw Object.assign(new Error("gone"), { code: "gone" }); }
      io = nio; restarts++;
    }
    $("bar2").value = 100;
    if (r.blocked && !r.restart) throw Object.assign(new Error(r.blocked), { code: "noroom" });
    const done = `${tot.fresh} of ours installed${tot.had && !tot.fresh ? " (all there already)" : ""}${tot.erased ? `, ${tot.erased} old ones out` : ""}` +
                 (tot.extra.length ? `; extras: ${tot.extra.join(", ")}` : "");
    if (r.blocked || manual)
      say(`${done}. Restart the FM-1 once (off, on)${r.blocked ? ", then Install again: the rest goes on then" : ": then they are live"}.`, r.blocked ? "bad" : "ok");
    else if (r.restart) {   // the last step: one restart, nothing to pick again afterwards
      const ok = await rebootOnly(io); io = null;
      say(ok ? `Done: ${done}. The FM-1 restarts now (~10 s); then they are live – pick them with ALGORITHM on the SYNTH page.`
             : `Done: ${done}. Restart the FM-1 once (off, on): then they are live.`, "ok");
    }
    else say(`Done: ${done}. Pick them with ALGORITHM on the SYNTH page.`, "ok");
    $("ins").textContent = "Install again";
    if (!r.blocked) light("s4");
  } catch (e) {
    say(e.code === "gone" ? "The FM-1 did not come back after its restart: unplug, plug in, then Install again – it goes on where it stopped." :
        (WHY[e.code] || "Stopped: " + e.message) + (e.code === "noroom" ? ` (${e.message})` : ""), "bad");
  } finally {
    busy = false; $("ins").disabled = false;
    if (io) io.close().catch(() => {});
  }
}

// step 3: the songs picked, each into a free song slot (or the one it has from before); none free: only the first asks to replace slot 6. The
// first is loaded
async function song() {
  if (busy) return;
  const picks = [...document.querySelectorAll(".pick:checked")].map((x) => ({ file: x.value, name: x.dataset.name }));
  if (!picks.length) { say3("Pick a song first.", "bad"); return; }
  let port = await knownPort(), con = null;
  if (!port) { say3(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");
    try { port = await pickPort(); } catch (_) { say3("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up.", "bad"); return; } }
  busy = true; $("song").disabled = true;
  try {
    say3("Connecting…");
    con = new Console(port); await con.open();
    const slots = (await listSlots(con)).song, put = [], left = [];
    for (const p of picks) {
      const had = slots.indexOf(p.name.toUpperCase()) + 1;
      if (had && !confirm(`Song slot ${had} already holds ${p.name}. Put this one over it? (Changes of yours in it are lost.)`)) { put.push({ ...p, n: had, kept: true }); continue; }
      let n = had || slots.findIndex((x) => x === null) + 1;
      if (!n && !put.length && !left.length && confirm(`All six song slots are used. Replace slot 6 (“${slots[5] || "unnamed"}”) with ${p.name}?`)) n = 6;
      if (!n) { left.push(p.name); continue; }
      say3(`Writing ${p.name} into song slot ${n}…`);
      const r = await fetch(`../demo-set/${p.file}.krs`);
      if (!r.ok) throw new Error(`${p.name} could not be fetched`);
      const f = await push(con, "song", n, new Uint8Array(await r.arrayBuffer()));
      slots[n - 1] = p.name.toUpperCase(); put.push({ ...p, n });
      if (f.queued) { say3(`${p.name} waits for slot ${n}: press STOP on the FM-1, it is written then. Then put the rest on.`, "ok"); light("s5"); return; }
    }
    const no = left.length ? ` No free slot for ${left.join(", ")}: free one in the Companion (tab 5, Songs), then again.` : "";
    if (!put.length) { say3(`Nothing changed.${no}`, "bad"); return; }
    const r = await con.ask(`load ${put[0].n}`, 4000), where = put.map((p) => `${p.name} (${p.n})`).join(", ");
    say3(r.startsWith("ok") ? `On the FM-1, by song slot: ${where}. ${put[0].name} is loaded: press PLAY. The others: SAVE, pick one.${no}`
                            : `On the FM-1, by song slot: ${where}. Load one on the SAVE page (it said: ${r.slice(0, 40)}).${no}`, "ok");
    $("song").textContent = "Put them on again";
    light("s5");
  } catch (e) {
    say3({ playing: "The FM-1 is playing: press STOP, then again.", busy: "The FM-1 is still writing another file: a moment, then again.", garbled: "The line was garbled: try again." }[e.code] || "Stopped: " + (e.reply || e.message), "bad");
  } finally {
    busy = false; $("song").disabled = false;
    if (con) con.close().catch(() => {});
  }
}
$("song").onclick = song;

if (!navigator.serial && !navigator.usb) { $("ins").disabled = true; say("This browser can't reach USB: Chrome or Edge on a computer or Android.", "bad"); }
else $("ins").onclick = go;
if (preferUsb()) {   // (Android's chooser lists the FM-1 small at the top, and its Connect stays grey until it is tapped: said before)
  const h = document.createElement("p"); h.className = "readout pickhint";
  h.innerHTML = "<b>Then a list opens at the top.</b> Tap <b>MuckeFM</b> in it – only then does <b>Verbinden / Connect</b> light up. If <b>MuckeFM</b> shows twice (Android keeps the FM-1 from before its restart): Cancel, unplug the cable, plug it in again, Install again.";
  $("ins").parentNode.before(h);
  const st = document.createElement("style"); st.textContent = ".pickhint { border-color: var(--go) !important; color: var(--head); margin-bottom: 12px; }"; document.head.append(st);
}
