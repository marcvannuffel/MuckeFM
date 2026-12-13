// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The installer's steps 2 to 4, on the same page and in the same look as step 1: all of MuckeFM's instruments (window.MFM_PLUGINS,
// ../app/mfm_plugins.js) into the FM-1 over its console (Fune's fm1_plugins.js), Web Serial on a computer, WebUSB on Android;
// then the demo song "Nachtzug" into a free song slot, loaded; then the Companion (which finds the allowed FM-1 by itself).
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
  full: "The FM-1 holds eight plugins at most.", garbled: "The line was garbled: try again.", noreply: "No answer from the FM-1: unplug, plug in, try again.",
  fetch: "Could not download it: are you online?" };
let busy = false;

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
    let dev = await P.listPlugs(io), fresh = 0, had = 0;
    for (let i = 0; i < list.length; i++) {
      const m = list[i];
      const r = await fetch(m.url); if (!r.ok) throw Object.assign(new Error(m.name), { code: "fetch" });
      const data = new Uint8Array(await r.arrayBuffer()), k = P.parseKpl(data);
      if (dev.plugs.some((p) => p.uid === k.uidText && p.v >= k.version && p.state !== "bad")) { had++; continue; }
      if (!P.fits(k, dev).ok) throw Object.assign(new Error(m.name), { code: "noroom" });
      await P.install(io, data, (p) => { say(`${m.name} (${i + 1}/${list.length})… ${Math.round(p * 100)}%`); $("bar2").value = Math.round((i + p) / list.length * 100); });
      fresh++; dev = await P.listPlugs(io);
    }
    $("bar2").value = 100;
    say(`Done: ${fresh} installed${had ? `, ${had} already there` : ""}. Pick them with ALGORITHM on the SYNTH page (one missing: restart the FM-1 once).`, "ok");
    $("ins").textContent = "Install again";
    light("s4");
  } catch (e) {
    say((WHY[e.code] || "Stopped: " + e.message) + (e.code === "noroom" ? ` (${e.message})` : ""), "bad");
  } finally {
    busy = false; $("ins").disabled = false;
    if (io) io.close().catch(() => {});
  }
}

// step 3: the demo song into the first free song slot (all six used: asked before one is replaced), then loaded
async function song() {
  if (busy) return;
  let port = await knownPort(), con = null;
  if (!port) { say3(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");
    try { port = await pickPort(); } catch (_) { say3("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up.", "bad"); return; } }
  busy = true; $("song").disabled = true;
  try {
    say3("Connecting…");
    con = new Console(port); await con.open();
    const data = new Uint8Array(await (await fetch("../demo-set/mucke-techno.krs")).arrayBuffer());
    const slots = await listSlots(con);
    let n = slots.song.findIndex((x) => x === null) + 1;
    const had = slots.song.findIndex((x) => x === "NACHTZUG") + 1;
    if (had) n = had;   // (put on before: the same slot again)
    if (!n) {
      if (!confirm(`All six song slots are used. Replace slot 6 (“${slots.song[5] || "unnamed"}”) with Nachtzug?`)) { say3("Nothing changed. Free a slot in the Companion (tab 5, Songs), then again.", "bad"); return; }
      n = 6;
    }
    say3(`Writing Nachtzug into song slot ${n}…`);
    const f = await push(con, "song", n, data);
    if (f.queued) { say3(`Nachtzug waits for slot ${n}: press STOP on the FM-1, it is written then. Load it on the SAVE page.`, "ok"); }
    else {
      const r = await con.ask(`load ${n}`, 4000);
      say3(r.startsWith("ok") ? `Nachtzug is in slot ${n} and loaded: press PLAY on the FM-1. Scenes: HOME + GLO, then the white keys.`
                              : `Nachtzug is in slot ${n}. Load it on the FM-1's SAVE page (it said: ${r.slice(0, 40)}).`, "ok");
    }
    $("song").textContent = "Put it on again";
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
  h.innerHTML = "<b>Then a list opens at the top.</b> Tap <b>MuckeFM</b> in it – only then does <b>Verbinden / Connect</b> light up.";
  $("ins").parentNode.before(h);
  const st = document.createElement("style"); st.textContent = ".pickhint { border-color: var(--go) !important; color: var(--head); margin-bottom: 12px; }"; document.head.append(st);
}
