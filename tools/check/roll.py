"""One track, and the part that sounds, rolled anew (0.8.56): SEQ held + PRESETS, SEQ held + ARP; HOME + REC brings the notes back, stopped and playing.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/roll.py build/check/roll"""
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


def pic(name=None):
    d.wait(1600)
    if name:
        d.lcd_png(os.path.join(OUT, name + ".png"))
    return d.lcd_hash(x=0, y=30, w=240, h=200)


def part():
    d.hold("SEQ", after=60); d.press("ARP", after=60); d.release("SEQ", after=100)


def undo():
    d.hold("HOME", after=60); d.press("REC", after=60); d.release("HOME", after=150)


# the tracker shows every track's notes at once
for k in ("HOME", "SEQ", "SEQ", "SEQ"):
    d.press(k, after=150)
a = pic("0_before"); part(); b = pic("1_part"); part(); c = pic("2_part_again")
ok("the part rolled: other notes", a != b); ok("again: others", b != c)
undo(); ok("one HOME + REC: all as before the first", pic("3_back") == a)
d.hold("SEQ", after=60); d.turn("PRESETS", 1, after=100); d.release("SEQ", after=100); e = pic("4_track")
ok("one track rolled", e != a); undo(); ok("back", pic() == a)
d.hold("SEQ", after=900); d.press("ARP", after=60); d.release("SEQ", after=100); f = pic("5_after_list")
ok("SEQ held long (the tools open), ARP: rolled, the tools closed", f != a); undo(); ok("back", pic() == a)
d.press("PLAY", after=700)
for i in range(6):
    part(); d.wait(300)
undo(); d.wait(300); d.press("PLAY", after=400)
ok("playing, six rolls, one back", pic("6_played") == a)
d.quit()
sys.exit(bad > 0)
