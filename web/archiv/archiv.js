// SPDX-License-Identifier: MPL-2.0
// MuckeFM's Archiv: the FM-1's slots (Fune's transfer.js: pull, push, list, zip) and a library kept in this browser
// (IndexedDB, nothing leaves the device unless shared or downloaded). Share: the Web Share API with files (Google Drive,
// OneDrive, iCloud, mail ...), else a download.
import { PlugConsole, instrumentStatus, instrumentLine } from "../lib/instruments.js";
import { Console, SLOTS, listSlots, pull, push, zip, fileName, fileInfo } from "./transfer.js";
import { UsbSerialPort, pickPort, preferUsb } from "./usbserial.js";
import { files, takes, songKey, migrateCompanion } from "../lib/store.js";
import { onWant } from "../lib/handoff.js";
import { MASTERS, FORMATS, master, wav, encode, share as shareAudio, download as dlAudio, safeName } from "../lib/audio.js";

const $ = (id) => document.getElementById(id);
const KIND = { song: "song", preset: "preset" };
const ERR = {
  notfune: "Not a song or preset file.", version: "Made by a newer firmware. Update the FM-1 first.", short: "The file is cut short.",
  damaged: "The file is damaged.", noengine: "A preset with no engine in it.", playing: "The FM-1 is playing. Stop it, then try again.",
  busy: "A file already waits for the FM-1 to stop.", garbled: "The data came over damaged. Try again.", refused: "The FM-1 refused the file.",
  toobig: "The file is too big for the FM-1.", noreply: "The FM-1 did not answer. Replug it and connect again.", device: "Unexpected answer from the FM-1.",
};
let con = null, slots = null, busy = false, showEmpty = false, pushTo = null;

function status(t, c = "") { $("status").textContent = t; $("status").className = c; }
const errText = (e) => (e.code === "wrongkind" ? `That file is a ${e.kind}. Use a ${e.kind} slot.` : ERR[e.code] || e.message);
const stamp = (d = new Date()) => `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, "0")}-${String(d.getDate()).padStart(2, "0")}`;

/* ---- the library: the site's store (lib/store.js): files, and the Companion's takes under their song ---- */
const libAll = () => files.all();
const libPut = (e) => files.add(e);
const libDel = (id) => files.del(id);
async function keep(data, origin) {   // a file into the library (checked first)
  const f = fileInfo(data);
  const file = fileName(f.kind, 0, f.name).replace(/^song0|^preset0/, f.kind);
  await libPut({ kind: f.kind, name: f.name || file, file, data, date: Date.now(), origin });
  return f;
}

/* ---- share and download ---- */
function download(name, data, type = "application/octet-stream") {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([data], { type })); a.download = safeName(name);
  document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
async function share(files) {   // [{name, data, type}]: the share menu, else downloads
  const fs = files.map((f) => new File([f.data], f.name, { type: f.type || "application/octet-stream" }));
  if (navigator.canShare && navigator.canShare({ files: fs })) {
    try { await navigator.share({ files: fs, title: "MUCKE FM", text: "From the MUCKE FM Archiv" }); status("Shared.", "ok"); return; }
    catch (e) { if (e.name === "AbortError") return; }
  }
  files.forEach((f) => download(f.name, f.data, f.type));
  status("This browser can't share files here: downloaded instead.", "ok");
}

