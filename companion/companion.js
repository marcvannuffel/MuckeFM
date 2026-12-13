// SPDX-License-Identifier: MPL-2.0
// MUCKE FM Companion: help that follows the FM-1 (the console's stat: page, track, engine, live mode, REC, tools), recording
// over the FM-1's USB audio (or any input), a master in the browser (OfflineAudioContext), share or download. Nothing uploaded.
import { Console } from "./transfer.js";
import { UsbSerialPort } from "./usbserial.js";

const $ = (id) => document.getElementById(id);
/* the steps as tabs (1 connect, 2 Jetzt, 3 rec, 4 share); what happens moves on by itself */
function tab(t) {
  document.querySelectorAll(".panel").forEach((p) => p.classList.toggle("sel", p.dataset.tab === t));
  document.querySelectorAll("#tabs button").forEach((b) => b.classList.toggle("sel", b.dataset.tab === t));
  scrollTo({ top: 0, behavior: "smooth" });
}
document.getElementById("tabs").onclick = (e) => { const b = e.target.closest("button"); if (b) tab(b.dataset.tab); };
document.addEventListener("click", (e) => { const g = e.target.closest("[data-go]"); if (g) tab(g.dataset.go); });
function status(t, c = "") { $("status").textContent = t; $("status").className = c; }

