"""Song Dice's black 10 (0.9.2): out to the live mode's four tracks and their pages, and back; what is loaded waits; held: over; HOME + ARP: back. No gap.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_trip.py build/check/dice_trip"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
fl = os.path.join(OUT, "flash.bin")
if os.path.exists(fl):
    os.remove(fl)
d = FM1(FW, fl)
d.wait(6000 - d.ms())
bad = 0


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


def shot(name):
    d.lcd_png(os.path.join(OUT, name + ".png"))


def names():
    return d.lcd_hash(x=0, y=162, w=240, h=11)


def listen(ms, step=150):
    out = []
    d.peak()
    for _ in range(ms // step):
        d.wait(step); out.append(d.peak())
    return out


def gap(p):
    run = best = 0
    for x in p:
        run = run + 1 if x == 0 else 0; best = max(best, run)
    return best


def step(name, act, ms=1200):
    act(); shot(name); p = listen(ms); ok("%s: no gap (%d x 0.15 s)" % (name, gap(p)), gap(p) < 2)


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("W5", after=200)
for _ in range(2):
    d.press("SAVE", after=250)
d.wait(2500); d.press("REC", after=300); shot("0_live")
step("1_tracks", lambda: d.press("B10", after=300))
step("2_back", lambda: d.press("B10", after=300))
step("3_loaded", lambda: d.press("B2", after=300))
step("4_out_again", lambda: d.press("B10", after=300))
d.press("B6", after=200); d.turn("K1", 6, after=200)
for i, k in enumerate(("FX", "SEL", "EDIT", "ENV", "LFO")):
    step("5%d_%s" % (i, k.lower()), lambda: d.press(k, after=400), 600)
d.hold("B10", after=600); shot("6_holding"); d.release("B10", after=300); shot("7_loaded_still")
d.press("B11", after=0); p = listen(3000); shot("8_fired"); ok("fired: no gap", gap(p) < 2)
d.press("B10", after=300); d.hold("B10", after=1300); d.release("B10", after=200); shot("9_over"); p = listen(1500); ok("held: over, it plays on", gap(p) < 2)
d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300); shot("a_dice"); p = listen(1500); ok("HOME + ARP: back, it plays on", gap(p) < 2)
d.quit()
sys.exit(bad > 0)
