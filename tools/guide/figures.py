#!/usr/bin/env python3
"""The guide's drawings (web/guide/index.html, between <!-- fig:NAME --> and <!-- /fig -->): how patterns, scenes and the song fit together, the way of
the sound, a pattern's own sound, a step's own values. Run in Docker:
  docker run --rm -v "$PWD:/w" -w /w python:3.12-slim python tools/guide/figures.py
Classes only (guide.css, .fig): f-i ink, f-o orange, f-n outline, f-s soft; text t, small s, d dim, w white, m middle, e end."""
import math, re
NAMES = ["1 Kiesel", "2 Stier", "3 Nebel", "4 Mops"]
def rect(x, y, w, h, c, r=4): return f'<rect class="{c}" x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{r}"/>'
def text(x, y, s, c="t"): return f'<text class="{c}" x="{x:g}" y="{y:g}">{s}</text>'
def line(d, c="f-l"): return f'<path class="{c}" d="{d}"/>'
def arrow(x, y, x2, y2):
    a = math.atan2(y2 - y, x2 - x); p = [(x2 - 6 * math.cos(a + s), y2 - 6 * math.sin(a + s)) for s in (.5, -.5)]
    return line(f"M{x:g} {y:g}L{x2:g} {y2:g}M{p[0][0]:.1f} {p[0][1]:.1f}L{x2:g} {y2:g}L{p[1][0]:.1f} {p[1][1]:.1f}")
def fig(h, body, label): return f'<figure class="fig"><svg viewBox="-1 0 342 {h}" role="img" aria-label="{label}">{"".join(body)}</svg></figure>'

def fits():
    S = [["A", None, "A", None], ["B", "A", "A", "A"]]; b = [text(0, 12, "patterns: each track has eight", "h")]
    for t in range(4):
        y = 22 + t * 25; b.append(text(0, y + 15, NAMES[t]))
        for p in range(8):
            L = "ABCDEFGH"[p]; one, two = S[0][t] == L, S[1][t] == L; x = 68 + p * 34
            b.append(rect(x, y, 30, 20, "f-i" if one else "f-o" if two else "f-n"))
            if one and two: b.append(line(f"M{x+30} {y+4}v12a4 4 0 0 1 -4 4h-22l22 -20a4 4 0 0 1 4 4z", "f-o"))
            b.append(text(x + 15, y + 14.5, L, "t m w" if one or two else "t m d"))
    y = 146; b.append(text(0, y, "scenes: which pattern each track plays now", "h"))
    for s in (0, 1):
        x = s * 174; b += [rect(x, y + 10, 166, 112, "f-n", 8), rect(x, y + 10, 166, 24, "f-o" if s else "f-i", 8), text(x + 83, y + 27, f"scene {s+1}", "t m w")]
        for t in range(4): b += [text(x + 12, y + 52 + t * 19, NAMES[t]), text(x + 154, y + 52 + t * 19, "pattern " + S[s][t] if S[s][t] else "rest", "t e" if S[s][t] else "t e d")]
    y = 296; b.append(text(0, y, "song: the scenes one after the other", "h")); w = 340 / 24
    b += [rect(0, y + 10, w * 8 - 2, 22, "f-i"), rect(w * 8, y + 10, w * 16, 22, "f-o"), text(w * 4, y + 25, "scene 1, 8 bars", "t m w"), text(w * 16, y + 25, "scene 2, 16 bars", "t m w")]
    for t in range(4):
        for k in range(24):
            q = S[k >= 8][t]; yy = y + 38 + t * 17
            if q: b.append(rect(k * w, yy, w - 2, 13, "f-o" if k >= 8 else "f-i", 2)); b.append(text(k * w + w / 2 - 1, yy + 10, q, "s m w"))
            else: b.append(line(f"M{k*w:.1f} {yy+6.5}h{w-2:.1f}", "f-s"))
    b += [text(0, y + 120, "bar 1", "s d"), text(w * 8, y + 120, "bar 9: B comes in, on the one", "s d")]
    return fig(y + 126, b, "Each track has eight patterns, A to H. Scene 1 plays A on Kiesel and Nebel, scene 2 plays B on Kiesel and A on the others. The song plays scene 1 for eight bars, then scene 2 for sixteen.")

