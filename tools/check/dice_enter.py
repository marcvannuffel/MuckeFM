"""Song Dice's next song comes in at the part this one is in (0.9.3), or at the one chosen with white 1..7; BACK: none of it, waiting or on the way.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_enter.py build/check/dice_enter"""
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


def names():   # the tempo: another one for each of the two songs
    return d.lcd_hash(x=174, y=4, w=46, h=16)


def players():   # the four tracks' row: two songs may have the same tempo
    return d.lcd_hash(x=0, y=162, w=240, h=11)


def where():   # the line under the white keys
    return d.lcd_hash(x=0, y=226, w=110, h=14)


d.press("HOME", after=200); d.dice(0)
d.wait(2000); d.press("REC", after=300); shot("0_live"); a = names(); p0 = players(); w0 = where()
d.press("W6", after=2600); shot("1_drop")
d.press("W11", after=300); shot("2_loaded"); w1 = where(); ok("a song loaded: it says from where", w1 != w0)
d.wait(3000); shot("2_loaded_b"); ok("and goes on saying it", where() == w1)
d.press("W4", after=300); shot("3_from_break"); w2 = where(); ok("white 4: from another part", w2 != w1)
d.press("W6", after=300); ok("white 6: the drop again", where() == w1)
d.press("B6", after=400); shot("4_back"); ok("BACK: nothing loaded", where() == w0 and names() == a)
d.press("W11", after=300); d.press("B11", after=3500); shot("5_on_the_way")
d.press("B6", after=1500); shot("6_back"); ok("BACK on the way: this song goes on", where() == w0 and names() == a)
d.press("W6", after=2600); d.press("W11", after=300); d.press("B11", after=0); d.wait(9500); shot("7_there"); ok("fired: the other song", (names() != a or players() != p0) and where() == w0)
p = d.peak(); d.wait(400); ok("it sounds", (d.peak() or 0) > 0)
d.press("B6", after=2500); shot("8_back"); ok("BACK, there already: the song before", names() == a and players() == p0)
d.quit()
sys.exit(bad > 0)
