"""The sound landscape (draw_land.c): a knob turned on a synth's pages shows what it did to the whole sound, over the knobs, and goes again; on Song Dice's board and
in its workshop inside the chip. Saves pictures; counts them, turning and not.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/land.py build/check/land"""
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
bad, TRACK = 0, int(os.environ.get("TRACK", "1"))


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


def shot(name):
    d.lcd_png(os.path.join(OUT, name + ".png"))


def bright(x0=0, y0=52, x1=240, y1=160):   # the picture's light, a point (0 .. 255)
    import base64
    b = base64.b64decode(d.call("FM1.getLcd")["data"]); s = n = 0
    for y in range(y0, y1, 3):
        for x in range(x0, x1, 3):
            i = (y * 240 + x) * 4; s += max(b[i:i + 3]); n += 1
    return s / n


def rate(ms, turn=None):   # pictures a second (the song's line and the meter move in each)
    n, was, t0, k = 0, None, d.ms(), 0
    while d.ms() - t0 < ms:
        if turn and d.ms() - t0 > k * 60:
            d.call("FM1.turnEncoder", encoder=2, clicks=turn if k // 8 % 2 else -turn); k += 1
        h = d.lcd_hash(x=0, y=0, w=240, h=240); n += h != was; was = h; d.wait(3)
    return n * 1000 / (d.ms() - t0)


d.press("HOME", after=200); d.dice(0); d.press("OCT-", after=3000)
ok("the board", d.board()); shot("01_board_before")
d.press("B11", after=300)
for i in range(6):
    shot("02_board_new_%d" % i); d.wait(300)
d.press("W6", ms=300, after=300)
for i in range(12):
    shot("03_board_key_%02d" % i); d.wait(300)
d.press("OCT-", after=2500); shot("04_shop_before"); d.turn("K2", 1, after=250)
for i in range(4):
    shot("05_shop_%d" % i); d.wait(250)
d.press("OCT+", after=900); d.press("B10", after=900); ok("out of it", not d.board())
d.hold("HOME"); d.turn("SELECT", TRACK); d.release("HOME", after=300)
d.press("EDIT", after=4000); d.turn("K1", -12, after=200); d.turn("K1", -12, after=3500); shot("10_sel_still"); a = d.lcd_hash(x=0, y=60, w=200, h=90)
still = rate(3000)
for name, k, clicks, gap in (("slow_open", "K1", 2, 60), ("slow_close", "K1", -2, 60)):
    for i in range(24):
        d.turn(k, clicks, after=gap)
        if i % 5 == 4:
            shot("11_%s_%02d" % (name, i))
    for i in range(5):
        d.wait(250); shot("11_%s_end%d" % (name, i))
    d.wait(2500)
for name, clicks in (("fast_open", 6), ("fast_close", -6), ("fast_open2", 6), ("fast_close2", -6)):
    for i in range(5):
        d.turn("K1", clicks, after=40); shot("12_%s_t%d" % (name, i))
    for i in range(8):
        shot("12_%s_%d" % (name, i)); d.wait(70)
    d.wait(2500)
d.turn("K1", 1, after=200); shot("13_one_click"); d.wait(2000); shot("14_gone")
turning = rate(3000, 2)
after = rate(2000)   # (the hand off the knob, the mountain still there: it flows on)
ok("it flows while it stands there: %.0f pictures a second" % after, after > 40)
print("     pictures a second: still %.1f, turning %.1f: %.1f ms more a picture" % (still, turning, 1000 / turning - 1000 / still))
for p, k in (("EDIT", "K1"), ("ENV", "K2"), ("LFO", "K2"), ("FX", "K2")):
    d.press(p, after=3000)
    for i in range(6):
        d.turn(k, 3, after=60)
    shot("20_" + p); d.wait(200); shot("21_" + p)
# the live mode, the tracks' desk, the drums' desk
d.press("HOME", after=200); d.dice(); d.press("W3", after=3500); d.press("B10", after=3500); shot("40_live_before")
for k, n in (("K1", 3), ("K2", 3)):
    for i in range(6):
        d.turn(k, n, after=60)
    shot("41_live_" + k); d.wait(250); shot("42_live_" + k); d.wait(2500)
d.press("ENV", after=900); d.press("HOME", after=900); d.press("HOME", after=900); d.press("HOME", after=900); d.press("B6", after=3000); shot("50_desk_before")
for k, n in (("K1", -4), ("K1", 4), ("K2", 4), ("K4", -4)):
    for i in range(8):
        d.turn(k, n, after=60)
    shot("51_desk_%s%+d" % (k, n)); d.wait(250); shot("52_desk_%s%+d" % (k, n)); d.wait(2500)
d.press("B5", after=300); d.press("EDIT", after=900); d.press("EDIT", after=3500); shot("60_drums_before")
for k, n in (("K1", -4), ("K2", 4), ("K4", 4)):
    for i in range(8):
        d.turn(k, n, after=60)
    shot("61_drums_" + k); d.wait(250); shot("62_drums_" + k); d.wait(2500)
d.press("PLAY", after=4000); d.press("SEL", after=2500); d.turn("K2", 8, after=150); shot("30_silent")
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log"), errors="replace").read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