/* ---------- help: what the page in hand is, its keys, its tips ---------- */
const PAGES = ["HOME", "STEP", "DRUM", "ROLL", "SONG", "SYNTH", "ENV 1", "ENV 2", "ENV DEST", "FX", "MIXER", "BUS 1", "BUS 2", "LFO", "ARP", "SCL", "CLOCK", "TRACKS", "EDIT"];
const K = (k) => `<kbd>${k}</kbd>`;
const HELP = {
  HOME: ["Mixer: four tracks. K1–K4 = the track's macros.", `${K("SELECT")} picks the track. ${K("HOME")} held long = settings.`, `Live mode: hold ${K("HOME")} + ${K("GLO")}.`],
  STEP: ["The steps of the track. White keys switch them.", `Hold a step + ${K("K1")}–${K("K4")} = lock a value on that step.`, `${K("K4")} (Prob) = chance of the step in hand.`, `Hold ${K("SEQ")} + white key N = track length N.`],
  DRUM: ["Eight lanes. Black keys pick a lane, white keys set its steps.", `Hold ${K("SEQ")} + black key = mute that lane.`, `Hold a step: ${K("K1")} = strength, ${K("ALGORITHM")} = ratchet.`],
  ROLL: ["Piano roll: the keys play notes here.", `${K("REC")} + ${K("PLAY")} = record what you play.`, `${K("SEQ")} again = STEP, again = tracker.`],
  SONG: ["Scenes and the chain (the song).", `Hold ${K("GLO")} + white key = launch a scene.`, `Groove ▸ Song writes a whole song in a style.`],
  SYNTH: [`${K("ALGORITHM")} = engine, ${K("PRESETS")} = preset.`, `Hold ${K("SEL")} + turn ${K("SELECT")} → Style: a sound in a style; ${K("ALGORITHM")} rolls again.`, `${K("SAVE")} = store the preset.`],
  EDIT: ["The engine's other values.", `${K("HOME")} + ${K("K")} = back to default.`],
  "ENV 1": ["Envelope 1: attack, decay, sustain, release; lower row: where it goes.", `${K("ENV")} again = envelope 2.`],
  "ENV 2": ["Envelope 2.", `${K("ENV")} again = envelope 1.`],
  FX: [`Insert 1 + 2. ${K("ALGORITHM")} picks the effect, K4 = mix.`, "Insert 2 is the Kanalzug: DJ filter, EQ with kills.", `Hold ${K("FX")} + keys = live FX.`],
  MIXER: ["Level, pan, sends to bus 1 / 2.", `Hold ${K("GLO")} + black 1–4 = mute, 5–8 = solo.`],
  "BUS 1": ["Shared effect 1: every track sends to it from the mixer."], "BUS 2": ["Shared effect 2."],
  LFO: ["Rate, wave, phase, fade; lower row: where it goes."],
  ARP: ["Arp: mode, rate, octaves, gate, hold.", `${K("ARP")} again = scale (root, scale, quantise, LEN).`],
  SCL: ["Scale: root, scale, quantise, transpose, LEN (track length)."],
  TRACKS: ["The tracks one above the other."], CLOCK: ["Tempo, swing, clock."], "ENV DEST": ["Where the envelopes go."],
};
const ENGINES = {
  mutr: ["Mutter: SEQP sends the steps' pitch to VCO 1+2 / none / VCO 2.", "8 steps like the original: hold SEQ + white 8."],
  stir: ["Stier: bass. GLID + legato for slides; DRV for grit."],
  kies: ["Kiesel: black keys pick the lane; DENS drops hits by chance."],
  mops: ["Mops: mono. OSC3 in Lo range is an LFO; MOD > 0 filter, < 0 pitch."],
  nebl: ["Nebel: chords on ROLL. ENV 1 is the filter, ATK/REL on EDIT."],
  acid: ["Acid: accent = a hard step; slide = a note longer than its step."],
};
const ENG_NAME = { mutr: "Mutter", stir: "Stier", kies: "Kiesel", mops: "Mops", nebl: "Nebel", acid: "Acid", DRUM: "Drum" };
const engName = (u) => ENG_NAME[u] || u;
function showHelp(st) {
  const name = st ? PAGES[st.page] || "?" : "—";
  let tips = st ? (HELP[name] || []).slice() : ["Connect the FM-1, or open the cheatsheet."];
  if (st && st.live) tips = ["Live mode: white keys = scenes, black 1–4 mute, 5–8 track, 9/10/11 set.", `${K("REC")} = snapshot. Schrauben. ${K("REC")} again: everything back.`, `${K("HOME")} or a page key = out.`];
  if (st && st.tools) tips.unshift(`Tools open: turn a knob to try, ${K("ALGORITHM")} rolls the dice, ${K("SAVE")} keeps, ${K("HOME")} throws away.`);
  if (st && !st.live && ["SYNTH", "EDIT", "ENV 1", "ENV 2", "STEP", "DRUM", "ROLL"].includes(name) && ENGINES[st.eng]) tips.push(...ENGINES[st.eng]);
  $("where").textContent = st ? (st.live ? "Live mode" : name) : "—";
  $("meta").innerHTML = st ? `Track <b>${st.track}</b> · ${engName(st.eng)} · ${st.bpm} BPM${st.playing ? ` · <b>playing</b> bar ${st.bar}` : ""}${st.rec ? " · <b>REC</b>" : ""}` : "Connect the FM-1 and the help follows the page you are on.";
  $("tips").innerHTML = tips.map((t) => `<li>${t}</li>`).join("") + '<li><a href="../cheatsheet.html" style="color:inherit">The whole cheatsheet</a></li>';
}
showHelp(null);

