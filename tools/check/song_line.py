"""Where the song is: the line along the top edge on every screen while a whole song plays, a part of it going round too; the song as a hill on GLO's page.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/song_line.py build/check/song_line"""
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


def line():   # the pixels of the top edge lighter than the bar: 1 where the song's line is drawn
    import base64
    b = base64.b64decode(d.call("FM1.getLcd")["data"])
    return sum(max(b[x * 4:x * 4 + 3]) > 150 for x in range(240))


d.press("HOME", after=200); d.dice(0); d.wait(2500); d.press("B11", after=4500)
if not d.board():
    d.press("OCT-", after=900)
ok("the board", d.board()); d.wait(6000); shot("1_board"); ok("the line on the board", line() > 0)
d.press("OCT-", after=2500); shot("2_shop"); ok("in the workshop", line() > 0)
d.press("OCT+", after=900); d.press("OCT+", after=1500); shot("3_song"); ok("on the song's screen", line() > 0)
d.press("B1", after=900); shot("4_loaded"); ok("with a track loaded", line() > 0)
d.press("B6", after=900); d.press("W12", after=2500); shot("5_next"); ok("with the next song loaded", line() > 0); d.press("B6", after=1500)
d.press("REC", after=600); d.press("B1", after=900); shot("5_live_track"); ok("LIVE, a track loaded", line() > 0); d.press("B6", after=900); d.press("W12", after=2500); shot("5_live_next"); ok("LIVE, the next song loaded", line() > 0)
d.press("B11", after=4000); shot("5_live_over"); ok("LIVE, on the way over", line() > 0); d.wait(5000); d.press("REC", after=600)
d.press("B10", after=1500); shot("6_out"); ok("out on the tracks", line() > 0)
d.press("GLO", after=1500); shot("7_glo"); ok("on GLO's page", line() > 0)
for i in range(4):
    d.wait(5000); shot("8_glo_%d" % i)
d.turn("SELECT", 4, after=600); shot("9_select"); d.press("PLAY", after=1500); shot("9_still"); ok("stopped: no line", line() == 0)
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log"), errors="replace").read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
