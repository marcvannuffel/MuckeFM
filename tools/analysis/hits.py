#!/usr/bin/env python3
"""Measure one-shot drum hits: peak, time to -20/-40 dB, pitch at 5/30/120 ms (autocorrelation), spectral centroid.
   hits.py FILE... (anything ffmpeg reads)  -> a table on stdout"""
import subprocess, sys, numpy as np
FS = 44100
def load(f):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-ar", str(FS), "-f", "f32le", "-"], capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(np.float64)
def pitch(x, t, win=0.04):
    a = int(t * FS); s = x[a:a + int(win * FS)]
    if len(s) < 256 or np.max(np.abs(s)) < 1e-4: return float("nan")
    s = s - s.mean(); c = np.correlate(s, s, "full")[len(s) - 1:]
    hi = int(FS / 25)
    neg = np.where(c[1:hi] < 0)[0]                 # past the first zero crossing of the autocorrelation
    if not len(neg): return float("nan")
    lo = neg[0] + 1
    k = lo + int(np.argmax(c[lo:hi]))
    if k + 1 < len(c) and k > 0:                   # parabolic interpolation of the peak
        a, b, d = c[k - 1], c[k], c[k + 1]; k = k + 0.5 * (a - d) / (a - 2 * b + d + 1e-12)
    return FS / k
def env_db(x):
    n = int(0.005 * FS); e = np.sqrt(np.convolve(x * x, np.ones(n) / n, "same")) + 1e-9
    return 20 * np.log10(e / e.max()), int(np.argmax(e))
print(f"{'file':40} {'len s':>6} {'-20dB ms':>8} {'-40dB ms':>8} {'f5ms':>6} {'f30ms':>6} {'f120ms':>6} {'centr Hz':>8}")
for f in sys.argv[1:]:
    x = load(f)
    if not len(x): continue
    d, pk = env_db(x)
    t20 = (np.argmax(d[pk:] < -20) / FS * 1000) if (d[pk:] < -20).any() else float("nan")
    t40 = (np.argmax(d[pk:] < -40) / FS * 1000) if (d[pk:] < -40).any() else float("nan")
    st = pk / FS
    sp = np.abs(np.fft.rfft(x[pk:pk + 8192] * np.hanning(len(x[pk:pk + 8192])))); fr = np.fft.rfftfreq(len(x[pk:pk + 8192]), 1 / FS)
    cen = float((sp * fr).sum() / (sp.sum() + 1e-12))
    print(f"{f.split('/')[-1][:40]:40} {len(x)/FS:6.2f} {t20:8.0f} {t40:8.0f} {pitch(x, st+0.005):6.0f} {pitch(x, st+0.03):6.0f} {pitch(x, st+0.12):6.0f} {cen:8.0f}")
