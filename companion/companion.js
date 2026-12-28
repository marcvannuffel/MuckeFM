// SPDX-License-Identifier: MPL-2.0
// MUCKE FM Companion: help that follows the FM-1 (the console's stat: page, track, engine, live mode, REC, tools), recording
// over the FM-1's USB audio (or any input), a master in the browser (OfflineAudioContext), share or download. Nothing uploaded.
import { PlugConsole, instrumentStatus, instrumentLine } from "../lib/instruments.js";
import { UsbSerialPort, pickPort, preferUsb, knownPort, onPlug } from "./usbserial.js";
import { UsbRec, crumb, lastCrumb } from "./usbrec.js";
import { takes, files, migrateCompanion } from "../lib/store.js";
import { onWant, onFree } from "../lib/handoff.js";
import { SLOTS, listSlots, pull, push, zip, fileName, fileInfo } from "./transfer.js";
import { MODES, FORMATS, master, reference, wav, encode, share, download, wave } from "../lib/audio.js";

const $ = (id) => document.getElementById(id);
/* the steps as tabs (1 connect, 2 Jetzt, 3 rec, 4 share, 5 songs, 6 claude; #songs etc. opens one); what happens moves on by itself */
function tab(t) {
  document.querySelectorAll(".panel").forEach((p) => p.classList.toggle("sel", p.dataset.tab === t));
  document.querySelectorAll("#tabs button").forEach((b) => b.classList.toggle("sel", b.dataset.tab === t));
  scrollTo({ top: 0, behavior: "smooth" });
}
const asked = /^#(connect|now|rec|takes|songs|claude)$/.test(location.hash) ? location.hash.slice(1) : null;   // (a link to a tab: it stays, connecting too)
if (asked) setTimeout(() => tab(asked), 0);
document.getElementById("tabs").onclick = (e) => { const b = e.target.closest("button"); if (b) tab(b.dataset.tab); };
document.addEventListener("click", (e) => { const g = e.target.closest("[data-go]"); if (g) tab(g.dataset.go); });
function status(t, c = "") { $("status").textContent = t; $("status").className = c; }

/* ---------- help: what the page in hand is, its keys, its tips ---------- */
const PAGES = ["HOME", "STEP", "DRUM", "ROLL", "SONG", "SYNTH", "ENV 1", "ENV 2", "ENV DEST", "FX", "MIXER", "BUS 1", "BUS 2", "LFO", "ARP", "SCL", "CLOCK", "TRACKS", "EDIT", "MASTER"];
const K = (k) => `<kbd>${k}</kbd>`;
// (the cheatsheet's words, web/cheatsheet.html: a key and what it does; what is held is filled there and says "Hold" here)
const H = (k) => `Hold ${K(k)}`, OCT = `${K("OCT−")} ${K("OCT+")}`;
const HELP = {
  HOME: ["The mixer: your four tracks.", `${OCT}: the track before, the next one.`, `${K("K1")} loudness, ${K("K2")} left or right, ${K("K3")} reverb, ${K("K4")} delay.`, `${H("GLO")} + black 1–4: a track off or on. + black 6–9: hear one alone.`, `${H("HOME")} + ${K("GLO")}: the live mode.`],
  STEP: ["The 16 steps of this track.", `${K("white 1–16")}: an empty step goes on. One that is on is selected; tap it again: off.`, `${K("SELECT")}: the values of the selected step. ${K("HOME")}: done.`, "A black key plays a note: the next new steps get it.", `Hold a step + ${K("K1")}–${K("K4")}: another sound value for this step only.`, "Hold a step + a later step: a longer note, up to there.", `${H("SEQ")} + ${OCT}: all notes a semitone lower, higher.`, `${K("ALGORITHM")}: another pattern, A to H.`],
  DRUM: ["Eight drums, 16 steps each.", `${K("black 1–8")}: choose a drum.`, `${K("white 1–16")}: an empty step goes on. One that is on is selected; tap it again: off.`, `${K("SELECT")}: the values of the selected step. ${K("HOME")}: done.`, `${H("SEQ")} + a black key: this drum off or on.`, `${K("ALGORITHM")}: another pattern, A to H.`],
  ROLL: ["Here all the keys play notes.", `${K("REC")}, then ${K("PLAY")}: record what you play.`, `Stopped: ${K("REC")}, then a key: a note a step.`, `${K("SEQ")}: the next page.`],
  SONG: ["Your scenes in a row, left to right.", `${K("REC")}, then white keys: add scenes in that order. ${K("REC")} again: done.`, `${K("SELECT")}: choose a place. ${K("K1")} which scene, ${K("K2")} how many bars.`, `${H("GLO")} + an empty white key: keep what plays now as a scene.`, `${H("GLO")} + ${K("PLAY")}: play the song from here.`],
  SYNTH: ["The sound of this track.", `${K("ALGORITHM")}: another instrument.`, `${K("PRESETS")}: another ready-made sound.`, `${K("K1")}–${K("K4")}: change the four values. ${K("SELECT")}: the next four.`, `${H("HOME")} + ${K("K1")}–${K("K4")}: this value back to normal.`],
  EDIT: ["More values of the instrument.", `${K("K1")}–${K("K4")}: change them. ${K("SELECT")}: the next four.`, `${H("HOME")} + ${K("K1")}–${K("K4")}: this value back to normal.`],
  "ENV 1": ["How a note starts and fades away.", `${K("K1")}–${K("K4")}: change it. ${K("SELECT")}: the next row.`, `${K("ENV")}: the next envelope.`],
  FX: ["Two effects for this track.", `${K("ALGORITHM")}: choose the effect. ${K("PRESETS")}: its ready-made settings.`, `${K("K1")}–${K("K4")}: change it. ${K("SELECT")}: the second effect.`, `${H("FX")} + a white key while it plays: an effect as long as you hold it.`],
  MIXER: ["The mixer: your four tracks.", `${OCT}: the track before, the next one.`, `${K("K1")} loudness, ${K("K2")} left or right, ${K("K3")} reverb, ${K("K4")} delay.`, `${H("GLO")} + black 1–4: a track off or on. + black 6–9: hear one alone.`],
  "BUS 1": ["The reverb, for all tracks.", `${K("K1")}–${K("K4")}: change it. ${K("SELECT")}: how much of each track goes in.`],
  "BUS 2": ["The delay, for all tracks.", `${K("K1")}–${K("K4")}: change it. ${K("SELECT")}: how much of each track goes in.`],
  MASTER: ["For the whole song: loud parts are held together.", `${K("K1")}: how hard, 0 is off.`, `${K("K3")} on a track: everything gives way to it.`, `${K("SELECT")}: an equaliser and a filter.`],
  LFO: ["A value that moves up and down by itself.", `${K("K1")}–${K("K4")}: how it moves. ${K("SELECT")}: what it moves.`],
  ARP: ["Hold a chord: it plays note by note.", `${K("K1")}: how. ${K("K2")}: how fast.`, `${K("SELECT")}: more, for example hold: it goes on when you let go.`, `${K("ARP")}: on to the scale.`],
  SCL: ["The scale: the keys play only notes that fit.", `${K("K1")}: the root note. ${K("K2")}: the scale. ${K("K3")}: how it helps you.`, `${K("SELECT")}, then ${K("K1")}: how many steps. ${K("K2")}: the speed of the track.`],
  TRACKS: ["Your four tracks, one above the other.", `${OCT}: the track before, the next one.`],
};
HELP["ENV 2"] = HELP["ENV 1"];
const ENGINES = {
  mutr: ["Mutter, for drums and odd notes. SEQP: do the steps change the pitch?"],
  stir: ["Stier, a bass. DRV makes it dirty, GLID lets notes slide."],
  kies: ["Kiesel, the drums."],
  mops: ["Mops, for leads and basses: one note at a time."],
  nebl: ["Nebel, for chords and long, wide sounds."],
};
const ENG_NAME = { mutr: "Mutter", stir: "Stier", kies: "Kiesel", mops: "Mops", nebl: "Nebel", acid: "Acid", DRUM: "Drum" };
const engName = (u) => ENG_NAME[u] || u;
function showHelp(st) {
  const name = st ? PAGES[st.page] || "?" : "—";
  let tips = st ? (HELP[name] || []).slice() : ["Connect the FM-1 (tab 1): here you see what its keys do, page by page."];
  if (st && st.live) tips = ["To play live.", `${K("white 1–16")}: play a scene.`, `${K("black 1–4")}: a track off or on. ${K("black 5–8")}: choose a track.`, `${K("K1")}–${K("K4")}: the four main values of its sound.`, `${H("FX")} + a white key: an effect as long as you hold it.`, `${K("REC")}: remember the sound. ${K("REC")} again: back to it.`, `${K("HOME")}: leave.`];
  else if (st && st.tools) tips = [`A list of tools: turn ${K("SELECT")} to one.`, `${K("K1")}–${K("K4")}: set it. You hear it at once.`, `${K("SAVE")}: do it. ${K("HOME")}: cancel.`];
  else if (st && ["SYNTH", "EDIT"].includes(name) && ENGINES[st.eng]) tips.push(...ENGINES[st.eng]);
  $("where").textContent = st ? (st.live ? "Live mode" : name) : "—";
  $("meta").innerHTML = st ? `${st.song !== "—" ? `<b>${st.song.replace(/[<>&]/g, "")}</b> · ` : ""}Track <b>${st.track}</b> · ${engName(st.eng)} · ${st.bpm} BPM${st.playing ? ` · <b>playing</b> bar ${st.bar}` : ""}${st.rec ? " · <b>REC</b>" : ""}` : "Connect the FM-1 and the help follows the page you are on.";
  $("tips").innerHTML = tips.map((t) => `<li>${t}</li>`).join("") + '<li><a class="plain" href="../cheatsheet.html">The whole cheatsheet</a></li>';
}
showHelp(null);

