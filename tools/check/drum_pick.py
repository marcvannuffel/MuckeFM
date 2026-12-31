"""Out of Song Dice (0.9.5): a drum's black key picks it without a sound, pressed again it sounds. One scene goes round, the other tracks muted, the drums' pattern cleared, so only the key is heard.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/drum_pick.py build/check/drum_pick"""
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


def loud(key):
    d.peak(); d.press(key, after=250); return d.peak()


def band():
    return d.lcd_hash(x=0, y=170, w=240, h=70)


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("W5", after=200)
for _ in range(2):
    d.press("SAVE", after=250)
d.wait(2500); d.press("REC", after=300); d.press("B10", after=400); d.press("B5", after=300)
d.press("W2", after=4500)
for k in ("B2", "B3", "B4"):
    d.press(k, after=100)
d.hold("SEQ", after=80); d.press("REC", after=80); d.release("SEQ", after=300)
d.press("SEL", after=6000); d.peak(); d.wait(2500); still = d.peak(); print("muted:", still)
for k in ("B2", "B3", "B1"):
    was = band(); a = loud(k); d.lcd_png(os.path.join(OUT, k + ".png")); now = band(); b = loud(k); d.wait(5000); d.peak()   # (its room dies away)
    print(k, "first", a, "again", b)
    ok("%s: picked, its values on the knobs" % k, now != was)
    ok("%s: first without a sound" % k, a <= still * 1.5 + 0.001)
    ok("%s: again: it sounds" % k, b > a * 3 + 0.001)
d.quit()
sys.exit(bad > 0)