/* ---------- the FM-1's console: stat, a few times a second ---------- */
let con = null, last = null, polling = false;
function parseStat(r) {
  const g = (k) => { const m = new RegExp(`(?:^| )${k}=(-?\\w+)`).exec(r); return m ? m[1] : null; };
  if (!/^stat/.test(r)) return null;
  return { page: +(/page=(\d+)/.exec(r) || [0, 0])[1], track: +g("track") || 1, playing: g("playing") === "1", live: g("live") === "1",
    rec: g("rec") === "1", tools: g("tools") === "1", eng: g("eng") || "?", bpm: +g("bpm") || 0, bar: +g("bar") || 0 };
}
async function poll() {
  if (polling) return; polling = true;
  while (con) {
    try {
      const st = parseStat(await con.ask("stat", 1500));
      if (st) { onState(st); last = st; }
    } catch (e) { if (e.code === "lost" || e.code === "noreply") { gone(); break; } }
    await new Promise((r) => setTimeout(r, 600));
  }
  polling = false;
}
function onState(st) {
  showHelp(st);
  if ($("auto").checked && last) {
    if (st.playing && !last.playing && !recording) startRec("auto");
    if (!st.playing && last.playing && recording && recording.auto) setTimeout(() => { if (recording && recording.auto && last && !last.playing) stopRec(); }, 1500);   // (the tails)
  }
}
function led(on, txt) { $("led").className = "dot" + (on ? " on" : ""); $("ledtxt").textContent = txt; }
function gone() { con = null; led(false, "FM-1 offline"); $("connect").textContent = "Connect FM-1"; showHelp(null); }
$("connect").onclick = async () => {
  if (con) { try { await con.close(); } catch (_) {} gone(); return; }
  let port;
  try { port = navigator.serial ? await navigator.serial.requestPort() : await UsbSerialPort.request(); } catch (_) { status("No port chosen.", "bad"); return; }
  try { con = new Console(port); await con.open(); const v = await con.ask("ver"); led(true, "FM-1 " + (/muckefm=(\S+)/.exec(v) || ["", "online"])[1]); $("connect").textContent = "Disconnect"; status(""); poll(); tab("now"); }
  catch (e) { con = null; status("That port is not the FM-1. Try again.", "bad"); }
};
if (!navigator.serial && !navigator.usb) { $("connect").disabled = true; $("conhint").textContent = "This browser can't reach the FM-1's console (iPhone, Firefox). Recording and the help still work."; }

