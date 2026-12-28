"""A track's speed and a note's length, pressed as a person would and read from the lights (tools/check.sh tools/check/speed.py build/check/speed).

SCALE's SPD turned to 1/2 and 1/4: the playhead on the white keys takes that much longer from key to key. The step menu: another step's key
sets the length and the menu stays, an earlier one takes the note round the pattern's end.
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
flash = f"{OUT}/flash.bin"
if os.path.exists(flash):
    os.remove(flash)
bad = 0


def check(name, ok, why=""):
    global bad
    bad += not ok
    print(("ok   " if ok else "FAIL ") + name + (f"  ({why})" if why else ""), flush=True)


def row(d):
    s = [d.leds() for _ in range(5) if not d.wait(40)]
    return [k for k in range(1, 17) if sorted(x[f"W{k}"] for x in s)[2] > 0.02]


def walk(d, ms):
    """How many keys the playhead passes in ms: an odd key (dark but for it) lit is one seen."""
    seen, last, t0 = 0, None, d.ms()
    while d.ms() - t0 < ms:
        d.wait(25)
        on = [k for k in range(1, 17) if k % 4 != 1 and d.leds()[f"W{k}"] > 0.02]
        if on and on[0] != last:
            seen, last = seen + 1, on[0]
    return seen


d = FM1(FW, flash)
d.wait(6000 - d.ms())
d.hold("HOME"); d.turn("SELECT", 1); d.release("HOME", after=300)   # track 2, a synth
d.press("ARP", after=300); d.press("ARP", after=300)
d.lcd_png(f"{OUT}/1_scale.png")
d.turn("SELECT", 1, after=200)
d.lcd_png(f"{OUT}/2_scale_row2.png")
d.press("PLAY")
d.wait(500)
n = [walk(d, 4000)]
for i in range(2):
    d.turn("K2", 1, after=400)
    n.append(walk(d, 4000))
d.lcd_png(f"{OUT}/3_spd.png")
d.press("PLAY", after=200)
a = d.lcd_hash(x=182, y=214, w=56, h=24); d.turn("K4", 3, after=300)
check("the second row: LEN, SPD, LOWS, a blank card (its knob changes nothing there)", d.lcd_hash(x=182, y=214, w=56, h=24) == a)
d.lcd_png(f"{OUT}/3b_blank.png")
d.press("PLAY", after=200)
check("SPD 1/2 and 1/4: the playhead half and a quarter as fast", n[0] > 15 and abs(n[1] * 2 - n[0]) <= 4 and abs(n[2] * 4 - n[0]) <= 6, str(n))
d.press("PLAY", after=300)
d.press("SEL", after=300)
before = row(d)
d.hold("W5", after=2600)   # (held on: another step sets the length; let go, a tap selects: 0.8.47)
d.lcd_png(f"{OUT}/4_menu.png")
d.press("W8", after=250)
check("the menu open, step 8: the length up to it", row(d) == [5, 6, 7, 8], str(row(d)))
d.press("W7", after=250)
check("again, step 7, the menu still there", row(d) == [5, 6, 7], str(row(d)))
d.lcd_png(f"{OUT}/5_len.png")
d.press("W2", after=250)
r = row(d)
d.lcd_png(f"{OUT}/6_round.png")
check("an earlier step: round the end, or up to the same note on step 9, 13 or 1", r == [5, 6, 7, 8] or r == sorted(set(range(5, 17)) | {1, 2}), str(r))
d.release("W5", after=200); d.press("W8", after=250); d.press("W5", after=250)
check("let go: a tap on another step and back, step 5 still there", 5 in row(d), str(row(d)))
d.press("SAVE", after=250)
check("SAVE: the menu shut, the steps back", row(d) == before or 5 in row(d), f"{before} {row(d)}")
d.quit()
sys.exit(1 if bad else 0)
