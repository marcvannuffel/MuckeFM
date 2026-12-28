"""The step menu put back, pressed as a person would and compared on the screen (tools/check.sh tools/check/reset.py build/check/reset).

HOME + K: each of PROB, VEL, LEN, RTCH as on every other step; HOME + the step's own key: all of them; the menu stays. The step selected breathes
on the other pages too.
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


d = FM1(FW, flash)
d.wait(9000)
for _ in range(3):
    d.press("HOME", after=200)


def pic(name):
    d.wait(1700)   # (the balloon gone)
    d.lcd_png(f"{OUT}/{name}.png")
    return d.lcd_hash(x=0, y=60, w=240, h=180)


def home(f):
    d.hold("HOME", after=60); f(); d.release("HOME", after=150)


def breath(key):
    v = [d.leds()[key] for _ in range(40) if not d.wait(50)]
    return max(v) - min(v)


d.press("SEQ"); d.press("SEQ")   # STEP
d.hold("W5", after=1500); d.release("W5", after=200)
own = {}
for k in ("K1", "K2", "K3", "K4"):
    d.turn(k, 1, after=400); d.turn(k, -1, after=400)   # (its row marked, the values as they are)
    own[k] = pic(f"1_{k}")
    d.turn(k, 3 if k != "K2" else -9, after=200)
    turned = pic(f"2_{k}")
    home(lambda: d.turn(k, 1, after=150))
    check(f"HOME + {k}: turned, and as before again, the menu still there", turned != own[k] and pic(f"3_{k}_home") == own[k])
for k in ("K1", "K2", "K3", "K4"):
    d.turn(k, 3 if k != "K2" else -9, after=200)
all4 = pic("4_all")
home(lambda: d.press("W5", after=100))
check("HOME + the step's own key: all four as before again, the menu still there", all4 != own["K4"] and pic("5_all_home") == own["K4"])
d.press("SAVE", after=300)
check("STEP: the step selected breathes", breath("W5") > 0.01, f"{breath('W5'):.3f}")
d.press("SEL", after=300)
check("SEL: the same step still breathes, another stands still", breath("W5") > 0.01 and breath("W1") < 0.004, f"{breath('W5'):.3f} {breath('W1'):.3f}")
d.press("HOME", after=300)
check("HOME: still", breath("W5") > 0.01, f"{breath('W5'):.3f}")
d.press("SEL", after=300)
d.press("W6"); d.press("W6"); d.press("W1", after=300)   # (on, off; another one selected)
v = [d.leds()["W6"] for _ in range(40) if not d.wait(50)]
dark = sum(x < 0.003 for x in v)
check("a step switched off, its note still there: blinks, dim", 8 <= dark <= 32 and 0.012 < max(v) < 0.045, f"dark {dark} of 40, to {max(v):.3f}")
d.hold("B11", after=100); d.press("W6"); d.release("B11", after=200)
v = [d.leds()["W6"] for _ in range(40) if not d.wait(50)]
check("the last black key held + a step that blinks: dark, nothing kept", max(v) < 0.004, f"{max(v):.3f}")
d.press("W6", after=200); d.press("W1", after=300)
on = max(d.leds()["W6"] for _ in range(6) if not d.wait(50))
d.hold("B11", after=100); d.press("W6"); d.release("B11", after=200)
v = [d.leds()["W6"] for _ in range(40) if not d.wait(50)]
check("the last black key held + a step: empty at once", on > 0.0175 and max(v) < 0.004, f"{on:.3f} -> {max(v):.3f}")
for page in ("SEL", "FX", "HOME"):   # (the white keys notes: the pattern's own are lit, the box's brightest; steps again: the steps)
    d.press(page, after=300); steps = d.lit("W", 0.004); d.press("B11", after=300)
    v = d.leds(); n = {k: round(x, 3) for k, x in v.items() if k[0] in "WB" and k[1:].isdigit() and k != "B11" and x > 0.004}
    d.press("B11", after=300)
    check(f"{page}, the white keys turned to notes: the pattern's notes are lit", 1 <= len(n) and len(n) < len(steps) and max(n.values()) > 0.04, str(n))
d.quit()
print("reset: " + ("FAILED" if bad else "ok"))
sys.exit(1 if bad else 0)
