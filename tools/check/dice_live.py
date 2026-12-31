"""Song Dice's LIVE MODE (0.9.1): REC on; a track, a part, the effects loaded, nothing of it heard; the last black key fires all of it at the bar, no gap;
BACK at the bar; the next song loaded with a white key, fired; a jump at the bar; REC off: STUDIO MODE, at once.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_live.py build/check/dice_live"""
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


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("W1", after=200)
for _ in range(2):
    d.press("SAVE", after=250)
d.wait(2500); shot("0_studio"); a = names()
d.press("REC", after=300); shot("1_live")
d.press("B2", after=300); shot("2_track")
d.hold("B11", after=600); shot("3_held"); d.press("W3", after=100); d.release("B11", after=200); d.press("B1", after=100); d.press("B8", after=300); shot("4_four")
p = listen(2400); ok("four loaded, the song plays on: %s" % p[:4], min(p) > 0 and names() == a)
d.press("B11", after=100); shot("5_fired"); p = listen(3000); shot("6_there"); ok("fired: no gap (%d x 0.15 s)" % gap(p), gap(p) < 2)
d.press("B6", after=0); p = listen(3000); shot("7_back"); ok("BACK at the bar: no gap", gap(p) < 2)
d.press("W6", after=0); p = listen(4200); shot("8_jump"); ok("the drop at the bar: no gap", gap(p) < 2)
d.press("W12", after=300); shot("9_song"); d.turn("PRESETS", 1, after=300); shot("a_kind"); p = listen(2000); ok("a song loaded, this one plays on", min(p) > 0 and names() == a)
d.press("B11", after=0); p = listen(12000); shot("b_song2"); ok("fired: over to it, no gap (%d x 0.15 s)" % gap(p), gap(p) < 4)
d.press("REC", after=300); shot("c_studio")
d.press("B2", after=1500); shot("d_atonce")
d.quit()
sys.exit(bad > 0)
