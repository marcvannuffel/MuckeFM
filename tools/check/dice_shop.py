"""Song Dice's third screen (0.9.5), OCT- from the board: one sound alone, rolled; its parts, another instrument, BACK, SAVE as a preset, back to the board; with
MuckeFM's instruments in the flash (tools/build-kpl.sh).
  FW=build/check/muckefm-emu.fwsc sh tools/check-strict.sh tools/check/dice_shop.py build/check/dice_shop"""
import glob, os, subprocess, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
fl = os.path.join(OUT, "flash.bin")
kpl = [k for n in ("dfam", "taurus", "plaits", "mops", "nebel") for k in glob.glob(f"build/kpl/{n}.kpl")]
assert len(kpl) == 5
subprocess.run([sys.executable, "tools/check/plugflash.py", FW, fl, *kpl], check=True, stdout=subprocess.DEVNULL)
bad = 0


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


log = open(os.path.join(OUT, "emu.log"), "w")
d = FM1(FW, fl, log=log)
d.wait(6000 - d.ms())


def shot(n):
    d.lcd_png(os.path.join(OUT, n + ".png"))


def loud(ms=800):
    m = 0
    d.peak()
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def bars():   # the chip's bars: the sound's values
    import base64   # (how high each is: their colour goes with the sound)
    r = d.call("FM1.getLcd"); b = base64.b64decode(r["data"]); w = r["w"]; h = []
    for x in range(90, 150):
        n = 0
        while n < 33:
            i = ((136 - n) * w + x) * 4
            if max(b[i:i + 3]) - min(b[i:i + 3]) < 24 and max(b[i:i + 3]) < 90: break
            n += 1
        h.append(n)
    return tuple(h)


def shop():
    r, g, b = d.pixel(3, 8)
    return b > 150 and 80 < r < 160 and g < 100


d.press("HOME", after=200); d.dice()
for _ in range(3):
    d.turn("SELECT", 1, after=80)   # Goa Prog
d.press("W3", after=3000); ok("a song plays", loud() > 0); d.press("OCT-", after=600); ok("OCT-: the sound alone", shop() and loud() > 0); shot("1_shop")
d.press("B2", after=3200); s = bars(); d.press("W5", after=1200); ok("a key: another sound, it plays on", bars() != s and loud() > 0); shot("2_new")
d.wait(2200); s2 = bars(); d.press("B6", after=2900); ok("BACK: the one before", bars() == s); d.press("B6", after=2900);   # (the sound landscape over the bars is gone by then)
ok("BACK again: forward", bars() == s2)
for k in range(1, 5):
    s = bars(); d.turn("K%d" % k, 1, after=300); shot("3_K%d" % k); d.wait(2600)
    for _ in range(2):   # (a throw may come out as it was)
        if k < 4 and bars() == s: d.turn("K%d" % k, 1, after=2900)
    ok("K%d%s" % (k, ": its values" if k < 4 else ": effects, the values stay"), (bars() != s) == (k < 4) and loud() > 0)
run = best = 0; d.peak()
for i in range(8):
    d.press("W%d" % (i + 1), ms=60, after=0)
    for _ in range(6):
        d.wait(150); run = run + 1 if d.peak() == 0 else 0; best = max(best, run)
ok("eight sounds in a row, never a gap (%d)" % best, best <= 4)
d.press("SAVE", after=900); shot("4_kept"); ok("SAVE: kept, it plays on", shop() and loud() > 0)
s = bars(); d.turn("SELECT", 1, after=900); shot("5_instrument"); ok("SELECT: another instrument", bars() != s)
d.press("B1", after=900); s = bars(); d.press("W9", after=900); ok("the drums", bars() != s and loud() > 0); shot("6_drums")
d.press("B5", after=900); ok("with all", loud() > 0)
d.press("B10", after=700); shot("6b_tracks"); ok("black 10: out to the tracks, it plays on", not shop() and not d.board() and loud() > 0); d.press("B10", after=700); ok("and back into the workshop", shop() and loud() > 0)
d.press("OCT+", after=700); ok("OCT+: the board, it plays on", d.board() and loud() > 0); shot("7_board")
d.press("REC", after=300); d.press("OCT-", after=600); d.press("B2", after=3000); s = bars(); d.turn("SELECT", 1, after=500); shot("7a_asks"); ok("LIVE: another instrument asks first", bars() == s)
d.press("B6", after=2500); ok("black 6: no", bars() == s); d.turn("SELECT", 1, after=300); d.press("B11", after=60); shot("7b_yes"); d.wait(2600); shot("7c_there"); ok("black 11: yes, on the one", bars() != s and loud() > 0)
d.press("PLAY", after=2500); q = loud(300); d.peak(); d.hold("W1", after=60); w = max(d.peak(), loud(300)); d.release("W1", after=300); ok("standing still the key sounds (%d, %d)" % (q, w), w > q + 100); shot("8_still")
d.press("EDIT", after=900); shot("9_edit"); ok("EDIT: out, onto its page", not shop() and not d.board())
d.quit(); log.close()
n = open(os.path.join(OUT, "emu.log"), errors="replace").read().count("NULL-PAGE")
ok("nothing an FM-1 faults on (%d)" % n, n == 0)
sys.exit(bad > 0)