/* ---------- the FM-1's console: stat, a few times a second ---------- */
let con = null, last = null, polling = false, conPort = null, usbRefused = "";
function parseStat(r) {
  const g = (k) => { const m = new RegExp(`(?:^| )${k}=(-?\\w+)`).exec(r); return m ? m[1] : null; };
  if (!/^stat/.test(r)) return null;
  return { page: +(/page=(\d+)/.exec(r) || [0, 0])[1], track: +g("track") || 1, playing: g("playing") === "1", live: g("live") === "1",
    rec: g("rec") === "1", tools: g("tools") === "1", eng: g("eng") || "?", bpm: +g("bpm") || 0, bar: +g("bar") || 0,
    slot: +g("slot") || 0, song: ((/ song=(\S+)/.exec(r) || [])[1] || "—").replace(/_/g, " ").replace(/^-$/, "—") };
}
async function poll() {
  if (polling) return; polling = true;
  while (con) {
    if (busy || Date.now() - claudeAt < 1500) { await new Promise((r) => setTimeout(r, 300)); continue; }   // (a transfer: the line is its own)
    try {
      const st = parseStat(await con.ask("stat", 1500));
      if (st) { onState(st); last = st; }
    } catch (e) { if (e.code === "lost" || e.code === "noreply") { gone(); break; } }
    await new Promise((r) => setTimeout(r, recording ? 2000 : 600));   // (recording: less on the USB line beside the audio)
  }
  polling = false;
}
function onState(st) {
  showHelp(st);
  if ($("auto").checked && last) {
    if (st.playing && !last.playing && !recording && onRecTab()) startRec("auto");   // (only with the Rec tab open: elsewhere PLAY plays, nothing else)
    if (!st.playing && last.playing && recording && recording.auto) setTimeout(() => { if (recording && recording.auto && last && !last.playing) stopRec(); }, 1500);   // (the tails)
  }
}
function led(on, txt) { $("led").className = "dot" + (on ? " on" : ""); $("ledtxt").textContent = txt; }
function gone() { $("fwupdate").hidden = true; if ($("usbmode")) $("usbmode").hidden = true; fm1Usb = ""; info.fw = info.ins = null; $("insbanner").hidden = true; if ($("hubline")) $("hubline").hidden = false; con = null; slots = null; drawSlots(); led(false, "FM-1 offline"); $("connect").textContent = "Connect FM-1"; showHelp(null); }
// (the firmware: the console's ver against the website's version.json, as the Archiv does; a newer one: a line with the installer)
const verName = (b) => { const m = /^(\d{1,2}\.\d+\.\d+)-\d{4}\./.exec(b || ""); return m ? `MuckeFM ${m[1]}` : b ? `build ${b}` : "an unknown firmware"; };
// (one box: the firmware and the instruments; calm when all is current, lit with the installer's link when not)
const info = { fw: null, ins: null };
// (missing or old instruments, unmistakable: a big banner at the top. None of ours: "Add the instruments"; some: "Update the instruments", naming them)
function drawBanner() {
  const b = $("insbanner"), ins = info.ins;
  b.hidden = true; info.banner = false;
  if (!ins || !ins.length) return;
  const todo = ins.filter((x) => x.status === "missing" || x.status === "update");
  if (!todo.length) return;
  const none = ins.every((x) => x.have == null), t = document.createElement("b"), d = document.createElement("span"), a = document.createElement("a");
  t.textContent = none ? "Add the instruments" : "Update the instruments";
  d.textContent = none ? "Five instruments and the demo songs, about a minute." : todo.map((x) => x.status === "missing" ? `${x.name} missing` : `${x.name} ${x.have} → ${x.latest}`).join(", ") + ".";
  a.className = "btn"; a.href = "../install/"; a.textContent = none ? "Add the instruments →" : "Update in the installer →";
  b.replaceChildren(t, d, a); b.hidden = false; info.banner = true;
}
function drawInfo() {
  const box = $("fwupdate"), parts = [];
  drawBanner(); if ($("hubline")) $("hubline").hidden = !!con;
  if (info.fw) { const a = document.createElement("a"); a.href = "../install/"; a.textContent = "Update in the installer →";
    parts.push([`New firmware: ${verName(info.fw.latest)} (this FM-1: ${verName(info.fw.have)}). Back up your songs first (tab 5). `, a]); }
  info.insBad = !!info.banner;
  if (info.ins && !info.banner) { const bad = info.ins.some((x) => x.status !== "ok"), line = [instrumentLine(info.ins)];
    if (bad) { const a = document.createElement("a"); a.href = "../install/#s3"; a.textContent = " Bring them in the installer →"; line.push(a); }
    parts.push(line); info.insBad = bad; }
  if (!parts.length) { box.hidden = true; return; }
  box.replaceChildren(...parts.map((p) => { const s = document.createElement("span"); s.append(...p); return s; }));
  box.classList.toggle("calm", !info.fw && !info.insBad); box.hidden = false;
}
async function firmwareCheck(v) {
  try {
    const have = (/muckefm=(\S+)/.exec(v) || [])[1] || "", latest = (await (await fetch("../version.json", { cache: "no-store" })).json()).build || "";
    info.fw = latest && have !== latest ? { have, latest } : null;
  } catch (_) { info.fw = null; }
  drawInfo();
}
async function attach(port, quiet) {
  try {
    con = new PlugConsole(port); await con.open(); conPort = port; const v = await con.ask("ver"); led(true, "FM-1 " + verName((/muckefm=(\S+)/.exec(v) || ["", ""])[1]).replace(/^MuckeFM /, ""));
    await firmwareCheck(v); $("connect").textContent = "Disconnect"; status(""); if ((!asked || asked === "connect") && document.querySelector('.panel[data-tab="connect"]').classList.contains("sel")) tab("now");   // (plugged in again on another tab: it stays)
   
    try { info.ins = await instrumentStatus(con); drawInfo(); } catch (_) {}
    usbMode().catch(() => {});
    refreshSlots(); poll(); return true;
  }
  catch (e) { try { con && await con.close(); } catch (_) {} con = null; if (!quiet) status("That port is not the FM-1. Try again.", "bad"); return false; }
}
$("connect").onclick = async () => {
  if (con) { try { await con.close(); } catch (_) {} gone(); return; }
  let port;
  try { port = await pickPort(); } catch (_) { status("No port chosen.", "bad"); return; }
  await attach(port, false);
};
// (an FM-1 allowed before, e.g. by the installer: connected at once, no list)
knownPort().then((p) => p && !con && attach(p, true)).then((ok) => { if (ok && !info.insBad) status("FM-1 connected by itself. Play something – the help follows.", "ok"); });
// (plugged in with the page open: the same; a few tries, as the FM-1 answers only once it has started. Not while the installer has it)
let installerHas = false, plugN = 0;
onPlug(async () => {
  const me = ++plugN;
  for (let n = 0; n < 8 && me === plugN && !con && !installerHas; n++) {
    await new Promise((r) => setTimeout(r, n ? 1200 : 700));
    if (me !== plugN || con || installerHas) return;
    const p = await knownPort();
    if (p && await attach(p, true)) { if (!info.insBad) status("FM-1 plugged in: connected by itself.", "ok"); return; }
  }
}, async (is) => {
  if (!con || !is(conPort)) return;
  const c = con; gone(); status("FM-1 unplugged. Plug it in again: it connects by itself.");
  try { await c.close(); } catch (_) {}
});
if (!preferUsb() && $("usbrecl")) $("usbrecl").hidden = true;
lastCrumb().then((c) => { if (c) { crumb(""); setTimeout(() => status("Last time the browser closed while recording straight over USB, at: " + c + ". Tell MuckeFM's maker (this line). Untick Straight from the FM-1 over USB to record the usual way meanwhile.", "bad"), 1500); } });   // (a computer: its own driver holds the FM-1's audio; Chrome there records it well)
if (preferUsb()) {   // (Android: the chooser lists the FM-1 small at the top; its Connect stays grey until it is tapped)
  const h = document.createElement("p"); h.className = "pickhint";
  h.textContent = "Android: a list opens at the top – tap “MuckeFM” in it, then “Verbinden / Connect”.";
  $("connect").parentNode.after(h);
}
if (!navigator.serial && !navigator.usb) { $("connect").disabled = true; $("conhint").textContent = "This browser can't reach the FM-1's console (iPhone, Firefox). Recording and the help still work."; }

