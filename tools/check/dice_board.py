"""Song Dice's board (0.9.5): what is touched rolls, all of it, a track, the genre; harder is wilder; SAVE and OCT- play on; how many pictures a second.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_board.py build/check/dice_board"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
fl = os.path.join(OUT, "flash.bin")
if os.path.exists(fl):
    os.remove(fl)
log = open(os.path.join(OUT, "emu.log"), "w")
d = FM1(FW, fl, log=log)
d.wait(6000 - d.ms())
bad = 0


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


def shot(name):
    d.lcd_png(os.path.join(OUT, name + ".png"))


def loud(ms=800):
    m = 0
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def rate(ms=1000):
    n, was, t0 = 0, None, d.ms()
    while d.ms() - t0 < ms:
        h = d.lcd_hash(x=0, y=0, w=240, h=209); n += h != was; was = h; d.wait(5)
    return n * 1000 / (d.ms() - t0)


def name():
    return d.lcd_hash(x=0, y=227, w=120, h=9)


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("SAVE", after=500); shot("0_board"); ok("silent", loud() == 0); e = name(); f = rate(); print("     empty: %.0f a second" % f)
d.hold("W5", after=250); shot("1_dice"); d.release("W5", after=1500); ok("a key: a song", loud() > 0); shot("2_plays"); ok("its genre is named", name() != e)
f = rate(); print("     it plays: %.0f a second" % f); ok("it moves", f > 15)
seen = set()
for k in ("W1", "W9", "B8", "W16", "W3", "W12"):
    d.press(k, after=1500); seen.add(name())
ok("the current picks the genre: %d of 6" % len(seen), len(seen) > 3)
n = name(); d.turn("K2", 1, after=1500); ok("K2: the genre stays, it plays", name() == n and loud() > 0); shot("3_bass")
d.turn("SELECT", 1, after=1500); m = name(); ok("SELECT: another genre", m != n); d.press("W7", after=1500); ok("picked by hand it stays", name() == m)
d.hold("W2", after=200); d.hold("W8", after=0); d.hold("B5", after=300); shot("4_chord"); d.release("W2"); d.release("W8"); d.release("B5", after=1200); ok("three keys at once", loud() > 0)
d.press("SAVE", after=700); shot("5_roll"); ok("SAVE: it plays on", loud(400) > 0); d.press("OCT-", after=500); shot("6_back"); ok("OCT-: the board, it plays on", loud(400) > 0)
d.press("SAVE", after=400); d.press("HOME", after=3000); q = [loud(300) for _ in range(12)]; print("     after HOME", q); ok("HOME: out, silent", q[-1] < 40); shot("7_out")
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log")).read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
