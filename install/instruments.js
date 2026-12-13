// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The installer's step 2, on the same page and in the same look as step 1: all of MuckeFM's instruments (window.MFM_PLUGINS,
// ../app/mfm_plugins.js) into the FM-1 over its console (Fune's fm1_plugins.js), Web Serial on a computer, WebUSB on Android.
import * as P from "../app/fm1_plugins.js";
import { pickPort, preferUsb } from "../app/transfer/usbserial.js";

const $ = (id) => document.getElementById(id);
const say = (t, c = "") => { $("status2").textContent = t; $("status2").className = c; };
const WHY = { playing: "The FM-1 is playing: press STOP, then again.", noroom: "No room left on the FM-1 for this one.",
  full: "The FM-1 holds eight plugins at most.", garbled: "The line was garbled: try again.", noreply: "No answer from the FM-1: unplug, plug in, try again.",
  fetch: "Could not download it: are you online?" };
let busy = false;

async function go() {
  if (busy) return;
  const list = window.MFM_PLUGINS || [];
  let io = null, port;
  say(preferUsb() ? "In the list at the top: tap MuckeFM, then Verbinden / Connect." : "Pick the FM-1 in the list, then Connect.");   // (an older message goes)
  try { port = await pickPort(); } catch (_) { say("No FM-1 chosen. In the list, tap MuckeFM first – then Connect lights up. Not in the list: unplug, plug in, wait for the MUCKE FM logo, then again.", "bad"); return; }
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
  } catch (e) {
    say((WHY[e.code] || "Stopped: " + e.message) + (e.code === "noroom" ? ` (${e.message})` : ""), "bad");
  } finally {
    busy = false; $("ins").disabled = false;
    if (io) io.close().catch(() => {});
  }
}

if (!navigator.serial && !navigator.usb) { $("ins").disabled = true; say("This browser can't reach USB: Chrome or Edge on a computer or Android.", "bad"); }
else $("ins").onclick = go;
if (preferUsb()) {   // (Android's chooser lists the FM-1 small at the top, and its Connect stays grey until it is tapped: said before)
  const h = document.createElement("p"); h.className = "readout pickhint";
  h.innerHTML = "<b>Then a list opens at the top.</b> Tap <b>MuckeFM</b> in it – only then does <b>Verbinden / Connect</b> light up.";
  $("ins").parentNode.before(h);
  const st = document.createElement("style"); st.textContent = ".pickhint { border-color: var(--go) !important; color: var(--head); margin-bottom: 12px; }"; document.head.append(st);
}