/* ---------- recording: the input's PCM into 16-bit chunks ---------- */
let ac = null, stream = null, node = null, recording = null, mrec = null;
// (the take itself from a MediaRecorder: the track as it comes from the FM-1, on its own clock. The AudioWorklet's copy runs on the
// phone's output clock (speaker, headphones): where the two clocks part, Chrome fills its gap with silence – a few samples every few
// ms, heard as crackle, seen 13 Dec on an Android phone. The worklet stays for the meter, and as the take where MediaRecorder fails)
const MREC_TYPES = ["audio/webm;codecs=pcm", "audio/webm;codecs=opus", "audio/mp4", "audio/webm"];
const MAX_S = 20 * 60;
async function listInputs() {
  const ds = (await navigator.mediaDevices.enumerateDevices()).filter((d) => d.kind === "audioinput");
  const sel = $("input"), was = sel.value;
  sel.replaceChildren(...ds.map((d, i) => new Option(d.label || "Input " + (i + 1), d.deviceId)));   // (labels: the system's, as text)
  const fm = ds.find((d) => /felucca|fm-?1|fune|mucke/i.test(d.label));
  sel.value = was && ds.some((d) => d.deviceId === was) ? was : fm ? fm.deviceId : ds[0] ? ds[0].deviceId : "";
  if (fm) status("FM-1 audio found.", "ok");
}
$("perm").onclick = async () => { try { (await navigator.mediaDevices.getUserMedia({ audio: true })).getTracks().forEach((t) => t.stop()); await listInputs(); } catch (e) { status("No audio permission.", "bad"); } };
navigator.mediaDevices?.addEventListener?.("devicechange", () => listInputs().catch(() => {}));
// the FM-1's own count of its USB audio (console `uac`): underruns = its ring ran dry (the render too slow: a crackle in the
// recording only), overruns, missed packets; r48 = it sends 48 kHz, else 44.1. Read before and after a take: who crackled
async function uacStat() {
  if (!con) return null;
  try { const r = await con.ask("uac", 1500); if (!/^uac /.test(r)) return null; const o = {}; for (const m of r.matchAll(/(\w+)=(-?\d+)/g)) o[m[1]] = +m[2]; return o; } catch (_) { return null; }
}
function onRecTab() { const p = document.querySelector('.panel[data-tab="rec"]'); return !!(p && p.classList.contains("sel")); }
// (MuckeFM) the FM-1's USB audio: Standard (USB audio 2.0: the phone's or computer's own audio takes it) or Companion (a vendor
// stream only the Companion reads, straight and whole). Android: Chrome may not claim an audio class interface, so straight over
// USB needs Companion. Firmware from 14 Dec on; an older one answers no `usbaudio` (the row stays hidden)
let fm1Usb = "";
async function usbMode(want) {
  const el = $("usbmode");
  if (!con) { el.hidden = true; return; }
  let r = "";
  try { r = await con.ask(want ? "usbaudio " + want : "usbaudio", 1500); } catch (_) {}
  const m = /^usbaudio (standard|companion)/.exec(r);
  if (!m) { el.hidden = true; fm1Usb = ""; return; }
  fm1Usb = m[1];
  const phone = preferUsb();
  el.hidden = !phone && fm1Usb === "standard";   // (a computer: the row only to come back from Companion, which hides the FM-1's audio from it)
  el.innerHTML = fm1Usb === "companion"
    ? (phone ? 'FM-1 USB audio: <b>Companion</b> – recorded here straight and whole; other apps do not see the FM-1 as audio. <button id="usbstd">Back to Standard</button>'
      : 'FM-1 USB audio: <b>Companion</b> – this computer does not see the FM-1 as audio, so it is missing from the inputs. <button id="usbstd" class="hot">Back to Standard</button> (it drops off for a moment and connects again by itself)')
    : 'FM-1 USB audio: <b>Standard</b> – the phone takes it (mono, crackle on Android). <button id="usbcmp" class="hot">Switch to Companion</button> (it drops off for a moment and connects again by itself)';
  const b = $("usbstd") || $("usbcmp");
  b.onclick = async () => {
    const to = fm1Usb === "companion" ? "standard" : "companion";
    await usbMode(to);
    status("The FM-1 drops off USB for a moment and comes back as " + (to === "companion" ? "the Companion's stream" : "USB audio") + ". It connects again by itself; if not, tap Connect (tab 1) and pick MuckeFM.", "ok");
    setTimeout(() => { try { con && con.close(); } catch (_) {} gone(); }, 600);
  };
}
async function startRec(how) {
  if (recording) return;
  const uac0 = await uacStat();
  if (con && conPort && conPort.device && $("usbrec") && $("usbrec").checked) {   // (MuckeFM) straight from the FM-1 (WebUSB): past the phone's audio
    const u = new UsbRec(conPort.device);
    if (u.usable) try {
      recording = { auto: how === "auto", chunks: [], n: 0, sr: 44100, t0: Date.now(), peak: 0, song: last ? last.song : "—", slot: last ? last.slot : 0,
        zero: 0, gaps: 0, gapSamples: 0, heard: false, uac0, fx: [], ch: 2, strict: true, usb: u, via: "straight from the FM-1 over USB" };
      await u.start((b) => {
        if (!recording || recording.usb !== u) return;
        let pk = 0; for (let i = 0; i < b.length; i++) { const v = b[i] < 0 ? -b[i] : b[i]; if (v > pk) pk = v; }
        recording.chunks.push(b); recording.n += b.length >> 1; recording.peak = Math.max(recording.peak * 0.95, pk / 32768);
        if (recording.n > MAX_S * recording.sr) stopRec();
      });
      $("rec").classList.add("on"); $("stop").disabled = false; $("led").className = "dot rec"; tab("rec");
      tick();
      status((how === "auto" ? "Recording – the FM-1 plays." : "Recording.") + " Straight from the FM-1 over USB.", "ok");
      usbRefused = "";
      return;
    } catch (e) { recording = null; try { await u.stop(); } catch (_) {} usbRefused = e && e.name === "SecurityError" && fm1Usb === "standard" ? "Chrome may not take the FM-1's audio while it is USB audio: switch it to Companion (button above)" : String(e && (e.name ? e.name + ": " : "") + (e.message || e)); status("The phone keeps the FM-1's audio to itself (" + usbRefused + "): recording the usual way.", "bad"); }
    else usbRefused = u.old ? "the FM-1's firmware is older: update it (installer) for the Companion stream" : "no audio stream found on the FM-1's USB (" + (conPort.device.configuration ? conPort.device.configuration.interfaces.length + " interfaces" : "no configuration") + ")";
  } else usbRefused = !$("usbrec") || !$("usbrec").checked ? "" : !con ? "the FM-1 not connected (tab 1)" : !conPort || !conPort.device ? "connected over Web Serial, not WebUSB" : "";
  if (fm1Usb === "companion") { status("The FM-1 sends its Companion stream, which only the straight way takes" + (usbRefused ? " (" + usbRefused + ")" : "") + ". Tick Straight from the FM-1 over USB, or switch it back to Standard.", "bad"); return; }   // (else the phone's own microphone would be recorded)
  try {
    // (no rate forced: the browser's own, as the phone runs it – a forced 44.1 kHz meant resampling there, and dropouts)
    // the processing off as a must (exact), so Android takes its unprocessed path, not the voice one (mono, a gate, automatic level:
    // a take full of holes and crackle, seen 2026-12-13); a phone that cannot: the wish only, and said after the take
    const dev = $("input").value ? { exact: $("input").value } : undefined;
    let strict = true;
    try { stream = await navigator.mediaDevices.getUserMedia({ audio: { deviceId: dev, channelCount: { ideal: 2 }, echoCancellation: { exact: false }, noiseSuppression: { exact: false }, autoGainControl: { exact: false } } }); }
    catch (e) {
      if (e.name !== "OverconstrainedError" && e.name !== "ConstraintNotSatisfiedError") throw e;
      strict = false;
      stream = await navigator.mediaDevices.getUserMedia({ audio: { deviceId: dev, channelCount: { ideal: 2 }, echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
    }
    { const t0 = stream.getAudioTracks()[0], s0 = t0 && t0.getSettings ? t0.getSettings() : {};   // (the track's own rate: no resampling in between)
      try { ac = new AudioContext(s0.sampleRate ? { latencyHint: "playback", sampleRate: s0.sampleRate } : { latencyHint: "playback" }); }
      catch (_) { ac = new AudioContext({ latencyHint: "playback" }); } }
    await ac.resume().catch(() => {});
    await ac.audioWorklet.addModule("tap.js");
    const src = ac.createMediaStreamSource(stream);
    node = new AudioWorkletNode(ac, "tap");
    { const mute = ac.createGain(); mute.gain.value = 0; node.connect(mute).connect(ac.destination); }   // (pulled by the output, silent: a steady clock)
    const tr = stream.getAudioTracks()[0], set = tr && tr.getSettings ? tr.getSettings() : {};
    recording = { auto: how === "auto", chunks: [], n: 0, sr: ac.sampleRate, t0: Date.now(), peak: 0, song: last ? last.song : "—", slot: last ? last.slot : 0,
      zero: 0, gaps: 0, gapSamples: 0, heard: false, uac0, fx: ["noiseSuppression", "autoGainControl", "echoCancellation"].filter((k) => set[k] === true), ch: set.channelCount || 0, strict };
    node.port.onmessage = (e) => {
      const [l, r] = e.data, n = l.length, b = new Int16Array(n * 2); let pk = 0;
      for (let i = 0; i < n; i++) { const a = Math.max(-1, Math.min(1, l[i])), c = Math.max(-1, Math.min(1, r[i])); b[2 * i] = a * 32767; b[2 * i + 1] = c * 32767; pk = Math.max(pk, Math.abs(a), Math.abs(c)); }
      if (!recording) return;
      for (let i = 0; i < n; i++) {   // (holes: exact digital zero for 10 ms .. 1 s between sounds – a gate on the way, or dropouts; the FM-1's own
        if (l[i] === 0 && r[i] === 0) recording.zero++;   //  sound never goes to exact zero mid-song, its tails ring on)
        else {
          if (recording.heard && recording.zero > recording.sr / 100 && recording.zero < recording.sr) { recording.gaps++; recording.gapSamples += recording.zero; }
          recording.zero = 0; recording.heard = true;
        }
      }
      recording.chunks.push(b); recording.n += n; recording.peak = Math.max(recording.peak * 0.95, pk);
      if (recording.n > MAX_S * recording.sr) stopRec();
    };
    src.connect(node);
    try {
      const type = window.MediaRecorder ? MREC_TYPES.find((t) => MediaRecorder.isTypeSupported(t)) : null;
      if (type) {
        mrec = new MediaRecorder(stream, { mimeType: type, audioBitsPerSecond: 510000 });
        const parts = []; mrec.ondataavailable = (e) => { if (e.data && e.data.size) parts.push(e.data); };
        recording.mrec = { type, parts, rate: set.sampleRate || 0, done: new Promise((res) => { mrec.onstop = res; }) };
        mrec.start(1000);
      }
    } catch (_) { mrec = null; recording.mrec = null; }
    $("rec").classList.add("on"); $("stop").disabled = false; $("led").className = "dot rec"; tab("rec");
    tick();
    status(how === "auto" ? "Recording – the FM-1 plays." : "Recording.", "ok");
  } catch (e) { status("Recording could not start: " + (e.message || e), "bad"); cleanup(); }
}
function tick() {
  if (!recording) { $("lvl").style.width = "0"; return; }
  const s = recording.n / recording.sr;
  $("time").textContent = `${String(Math.floor(s / 60)).padStart(2, "0")}:${String(Math.floor(s % 60)).padStart(2, "0")}`;
  $("lvl").style.width = Math.min(100, recording.peak * 100) + "%"; $("lvl").style.background = recording.peak > 0.98 ? "var(--red)" : "var(--acid)";
  requestAnimationFrame(tick);
}
function cleanup() { try { mrec && mrec.state !== "inactive" && mrec.stop(); } catch (_) {} mrec = null; try { node && node.disconnect(); } catch (_) {} stream && stream.getTracks().forEach((t) => t.stop()); ac && ac.close(); ac = stream = node = null; $("rec").classList.remove("on"); $("stop").disabled = true; led(!!con, con ? $("ledtxt").textContent : "FM-1 offline"); }
// the holes of a take counted again on what is kept (exact digital zero for 10 ms .. 1 s between sounds), and the short ones: a few
// samples of zero inside the sound, many times – the clocks' gap filled with silence
function holes(r, pcm) {
  let z = 0, heard = false; r.gaps = 0; r.gapSamples = 0; r.ticks = 0;
  for (let i = 0; i < r.n; i++) {
    if (pcm[2 * i] === 0 && pcm[2 * i + 1] === 0) z++;
    else { if (heard && z > r.sr / 100 && z < r.sr) { r.gaps++; r.gapSamples += z; } else if (heard && z >= 3 && z < r.sr / 1000) r.ticks++; z = 0; heard = true; }
  }
}
async function stopRec() {
  if (!recording) return;
  const r = recording; recording = null;
  if (r.usb) { await r.usb.stop(); r.usbStat = { packets: r.usb.packets, empty: r.usb.empty, bad: r.usb.bad }; }
  cleanup();
  let pcm = new Int16Array(r.n * 2); { let o = 0; for (const c of r.chunks) { pcm.set(c, o); o += c.length; } }
  if (r.n < r.sr / 2) { status("Too short: nothing kept."); return; }
  if (r.usb) holes(r, pcm);
  else r.via = "worklet";
  if (r.mrec && !r.usb) try {   // the MediaRecorder's take, decoded at the track's own rate: in place of the worklet's when it holds the sound
    await Promise.race([r.mrec.done, new Promise((res) => setTimeout(res, 3000))]);
    const blob = new Blob(r.mrec.parts, { type: r.mrec.type });
    const rate = r.mrec.rate >= 8000 ? r.mrec.rate : r.sr;
    const buf = await new OfflineAudioContext(2, 1, rate).decodeAudioData(await blob.arrayBuffer());
    if (buf.length > rate / 2) {
      const L = buf.getChannelData(0), R = buf.numberOfChannels > 1 ? buf.getChannelData(1) : L, n = buf.length;
      pcm = new Int16Array(n * 2);
      for (let i = 0; i < n; i++) { pcm[2 * i] = Math.max(-1, Math.min(1, L[i])) * 32767; pcm[2 * i + 1] = Math.max(-1, Math.min(1, R[i])) * 32767; }
      r.n = n; r.sr = buf.sampleRate; r.via = r.mrec.type.includes("pcm") ? "direct, PCM" : "direct, " + r.mrec.type.split(/[;/]/)[1];
      holes(r, pcm);
    }
  } catch (_) { /* (the worklet's take stays) */ }
  const song = r.song || "—";
  try { await addTake({ uac: r.uac || null, name: `${song !== "—" ? song : "MUCKE FM"} ${new Date(r.t0).toLocaleString().replace(/[/:]/g, "-")}`, sr: r.sr, pcm, song, slot: r.slot || 0, date: r.t0 }); }
  catch (e) {   // (the browser's storage full, most likely): the take not lost yet, offered as a WAV right away
    status("Could not keep the take in this browser (storage full?): downloading it as WAV instead.", "bad");
    const b = new AudioBuffer({ numberOfChannels: 2, length: r.n, sampleRate: r.sr }), L = b.getChannelData(0), Rr = b.getChannelData(1);
    for (let i = 0; i < r.n; i++) { L[i] = pcm[2 * i] / 32768; Rr[i] = pcm[2 * i + 1] / 32768; }
    download(`MUCKE FM take ${new Date(r.t0).toLocaleString()}.wav`, wav(b)); return;
  }
  const uac1 = await uacStat(), u0 = r.uac0;
  let fm1 = "";
  if (u0 && uac1) {
    const d = (k) => (uac1[k] || 0) - (u0[k] || 0), under = d("underruns"), over = d("overruns"), missed = d("missed");
    r.uac = { rate: uac1.r48 ? 48000 : 44100, under, over, missed, phone: r.sr };
    fm1 = under + over + missed ? ` The FM-1 itself counted ${under} underruns, ${over} overruns, ${missed} missed packets: it could not keep up (sends ${r.uac.rate / 1000} kHz).`
                                : r.usb ? ` The FM-1 sent cleanly (no underruns)${r.usbStat && r.usbStat.empty + r.usbStat.bad ? `; ${r.usbStat.empty + r.usbStat.bad} of ${r.usbStat.packets} packets came empty` : ""}.`
                                         : ` The FM-1 sent cleanly (${r.uac.rate / 1000} kHz, no underruns): the cuts happened in the phone (it records at ${r.sr / 1000} kHz).`;
  }
  const fxs = { noiseSuppression: "noise suppression", autoGainControl: "automatic level", echoCancellation: "echo cancelling" };
  if (r.gaps >= 3) status(`Take kept (${r.via}${!r.usb && usbRefused ? "; not straight over USB: " + usbRefused : ""}) – but it has ${r.gaps} holes of silence (${(r.gapSamples / r.sr).toFixed(1)} s, heard as crackle): the quiet parts were cut on the way from the FM-1${r.fx.length ? ` – this phone kept its ${r.fx.map((k) => fxs[k]).join(" and ")} on, though asked not to` : ""}${r.strict ? "" : " – it refused to switch its voice processing off"}${r.ch === 1 ? "; and it gave the sound in mono" : ""}. To compare: record the same on a computer (Chrome).${fm1}`, "bad");
  else if (!r.usb && usbRefused && preferUsb()) status(`Take kept the usual way (${r.via}, ${r.sr / 1000} kHz) – not straight over USB: ${usbRefused}.${fm1}`, "bad");
  else status(`Take kept (${r.via}, ${r.sr / 1000} kHz${r.ticks ? `, ${r.ticks} tiny gaps` : ""})${r.ch === 1 ? " – the phone gave the FM-1's sound in mono" : ""}. Press ▶ Listen; RAW against a master.${fm1}`, fm1 && r.uac && r.uac.under + r.uac.over + r.uac.missed ? "bad" : "ok");
  tab("takes");
}
$("rec").onclick = () => (recording ? stopRec() : startRec("hand"));
$("stop").onclick = () => stopRec();

/* ---------- takes: in the site's store, filed under the song they were made with; a master, a format, share ---------- */
async function addTake(t) { await takes.add(t); drawTakes(); }
function askFile() {   // the device's own picker: a song, or nothing
  return new Promise((ok) => {
    const i = document.createElement("input"); i.type = "file"; i.accept = "audio/*,.mp3,.wav,.flac,.m4a,.ogg";
    i.onchange = () => ok(i.files[0] || null); i.addEventListener("cancel", () => ok(null)); i.click();
  });
}
async function drawTakes() {
  const all = (await takes.list()).reverse(), ul = $("takes");   // (without their audio: each loaded when mastered)
  ul.innerHTML = all.length ? "" : '<li class="note">No takes yet. Press PLAY on the FM-1 (auto) or ● Rec.</li>';
  for (const t of all) {
    const li = document.createElement("li"), secs = t.frames / t.sr;
    li.innerHTML = `<span class="name"></span><small></small><canvas></canvas>
      <div class="row"><button class="hot big" data-a="play">▶ Listen</button></div>
      <p class="note">RAW = as recorded, no mastering. Switch while it plays: it goes on at the same spot – before / after.</p>
      <div class="seg m">${MODES.map((k) => `<button data-m="${k}"${k === (t.m || "Club") ? ' class="sel"' : ""}>${k}</button>`).join("")}</div>
      <p class="note ref" hidden><span></span> <button>Other song</button></p>
      <audio controls preload="none"></audio>
      <div class="seg f" style="margin-bottom:.5rem">${Object.keys(FORMATS).map((k) => `<button data-f="${k}"${k === (t.f || "MP3 320") ? ' class="sel"' : ""}>${k}</button>`).join("")}</div>
      <div class="row"><button class="hot" data-a="share">Share</button><button data-a="dl">Download</button><button data-a="del">Delete</button></div>`;
    li.querySelector(".name").textContent = t.name;
    li.querySelector("small").textContent = `${Math.floor(secs / 60)}:${String(Math.floor(secs % 60)).padStart(2, "0")} · song ${t.song || "—"}${t.slot ? " (slot " + t.slot + ")" : ""} · in the Archiv under its song`;
    const au = li.querySelector("audio"), cv = li.querySelector("canvas");
    let cur = null, full = null;
    const made = {};   // (each master made once for this take: its buffer and its URL, so A/B switching is instant)
    const line = () => { const p = li.querySelector(".ref"); p.hidden = t.m !== "Match" || !t.ref; if (t.ref) p.querySelector("span").textContent = `Towards “${t.ref.name}”.`; };
    line();
    const pick = async () => {   // Match: a song from this device, measured here; what was measured is kept for the next take, the song is not
      const f = await askFile(); if (!f) return false;
      status(`Measuring “${f.name}”…`); const r = await reference(f);
      try { localStorage.setItem("muckefm-match", JSON.stringify(r)); } catch { /* (full, private: for this take only) */ }
      if (made.Match) { URL.revokeObjectURL(made.Match.url); delete made.Match; }
      t.ref = r; return true;
    };
    const go = async (m) => {
      if (m === "Match" && !t.ref) { try { t.ref = JSON.parse(localStorage.getItem("muckefm-match")); } catch { t.ref = null; } if (!t.ref && !(await pick())) { status("Match goes by a song you like: tap it again and pick one from this device. It is not uploaded.", ""); return; } }
      if (!full) full = await takes.get(t.id);
      au.hidden = false;
      li.querySelectorAll(".m button").forEach((b) => b.classList.toggle("sel", b.dataset.m === m));
      if (!made[m]) {
        status(m === "Raw" ? "Raw take…" : `Mastering: ${m}…`);
        const b = await master(full, m, t.ref);
        made[m] = { b, url: URL.createObjectURL(wav(b)) };
      }
      const playing = !au.paused, pos = au.currentTime || 0;   // (switching while it plays: the same spot, playing on)
      cur = { m, b: made[m].b };
      au.src = made[m].url; wave(cv, cur.b);
      if (pos) au.addEventListener("loadedmetadata", () => { au.currentTime = Math.min(pos, au.duration || pos); }, { once: true });
      if (playing) au.play().catch(() => {});
      status(m === "Raw" ? "RAW: as recorded, no mastering." : m === "Match" ? `Match: towards “${t.ref.name}”. Compare with RAW.` : `${m}: mastered. Compare with RAW.`, "ok");
      t.m = m; line(); takes.patch(t.id, m === "Match" ? { m, ref: t.ref } : { m });
    };
    const pb = li.querySelector('[data-a="play"]');
    au.addEventListener("play", () => { pb.textContent = "❚❚ Pause"; });
    au.addEventListener("pause", () => { pb.textContent = "▶ Listen"; });
    pb.onclick = async () => {
      try { if (!cur) await go(t.m || "Club"); if (au.paused) await au.play(); else au.pause(); }
      catch (e) { status("Could not play: " + e.message, "bad"); }
    };
    const out = async () => {
      if (!cur) await go(t.m || "Club");
      const f = t.f || "MP3 320"; status(`Encoding ${f}…`);
      const e = await encode(cur.b, f, (v) => status(`Encoding ${f}… ${Math.round(v * 100)}%`));
      return { name: `${t.name} (${cur.m}).${e.ext}`, blob: e.blob };
    };
    li.querySelector(".m").onclick = (e) => { const b = e.target.closest("button"); if (b) go(b.dataset.m).catch((e) => status("Master failed: " + e.message, "bad")); };
    li.querySelector(".ref button").onclick = async () => { try { if (await pick()) await go("Match"); } catch (e) { status(e.message, "bad"); } };
    li.querySelector(".f").onclick = (e) => { const b = e.target.closest("button"); if (!b) return; t.f = b.dataset.f; takes.patch(t.id, { f: t.f }); li.querySelectorAll(".f button").forEach((x) => x.classList.toggle("sel", x === b)); };
    li.querySelector('[data-a="share"]').onclick = async () => { try { const o = await out(); const r = await share(o.name, o.blob); status(r === 1 ? "Shared." : r === 0 ? "This browser can't share files here: downloaded instead." : "", "ok"); } catch (e) { status(e.message, "bad"); } };
    li.querySelector('[data-a="dl"]').onclick = async () => { try { const o = await out(); download(o.name, o.blob); status(`${o.name} downloaded.`, "ok"); } catch (e) { status(e.message, "bad"); } };
    li.querySelector('[data-a="del"]').onclick = async () => { if (confirm(`Delete “${t.name}”?`)) { Object.values(made).forEach((x) => URL.revokeObjectURL(x.url)); await takes.del(t.id); drawTakes(); } };
    au.hidden = true;   // (mastered when a master is picked, or on share / download: not all at once on opening)
    ul.append(li);
  }
}
migrateCompanion().catch(() => {}).then(drawTakes);
if (navigator.mediaDevices) listInputs().catch(() => {});
if ("serviceWorker" in navigator) navigator.serviceWorker.register("sw.js").catch(() => {});

/* ---------- 5 · songs: the FM-1's six song slots and the songs kept in this browser (the Archiv's library) ---------- */
let slots = null, busy = false;
const SERR = { notfune: "Not a song file.", version: "Made by a newer firmware. Update the FM-1 first.", short: "The file is cut short.", damaged: "The file is damaged.",
  playing: "The FM-1 is playing. Stop it, then try again.", busy: "A file already waits for the FM-1 to stop.", garbled: "The data came over damaged. Try again.",
  refused: "The FM-1 refused the file.", toobig: "The file is too big.", wrongkind: "That file is a preset: presets go in the Archiv." };
const serr = (e) => SERR[e.code] || e.message;
async function srun(f) {
  if (busy || !con) return;
  busy = true; drawSlots();
  try { await f(); } catch (e) { if (e.code === "lost") { gone(); status("Disconnected. Connect again.", "bad"); } else status(serr(e), "bad"); }
  busy = false; drawSlots(); drawSongs();
}
async function refreshSlots() { try { slots = await listSlots(con); } catch (_) { slots = null; } drawSlots(); drawSongs(); }
async function keepSong(data, origin) {
  const f = fileInfo(data);
  if (f.kind !== "song") throw Object.assign(new Error("preset"), { code: "wrongkind" });
  const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
  if ((await files.all()).some((e) => e.kind === "song" && e.data && same(new Uint8Array(e.data), data))) return f;   // (already kept: once is enough)
  await files.add({ kind: "song", name: f.name || "song", file: fileName("song", 0, f.name).replace(/^song0/, "song"), data, date: Date.now(), origin });
  return f;
}
const btn = (t, f, hot) => { const b = document.createElement("button"); b.textContent = t; if (hot) b.className = "hot"; b.disabled = busy || (!con && /FM-1|Pull|Load/.test(t)); b.onclick = f; return b; };
function drawSlots() {
  const ol = $("slotlist"); ol.textContent = "";
  $("songhint").textContent = !con ? "Connect the FM-1 (tab 1): its six song slots show here." : !slots ? "Reading the slots…" : "The FM-1's song slots. Pull keeps one here; Load plays it on the FM-1.";
  $("sbackup").disabled = busy || !con || !slots || !slots.song.some((s) => s !== null);
  if (!con || !slots) return;
  slots.song.forEach((name, i) => {
    const n = i + 1, li = document.createElement("li"), empty = name === null;
    li.className = (empty ? "empty" : "") + (last && last.slot === n ? " on" : "");
    li.innerHTML = '<span class="n"></span><span class="name"></span>';
    li.querySelector(".n").textContent = n; li.querySelector(".name").textContent = empty ? "(empty)" : name || "(no name)";
    if (!empty) li.append(btn("Pull", () => srun(async () => { status(`Reading song ${n}…`); const f = await pull(con, "song", n); await keepSong(f.data, `FM-1 song ${n}`); status(`${f.name || "Song " + n} kept on this device.`, "ok"); })),
      btn("Load", () => srun(async () => { const r = await con.ask(`load ${n}`, 4000); status(r.startsWith("ok") ? `Song ${n} loaded on the FM-1.` : "The FM-1 didn't load it" + (/playing/.test(r) ? ": stop it first." : "."), r.startsWith("ok") ? "ok" : "bad"); })));
    ol.append(li);
  });
}
async function toSlot(e, n) {
  const old = slots && slots.song[n - 1];
  if (old !== null && old !== undefined && !confirm(`Replace song ${n}${old ? ` (${old})` : ""} on the FM-1? It can't be undone.`)) return;
  await srun(async () => {
    status(`Writing song ${n}…`);
    const res = await push(con, "song", n, e.data); slots = await listSlots(con);
    status(res.queued ? `${e.name} waits for song ${n}: written when the FM-1 stops.` : `${e.name} is in song ${n}.`, "ok");
  });
}
async function drawSongs() {
  const ul = $("slib"), all = (await files.all()).filter((e) => e.kind === "song").sort((a, b) => b.date - a.date);
  ul.textContent = "";
  if (!all.length) { ul.innerHTML = '<li class="note">No songs kept yet. Pull one from the FM-1, add the demo sets or a file.</li>'; return; }
  for (const e of all) {
    const li = document.createElement("li");
    li.innerHTML = '<span class="name"></span><small></small><div class="sacts"></div>';
    li.querySelector(".name").textContent = e.name;
    li.querySelector("small").textContent = `${new Date(e.date).toLocaleDateString()} · ${e.origin || ""}`;
    const sel = document.createElement("select");
    for (let n = 1; n <= SLOTS.song; n++) { const o = document.createElement("option"); o.value = n; const s = slots && slots.song[n - 1]; o.textContent = `slot ${n}` + (s === null || !slots ? "" : ` (${s || "no name"})`); sel.append(o); }
    if (slots) { const free = slots.song.indexOf(null); if (free >= 0) sel.value = free + 1; }
    sel.disabled = busy || !con;
    const acts = li.querySelector(".sacts");
    acts.append(sel, btn("→ FM-1", () => toSlot(e, +sel.value), true),
      btn("Share", () => shareFiles([{ name: e.file, data: e.data }])),
      btn("Delete", async () => { if (confirm(`Delete ${e.name} from this device?`)) { await files.del(e.id); drawSongs(); } }));
    ul.append(li);
  }
}
function dl(name, data) {
  const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([data], { type: "application/octet-stream" })); a.download = name;
  document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
async function shareFiles(list) {
  const fs = list.map((f) => new File([f.data], f.name, { type: "application/octet-stream" }));
  if (navigator.canShare && navigator.canShare({ files: fs })) {
    try { await navigator.share({ files: fs, title: "MUCKE FM" }); return; } catch (e) { if (e.name === "AbortError") return; }
  }
  list.forEach((f) => dl(f.name, f.data));
}
$("sbackup").onclick = () => srun(async () => {
  const out = [];
  for (let n = 1; n <= SLOTS.song; n++) {
    if (slots.song[n - 1] === null) continue;
    status(`Reading song ${n}…`);
    const f = await pull(con, "song", n); await keepSong(f.data, `FM-1 song ${n} (backup)`);
    out.push({ name: `songs/${String(n).padStart(2, "0")}-${fileName("song", n, f.name)}`, data: f.data });
  }
  const d = new Date(), stamp = `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, "0")}-${String(d.getDate()).padStart(2, "0")}`;
  dl(`muckefm-songs-${stamp}.zip`, zip(out)); status(`${out.length} song${out.length === 1 ? "" : "s"} backed up: the zip is downloaded, each one kept here too.`, "ok");
});
$("sdemos").onclick = async () => {
  let n = 0;
  for (const f of ["licht.krs", "rost.krs", "brecher.krs", "spirale.krs", "mucke-hard.krs", "mucke-techno.krs", "mucke-acid.krs", "vier-muetter.krs", "keller.krs", "rauch.krs"]) {
    try { const r = await fetch(`../demo-set/${f}`); if (r.ok) { await keepSong(new Uint8Array(await r.arrayBuffer()), "demo set"); n++; } } catch (_) {}
  }
  status(n ? `${n} demo set${n === 1 ? "" : "s"} kept on this device.` : "No demo sets found.", n ? "ok" : "bad"); drawSongs();
};
$("sfile").onclick = () => { $("sfin").value = ""; $("sfin").click(); };
$("sfin").onchange = async () => {
  for (const f of $("sfin").files) {
    if (f.size > 65536) { status(`${f.name}: too big for a song.`, "bad"); continue; }
    try { const s = await keepSong(new Uint8Array(await f.arrayBuffer()), "file"); status(`${s.name || f.name} kept on this device.`, "ok"); } catch (e) { status(`${f.name}: ${serr(e)}`, "bad"); }
  }
  drawSongs();
};
document.querySelector('#tabs [data-tab="songs"]').addEventListener("click", () => { if (con && !busy) refreshSlots(); });
migrateCompanion().catch(() => {}).then(() => { drawSlots(); drawSongs(); });

/* ---------- 6 · claude: the MCP server on this computer (mcp/src/bridge.js) asks the FM-1 through this page ---------- */
let claudeWs = null, claudeAt = 0, claudeN = 0, claudeTimer = null;
const CLAUDE_URL = "ws://127.0.0.1:7466";
function claudeShow(t, on) { $("claudest").textContent = t; $("claudest").classList.toggle("on", !!on); }
function claudeTry() {
  clearTimeout(claudeTimer);
  if (!$("claudeon").checked) { claudeShow("Off."); return; }
  if (claudeWs) return;
  let ws;
  try { ws = new WebSocket(CLAUDE_URL); } catch (_) { claudeShow("This browser won't reach the MCP server."); return; }
  claudeWs = ws;
  ws.onopen = () => { ws.send(JSON.stringify({ hello: "muckefm-companion" })); claudeShow(con ? "Claude connected. Ask away." : "Claude connected – connect the FM-1 (tab 1).", true); };
  ws.onmessage = async (ev) => {
    let o; try { o = JSON.parse(ev.data); } catch (_) { return; }
    if (typeof o.id !== "number" || typeof o.cmd !== "string" || o.cmd.length > 200 || /[\r\n]/.test(o.cmd)) return;
    const answer = (x) => { try { ws.send(JSON.stringify({ id: o.id, ...x })); } catch (_) {} };
    if (!con) { answer({ code: "lost", message: "The FM-1 is not connected in the Companion (tab 1)." }); return; }
    if (busy) { answer({ code: "noreply", message: "The Companion is busy with a transfer. Try again in a moment." }); return; }
    claudeAt = Date.now();
    const t = Math.min(Math.max(+o.t || 1500, 500), 60000);
    try {
      const r = o.op === "lines" ? await con.askLines(o.cmd, (l) => +((/ n=(\d+)/.exec(l) || [0, 0])[1]), t) : await con.ask(o.cmd, t);
      claudeAt = Date.now(); claudeN++; answer({ r });
      claudeShow(`Claude connected · ${claudeN} command${claudeN === 1 ? "" : "s"} · last: ${o.cmd.split(" ")[0]}`, true);
    } catch (e) { answer({ code: e.code || "noreply", message: e.message }); if (e.code === "lost") gone(); }
  };
  ws.onclose = () => {
    const was = claudeWs === ws; claudeWs = null;
    if (!$("claudeon").checked) { claudeShow("Off."); return; }
    claudeShow("Waiting for Claude: the MCP server starts with Claude Desktop / Claude Code (setup below).");
    if (was) claudeTimer = setTimeout(claudeTry, 4000);
  };
}
$("claudeon").checked = localStorage.getItem("muckefm-claude") === "1";
$("claudeon").onchange = () => {
  localStorage.setItem("muckefm-claude", $("claudeon").checked ? "1" : "0");
  if ($("claudeon").checked) claudeTry(); else { const w = claudeWs; claudeWs = null; w && w.close(); claudeShow("Off."); }
};
claudeTry();
document.querySelectorAll("code.cp").forEach((c) => { c.title = "Copy"; c.onclick = async () => { try { await navigator.clipboard.writeText(c.textContent); status("Copied.", "ok"); } catch (_) {} }; });

/* ---------- the installer in another tab wants the FM-1 (lib/handoff.js): let it go, take it back when it is done ---------- */
let yielded = false;
onWant(async () => {
  installerHas = true;
  if (!con) return;
  yielded = true;
  try { await con.close(); } catch (_) {}
  gone(); status("The installer has the FM-1 now. Come back here afterwards: it connects again by itself.", "ok");
});
onFree(() => {
  installerHas = false;
  if (!yielded) return;
  let n = 0;
  const again = async () => {   // (after a firmware the FM-1 restarts: a few tries)
    if (con || ++n > 12) return;
    const p = await knownPort();
    if (p && await attach(p, true)) { yielded = false; status("FM-1 connected again.", "ok"); } else setTimeout(again, 3000);
  };
  setTimeout(again, 2000);
});
