"""Song Dice's wall (0.9.5): sprayed in silence, a song rolled under it, a stroke heard at once, BACK, SAVE makes the song; how many pictures a second it draws, the wall full too.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_spray.py build/check/dice_spray"""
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


def wall():
    return d.lcd_hash(x=0, y=60, w=240, h=95)


def loud(ms=600):
    m = 0
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def rate(ms=1000):   # different pictures a second
    n, was, t0 = 0, None, d.ms()
    while d.ms() - t0 < ms:
        h = d.lcd_hash(x=0, y=45, w=240, h=110); n += h != was; was = h; d.wait(5)
    return n * 1000 / (d.ms() - t0)


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("W4", after=200); d.press("SAVE", after=400); shot("0_wall")
print("     empty: %.0f a second" % rate())
d.press("B3"); d.hold("W5", after=400); d.hold("W11", after=0); d.release("W5", after=500); shot("1_spray"); d.release("W11", after=500); ok("silent", loud() == 0)
d.press("B1")
for k in ("W1", "W7", "W1", "W7"):
    d.press(k, after=420)
d.press("B2"); d.turn("K1", 10); d.hold("W3", after=1500); d.release("W3", after=500); shot("2_more")
d.press("B11", after=500); shot("3_dice"); d.wait(2500); ok("a song under it", loud() > 0); shot("4_heard"); print("     four strokes, playing: %.0f a second" % rate())
d.press("B4"); d.hold("W9", after=900); d.release("W9", after=400); shot("5_chords"); d.press("B6", after=400); shot("6_back"); ok("it plays on", loud() > 0)
def line():
    return d.lcd_hash(x=60, y=228, w=170, h=11)
q = line(); d.turn("K2", 3); r = line(); ok("K2: the corners", q != r); d.turn("K3", 4); ok("K3: chaos", line() != r); d.turn("K1", 20); shot("7_knobs"); d.turn("K3", -6)
for i in range(26):
    d.press("B%d" % (1 + i % 4), ms=30, after=30); d.hold("W%d" % (1 + i * 7 % 16), after=250); d.hold("W%d" % (1 + i * 5 % 16), after=0); d.release("W%d" % (1 + i * 7 % 16), after=250); d.release("W%d" % (1 + i * 5 % 16), after=60)
shot("8_full"); f = rate(); print("     full, all far off: %.0f a second" % f); ok("the full wall still moves", f > 8); ok("and sounds", loud() > 0)
d.press("SAVE", after=2500); shot("9_song"); ok("SAVE: the song", loud(2000) > 0)
d.press("W6", after=3000); shot("a_drop"); ok("the drop", loud() > 0)
d.press("OCT-", after=1500); shot("b_wall"); ok("OCT-: the wall again", loud() > 0)
d.press("B10", after=500); shot("c_clear"); d.press("HOME", after=500); shot("d_out")
d.quit()
sys.exit(bad > 0)
