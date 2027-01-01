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
    m = 0; d.peak(); d.wait(50); d.peak()   # (the largest sample since the last call: what sounded before is let go)
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def rate(ms=1000):
    n, was, t0 = 0, None, d.ms()
    while d.ms() - t0 < ms:
        h = d.lcd_hash(x=0, y=0, w=240, h=209); n += h != was; was = h; d.wait(5)
    return n * 1000 / (d.ms() - t0)


def name():
    return d.lcd_hash(x=0, y=219, w=64, h=14)


d.press("HOME", after=200); d.dice()
shot("0_board"); ok("silent", loud() == 0); e = name(); f = rate(); print("     empty: %.0f a second" % f)
d.hold("W5", after=250); shot("1_dice"); d.release("W5", after=1500); ok("a key: a song", loud() > 0); shot("2_plays"); ok("its genre is named", name() != e)
f = rate(); print("     it plays: %.0f a second" % f); ok("it moves", f > 15)
seen = set()
for k in range(6):
    d.press("B11", after=1500); seen.add(name())
ok("the current picks the genre: %d of 6" % len(seen), len(seen) > 2)
d.turn("SELECT", 1, after=400); shot("c_select"); d.turn("SELECT", -1, after=400); d.turn("PRESETS", 1, after=400); shot("c_presets"); d.turn("ALGORITHM", 1, after=400); shot("c_algo"); d.turn("K1", 1, after=400); shot("c_k1"); d.hold("W7", after=1500); shot("c_held"); d.release("W7", after=2500)
n = name(); d.turn("K2", 1, after=1500); ok("K2: the genre stays, it plays", name() == n and loud() > 0); shot("3_bass")
d.turn("SELECT", 1, after=1500); m = name(); ok("SELECT: another genre", m != n); d.turn("SELECT", 1, after=350); ok("PRODUCTION: no dice first, it plays at once", loud(250) > 0); d.turn("SELECT", -1, after=1200); d.press("B11", after=1500); ok("picked by hand it stays", name() == m)
d.hold("W2", after=200); d.hold("W8", after=0); d.hold("B5", after=300); shot("4_chord"); d.release("W2"); d.release("W8"); d.release("B5", after=1200); ok("three keys at once", loud() > 0)
for k in range(1, 17):   # a white key each: one thing of the song, it plays on, and the foot says which
    d.press("W%d" % k, after=350); n = loud(400)
    if k in (1, 8, 13): shot("k%d" % k)
    if not n: ok("W%d: it plays on" % k, False)
ok("sixteen white keys, it plays on", loud() > 0)
d.press("REC", after=300); d.press("W5", after=120); shot("m_live_key"); d.wait(3000)
n = name(); d.turn("SELECT", 1, after=700); shot("n_asks"); ok("LIVE: another genre asks first", name() != n and not d.lcd_hash(x=0, y=212, w=8, h=2) == d.lcd_hash(x=0, y=236, w=8, h=2)); d.press("B6", after=400); ok("black 6: no", name() == n)
d.turn("SELECT", 1, after=6600); ok("not answered: nothing", name() == n and loud(300) > 0)
d.press("B11", after=400); shot("n_asks_song"); d.press("B11", after=100); d.press("B11", after=100); d.press("B11", after=250); shot("n_sooner"); g = 0
for _ in range(30):
    d.wait(150); g = g + 1 if not (d.peak() or 0) else 0
ok("LIVE, the key again and again: over in a bar", loud() > 0 and g < 5); shot("o_there"); d.press("REC", after=300)
d.press("OCT+", after=700); shot("5_roll"); ok("OCT+: it plays on", loud(400) > 0); d.press("OCT-", after=500); shot("6_back"); ok("OCT-: the board, it plays on", loud(400) > 0)
d.press("HOME", after=3000); q = [loud(300) for _ in range(12)]; print("     after HOME", q); ok("HOME: out, silent", q[-1] < 40); shot("7_out")
d.press("PLAY", after=300) if loud(300) else None
d.dice(); d.press("W3", after=2600)
d.press("B10", after=700); d.wait(300); shot("p_tracks"); ok("black 10: out to the tracks, it plays on", not d.board() and loud() > 0)
d.press("B10", after=700); shot("q_back"); ok("black 10: the board again", d.board() and loud() > 0)
d.press("HOME", after=900); ok("HOME after that: out, the song is the one in hand and plays on", not d.board() and loud() > 0)
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log")).read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
