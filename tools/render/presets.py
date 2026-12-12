#!/usr/bin/env python3
"""Render each factory preset of an engine as a short 8-step pattern (velocities and pitches per step, DFAM-style),
one after the other, into one WAV. Runs the renderer built by tools/render.sh (build/render/<name>).
   presets.py NAME OUT.wav [BPM]"""
import re, subprocess, sys, wave, os
name, out = sys.argv[1], sys.argv[2]; bpm = float(sys.argv[3]) if len(sys.argv) > 3 else 120
src = open(f"plugins/{name}/{name}.c").read(); pre = open(f"plugins/{name}/{name}_presets.h").read()
enums = {m.group(1): re.findall(r'"([^"]+)"', m.group(2)) for m in re.finditer(r'static const char \*const (\w+)\[\] = \{([^}]*)\}', src)}
lab = {m.group(1): m.group(2) for m in re.finditer(r'\{"(\w+)", KF_\w+, -?\d+, -?\d+, -?\d+, (\w+), ', src)}
step = 60000 / bpm / 2                     # eighth notes
pat = [(0, 127), (0, 70), (12, 110), (0, 60), (7, 127), (0, 80), (3, 100), (-5, 90)]
frames = []
for pname, body in re.findall(r'\{"([^"]+)", "([^"]+)"\}', pre):
    args = []
    for kv in body.split():
        k, v = kv.split("=", 1)
        if lab.get(k, "0") != "0" and lab[k] in enums: v = str(enums[lab[k]].index(v))
        elif v in ("On", "Off"): v = "1" if v == "On" else "0"
        args.append(f"{k}={v}")
    notes = ",".join(f"{int(i * step + r * 8 * step)}:{33 + d}:{vel}:{int(step / 2)}" for r in range(2) for i, (d, vel) in enumerate(pat))
    tmp = f"build/render/p_{len(frames)}.wav"
    subprocess.run([f"build/render/{name}", tmp, str(int(16 * step + 600)), notes] + args, check=True)
    with wave.open(tmp) as w: frames.append(w.readframes(w.getnframes()))
    print(pname)
with wave.open(out, "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100)
    for f in frames: w.writeframes(f + b"\0\0" * 8820)
