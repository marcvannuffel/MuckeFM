// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The installer's steps 2 to 4, on the same page and in the same look as step 1: all of MuckeFM's instruments (window.MFM_PLUGINS,
// ../app/mfm_plugins.js) into the FM-1 over its console (Fune's fm1_plugins.js), Web Serial on a computer, WebUSB on Android;
// then the demo songs picked into free song slots, the first loaded; then the Companion (which finds the allowed FM-1 by itself).
import * as P from "../app/fm1_plugins.js";
import { pickPort, preferUsb, knownPort } from "../app/transfer/usbserial.js";
import { Console, listSlots, push } from "../app/transfer/transfer.js";
import { want, free } from "../lib/handoff.js";
import { installAll } from "./pass.js";
import { installEverything, STEP } from "./all.js";

// (the Companion or the Archiv open in another tab holds the FM-1: asked to let go now, and before every button here; told when we leave)
want("installer");
document.addEventListener("pointerdown", (e) => { if (e.target.closest("button")) want("installer"); }, true);
addEventListener("pagehide", () => free("installer"));

const $ = (id) => document.getElementById(id);
const say = (t, c = "") => { $("status2").textContent = t; $("status2").className = c; };
const say3 = (t, c = "") => { $("status3").textContent = t; $("status3").className = c; };
// (top: while Install everything runs, its bar: the Continue buttons go under it, and the page stays where it is)
let top = null;
const light = (id) => { ["s3", "s4", "s5"].forEach((x) => $(x).classList.toggle("now", x === id)); if (!top) $(id).scrollIntoView({ behavior: "smooth", block: "center" }); };
const sleep = (ms) => new Promise((res) => setTimeout(res, ms));
const WHY = { playing: "The FM-1 is playing: press STOP, then again.", noroom: "No room left on the FM-1 for this one.",
  full: "The FM-1 holds no more plugins (an older firmware: eight; install the firmware first, step 1).", garbled: "The line was garbled: try again.", noreply: "No answer from the FM-1: unplug, plug in, try again.",
  fetch: "Could not download it: are you online?",
  inuse: "The FM-1's connection is in use: another tab (the Companion, the Archiv, the app, an installer) or a program has it. Close that, then click again." };
// (a tab asked to let go may need a moment longer to close: ask again and retry, then say so)
async function opened(open) {
  for (let i = 0; ; i++) {
    try { return await open(); }
    catch (e) { if (e.code !== "inuse" || i >= 3) throw e; await want("installer"); await new Promise((r) => setTimeout(r, 800)); }
  }
}
let busy = false;
// Install everything runs: the single steps' buttons (here and page.js's Connect/Install) do nothing until it ends
let running = false;
document.addEventListener("click", (e) => {
  if (running && e.target.closest("#ins, #song, #find, #go")) { e.preventDefault(); e.stopImmediatePropagation(); }
}, true);
// (once a port was ever seen: the FM-1 is only slow to come back, no tap needed; never seen: a tap is what Chrome needs)
let seen = false;
const known = async () => { const p = await knownPort(); if (p) seen = true; return p; };
const NEVER_TRIES = 4;   // failed tries before the tap button shows on a computer that never allowed the port

// (MuckeFM) what step 2 does (pass.js, where the steps are told): tidy up, ours at their latest version (room made from what is not
// ours where there is none), the extras where room is left, and one restart at the end when a new version waits for it
const EXTRAS = [{ name: "Acid (303)", url: "../plugins/extra/acid.kpl" }, { name: "Macro", url: "../plugins/extra/macro.kpl" },
                { name: "Vector", url: "../plugins/extra/vector.kpl" }];
