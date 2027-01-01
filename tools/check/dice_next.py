"""Song Dice's next song (0.9.0): the last black key held + white 8..16, it waits; the key again, four bars over to it, no gap; BACK; the key held long
with nothing chosen rolls nothing; one track rolled: its name.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_next.py build/check/dice_next"""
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


def names():   # what plays on the four tracks, and the way
    return d.lcd_hash(x=0, y=162, w=240, h=11)


def tempo():   # two songs may have the same four players: then the tempo tells them apart
    return d.lcd_hash(x=174, y=4, w=46, h=16)


def listen(ms, step=200):
    out = []
    for _ in range(ms // step):
        d.peak(); d.wait(step); out.append(d.peak())
    return out


d.press("HOME", after=200); d.dice(0)
if d.peak() is None:
    print("(no peak)")
d.wait(2500); shot("0_song"); a = names(); t0 = tempo()
d.press("B11", ms=900, after=700); shot("1_held_long"); ok("the roll key held long, nothing chosen: nothing rolled", names() == a)
d.hold("B11", after=100); d.press("B2", after=100); d.release("B11", after=1100); shot("2_bass")
d.hold("B11", after=600); shot("3_held"); d.press("W12", after=100); d.release("B11", after=400); shot("4_waits")
p = listen(3000); ok("it waits, this one plays on: %s" % p[:4], min(p) > 0 and names() == a)
d.press("B6", after=1500); shot("5_no")
d.hold("B11", after=300); d.press("W12", after=100); d.release("B11", after=300); d.press("B11", after=0)
p = []
for i in range(6):
    p += listen(1600); shot("6_over_%d" % i)
run = best = 0
for x in p:
    run = run + 1 if x == 0 else 0; best = max(best, run)
ok("over to it: no silence of 0.6 s (%d x 0.2 s), %d of %d heard" % (best, sum(x > 0 for x in p), len(p)), best < 3)
b = names(); shot("7_there"); ok("another song", b != a or tempo() != t0)
d.press("B6", after=1500); shot("8_back"); ok("BACK: the one before", names() == a and tempo() == t0)
d.press("HOME", after=600); shot("9_home")
d.quit()
sys.exit(bad > 0)
