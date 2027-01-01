"""0.9.5: a knob's recorded moves taken away: the last black key held + that knob. The other knob's moves, the notes and the value stay; HOME + REC has them back.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/knob_moves.py build/check/knob_moves"""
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


def ok(name, v):
    print(("ok   " if v else "FAIL ") + name, flush=True)


def shot(name):
    d.lcd_png(os.path.join(OUT, name + ".png"))


def faces(k):   # how many faces knob k's card shows while the song goes round: 1 when nothing moves it
    d.wait(1600); s = set()
    for _ in range(50):
        d.wait(90); s.add(d.lcd_hash(x=60 * k, y=205, w=60, h=35))
    return len(s)


d.press("HOME", after=500); d.press("HOME", after=900); d.press("SEL", after=600)
for w in ("W1", "W4", "W7", "W11"):   # a pattern of one's own, round and round
    d.press(w, after=200)
d.press("PLAY", after=2500); shot("1_sel")
k0 = [faces(0), faces(1)]; print("before", k0, flush=True)
d.press("REC", after=300)
for i in range(14):
    d.turn("K1", 5 if i < 7 else -5, after=130); d.turn("K2", 5 if i < 7 else -5, after=130)
d.press("REC", after=2500); k1 = [faces(0), faces(1)]; print("recorded", k1, flush=True); shot("2_recorded")
ok("K1 and K2 move by themselves", k1[0] > 2 and k1[1] > 2)
d.hold("B11"); d.turn("K1", 1, after=120); shot("3_gone"); d.turn("K1", 2, after=300); d.release("B11", after=300); shot("4_after")
k2 = [faces(0), faces(1)]; print("K1 gone", k2, flush=True)
ok("K1 stands still", k2[0] == 1); ok("K2 moves on", k2[1] > 2)
d.hold("HOME"); d.press("REC", after=200); d.release("HOME", after=1800); k3 = [faces(0), faces(1)]; print("undone", k3, flush=True); shot("5_undone")
ok("HOME + REC: K1's moves are back", k3[0] > 2)
d.peak(); d.wait(900); ok("the song plays", (d.peak() or 0) > 0)
d.hold("B11"); d.turn("K3", 1, after=120); shot("6_none"); d.release("B11", after=300)
d.quit()
