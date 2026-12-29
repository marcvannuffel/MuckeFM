"""Song Dice on a song of one's own, and one part alone (0.8.57): HOME + ARP, the last black key; white a scene; the last black key held + a scene, + a track;
BACK; HOME brings the song back.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_own.py build/check/dice_own"""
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


def tracker(name):
    for k in ("HOME", "SEQ", "SEQ", "SEQ"):
        d.press(k, after=150)
    d.wait(1600)
    shot(name)
    return d.lcd_hash(x=0, y=60, w=240, h=110)


def enter():
    d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)


t0 = tracker("0_song")
enter(); d.wait(400); shot("1_type")
d.press("B11", after=900); shot("2_own")
d.press("W1", after=900); shot("3_scene")
d.hold("B11", after=300); shot("4_held"); d.press("W1", after=200); d.release("B11", after=700); shot("5_rolled")
d.hold("B11", after=100); d.press("B2", after=100); d.release("B11", after=700); shot("6_track")
d.press("B6", after=700); shot("7_back")
d.press("HOME", after=600)
ok("HOME: the song as it was", tracker("8_song_again") == t0)
enter(); d.press("B11", after=500); d.hold("B11", after=60); d.press("W1", after=60); d.release("B11", after=500)
d.press("EDIT", after=800); d.press("PLAY", after=300)
ok("EDIT: the rolled one is the song", tracker("9_edit") != t0)
# a song of the dice, one part of it alone
d.press("HOME", after=200); enter()
d.wait(300); shot("a_again")
d.press("HOME", after=300)
d.quit()
sys.exit(bad > 0)
