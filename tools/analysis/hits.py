#!/usr/bin/env python3
"""Measure one-shot drum hits: peak, time to -20/-40 dB, pitch at 5/30/120 ms (autocorrelation), spectral centroid.
   hits.py FILE... (anything ffmpeg reads)  -> a table on stdout"""
import subprocess, sys, numpy as np
FS = 44100
def load(f):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-ar", str(FS), "-f", "f32le", "-"], capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(np.float64)
def lowpass(x, fc=700.0, n=3):
    a = 1 - np.exp(-2 * np.pi * fc / FS); y = x.copy()
    for _ in range(n):
        z = np.empty_like(y); acc = 0.0
        for i, v in enumerate(y): acc += a * (v - acc); z[i] = acc
        y = z
    return y
def pitch(x, t, win=0.012):
    """the fundamental around time t: rising zero crossings of the low-passed signal in a short window (fast sweeps)"""
    a = int(max(0.0, t - win / 2) * FS); s = x[a:a + int(win * FS)]
    if len(s) < 64 or np.max(np.abs(s)) < 1e-4: return float("nan")
    s = s - s.mean(); z = np.where((s[:-1] < 0) & (s[1:] >= 0))[0]
    if len(z) < 2:                                   # under ~1 period in the window: widen it once
        return pitch(x, t, win * 3) if win < 0.03 else float("nan")
    zf = z + (-s[z] / (s[z + 1] - s[z]))             # interpolated crossings
    return (len(zf) - 1) * FS / (zf[-1] - zf[0])
def env_db(x):
    n = int(0.005 * FS); e = np.sqrt(np.convolve(x * x, np.ones(n) / n, "same")) + 1e-9
    return 20 * np.log10(e / e.max()), int(np.argmax(e))
print(f"{'file':40} {'len s':>6} {'-20dB ms':>8} {'-40dB ms':>8} {'f8ms':>6} {'f30ms':>6} {'f120ms':>6} {'centr Hz':>8}")
for f in sys.argv[1:]:
    x = load(f)
    if not len(x): continue
    xl = lowpass(x)
    d, pk = env_db(x)
    t20 = (np.argmax(d[pk:] < -20) / FS * 1000) if (d[pk:] < -20).any() else float("nan")
    t40 = (np.argmax(d[pk:] < -40) / FS * 1000) if (d[pk:] < -40).any() else float("nan")
    st = pk / FS
    sp = np.abs(np.fft.rfft(x[pk:pk + 8192] * np.hanning(len(x[pk:pk + 8192])))); fr = np.fft.rfftfreq(len(x[pk:pk + 8192]), 1 / FS)
    cen = float((sp * fr).sum() / (sp.sum() + 1e-12))
    print(f"{f.split('/')[-1][:40]:40} {len(x)/FS:6.2f} {t20:8.0f} {t40:8.0f} {pitch(xl, st+0.008):6.0f} {pitch(xl, st+0.03):6.0f} {pitch(xl, st+0.12):6.0f} {cen:8.0f}")