async function drawLib() {
  const all = (await libAll()).sort((a, b) => b.date - a.date), tk = (await takes.list()).sort((a, b) => (b.date || 0) - (a.date || 0)), ul = $("lib");
  ul.textContent = "";
  const groups = new Map();   // a song's name: its setup files and its takes; presets on their own
  for (const e of all) { const k = e.kind === "song" ? "song:" + songKey(e.name) : "preset"; if (!groups.has(k)) groups.set(k, { name: e.kind === "song" ? e.name : "Presets", files: [], takes: [] }); groups.get(k).files.push(e); }
  for (const t of tk) { const k = "song:" + songKey(t.song); if (!groups.has(k)) groups.set(k, { name: t.song && t.song !== "—" ? t.song : "Takes without a song", files: [], takes: [] }); groups.get(k).takes.push(t); }
  for (const [k, g] of groups) {
    const h = document.createElement("li"); h.className = "group";
    h.innerHTML = `<span class="k">${k === "preset" ? "presets" : "song"}</span><span class="name"><b></b><small></small></span>`;
    h.querySelector("b").textContent = g.name;
    h.querySelector("small").textContent = k === "preset" ? `${g.files.length} preset${g.files.length === 1 ? "" : "s"}` : `${g.files.length} setup file${g.files.length === 1 ? "" : "s"} · ${g.takes.length} take${g.takes.length === 1 ? "" : "s"}`;
    ul.append(h);
    g.files.forEach((e) => ul.append(fileRow(e)));
    g.takes.forEach((t) => ul.append(takeRow(t)));
  }
  $("libcount").textContent = all.length + tk.length ? `${all.length} files · ${tk.length} takes` : "empty";
  $("shareall").disabled = $("dlall").disabled = !all.length;
}
function fileRow(e) {
  const li = document.createElement("li");
  const k = document.createElement("span"); k.className = "k"; k.textContent = e.kind === "song" ? "setup" : "preset";
  const nm = document.createElement("span"); nm.className = "name"; nm.textContent = e.name;
  const sm = document.createElement("small"); sm.textContent = `${e.file} · ${new Date(e.date).toLocaleString()} · ${e.origin}`; nm.append(sm);
  const acts = document.createElement("span"); acts.className = "acts";
  const b = (t, f, hot) => { const x = document.createElement("button"); x.textContent = t; if (hot) x.className = "hot"; x.onclick = f; acts.append(x); return x; };
  b("Share", () => share([{ name: e.file, data: e.data }]), true);
  b("Download", () => download(e.file, e.data));
  if (con && slots) {
    const sel = document.createElement("select");
    for (let n = 1; n <= SLOTS[e.kind]; n++) { const o = document.createElement("option"); o.value = n; o.textContent = `${e.kind} ${n}${slots[e.kind][n - 1] !== null ? " · " + (slots[e.kind][n - 1] || "used") : " · empty"}`; sel.append(o); }
    { const free = slots[e.kind].indexOf(null); sel.value = String(free >= 0 ? free + 1 : 1); }   /* (the first empty slot) */
    acts.append(sel);
    b("→ FM-1", () => toSlot(e, +sel.value, li));
  }
  b("Delete", async () => { if (confirm(`Delete “${e.name}” from this device?`)) { await libDel(e.id); drawLib(); } });
  li.append(k, nm, acts);
  return li;
}
function takeRow(t) {   // a recording from the Companion: its master, a format, share
  const li = document.createElement("li"), secs = t.frames / t.sr;
  const k = document.createElement("span"); k.className = "k"; k.textContent = "take";
  const nm = document.createElement("span"); nm.className = "name"; nm.textContent = t.name;
  const sm = document.createElement("small"); sm.textContent = `${Math.floor(secs / 60)}:${String(Math.floor(secs % 60)).padStart(2, "0")} · master ${t.m || "Club"} · ${t.f || "MP3 320"}`; nm.append(sm);
  const acts = document.createElement("span"); acts.className = "acts";
  const au = document.createElement("audio"); au.controls = true; au.preload = "none"; au.style.width = "100%";
  const fsel = document.createElement("select"); Object.keys(FORMATS).forEach((f) => { const o = document.createElement("option"); o.value = o.textContent = f; fsel.append(o); }); fsel.value = t.f || "MP3 320";
  fsel.onchange = () => { t.f = fsel.value; takes.patch(t.id, { f: t.f }); };
  let full = null; const pcm = async () => full || (full = await takes.get(t.id));   // (the audio: loaded when wanted)
  const out = async () => { status(`Mastering ${t.m || "Club"}…`); const b = await master(await pcm(), t.m || "Club", t.ref); status(`Encoding ${fsel.value}…`); const e = await encode(b, fsel.value); status(""); return { name: `${t.name} (${t.m || "Club"}).${e.ext}`, blob: e.blob, b }; };
  const b = (txt, f, hot) => { const x = document.createElement("button"); x.textContent = txt; if (hot) x.className = "hot"; x.onclick = f; acts.append(x); return x; };
  b("Listen", async () => { try { status(`Mastering ${t.m || "Club"}…`); const bb = await master(await pcm(), t.m || "Club", t.ref); if (au.src) URL.revokeObjectURL(au.src); au.src = URL.createObjectURL(wav(bb)); status(""); au.play().catch(() => {}); } catch (e) { status(e.message, "bad"); } });
  acts.append(fsel);
  b("Share", async () => { let o; try { o = await out(); } catch (e) { status(e.message, "bad"); return; } const r = await shareAudio(o.name, o.blob); status(r === 1 ? "Shared." : r === 0 ? "Downloaded (this browser can't share files here)." : "", "ok"); }, true);
  b("Download", async () => { let o; try { o = await out(); } catch (e) { status(e.message, "bad"); return; } dlAudio(o.name, o.blob); status(`${o.name} downloaded.`, "ok"); });
  b("Delete", async () => { if (confirm(`Delete the take “${t.name}”?`)) { await takes.del(t.id); drawLib(); } });
  li.append(k, nm, acts, au);
  return li;
}
async function libZip() {
  const all = await libAll();
  const seen = {};
  return all.map((e) => { let n = `${e.kind}s/${e.file}`; while (seen[n]) n = n.replace(/(\.\w+)$/, "-2$1"); seen[n] = 1; return { name: n, data: e.data }; });
}
$("shareall").onclick = async () => share([{ name: `muckefm-archiv-${stamp()}.zip`, data: zip(await libZip()), type: "application/zip" }]);
$("dlall").onclick = async () => download(`muckefm-archiv-${stamp()}.zip`, zip(await libZip()), "application/zip");
async function addFiles(list) {
  let n = 0;
  for (const f of list) {
    if (f.size > 65536) { status(`${f.name}: too big for an FM-1 file (songs and presets are a few KB)`, "bad"); continue; }
    try { await keep(new Uint8Array(await f.arrayBuffer()), "added"); n++; } catch (e) { status(`${f.name}: ${errText(e)}`, "bad"); }
  }
  if (n) status(`${n} file${n === 1 ? "" : "s"} kept on this device.`, "ok");
  migrateCompanion().catch(() => {}).then(drawLib);
}
$("import").onclick = () => { $("files").value = ""; $("files").click(); };
$("files").onchange = () => addFiles([...$("files").files]);
$("demos").onclick = async () => {
  let n = 0;
  for (const f of ["licht.krs", "rost.krs", "brecher.krs", "spirale.krs", "mucke-hard.krs", "mucke-techno.krs", "mucke-acid.krs", "vier-muetter.krs", "keller.krs", "rauch.krs"]) {
    try { const r = await fetch(`../demo-set/${f}`); if (r.ok) { await keep(new Uint8Array(await r.arrayBuffer()), "demo set"); n++; } } catch (_) {}
  }
  status(n ? `${n} demo set${n === 1 ? "" : "s"} kept on this device.` : "No demo sets found.", n ? "ok" : "bad"); migrateCompanion().catch(() => {}).then(drawLib);
};
const zone = $("zone");
zone.ondragover = (e) => { e.preventDefault(); zone.classList.add("on"); };
zone.ondragleave = () => zone.classList.remove("on");
zone.ondrop = (e) => { e.preventDefault(); zone.classList.remove("on"); addFiles([...e.dataTransfer.files]); };