/* ---------- recording: the input's PCM into 16-bit chunks ---------- */
let ac = null, stream = null, node = null, recording = null;
const MAX_S = 20 * 60;
async function listInputs() {
  const ds = (await navigator.mediaDevices.enumerateDevices()).filter((d) => d.kind === "audioinput");
  const sel = $("input"), was = sel.value;
  sel.innerHTML = ds.map((d, i) => `<option value="${d.deviceId}">${d.label || "Input " + (i + 1)}</option>`).join("");
  const fm = ds.find((d) => /felucca|fm-?1|fune|mucke/i.test(d.label));
  sel.value = was && ds.some((d) => d.deviceId === was) ? was : fm ? fm.deviceId : ds[0] ? ds[0].deviceId : "";
  if (fm) status("FM-1 audio found.", "ok");
}
$("perm").onclick = async () => { try { (await navigator.mediaDevices.getUserMedia({ audio: true })).getTracks().forEach((t) => t.stop()); await listInputs(); } catch (e) { status("No audio permission.", "bad"); } };
navigator.mediaDevices?.addEventListener?.("devicechange", () => listInputs().catch(() => {}));
const WORKLET = `class Tap extends AudioWorkletProcessor { process(i) { const a = i[0]; if (a && a.length) this.port.postMessage([a[0].slice(), (a[1] || a[0]).slice()]); return true; } } registerProcessor("tap", Tap);`;
async function startRec(how) {
  if (recording) return;
  try {
    stream = await navigator.mediaDevices.getUserMedia({ audio: { deviceId: $("input").value ? { exact: $("input").value } : undefined, channelCount: 2,
      echoCancellation: false, noiseSuppression: false, autoGainControl: false, sampleRate: 44100 } });
    ac = new AudioContext({ sampleRate: 44100 }); await ac.resume().catch(() => {});
    await ac.audioWorklet.addModule(URL.createObjectURL(new Blob([WORKLET], { type: "text/javascript" })));
    const src = ac.createMediaStreamSource(stream);
    node = new AudioWorkletNode(ac, "tap");
    recording = { auto: how === "auto", chunks: [], n: 0, sr: ac.sampleRate, t0: Date.now(), peak: 0 };
    node.port.onmessage = (e) => {
      const [l, r] = e.data, n = l.length, b = new Int16Array(n * 2); let pk = 0;
      for (let i = 0; i < n; i++) { const a = Math.max(-1, Math.min(1, l[i])), c = Math.max(-1, Math.min(1, r[i])); b[2 * i] = a * 32767; b[2 * i + 1] = c * 32767; pk = Math.max(pk, Math.abs(a), Math.abs(c)); }
      if (!recording) return;
      recording.chunks.push(b); recording.n += n; recording.peak = Math.max(recording.peak * 0.95, pk);
      if (recording.n > MAX_S * recording.sr) stopRec();
    };
    src.connect(node);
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
function cleanup() { try { node && node.disconnect(); } catch (_) {} stream && stream.getTracks().forEach((t) => t.stop()); ac && ac.close(); ac = stream = node = null; $("rec").classList.remove("on"); $("stop").disabled = true; led(!!con, con ? $("ledtxt").textContent : "FM-1 offline"); }
function stopRec() {
  if (!recording) return;
  const r = recording; recording = null; cleanup();
  const pcm = new Int16Array(r.n * 2); let o = 0; for (const c of r.chunks) { pcm.set(c, o); o += c.length; }
  if (r.n < r.sr / 2) { status("Too short: nothing kept."); return; }
  addTake({ name: `MUCKE FM ${new Date(r.t0).toLocaleString().replace(/[/:]/g, "-")}`, sr: r.sr, pcm });
  status("Take kept. Pick a master, listen, share.", "ok"); tab("takes");
}
$("rec").onclick = () => (recording ? stopRec() : startRec("hand"));
$("stop").onclick = () => stopRec();

/* ---------- the master: two passes in an OfflineAudioContext, loudness to a target, a ceiling at -1 dBFS ---------- */
const MASTERS = {
  Raw: null,
  Clear: { lufs: -14, low: 0, high: 0.5, thr: -20, ratio: 2 },
  Warm: { lufs: -12, low: 1.5, high: -1, thr: -18, ratio: 2.5 },
  Club: { lufs: -9, low: 1, high: 1.5, thr: -16, ratio: 3.5 },
};
function toBuffer(take) {
  const n = take.pcm.length / 2, b = new AudioBuffer({ length: n, numberOfChannels: 2, sampleRate: take.sr });
  const l = b.getChannelData(0), r = b.getChannelData(1);
  for (let i = 0; i < n; i++) { l[i] = take.pcm[2 * i] / 32768; r[i] = take.pcm[2 * i + 1] / 32768; }
  return b;
}
function trim(b) {   // silence off both ends (-54 dB), a short fade at the end
  const th = 0.002, L = b.getChannelData(0), R = b.getChannelData(1);
  let s = 0, e = b.length - 1;
  while (s < e && Math.abs(L[s]) < th && Math.abs(R[s]) < th) s++;
  while (e > s && Math.abs(L[e]) < th && Math.abs(R[e]) < th) e--;
  s = Math.max(0, s - Math.floor(b.sampleRate * 0.01)); e = Math.min(b.length - 1, e + Math.floor(b.sampleRate * 0.3));
  const out = new AudioBuffer({ length: e - s + 1, numberOfChannels: 2, sampleRate: b.sampleRate });
  for (let c = 0; c < 2; c++) { const d = out.getChannelData(c); d.set(b.getChannelData(c).subarray(s, e + 1)); const f = Math.min(d.length, Math.floor(b.sampleRate * 0.05)); for (let i = 0; i < f; i++) d[d.length - 1 - i] *= i / f; }
  return out;
}
async function render(b, m, gain) {
  const oc = new OfflineAudioContext(2, b.length, b.sampleRate), s = oc.createBufferSource(); s.buffer = b;
  const hp = oc.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 25; hp.Q.value = 0.7;
  const lo = oc.createBiquadFilter(); lo.type = "lowshelf"; lo.frequency.value = 110; lo.gain.value = m.low;
  const hi = oc.createBiquadFilter(); hi.type = "highshelf"; hi.frequency.value = 8000; hi.gain.value = m.high;
  const cp = oc.createDynamicsCompressor(); cp.threshold.value = m.thr; cp.ratio.value = m.ratio; cp.knee.value = 6; cp.attack.value = 0.02; cp.release.value = 0.25;
  const g = oc.createGain(); g.gain.value = gain;
  const lim = oc.createDynamicsCompressor(); lim.threshold.value = -2; lim.ratio.value = 20; lim.knee.value = 0; lim.attack.value = 0.001; lim.release.value = 0.08;
  s.connect(hp).connect(lo).connect(hi).connect(cp).connect(g).connect(lim).connect(oc.destination); s.start();
  return oc.startRendering();
}
async function loudness(b) {   // an estimate of integrated loudness (K-weighting by two filters, 400 ms blocks, gated)
  const oc = new OfflineAudioContext(2, b.length, b.sampleRate), s = oc.createBufferSource(); s.buffer = b;
  const f1 = oc.createBiquadFilter(); f1.type = "highshelf"; f1.frequency.value = 1500; f1.gain.value = 4;
  const f2 = oc.createBiquadFilter(); f2.type = "highpass"; f2.frequency.value = 38; f2.Q.value = 0.5;
  s.connect(f1).connect(f2).connect(oc.destination); s.start();
  const k = await oc.startRendering(), L = k.getChannelData(0), R = k.getChannelData(1), N = Math.floor(b.sampleRate * 0.4), ms = [];
  for (let i = 0; i + N <= k.length; i += N >> 2) { let a = 0; for (let j = i; j < i + N; j++) a += L[j] * L[j] + R[j] * R[j]; ms.push(a / N); }
  const lu = (z) => -0.691 + 10 * Math.log10(z + 1e-12), abs = ms.filter((z) => lu(z) > -70);
  if (!abs.length) return -70;
  const rel = lu(abs.reduce((p, z) => p + z, 0) / abs.length) - 10, g2 = abs.filter((z) => lu(z) > rel);
  return lu(g2.reduce((p, z) => p + z, 0) / g2.length);
}
async function master(take, name) {
  const m = MASTERS[name], b = trim(toBuffer(take));
  if (!m) return b;
  const first = await render(b, m, 1), lufs = await loudness(first);
  let out = await render(b, m, Math.min(16, Math.pow(10, (m.lufs - lufs) / 20)));
  let pk = 0; for (let c = 0; c < 2; c++) for (const x of out.getChannelData(c)) pk = Math.max(pk, Math.abs(x));
  const ceil = Math.pow(10, -1 / 20); if (pk > ceil) for (let c = 0; c < 2; c++) { const d = out.getChannelData(c); for (let i = 0; i < d.length; i++) d[i] *= ceil / pk; }
  return out;
}
function wav(b) {   // 16-bit PCM WAV
  const n = b.length, buf = new ArrayBuffer(44 + n * 4), v = new DataView(buf), L = b.getChannelData(0), R = b.getChannelData(1);
  const w = (o, s) => [...s].forEach((c, i) => v.setUint8(o + i, c.charCodeAt(0)));
  w(0, "RIFF"); v.setUint32(4, 36 + n * 4, true); w(8, "WAVE"); w(12, "fmt "); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 2, true);
  v.setUint32(24, b.sampleRate, true); v.setUint32(28, b.sampleRate * 4, true); v.setUint16(32, 4, true); v.setUint16(34, 16, true); w(36, "data"); v.setUint32(40, n * 4, true);
  for (let i = 0, o = 44; i < n; i++, o += 4) { v.setInt16(o, Math.max(-1, Math.min(1, L[i])) * 32767, true); v.setInt16(o + 2, Math.max(-1, Math.min(1, R[i])) * 32767, true); }
  return new Blob([buf], { type: "audio/wav" });
}
function wave(cv, b) {
  const c = cv.getContext("2d"), W = cv.width = cv.clientWidth * devicePixelRatio, H = cv.height = 80 * devicePixelRatio, L = b.getChannelData(0), step = Math.max(1, Math.floor(L.length / W));
  c.fillStyle = "#111"; c.fillRect(0, 0, W, H); c.fillStyle = "#c8ff00";
  for (let x = 0; x < W; x++) { let mx = 0; for (let i = x * step; i < (x + 1) * step && i < L.length; i += 4) mx = Math.max(mx, Math.abs(L[i])); const h = mx * H; c.fillRect(x, (H - h) / 2, 1, Math.max(1, h)); }
}

/* ---------- takes: kept in this browser (IndexedDB), each with its master, share, download ---------- */
let dbp = null;
const db = () => dbp || (dbp = new Promise((ok, no) => { const r = indexedDB.open("muckefm-companion", 1); r.onupgradeneeded = () => r.result.createObjectStore("takes", { keyPath: "id", autoIncrement: true }); r.onsuccess = () => ok(r.result); r.onerror = () => no(r.error); }));
async function tx(mode, f) { const d = await db(); return new Promise((ok, no) => { const t = d.transaction("takes", mode), r = f(t.objectStore("takes")); t.oncomplete = () => ok(r && r.result); t.onerror = () => no(t.error); }); }
async function addTake(t) { await tx("readwrite", (s) => s.add(t)); drawTakes(); }
async function drawTakes() {
  const all = (await tx("readonly", (s) => s.getAll())).reverse(), ul = $("takes");
  ul.innerHTML = all.length ? "" : '<li class="note">No takes yet. Press PLAY on the FM-1 (auto) or ● Rec.</li>';
  for (const t of all) {
    const li = document.createElement("li"), secs = t.pcm.length / 2 / t.sr;
    li.innerHTML = `<span class="name"></span><small>${Math.floor(secs / 60)}:${String(Math.floor(secs % 60)).padStart(2, "0")} · ${t.sr} Hz</small><canvas></canvas>
      <div class="seg">${Object.keys(MASTERS).map((k) => `<button data-m="${k}"${k === (t.m || "Club") ? ' class="sel"' : ""}>${k}</button>`).join("")}</div>
      <audio controls preload="none"></audio>
      <div class="row"><button class="hot" data-a="share">Share</button><button data-a="dl">Download .wav</button><button data-a="del">Delete</button></div>`;
    li.querySelector(".name").textContent = t.name;
    const au = li.querySelector("audio"), cv = li.querySelector("canvas");
    let cur = null;
    const go = async (m) => {
      li.querySelectorAll(".seg button").forEach((b) => b.classList.toggle("sel", b.dataset.m === m));
      status(m === "Raw" ? "Raw take." : `Mastering: ${m}…`);
      const b = await master(t, m); cur = { m, blob: wav(b) };
      if (au.src) URL.revokeObjectURL(au.src); au.src = URL.createObjectURL(cur.blob); wave(cv, b);
      status(m === "Raw" ? "Raw take, trimmed." : `${m} master ready: listen, then share.`, "ok");
      t.m = m; tx("readwrite", (s) => s.put(t));
    };
    li.querySelector(".seg").onclick = (e) => { const b = e.target.closest("button"); if (b) go(b.dataset.m); };
    li.querySelector('[data-a="share"]').onclick = async () => { if (!cur) await go(t.m || "Club"); share(`${t.name} (${cur.m}).wav`, cur.blob); };
    li.querySelector('[data-a="dl"]').onclick = async () => { if (!cur) await go(t.m || "Club"); download(`${t.name} (${cur.m}).wav`, cur.blob); };
    li.querySelector('[data-a="del"]').onclick = async () => { if (confirm(`Delete “${t.name}”?`)) { await tx("readwrite", (s) => s.delete(t.id)); drawTakes(); } };
    ul.append(li);
    go(t.m || "Club").catch((e) => status("Master failed: " + e.message, "bad"));
  }
}
function download(name, blob) { const a = document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = name; document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 2000); }
async function share(name, blob) {
  const f = new File([blob], name.replace(/[\\/:*?"<>|]/g, "-"), { type: "audio/wav" });
  if (navigator.canShare && navigator.canShare({ files: [f] })) { try { await navigator.share({ files: [f], title: "MUCKE FM", text: "Fresh off the FM-1 🔊" }); return; } catch (e) { if (e.name === "AbortError") return; } }
  download(f.name, blob); status("This browser can't share files here: downloaded instead.", "ok");
}
drawTakes();
if (navigator.mediaDevices) listInputs().catch(() => {});
if ("serviceWorker" in navigator) navigator.serviceWorker.register("sw.js").catch(() => {});