def path():
    b = []; R = [("SEQ", "the pattern"), ("ARP", "arpeggiator, scale"), ("SEL EDIT", "the instrument"), ("FX", "FX 1, then FX 2"), ("HOME", "level, pan"), ("FX + white", "live fx"), ("GLO 4x", "MASTER: EQ, comp."), ("MASTER", "volume, limiter")]
    Y = [22, 64, 106, 164, 206, 276, 318, 360]
    b.append(text(0, 12, "each track for itself", "h"))
    for i, ((k, s), y) in enumerate(zip(R, Y)):
        b += [rect(0, y + 3, 68, 22, "f-k", 5), text(34, y + 18, k, "s m"), rect(78, y, 132, 28, "f-o" if i == 2 else "f-i" if i > 4 else "f-n", 7), text(144, y + 18.5, s, "t m w" if i == 2 or i > 4 else "t m")]
        if i: b.append(arrow(144, Y[i - 1] + 28, 144, y - 1))
    for y, k, s in ((92, "ENV", "one note's shape"), (128, "LFO", "moves by itself")):
        b += [rect(238, y, 34, 20, "f-k", 5), text(255, y + 14, k, "s m"), text(238, y + 32 if y > 100 else y - 5, s, "s d"), arrow(236, y + 10, 212, 116 if y < 100 else 124)]
    b += [arrow(210, 220, 236, 220), rect(238, 194, 102, 22, "f-n", 6), text(289, 209, "bus 1 reverb", "t m"), rect(238, 222, 102, 22, "f-n", 6), text(289, 237, "bus 2 delay", "t m"), text(214, 189, "sends", "s d"), line("M289 244V332H212"), arrow(222, 332, 212, 332)]
    b += [line("M0 256h230", "f-d"), text(0, 270, "all together", "h"), arrow(144, 388, 144, 404), text(144, 417, "out", "t m")]
    return fig(422, b, "The pattern goes through the arpeggiator to the instrument, which ENV and LFO shape, then through FX 1 and FX 2 to level and pan; from there the sends feed the reverb and the delay. Then, for all tracks together, live fx, the master's EQ and compressor, volume and limiter.")

def kick(x, y, w, a, c):
    n = 60; p = [f"{x + w*i/n:.1f} {y - a*math.exp(-i/n*(5 if a < 12 else 2.6))*math.sin(i/n*(26 if a < 12 else 17)*(1 - .35*i/n)):.1f}" for i in range(n + 1)]
    return line("M" + "L".join(p), c)
def own():
    b = [text(0, 12, "the kick's track in the song", "h")]; w = 340 / 12
    for s, (k, c, n) in enumerate((("A", "f-i", "the track's sound"), ("B", "f-o", "its own sound, 2"), ("A", "f-i", "the track's again"))):
        x = s * 4 * w; b += [rect(x, 22, w * 4 - 3, 24, c, 6), text(x + w * 2 - 1, 38.5, "pattern " + k, "t m w"), text(x + w * 2 - 1, 128, n, "s m")]
        for q in range(4): b += [kick(x + q * w, 84, w - 4, 26 if s == 1 else 9, "f-wo" if s == 1 else "f-w"), text(x + q * w, 62, str(s * 4 + q + 1), "s d")]
    b += [line(f"M{4*w-1.5:.1f} 50V116M{8*w-1.5:.1f} 50V116", "f-d"), text(4 * w + 2, 144, "changes on the one of bar 5", "s d")]
    return fig(150, b, "Bars 1 to 4 play pattern A with the track's thin kick, bars 5 to 8 pattern B with its own fat kick, bars 9 to 12 A again, thin.")

def step():
    b = [text(0, 12, "hold step 7, turn: only step 7", "h")]; w = 340 / 16; H = [30, 0, 22, 0, 30, 0, 46, 0, 30, 0, 22, 0, 30, 0, 22, 14]
    for i in range(16):
        x = i * w; o = i == 6; b.append(rect(x, 76, w - 3, 16, "f-o" if o else "f-n", 4)); b.append(text(x + w / 2 - 1.5, 88, str(i + 1), "s m w" if o else "s m d"))
        if H[i]: b.append(rect(x + (6 if o else 0), 70 - H[i], (w - 3) / 2 - 2 if o else w - 3, H[i], "f-o" if o else "f-i", 2))
        if o: b.append(rect(x + 6 + (w - 3) / 2, 70 - H[i], (w - 3) / 2 - 2, H[i], "f-o", 2))
    b.append(text(6 * w + 28, 32, "louder, brighter, a little late, struck twice", "s"))
    return fig(98, b, "Sixteen steps; step 7 alone is higher, a little later and struck twice.")

p = "web/guide/index.html"; t = open(p, encoding="utf-8", newline="").read(); nl = "\r\n" if "\r\n" in t else "\n"
for name, f in (("fits", fits), ("path", path), ("own", own), ("step", step)):
    t, n = re.subn(rf"<!-- fig:{name} -->.*?<!-- /fig -->", lambda m: f"<!-- fig:{name} -->{nl}{f()}{nl}<!-- /fig -->", t, flags=re.S); assert n == 1, (name, n)
open(p, "w", encoding="utf-8", newline="").write(t); print("4 drawings")
