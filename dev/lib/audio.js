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
function peak(x, i, n) {
  const a = i ? x[i - 1] : 0, b = x[i], c = i + 1 < n ? x[i + 1] : 0, d = i + 2 < n ? x[i + 2] : 0; let m = Math.abs(b);
  for (let f = 0.25; f < 1; f += 0.25) { const v = Math.abs(b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)))); if (v > m) m = v; }
  return m;
}
// the limiter: it sees a peak 8 ms before it comes, holds 25 ms (longer than a bass note's swing: no buzz on kick and bass), lets go over 150 ms.
// Nothing comes out over the ceiling, and nothing is moved in time
export function limit(L, R, sr, gain, ceil) {
  const n = L.length, A = Math.max(1, Math.round(0.008 * sr)), H = Math.round(0.025 * sr), re = 1 - Math.exp(-1 / (0.15 * sr)), M = 8191, P = new Float32Array(M + 1), q = new Int32Array(M + 1);   // (rings: a take of 20 minutes needs no more room than a short one)
  let h = 0, t = 0, k = 0, e = 1, s = A; const hist = new Float32Array(A).fill(1);
  for (let i = 0; i < n; i++) {   // the lowest gain asked for from H before to A after; eased in over those 8 ms
    for (; k < n && k <= i + A; k++) { const p = P[k & M] = Math.max(peak(L, k, n), peak(R, k, n)); while (t > h && P[q[(t - 1) & M] & M] <= p) t--; q[t++ & M] = k; }
    while (q[h & M] < i - H) h++;
    const need = Math.min(1, ceil / (P[q[h & M] & M] * gain + 1e-9)), o = i % A; e = need < e ? need : e + re * (need - e);
    if (!i) { hist.fill(e = need); s = A * hist[0]; }   // (a take may begin with a hit)
    s += e - hist[o]; hist[o] = e;
    const g = gain * Math.min(s / A, 1); L[i] *= g; R[i] *= g;
  }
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
// ---- Match: towards a song you like. Only what is measured of it is used (its tone, loudness, density, width), nothing of its sound
export const MODES = [...Object.keys(MASTERS), "Match"];
const BANDS = Array.from({ length: 29 }, (_, i) => 25 * Math.pow(2, i / 3));   // thirds of an octave, 25 Hz .. 16 kHz
function fft(re, im) {   // in place, a power of two
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { let x = re[i]; re[i] = re[j]; re[j] = x; x = im[i]; im[i] = im[j]; im[j] = x; } }
  for (let len = 2; len <= n; len <<= 1) {
    const h = len >> 1, wr = Math.cos(-2 * Math.PI / len), wi = Math.sin(-2 * Math.PI / len);
    for (let i = 0; i < n; i += len) {
      let r = 1, m = 0;
      for (let k = i; k < i + h; k++) { const a = re[k + h] * r - im[k + h] * m, c = re[k + h] * m + im[k + h] * r; re[k + h] = re[k] - a; im[k + h] = im[k] - c; re[k] += a; im[k] += c; const z = r * wr - m * wi; m = r * wi + m * wr; r = z; }
    }
  }
}
function loudHit(L, R, sr) {   // the peaks of 50 ms each: how high the loud ones go (dB; one in fifty is higher)
  const W = Math.floor(sr * 0.05), hits = [];
  for (let i = 0; i < L.length; i += W) { let p = 0; for (let k = i, e = Math.min(L.length, i + W); k < e; k++) p = Math.max(p, Math.abs(L[k]), Math.abs(R[k])); hits.push(p); }
  hits.sort((a, c) => a - c); return dB(hits[Math.floor(hits.length * 0.98)] || 0);
}
export async function measure(b) {   // over the song's louder half, as it is the loud part that has to stand beside the other
  const N = 4096, sr = b.sampleRate, L = b.getChannelData(0), R = b.getChannelData(b.numberOfChannels > 1 ? 1 : 0), at = [];
  for (let i = 0; i + N <= L.length; i += N) { let s = 0; for (let k = i; k < i + N; k++) s += L[k] * L[k] + R[k] * R[k]; at.push([i, s]); }
  const mean = at.reduce((p, x) => p + x[1], 0) / Math.max(1, at.length), use = at.filter((x) => x[1] >= mean), step = Math.max(1, Math.floor(use.length / 1500));
  const re = new Float64Array(N), im = new Float64Array(N), tone = new Float64Array(BANDS.length); let mid = 0, side = 0;
  for (let u = 0; u < use.length; u += step) {
    const i = use[u][0];
    for (let k = 0; k < N; k++) { const w = 0.5 - 0.5 * Math.cos(2 * Math.PI * k / N); re[k] = w * (L[i + k] + R[i + k]) / 2; im[k] = w * (L[i + k] - R[i + k]) / 2; }   // (middle and sides in one go)
    fft(re, im);
    for (let k = 1, f; k < N / 2; k++) {
      f = k * sr / N; const a = re[k], c = im[k], d = re[N - k], e = im[N - k], pm = ((a + d) ** 2 + (c - e) ** 2) / 4, ps = ((c + e) ** 2 + (d - a) ** 2) / 4;
      if (f > 200) { mid += pm; side += ps; }
      const q = Math.round(3 * Math.log2(f / 25)); if (q >= 0 && q < BANDS.length) tone[q] += pm + ps;
    }
  }
  const lufs = await loudness(b);
  return { v: 1, lufs, dense: loudHit(L, R, sr) - lufs, wide: Math.sqrt(side / (mid + 1e-12)), tone: Array.from(tone, (x) => +(10 * Math.log10(x + 1e-12)).toFixed(2)) };
}
export async function reference(file) {   // a song from this device: read, measured, let go
  let b; try { b = await new OfflineAudioContext(2, 1, 44100).decodeAudioData(await file.arrayBuffer()); } catch { throw new Error("This browser cannot read that file: try an MP3 or WAV."); }
  if (b.duration < 5) throw new Error("Too short: a whole song works best.");
  const m = await measure(b); if (m.lufs < -50) throw new Error("There is no sound in that file.");
  return { ...m, name: file.name.replace(/\.\w+$/, "").slice(0, 60) };
}
const between = (x, a, b) => Math.min(b, Math.max(a, x));
export function curve(own, ref) {   // how far each band goes towards the other song (dB): seven tenths of the way, 6 dB at most, eased
  let d = own.tone.map((x, i) => ref.tone[i] - x); const core = d.slice(6, 25), mean = core.reduce((p, x) => p + x, 0) / core.length, top = Math.max(...own.tone);
  for (let k = 0; k < 2; k++) d = d.map((x, i) => (d[Math.max(0, i - 1)] + 2 * x + d[Math.min(d.length - 1, i + 1)]) / 4);
  return d.map((x, i) => between(0.7 * (x - mean), -6, own.tone[i] < top - 45 ? 1 : i < 3 ? 2 : i > 26 ? 4 : 6));   // (next to nothing there, the very low, the very high: hardly lifted)
}
function filter(c, sr) {   // that curve as a filter without delay and without an echo before the hit (minimum phase)
  const N = 8192, re = new Float64Array(N), im = new Float64Array(N);
  for (let k = 0; k <= N / 2; k++) { const p = between(3 * Math.log2(Math.max(1, k * sr / N) / 25), 0, c.length - 1), i = Math.min(c.length - 2, Math.floor(p)); re[k] = re[(N - k) % N] = (c[i] + (p - i) * (c[i + 1] - c[i])) * Math.LN10 / 20; }
  fft(re, im);
  for (let k = 0; k < N; k++) { re[k] = (k === 0 || k === N / 2 ? 1 : k < N / 2 ? 2 : 0) * re[k] / N; im[k] = 0; }
  fft(re, im);
  for (let k = 0; k < N; k++) { const e = Math.exp(re[k]), a = im[k]; re[k] = e * Math.cos(a); im[k] = -e * Math.sin(a); }   // (turned back by the same transform: conjugated)
  fft(re, im);
  const h = new Float32Array(N / 2); for (let k = 0; k < h.length; k++) h[k] = re[k] / N * (k < h.length / 2 ? 1 : 0.5 + 0.5 * Math.cos(2 * Math.PI * (k / h.length - 0.5)));
  return h;
}
async function towards(b, own, ref) {   // the tone, then the width (over 150 Hz: the bass stays in the middle)
  const sr = b.sampleRate, oc = new OfflineAudioContext(2, b.length, sr), s = oc.createBufferSource(), cv = oc.createConvolver(), h = filter(curve(own, ref), sr), ir = new AudioBuffer({ length: h.length, numberOfChannels: 2, sampleRate: sr });
  ir.getChannelData(0).set(h); ir.getChannelData(1).set(h); cv.normalize = false; cv.buffer = ir; s.buffer = b;
  const hp = oc.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 25; hp.Q.value = 0.7;
  s.connect(hp).connect(cv).connect(oc.destination); s.start();
  const x = await oc.startRendering(), g = own.wide < 0.02 ? 1 : between(1 + 0.7 * (ref.wide / own.wide - 1), 0.75, 1.35);
  if (Math.abs(g - 1) > 0.02) {
    const L = x.getChannelData(0), R = x.getChannelData(1), a = Math.exp(-2 * Math.PI * 150 / sr); let y = 0, p = 0;
    for (let i = 0; i < L.length; i++) { const q = (L[i] - R[i]) / 2; y = a * (y + q - p); p = q; L[i] += (g - 1) * y; R[i] -= (g - 1) * y; }
  }
  return x;
}
export async function master(take, name, ref) {   // ref: for Match, what reference() measured
  const b = trim(toBuffer(take)); let m = MASTERS[name], x;
  if (name === "Match") {
    if (!ref) throw new Error("Match needs a song to go by.");
    const own = await measure(b);
    m = { lufs: between(ref.lufs, -16, -8), over: -4, ratio: between(1.5 + 0.15 * (own.dense - ref.dense), 1.3, 2.5), push: 2.5 }; x = await towards(b, own, ref);
  } else if (!m) return b; else x = await tone(b, m);
  const sr = b.sampleRate, ceil = lin(-1.6), n = b.length, L = x.getChannelData(0), R = x.getChannelData(1);
  glue(L, R, sr, (await loudness(x)) + m.over, m.ratio);
  const most = dB(ceil) + m.push - loudHit(L, R, sr);   // (how far it may go up before the limiter takes more than push off the loud hits)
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