async function fetchKpl(m) {
  const r = await fetch(m.url); if (!r.ok) throw Object.assign(new Error(m.name), { code: "fetch" });
  const data = new Uint8Array(await r.arrayBuffer());
  return { m, data, k: P.parseKpl(data) };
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
  await sleep(4000);
  const l = await reach(preferUsb() ? 12 : 30, preferUsb());
  return l ? l.io : null;
}
// the FM-1 on its console: `tries` times a second the allowed one, then (tap) up to three taps on Continue. -> { port, io } or null
async function reach(tries, tap) {
  for (let t = 0; t < tries; t++) {   // (it comes back on USB after its boot: the same allowed device)
    const port = await known();
    if (port) try { const io = await P.consoleIo(port); await io.ask("ver", 1500); return { port, io }; } catch (_) {}
    if (tap && !seen && !preferUsb() && t + 1 >= NEVER_TRIES) break;   // (never allowed on this computer: no waiting 30 s for nothing)
    if (t < tries - 1) await sleep(1000);
  }
  // Android: the FM-1 back after its restart is a new device to Chrome (no serial number: the permission went with the old one),
  // and only a tap may open the list again: a button for it, the installation goes on from there. (Install everything: on a computer
  // too, when the FM-1 was never allowed before: its console only comes with the firmware of step 1)
  if (tap) for (let t = 0; t < 3; t++) {
    const port = await tapToPick();
    if (!port) break;
    try { const io = await P.consoleIo(port); await io.ask("ver", 1500); return { port, io }; }
    catch (_) { say("That was not the FM-1 as it is now (Android may list it twice): tap Continue again, and the other MuckeFM.", "bad"); }
  }
  return null;
}
// a button under the bar: tapped, the device list opens (a tap is what Chrome asks for). -> the port, or null (cancelled)
function tapToPick() {
  return new Promise((done) => {
    const b = document.createElement("button");
    b.className = $("ins").className; b.textContent = "Continue: pick MuckeFM";
    (top || $("bar2")).after(b);
    say(preferUsb() ? "The FM-1 restarted. Tap Continue, then in the list at the top MuckeFM (listed twice? try the last one) and Verbinden / Connect: the installation goes on."
                    : "Click Continue, then pick the FM-1 in the list and Connect: the installation goes on.");
    b.onclick = async () => { b.remove(); try { done(await pickPort()); } catch (_) { done(null); } };
  });
}
// step 2. link: { port, io } already open (Install everything), else the FM-1 is asked for here.
// -> { ok, why, names, restarted, note } (what Install everything goes on with; the button itself only shows the page)
async function go(link) {
  if (busy) { if (link && link.io) link.io.close().catch(() => {}); return { ok: false, why: "Another step is still running." }; }
  const list = window.MFM_PLUGINS || [];
  let io = link ? link.io : null, port = link ? link.port : null, out = { ok: false };
  say("");   // (an older message goes)
  await want("installer");
  if (!port) port = await knownPort();
  if (!port) say(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");   // (allowed before: no list)
  if (!port) try { port = await pickPort(); } catch (_) { say("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up. Not in the list: unplug, plug in, wait for the MUCKE FM logo, then again.", "bad"); return { ok: false, why: $("status2").textContent }; }
  busy = true; $("ins").disabled = true; $("bar2").hidden = false; $("bar2").value = 0;
  try {
    say("Connecting…");
    if (!io) io = await opened(() => P.consoleIo(port));
    if (await P.isPlaying(io)) throw Object.assign(new Error("playing"), { code: "playing" });
    const ours = [];
    for (const m of list) ours.push(await fetchKpl(m));
    const extras = [];
    for (const m of EXTRAS) try { extras.push(await fetchKpl(m)); } catch (_) {}   // (an extra that does not come is left out)
    // check everything, install what is missing or older, and restart once at the end when something waits for it: the new versions
    // went in beside the live ones (firmware from 14 Dec on: 16 places, 4 KB), so nothing has to go first. Only when there is no
    // unbroken room left does a restart come first (a live plugin switched off), then the pass goes on (pass.js installAll)
    const ctx = { io, P, say, bar: (v) => { $("bar2").value = v; } };
    const again = async (old) => {
      const nio = await restart(old);
      if (nio === null) { io = null; throw Object.assign(new Error("gone"), { code: "gone" }); }
      if (nio) io = nio;
      return nio;
    };
    const { r, tot, manual } = await installAll(ctx, ours, extras, again);
    io = ctx.io;
    $("bar2").value = 100;
    // blocked, and neither a restart nor anything else frees room: no room. Blocked while a restart would free room or new versions
    // wait for one: said plainly, restart, then Install again
    if (r.blocked && !r.restart && !r.waiting) throw Object.assign(new Error(r.blocked), { code: "noroom" });
    const done = `${tot.fresh} of ours installed${tot.had && !tot.fresh ? " (all there already)" : ""}${tot.erased ? `, ${tot.erased} old ones out` : ""}` +
                 (tot.extra.length ? `; extras: ${tot.extra.join(", ")}` : "");
    out = { ok: !r.blocked, names: list.map((m) => m.name).concat(tot.extra), restarted: false };
    if (r.blocked)
      say(`Not all in yet (${r.blocked} is missing). Restart the FM-1 (off, on), then press Install again: the rest goes in then. So far: ${done}.`, "bad");
    else if (manual) {
      say(`${done}. Restart the FM-1 once (off, on): then they are live.`, "ok");
      out.note = "Restart the FM-1 once (off, on): then the instruments are live.";
    }
    else if (r.restart) {   // the last step: one restart, nothing to pick again afterwards
      const ok = await rebootOnly(io); io = null;
      out.restarted = ok; if (!ok) out.note = "Restart the FM-1 once (off, on): then the instruments are live.";
      say(ok ? `Done: ${done}. The FM-1 restarts now (~10 s); then they are live – pick them with ALGORITHM on the SYNTH page.`
             : `Done: ${done}. Restart the FM-1 once (off, on): then they are live.`, "ok");
    }
    else say(`Done: ${done}. Pick them with ALGORITHM on the SYNTH page.`, "ok");
    $("ins").textContent = "Install again";
    if (!r.blocked) light("s4");
  } catch (e) {
    say(e.code === "gone" ? "The FM-1 did not come back after its restart: unplug, plug in, then Install again – it goes on where it stopped." :
        (WHY[e.code] || "Stopped: " + e.message) + (e.code === "noroom" ? ` (${e.message})` : ""), "bad");
    out = { ok: false };
  } finally {
    busy = false; $("ins").disabled = running;
    if (io) io.close().catch(() => {});
  }
  if (!out.ok) out.why = $("status2").textContent;
  return out;
}

// step 3: the songs picked, each into a free song slot (or the one it has from before); none free: only the first asks to replace slot 6. The
// first is loaded
// given: the FM-1's port (Install everything: a song already in its slot is then kept without asking).
// -> { ok, why, where, loaded } (what Install everything says at the end; the button itself only shows the page)
async function song(given) {
  if (busy) return { ok: false, why: "Another step is still running." };
  const auto = !!given, fail = () => ({ ok: false, why: $("status3").textContent });
  const fresh = !!($("fresh") && $("fresh").checked);   // (ticked: a song already in its slot is put over again, as it ships)
  const picks = [...document.querySelectorAll(".pick:checked")].map((x) => ({ file: x.value, name: x.dataset.name, slot: x.dataset.slot }));
  if (!picks.length) { say3("Pick a song first.", "bad"); return fail(); }
  let port = given || await knownPort(), con = null, out = null;
  if (!port) { say3(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");
    try { port = await pickPort(); } catch (_) { say3("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up.", "bad"); return fail(); } }
  busy = true; $("song").disabled = true;
  try {
    say3("Connecting…");
    con = await opened(async () => { const c = new Console(port); await c.open(); return c; });
    const slots = (await listSlots(con)).song, put = [], left = [];
    for (const p of picks) {
      const had = slots.indexOf(p.slot) + 1;
      if (had && !fresh && (auto || !confirm(`Song slot ${had} already holds ${p.name}. Put this one over it? (Changes of yours in it are lost.)`))) { put.push({ ...p, n: had, kept: true }); continue; }
      let n = had || slots.findIndex((x) => x === null) + 1;
      if (!n && !put.length && !left.length && confirm(`All six song slots are used. Replace slot 6 (“${slots[5] || "unnamed"}”) with ${p.name}?`)) n = 6;
      if (!n) { left.push(p.name); continue; }
      say3(`Writing ${p.name} into song slot ${n}…`);
      const r = await fetch(`../../demo-set/${p.file}.krs`);
      if (!r.ok) throw new Error(`${p.name} could not be fetched`);
      const f = await push(con, "song", n, new Uint8Array(await r.arrayBuffer()));
      slots[n - 1] = p.slot; put.push({ ...p, n });
      if (f.queued) { say3(`${p.name} waits for slot ${n}: press STOP on the FM-1, it is written then. Then put the rest on.`, "ok"); light("s5"); return { ok: false, why: $("status3").textContent }; }
    }
    const no = left.length ? ` No free slot for ${left.join(", ")}: free one in the Companion (tab 5, Songs), then again.` : "";
    if (!put.length) { say3(`Nothing changed.${no}`, "bad"); return fail(); }
    const r = await con.ask(`load ${put[0].n}`, 4000), where = put.map((p) => `${p.name} (${p.n})`).join(", ");
    say3(r.startsWith("ok") ? `On the FM-1, by song slot: ${where}. ${put[0].name} is loaded: press PLAY. The others: SAVE, pick one.${no}`
                            : `On the FM-1, by song slot: ${where}. Load one on the SAVE page (it said: ${r.slice(0, 40)}).${no}`, "ok");
    $("song").textContent = "Put them on again";
    light("s5");
    out = { ok: true, where, loaded: r.startsWith("ok") ? put[0].name : "" };
  } catch (e) {
    say3({ playing: "The FM-1 is playing: press STOP, then again.", busy: "The FM-1 is still writing another file: a moment, then again.", garbled: "The line was garbled: try again.", inuse: WHY.inuse }[e.code] || "Stopped: " + (e.reply || e.message), "bad");
  } finally {
    busy = false; $("song").disabled = running;
    if (con) con.close().catch(() => {});
  }
  return out || fail();
}
$("song").onclick = () => song();

// step 1 for Install everything: page.js's own Connect and Install (its checks, its tick, its messages), skipped when the FM-1 already
// runs this package (what page.js tells under Connect, found.dataset.fw, tools/rebrand_installer.py)
async function firmware() {
  await $("find").onclick();
  const f = $("found");
  if ($("s2").hidden) return { ok: false, why: f.textContent };
  if (f.dataset.fw === "current") return { ok: true, skipped: true, name: f.dataset.name };
  $("agree").checked = $("agreeall").checked; $("agree").onchange();   // (the same tick, given once at the top)
  if ($("go").disabled) return { ok: false, why: $("status").textContent || "Tick “At my own risk” first." };
  await $("go").onclick();
  return $("status").className === "ok" ? { ok: true, name: f.dataset.name } : { ok: false, why: $("status").textContent };
}
// Install everything (all.js): one line and one bar at the top, fed by the step that runs (its own line and bar below)
const SRC = { 1: ["status", "bar", 0, 45], 2: ["status2", "bar2", 45, 40], 3: ["status3", null, 85, 15] };
async function everything() {
  if (busy || !$("agreeall").checked) return;
  let at = 1, seen = "";
  const line = (t, c = "", bare = false) => { $("statusall").textContent = bare ? t : `Step ${at} of 3, ${STEP[at]}: ${t}`; $("statusall").className = c; };
  const tell = (n, t, c = "") => {   // (the end, done or stopped, names its step itself)
    at = n; seen = $(SRC[n][0]).textContent; line(t, c, !!c);
    $("barall").value = c === "ok" ? 100 : Math.max(+$("barall").value, SRC[n][2]);
  };
  const feed = setInterval(() => {   // (what the step says below, said here too)
    const [st, bar, from, span] = SRC[at], t = $(st).textContent;
    if (t && t !== seen) { seen = t; line(t, $(st).className === "bad" ? "bad" : ""); }
    if (bar && !$(bar).hidden) $("barall").value = Math.max(+$("barall").value, from + span * $(bar).value / 100);
  }, 250);
  document.documentElement.classList.add("allrun"); top = $("barall");
  $("all").disabled = true; $("barall").hidden = false; $("barall").value = 0;
  running = true; $("ins").disabled = true; $("song").disabled = true;
  known();   // (not awaited: step 1 must start inside the click; tells reach() whether the port was ever allowed)
  try {
    // (back after a restart: first a moment, so the FM-1 that is just going down is not taken for the one coming back)
    const back = async (fresh) => { if (fresh) await sleep(4000); return reach(fresh ? (preferUsb() ? 12 : 30) : 1, true); };
    const r = await installEverything({ firmware, back,
                                        instruments: go, songs: song }, tell);
    if (r.ok) { $("all").textContent = "Install everything again"; light("s5"); }
  } finally {
    running = false; $("ins").disabled = false; $("song").disabled = false;
    clearInterval(feed); top = null; document.documentElement.classList.remove("allrun");
    $("all").disabled = !$("agreeall").checked;
  }
}

if (!navigator.serial && !navigator.usb) { $("ins").disabled = true; say("This browser can't reach USB: Chrome or Edge on a computer or Android.", "bad"); }
else $("ins").onclick = () => go();
if (!navigator.serial && !navigator.usb || !navigator.requestMIDIAccess || !window.isSecureContext) $("sall").hidden = true;   // (no way to both steps)
else {
  $("agreeall").onchange = () => { $("all").disabled = busy || !$("agreeall").checked; };
  $("all").onclick = everything;
}
if (preferUsb()) {   // (Android's chooser lists the FM-1 small at the top, and its Connect stays grey until it is tapped: said before)
  const h = document.createElement("p"); h.className = "readout pickhint";
  h.innerHTML = "<b>Then a list opens at the top.</b> Tap <b>MuckeFM</b> in it – only then does <b>Verbinden / Connect</b> light up. If <b>MuckeFM</b> shows twice (Android keeps the FM-1 from before its restart): Cancel, unplug the cable, plug it in again, Install again. Making room may restart the FM-1 a few times: Continue each time.";
  $("ins").parentNode.before(h);
  const st = document.createElement("style"); st.textContent = ".pickhint { border-color: var(--go) !important; color: var(--head); margin-bottom: 12px; }"; document.head.append(st);
}
