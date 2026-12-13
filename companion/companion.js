// SPDX-License-Identifier: MPL-2.0
// MUCKE FM Companion: help that follows the FM-1 (the console's stat: page, track, engine, live mode, REC, tools), recording
// over the FM-1's USB audio (or any input), a master in the browser (OfflineAudioContext), share or download. Nothing uploaded.
import { PlugConsole, instrumentStatus, instrumentLine } from "../lib/instruments.js";
import { UsbSerialPort, pickPort, preferUsb, knownPort } from "./usbserial.js";
import { takes, migrateCompanion } from "../lib/store.js";
import { MASTERS, FORMATS, master, wav, encode, share, download, wave } from "../lib/audio.js";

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
  SYNTH: [`${K("ALGORITHM")} = engine: MuckeFM's five, round. Hold ${K("SEL")} + turn ${K("ALGORITHM")}: the bin (Fune's engines).`, `${K("PRESETS")} = preset.`, `Hold ${K("SEL")} + turn ${K("SELECT")} → Style: a sound in a style; ${K("ALGORITHM")} rolls again.`, `${K("SAVE")} = store the preset.`],
  EDIT: ["The engine's other values.", `${K("HOME")} + ${K("K")} = back to default.`],
  "ENV 1": ["Envelope 1: attack, decay, sustain, release; lower row: where it goes.", `${K("ENV")} again = envelope 2.`],
  "ENV 2": ["Envelope 2.", `${K("ENV")} again = envelope 1.`],
  FX: [`Insert 1 + 2. ${K("ALGORITHM")} picks the effect, K4 = mix.`, `Another track's effects: hold ${K("HOME")} + turn ${K("SELECT")} – the page stays.`, "Insert 2 is the Kanalzug: DJ filter, EQ with kills.", `Hold ${K("FX")} + white keys = live FX (tap twice: locked). 16 = Duck, the pump. Black keys: rate, tracks.`],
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
  if (st && st.live) tips = ["Live mode: white keys = scenes, black 1–4 mute, 5–8 track, 9/10/11 set.", `${K("REC")} = snapshot. Schrauben. ${K("REC")} again: everything back.`, `Hold ${K("FX")} + white keys = live FX, Duck (16) pumps. ${K("FX")} alone, ${K("HOME")} or a page key = out.`];
  if (st && st.tools) tips.unshift(`Tools open: turn a knob to try, ${K("ALGORITHM")} rolls the dice, ${K("SAVE")} keeps, ${K("HOME")} throws away.`);
  if (st && !st.live && ["SYNTH", "EDIT", "ENV 1", "ENV 2", "STEP", "DRUM", "ROLL"].includes(name) && ENGINES[st.eng]) tips.push(...ENGINES[st.eng]);
  $("where").textContent = st ? (st.live ? "Live mode" : name) : "—";
  $("meta").innerHTML = st ? `${st.song !== "—" ? `<b>${st.song.replace(/[<>&]/g, "")}</b> · ` : ""}Track <b>${st.track}</b> · ${engName(st.eng)} · ${st.bpm} BPM${st.playing ? ` · <b>playing</b> bar ${st.bar}` : ""}${st.rec ? " · <b>REC</b>" : ""}` : "Connect the FM-1 and the help follows the page you are on.";
  $("tips").innerHTML = tips.map((t) => `<li>${t}</li>`).join("") + '<li><a href="../cheatsheet.html" style="color:inherit">The whole cheatsheet</a></li>';
}
showHelp(null);

