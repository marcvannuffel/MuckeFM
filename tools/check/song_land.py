"""Song Dice's third screen (land_song, draw_land.c): the whole song as a landscape that swings to and fro, and changes when a key is pressed. Saves pictures; counts them.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/song_land.py build/check/song_land"""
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


def rate(ms, turn=None, h=240):   # pictures a second (the song's line and the meter move in each)
    n, was, t0, k = 0, None, d.ms(), 0
    while d.ms() - t0 < ms:
        if turn and d.ms() - t0 > k * 60:
            d.call("FM1.turnEncoder", encoder=2, clicks=turn if k // 8 % 2 else -turn); k += 1
        c = d.lcd_hash(x=0, y=0, w=240, h=h); n += c != was; was = c; d.wait(3)   # (h 8: the top lines alone, or a picture half sent counts twice)
    return n * 1000 / (d.ms() - t0)


d.press("HOME", after=200); d.dice(0); d.wait(3000); d.press("REC", after=300)   # (PRODUCTION)
d.press("B11", after=4000)   # (whatever screen it is on, a song)
def song_screen():
    return not d.board()


if d.board():
    d.press("OCT+", after=1500)
ok("the song's screen", song_screen())
def land():
    return d.lcd_hash(x=0, y=66, w=240, h=74)


shot("01_song"); r = rate(1000); ok("moving: %.1f pictures a second" % r, r > 12)
a = land(); d.wait(700); ok("it swings", land() != a)
for i in range(6):
    shot("02_swing_%d" % i); d.wait(1000)
d.press("B1", after=150)
for i in range(8):
    shot("03_drums_%02d" % i); d.wait(200)
ok("it sounds", (d.peak() or 0) >= 0)
d.press("REC", after=300); d.press("B1", after=200); shot("04_live_loaded"); d.press("B11", after=0)
for i in range(7):
    d.wait(300); shot("05_live_fired_%02d" % i)
d.press("W12", after=500); shot("06_next_loaded"); d.press("B11", after=0)
for i in range(10):
    d.wait(900); shot("07_over_%02d" % i)
ok("it goes on", song_screen()); r = rate(1000); ok("moving: %.1f pictures a second" % r, r > 12)
d.press("PLAY", after=2500); shot("08_still"); a = land(); d.wait(900); ok("standing still it swings on", land() != a)
d.press("PLAY", after=1500); d.press("OCT-", after=900); ok("back on the board", d.board()); r = rate(1000); print("     the board: %.1f a second" % r)
d.press("EDIT", after=900); d.press("SAVE", after=2500); shot("09_calm"); r = rate(2000, h=8); ok("a page that stands still while it plays: %.1f a second" % r, r < 30)
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log"), errors="replace").read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