/* ---- the FM-1 ---- */
async function run(f) {
  if (busy || !con) return;
  busy = true; enable();
  try { await f(); } catch (e) { if (e.code === "lost") { disconnected(); status("Disconnected. Connect again.", "bad"); } else status(errText(e), "bad"); }
  busy = false; enable();
}
function enable() {
  document.querySelectorAll("ol button, ul.lib button").forEach((b) => { if (/FM-1/.test(b.textContent)) b.disabled = busy; });
  document.querySelectorAll("ol button").forEach((b) => { b.disabled = busy; });
  $("backup").disabled = busy || !con || !slots || ![...slots.song, ...slots.preset].some((s) => s !== null);
  $("connect").disabled = busy;
}
function progress(li) { return (v) => { li.classList.add("busy"); li.querySelector(".name").dataset.pct = Math.round(v * 100) + "%"; }; }
const done = (li) => li && li.classList.remove("busy");
function draw() {
  for (const kind of ["song", "preset"]) {
    const ol = $(kind), list = slots[kind];
    ol.textContent = "";
    list.forEach((name, i) => {
      const n = i + 1, empty = name === null;
      if (kind === "preset" && empty && !showEmpty) return;
      const li = document.createElement("li"); li.className = empty ? "empty" : "";
      const num = document.createElement("span"); num.className = "n"; num.textContent = n;
      const nm = document.createElement("span"); nm.className = "name"; nm.textContent = empty ? "(empty)" : name || "(no name)";
      const acts = document.createElement("span"); acts.className = "acts";
      if (!empty) { const d = document.createElement("button"); d.textContent = "Pull"; d.className = "hot"; d.onclick = () => run(() => doPull(kind, n, li)); acts.append(d); }
      const u = document.createElement("button"); u.textContent = empty ? "Load file" : "Replace from file";
      u.onclick = () => { if (!busy) { pushTo = { kind, n, li }; $("file").value = ""; $("file").click(); } };
      acts.append(u);
      li.append(num, nm, acts);
      li.ondragover = (ev) => { ev.preventDefault(); li.classList.add("drop"); };
      li.ondragleave = () => li.classList.remove("drop");
      li.ondrop = (ev) => { ev.preventDefault(); li.classList.remove("drop"); const f = ev.dataTransfer.files[0]; if (f) loadFile(f, { kind, n, li }); };
      ol.append(li);
    });
    $(kind + "count").textContent = `${list.filter((s) => s !== null).length} / ${SLOTS[kind]}`;
  }
  $("allpresets").hidden = !slots.preset.some((s) => s === null);
  $("allpresets").textContent = showEmpty ? "Hide empty slots" : "Show empty slots";
  $("songs").hidden = $("presets").hidden = false;
  enable(); migrateCompanion().catch(() => {}).then(drawLib);
}
async function refresh() { slots = await listSlots(con); draw(); }
async function doPull(kind, n, li) {
  status(`Reading ${kind} ${n}…`);
  try { const f = await pull(con, kind, n, progress(li)); await keep(f.data, `FM-1 ${kind} ${n}`); status(`${f.name || kind + " " + n} kept on this device.`, "ok"); drawLib(); }
  finally { done(li); }
}
async function pushData(data, to) {
  let f;
  try { f = fileInfo(data); } catch (e) { status(errText(e), "bad"); return; }
  if (f.kind !== to.kind) { status(errText({ code: "wrongkind", kind: f.kind }), "bad"); return; }
  const old = slots[to.kind][to.n - 1];
  if (old !== null && !confirm(`Replace ${to.kind} ${to.n}${old ? ` (${old})` : ""} on the FM-1? It can't be undone.`)) return;
  await run(async () => {
    status(`Writing ${to.kind} ${to.n}…`);
    try { const res = await push(con, to.kind, to.n, f.data, to.li ? progress(to.li) : () => {}); await refresh();
      status(res.queued ? `${f.name || "The file"} waits for ${to.kind} ${to.n}: written when the FM-1 stops.` : `${f.name || "The file"} is in ${to.kind} ${to.n}.`, "ok"); }
    finally { done(to.li); }
  });
}
async function loadFile(file, to) { if (!busy && con) pushData(new Uint8Array(await file.arrayBuffer()), to); }
function toSlot(e, n, li) { if (con) pushData(e.data, { kind: e.kind, n, li }); }
$("file").onchange = () => { const f = $("file").files[0]; if (f && pushTo) loadFile(f, pushTo); };
$("backup").onclick = () => run(async () => {
  const files = [];
  for (const kind of ["song", "preset"])
    for (let n = 1; n <= SLOTS[kind]; n++) {
      if (slots[kind][n - 1] === null) continue;
      status(`Reading ${kind} ${n}…`);
      const f = await pull(con, kind, n);
      await keep(f.data, `FM-1 ${kind} ${n} (backup)`);
      files.push({ name: `${kind}s/${String(n).padStart(2, "0")}-${fileName(kind, n, f.name)}`, data: f.data });
    }
  if (!files.length) { status("Nothing to back up."); return; }
  const name = `muckefm-fm1-${stamp()}.zip`;
  download(name, zip(files), "application/zip");
  status(`${files.length} files kept on this device, and ${name} downloaded.`, "ok"); migrateCompanion().catch(() => {}).then(drawLib);
});
$("allpresets").onclick = () => { showEmpty = !showEmpty; draw(); };
// (MuckeFM) the FM-1's firmware (the console's ver: "ver 0.0.3 Alpha muckefm=0.1.0-2026.12.13-abc1234") against the website's
// version.json: another build there, an update offered (the installer)
async function checkUpdate() {
  try {
    const r = await con.ask("ver"), have = (/muckefm=(\S+)/.exec(r) || [])[1] || "";
    const j = await (await fetch("../version.json", { cache: "no-store" })).json(), latest = j.build || "";
    const box = $("update");
    if (!latest) return;
    const link = (txt) => { const a = document.createElement("a"); a.href = "../install/"; a.textContent = txt; return a; };   // (the device's and the site's words: as text only)
    if (!have) box.replaceChildren(`This FM-1 runs an older or other firmware${/^ver /.test(r) ? ` (${r.slice(4, 64)})` : ""}. `, link(`Install MUCKE FM ${latest}`));
    else if (have !== latest) box.replaceChildren(`Update available: ${latest} (this FM-1: ${have}). Back up all first, then `, link("to the installer"), ".");
    else { box.textContent = `Firmware up to date (${have}).`; box.className = "uptodate"; }
    box.hidden = false;
    try {   // (the instruments: their versions against the website's)
      const ins = await instrumentStatus(con), line = document.createElement("div"), bad = ins.some((x) => x.status !== "ok");
      line.append(instrumentLine(ins) + " ");
      if (bad) { const a = document.createElement("a"); a.href = "../install/#s3"; a.textContent = "Install them (step 2)"; line.append(a); box.className = ""; }
      box.append(line);
    } catch (_) {}
  } catch (_) {}
}
function disconnected() { con = null; slots = null; $("update").hidden = true; $("update").className = ""; $("found").textContent = "Not connected"; $("songs").hidden = $("presets").hidden = true; enable(); drawLib(); }
$("connect").onclick = async () => {
  if (busy) return;
  if (con) { await con.close(); disconnected(); }
  let port;
  try { port = await pickPort(); } catch (_) { status("No port chosen.", "bad"); return; }
  $("found").textContent = "Connecting…"; status(""); busy = true; enable();
  try {
    con = new PlugConsole(port); await con.open(); slots = await listSlots(con);
    $("found").innerHTML = '<span class="dev">FM-1</span> connected'; busy = false; draw();
    checkUpdate();
  } catch (e) { if (con) await con.close(); disconnected(); status(e.code === "noreply" ? "That port is not the FM-1. Connect again and pick the FM-1." : errText(e), "bad"); }
  busy = false; enable();
};
if (navigator.serial) navigator.serial.addEventListener("disconnect", (ev) => { if (con && ev.target === con.port) { disconnected(); status("Disconnected. Connect again.", "bad"); } });
if (navigator.usb) navigator.usb.addEventListener("disconnect", (ev) => { if (con && con.port.device === ev.device) { disconnected(); status("Disconnected.", "bad"); } });
if (preferUsb()) {   // (Android: the chooser lists the FM-1 small at the top; its Connect stays grey until it is tapped)
  const h = document.createElement("p"); h.className = "pickhint";
  h.textContent = "Android: a list opens at the top – tap “MuckeFM” in it, then “Verbinden / Connect”.";
  $("connect").parentNode.after(h);
}
if ((!navigator.serial && !navigator.usb) || !window.isSecureContext) { $("noserial").hidden = false; $("s1").hidden = true; }
if (navigator.storage && navigator.storage.persist) navigator.storage.persist().catch(() => {});   // (ask the browser not to clear it on its own)
migrateCompanion().catch(() => {}).then(drawLib);

// (the installer in another tab wants the FM-1: let go)
onWant(async () => { if (!con) return; try { await con.close(); } catch (_) {} disconnected(); status("The installer has the FM-1 now. Connect again here afterwards.", "ok"); });