/* ---------- the FM-1's console: stat, a few times a second ---------- */
let con = null, last = null, polling = false;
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
    if (st.playing && !last.playing && !recording) startRec("auto");
    if (!st.playing && last.playing && recording && recording.auto) setTimeout(() => { if (recording && recording.auto && last && !last.playing) stopRec(); }, 1500);   // (the tails)
  }
}
function led(on, txt) { $("led").className = "dot" + (on ? " on" : ""); $("ledtxt").textContent = txt; }
function gone() { $("fwupdate").hidden = true; con = null; led(false, "FM-1 offline"); $("connect").textContent = "Connect FM-1"; showHelp(null); }
// (the firmware: the console's ver against the website's version.json, as the Archiv does; a newer one: a line with the installer)
const verName = (b) => { const m = /^(\d{1,2}\.\d+\.\d+)-\d{4}\./.exec(b || ""); return m ? `MuckeFM ${m[1]}` : b ? `build ${b}` : "an unknown firmware"; };
async function firmwareCheck(v) {
  const box = $("fwupdate");
  try {
    const have = (/muckefm=(\S+)/.exec(v) || [])[1] || "", latest = (await (await fetch("../version.json", { cache: "no-store" })).json()).build || "";
    if (!latest || have === latest) { box.hidden = true; return; }
    const a = document.createElement("a"); a.href = "../install/"; a.textContent = "Update in the installer →";
    box.replaceChildren(`New firmware: ${verName(latest)} (this FM-1: ${verName(have)}). Back up your songs first (Archiv). `, a);
    box.hidden = false;
  } catch (_) { box.hidden = true; }
}
async function attach(port, quiet) {
  try {
    con = new PlugConsole(port); await con.open(); const v = await con.ask("ver"); led(true, "FM-1 " + verName((/muckefm=(\S+)/.exec(v) || ["", ""])[1]).replace(/^MuckeFM /, ""));
    firmwareCheck(v); $("connect").textContent = "Disconnect"; status(""); tab("now");
    try { const ins = await instrumentStatus(con); if (ins.some((x) => x.status !== "ok")) status(instrumentLine(ins) + " The installer's step 2 brings them.", "bad"); else if (!quiet) status(instrumentLine(ins), "ok"); } catch (_) {}
    poll(); return true;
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
knownPort().then((p) => p && !con && attach(p, true)).then((ok) => { if (ok && $("status").className !== "bad") status("FM-1 connected by itself. Play something – the help follows.", "ok"); });
if (preferUsb()) {   // (Android: the chooser lists the FM-1 small at the top; its Connect stays grey until it is tapped)
  const h = document.createElement("p"); h.className = "pickhint";
  h.textContent = "Android: a list opens at the top – tap “MuckeFM” in it, then “Verbinden / Connect”.";
  $("connect").parentNode.after(h);
}
if (!navigator.serial && !navigator.usb) { $("connect").disabled = true; $("conhint").textContent = "This browser can't reach the FM-1's console (iPhone, Firefox). Recording and the help still work."; }

/* ---------- recording: the input's PCM into 16-bit chunks ---------- */
let ac = null, stream = null, node = null, recording = null;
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
async function startRec(how) {
  if (recording) return;
  const uac0 = await uacStat();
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
    ac = new AudioContext({ latencyHint: "playback" }); await ac.resume().catch(() => {});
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
async function stopRec() {
  if (!recording) return;
  const r = recording; recording = null; cleanup();
  const pcm = new Int16Array(r.n * 2); let o = 0; for (const c of r.chunks) { pcm.set(c, o); o += c.length; }
  if (r.n < r.sr / 2) { status("Too short: nothing kept."); return; }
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
                                : ` The FM-1 sent cleanly (${r.uac.rate / 1000} kHz, no underruns): the cuts happened in the phone (it records at ${r.sr / 1000} kHz).`;
  }
  const fxs = { noiseSuppression: "noise suppression", autoGainControl: "automatic level", echoCancellation: "echo cancelling" };
  if (r.gaps >= 3) status(`Take kept – but it has ${r.gaps} holes of silence (${(r.gapSamples / r.sr).toFixed(1)} s, heard as crackle): the quiet parts were cut on the way from the FM-1${r.fx.length ? ` – this phone kept its ${r.fx.map((k) => fxs[k]).join(" and ")} on, though asked not to` : ""}${r.strict ? "" : " – it refused to switch its voice processing off"}${r.ch === 1 ? "; and it gave the sound in mono" : ""}. To compare: record the same on a computer (Chrome).${fm1}`, "bad");
  else status(`Take kept${r.ch === 1 ? " (the phone gave the FM-1's sound in mono)" : ""}. Press ▶ Listen; RAW against a master.${fm1}`, fm1 && r.uac && r.uac.under + r.uac.over + r.uac.missed ? "bad" : "ok");
  tab("takes");
}
$("rec").onclick = () => (recording ? stopRec() : startRec("hand"));
$("stop").onclick = () => stopRec();

/* ---------- takes: in the site's store, filed under the song they were made with; a master, a format, share ---------- */
async function addTake(t) { await takes.add(t); drawTakes(); }
async function drawTakes() {
  const all = (await takes.list()).reverse(), ul = $("takes");   // (without their audio: each loaded when mastered)
  ul.innerHTML = all.length ? "" : '<li class="note">No takes yet. Press PLAY on the FM-1 (auto) or ● Rec.</li>';
  for (const t of all) {
    const li = document.createElement("li"), secs = t.frames / t.sr;
    li.innerHTML = `<span class="name"></span><small></small><canvas></canvas>
      <div class="row"><button class="hot big" data-a="play">▶ Listen</button></div>
      <p class="note">RAW = as recorded, no mastering. Switch while it plays: it goes on at the same spot – before / after.</p>
      <div class="seg m">${Object.keys(MASTERS).map((k) => `<button data-m="${k}"${k === (t.m || "Club") ? ' class="sel"' : ""}>${k}</button>`).join("")}</div>
      <audio controls preload="none"></audio>
      <div class="seg f" style="margin-bottom:.5rem">${Object.keys(FORMATS).map((k) => `<button data-f="${k}"${k === (t.f || "MP3 320") ? ' class="sel"' : ""}>${k}</button>`).join("")}</div>
      <div class="row"><button class="hot" data-a="share">Share</button><button data-a="dl">Download</button><button data-a="del">Delete</button></div>`;
    li.querySelector(".name").textContent = t.name;
    li.querySelector("small").textContent = `${Math.floor(secs / 60)}:${String(Math.floor(secs % 60)).padStart(2, "0")} · song ${t.song || "—"}${t.slot ? " (slot " + t.slot + ")" : ""} · in the Archiv under its song`;
    const au = li.querySelector("audio"), cv = li.querySelector("canvas");
    let cur = null, full = null;
    const made = {};   // (each master made once for this take: its buffer and its URL, so A/B switching is instant)
    const go = async (m) => {
      if (!full) full = await takes.get(t.id);
      au.hidden = false;
      li.querySelectorAll(".m button").forEach((b) => b.classList.toggle("sel", b.dataset.m === m));
      if (!made[m]) {
        status(m === "Raw" ? "Raw take…" : `Mastering: ${m}…`);
        const b = await master(full, m);
        made[m] = { b, url: URL.createObjectURL(wav(b)) };
      }
      const playing = !au.paused, pos = au.currentTime || 0;   // (switching while it plays: the same spot, playing on)
      cur = { m, b: made[m].b };
      au.src = made[m].url; wave(cv, cur.b);
      if (pos) au.addEventListener("loadedmetadata", () => { au.currentTime = Math.min(pos, au.duration || pos); }, { once: true });
      if (playing) au.play().catch(() => {});
      status(m === "Raw" ? "RAW: as recorded, no mastering." : `${m}: mastered. Compare with RAW.`, "ok");
      t.m = m; takes.patch(t.id, { m });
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
