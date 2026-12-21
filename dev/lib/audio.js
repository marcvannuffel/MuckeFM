// SPDX-License-Identifier: MPL-2.0
// MUCKE FM's master and export, in the browser: trim, EQ, glue, loudness to a target, a ceiling at -1 dBFS; WAV or MP3 (LAME,
// lame.min.js beside this file, LGPL: lame.sourceforge.net).
export const MASTERS = {
  Raw: null,
  Clear: { lufs: -14, low: 0, high: 0.5, thr: -20, ratio: 2 },
  Warm: { lufs: -12, low: 1.5, high: -1, thr: -18, ratio: 2.5 },
  Club: { lufs: -9, low: 1, high: 1.5, thr: -16, ratio: 3.5 },
};
export const FORMATS = { "MP3 320": { ext: "mp3", kbps: 320 }, "MP3 192": { ext: "mp3", kbps: 192 }, WAV: { ext: "wav" } };
export function toBuffer(take) {
  const n = take.pcm.length / 2, b = new AudioBuffer({ length: n, numberOfChannels: 2, sampleRate: take.sr });
  const l = b.getChannelData(0), r = b.getChannelData(1);
  for (let i = 0; i < n; i++) { l[i] = take.pcm[2 * i] / 32768; r[i] = take.pcm[2 * i + 1] / 32768; }
  return b;
}
export function trim(b) {   // silence off both ends (-54 dB), a short fade at the end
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
export async function loudness(b) {   // an estimate of integrated loudness (K-weighting by two filters, 400 ms blocks, gated)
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
export async function master(take, name) {
  const m = MASTERS[name], b = trim(toBuffer(take));
  if (!m) return b;
  const first = await render(b, m, 1), lufs = await loudness(first);
  const out = await render(b, m, Math.min(16, Math.pow(10, (m.lufs - lufs) / 20)));
  let pk = 0; for (let c = 0; c < 2; c++) for (const x of out.getChannelData(c)) pk = Math.max(pk, Math.abs(x));
  const ceil = Math.pow(10, -1 / 20); if (pk > ceil) for (let c = 0; c < 2; c++) { const d = out.getChannelData(c); for (let i = 0; i < d.length; i++) d[i] *= ceil / pk; }
  return out;
}
export function wav(b) {   // 16-bit PCM WAV
  const n = b.length, buf = new ArrayBuffer(44 + n * 4), v = new DataView(buf), L = b.getChannelData(0), R = b.getChannelData(1);
  const w = (o, s) => [...s].forEach((c, i) => v.setUint8(o + i, c.charCodeAt(0)));
  w(0, "RIFF"); v.setUint32(4, 36 + n * 4, true); w(8, "WAVE"); w(12, "fmt "); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 2, true);
  v.setUint32(24, b.sampleRate, true); v.setUint32(28, b.sampleRate * 4, true); v.setUint16(32, 4, true); v.setUint16(34, 16, true); w(36, "data"); v.setUint32(40, n * 4, true);
  for (let i = 0, o = 44; i < n; i++, o += 4) { v.setInt16(o, Math.max(-1, Math.min(1, L[i])) * 32767, true); v.setInt16(o + 2, Math.max(-1, Math.min(1, R[i])) * 32767, true); }
  return new Blob([buf], { type: "audio/wav" });
}
let lameP = null;
function lame() {   // lame.min.js as a plain script (it is not a module): window.lamejs
  if (!lameP) lameP = new Promise((ok, no) => {
    if (window.lamejs) return ok(window.lamejs);
    const s = document.createElement("script"); s.src = new URL("lame.min.js", import.meta.url).href;
    s.onload = () => ok(window.lamejs); s.onerror = () => { lameP = null; s.remove(); no(new Error("MP3 encoder not loaded (offline?) – try again")); }; document.head.append(s);
  });
  return lameP;
}
export async function mp3(b, kbps = 320, progress = () => {}) {
  const L = await lame(), enc = new L.Mp3Encoder(2, b.sampleRate, kbps), l = b.getChannelData(0), r = b.getChannelData(1);
  const out = [], BLK = 1152 * 40, li = new Int16Array(BLK), ri = new Int16Array(BLK);
  for (let i = 0; i < b.length; i += BLK) {
    const n = Math.min(BLK, b.length - i);
    for (let j = 0; j < n; j++) { li[j] = Math.max(-1, Math.min(1, l[i + j])) * 32767; ri[j] = Math.max(-1, Math.min(1, r[i + j])) * 32767; }
    const d = enc.encodeBuffer(li.subarray(0, n), ri.subarray(0, n)); if (d.length) out.push(new Uint8Array(d));
    progress(i / b.length);
    if ((i / BLK) % 8 === 7) await new Promise((z) => setTimeout(z, 0));   // (the page stays alive)
  }
  const e = enc.flush(); if (e.length) out.push(new Uint8Array(e));
  return new Blob(out, { type: "audio/mpeg" });
}
export async function encode(b, fmt, progress) {
  const f = FORMATS[fmt] || FORMATS["MP3 320"];
  return { blob: f.ext === "wav" ? wav(b) : await mp3(b, f.kbps, progress), ext: f.ext };
}
// a file name safe on every system: no path or reserved characters, no control or direction marks, not too long
export const safeName = (n) => String(n).replace(/[\\/:*?"<>|\p{Cc}\p{Cf}]/gu, "-").replace(/^[.\s]+/, "").slice(0, 120) || "muckefm";
export function download(name, blob) { name = safeName(name); const a = document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = name; document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 2000); }
export async function share(name, blob, text = "Fresh off the FM-1 🔊") {   // the share menu, else a download; 1 shared, 0 downloaded
  const f = new File([blob], safeName(name), { type: blob.type });
  if (navigator.canShare && navigator.canShare({ files: [f] })) { try { await navigator.share({ files: [f], title: "MUCKE FM", text }); return 1; } catch (e) { if (e.name === "AbortError") return -1; } }
  download(f.name, blob); return 0;
}
export function wave(cv, b) {
  const c = cv.getContext("2d"), W = cv.width = Math.max(1, cv.clientWidth * devicePixelRatio), H = cv.height = 80 * devicePixelRatio, L = b.getChannelData(0), step = Math.max(1, Math.floor(L.length / W));
  c.fillStyle = "#111"; c.fillRect(0, 0, W, H); c.fillStyle = "#c8ff00";
  for (let x = 0; x < W; x++) { let mx = 0; for (let i = x * step; i < (x + 1) * step && i < L.length; i += 4) mx = Math.max(mx, Math.abs(L[i])); const h = mx * H; c.fillRect(x, (H - h) / 2, 1, Math.max(1, h)); }
}
