// SPDX-License-Identifier: MPL-2.0
// MUCKE FM's master and export, in the browser: trim, EQ, glue, loudness to a target as far as it stays clean, a limiter that looks ahead (samples to -1.6 dBFS, true peaks under about -0.5); WAV or MP3 (LAME,
// lame.min.js beside this file, LGPL: lame.sourceforge.net).
// lufs: the target; low, high: the shelves (dB); over, ratio: the glue, from so many dB over the take's own loudness; push: the most the limiter may take off
// the loud hits (dB). What would need more stays quieter: a take that is loud already is not squeezed until it breaks up
export const MASTERS = {
  Raw: null,
  Clear: { lufs: -14, low: 0, high: 0.5, over: -2, ratio: 1.5, push: 1.2 },
  Warm: { lufs: -12, low: 1.5, high: -1, over: -4, ratio: 2, push: 1.8 },
  Club: { lufs: -9, low: 0.5, high: 1.5, over: -4, ratio: 2, push: 2.5 },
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
async function tone(b, m) {
  const oc = new OfflineAudioContext(2, b.length, b.sampleRate), s = oc.createBufferSource(); s.buffer = b;
  const hp = oc.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 25; hp.Q.value = 0.7;
  const lo = oc.createBiquadFilter(); lo.type = "lowshelf"; lo.frequency.value = 110; lo.gain.value = m.low;
  const hi = oc.createBiquadFilter(); hi.type = "highshelf"; hi.frequency.value = 8000; hi.gain.value = m.high;
  s.connect(hp).connect(lo).connect(hi).connect(oc.destination); s.start();
  return oc.startRendering();
}
const dB = (x) => 20 * Math.log10(x + 1e-9), lin = (d) => Math.pow(10, d / 20);
// the glue: a slow compressor on both sides alike, in place, without delay. It hears the take without its lowest octaves, so the kick does not pump the rest
export function glue(L, R, sr, thr, ratio) {
  const N = 32, hp = Math.exp(-2 * Math.PI * 120 / sr), at = 1 - Math.exp(-N / (0.02 * sr)), re = 1 - Math.exp(-N / (0.25 * sr)), av = 1 - Math.exp(-N / (0.03 * sr)), knee = 6;
  let xl = 0, xr = 0, yl = 0, yr = 0, p = 0, gr = 0, g0 = 1;
  for (let i = 0; i < L.length; i += N) {
    const e = Math.min(L.length, i + N); let s = 0;
    for (let k = i; k < e; k++) { yl = hp * (yl + L[k] - xl); xl = L[k]; yr = hp * (yr + R[k] - xr); xr = R[k]; s += yl * yl + yr * yr; }
    p += av * (s / (e - i) - p);
    const o = 10 * Math.log10(p + 1e-12) - thr, w = o <= -knee / 2 ? 0 : o >= knee / 2 ? o : (o + knee / 2) ** 2 / (2 * knee), want = w * (1 - 1 / ratio);
    gr += (want > gr ? at : re) * (want - gr);
    const g1 = lin(-gr), d = (g1 - g0) / (e - i);
    for (let k = i; k < e; k++) { g0 += d; L[k] *= g0; R[k] *= g0; }
    g0 = g1;
  }
}
// a sample's true peak, near enough: itself and three places on the curve to the next one
function peaks(L, R) {
  const n = L.length, P = new Float32Array(n);
  for (const x of [L, R]) for (let i = 0; i < n; i++) {
    const a = i ? x[i - 1] : 0, b = x[i], c = i + 1 < n ? x[i + 1] : 0, d = i + 2 < n ? x[i + 2] : 0; let m = Math.abs(b);
    for (const f of [0.25, 0.5, 0.75]) { const v = Math.abs(b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)))); if (v > m) m = v; }
    if (m > P[i]) P[i] = m;
  }
  return P;
}
// the limiter: it sees a peak 8 ms before it comes, holds 25 ms (longer than a bass note's swing: no buzz on kick and bass), lets go over 150 ms.
// Nothing comes out over the ceiling, and nothing is moved in time
export function limit(L, R, sr, gain, ceil) {
  const n = L.length, A = Math.max(1, Math.round(0.008 * sr)), H = Math.round(0.025 * sr), re = 1 - Math.exp(-1 / (0.15 * sr)), P = peaks(L, R), G = new Float32Array(n), q = new Int32Array(n);
  let h = 0, t = 0, k = 0, e = 1;
  for (let i = 0; i < n; i++) {   // the lowest gain asked for from H before to A after
    for (; k < n && k <= i + A; k++) { while (t > h && P[q[t - 1]] <= P[k]) t--; q[t++] = k; }
    while (q[h] < i - H) h++;
    const need = Math.min(1, ceil / (P[q[h]] * gain + 1e-9)); e = need < e ? need : e + re * (need - e); G[i] = e;
  }
  let s = A; const hist = new Float32Array(A).fill(1);   // eased in over those 8 ms
  for (let i = 0; i < n; i++) { const o = i % A; s += G[i] - hist[o]; hist[o] = G[i]; const g = gain * Math.min(s / A, 1); L[i] *= g; R[i] *= g; }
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
  const x = await tone(b, m), sr = b.sampleRate, ceil = lin(-1.6), n = b.length;
  glue(x.getChannelData(0), x.getChannelData(1), sr, (await loudness(x)) + m.over, m.ratio);
  const L = x.getChannelData(0), R = x.getChannelData(1), W = Math.floor(sr * 0.05), hits = [];
  for (let i = 0; i < n; i += W) { let p = 0; for (let k = i; k < Math.min(n, i + W); k++) p = Math.max(p, Math.abs(L[k]), Math.abs(R[k])); hits.push(p); }
  hits.sort((a, c) => a - c);
  const most = dB(ceil) + m.push - dB(hits[Math.floor(hits.length * 0.98)]);   // (how far it may go up before the limiter takes more than push off the loud hits)
  let g = Math.min(m.lufs - (await loudness(x)), most, 24), out;
  for (let k = 0; k < 2; k++) {
    out = new AudioBuffer({ length: n, numberOfChannels: 2, sampleRate: sr });
    out.getChannelData(0).set(L); out.getChannelData(1).set(R);
    limit(out.getChannelData(0), out.getChannelData(1), sr, lin(g), ceil);
    const d = m.lufs - (await loudness(out)); if (k || d < 0.3 || g >= most) break;   // (the limiter took some of it: once more, if there is room)
    g = Math.min(g + d, most);
  }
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
