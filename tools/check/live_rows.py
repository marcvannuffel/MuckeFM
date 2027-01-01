"""0.9.5: black 10 out to the live mode; where the song is (its part, its step, the line along the top); SELECT four more knobs a track, OCT the track; a page's rows named as SELECT
walks them; ENV: dots alone; ENV 2's first row with AMT and LVL; black 10 in and out: the page one was on.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/live_rows.py build/check/live_rows"""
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


def part(x, y, w, h):
    return d.lcd_hash(x=x, y=y, w=w, h=h)


d.press("HOME", after=200); d.dice(); d.press("REC", after=200); d.press("W3", after=2600); d.press("B10", after=900)
ok("out, in the live mode", not d.board() and loud() > 0); shot("1_live")
top = part(0, 0, 240, 2); d.wait(5000); ok("the song's line runs on", part(0, 0, 240, 2) != top)
knobs = part(0, 175, 240, 65); d.turn("SELECT", 1, after=500); shot("2_more"); ok("SELECT: four other knobs", part(0, 175, 240, 65) != knobs)
d.press("OCT+", after=400); v = part(0, 222, 60, 18); d.turn("K1", -8, after=400); shot("3_level"); ok("K1 there acts", part(0, 222, 60, 18) != v)
v = part(180, 222, 60, 18); d.turn("K4", 6, after=400); shot("4_k4"); ok("K4 there: one more of the instrument's", part(180, 222, 60, 18) != v)
v = part(0, 175, 240, 65); d.turn("SELECT", -1, after=500); ok("SELECT: back", part(0, 175, 240, 65) != v and loud() > 0); shot("5_back")
v = part(0, 0, 20, 20); d.press("OCT-", after=500); ok("OCT-: the track before", part(0, 0, 20, 20) != v)
d.press("EDIT", after=400); d.press("EDIT", after=2200); shot("m1_mixer"); d.turn("K2", 20, after=300); d.turn("K4", -20, after=300); d.turn("K1", -12, after=300); d.press("B3", after=300); d.turn("K3", 15, after=1800); shot("m2_turned"); ok("the drums' mixer: it plays on", loud() > 0); d.press("EDIT", after=2200); shot("m3_sends"); d.press("OCT+", after=400)
d.press("SEL", after=300); shot("6_sel"); d.wait(2000); shot("7_sel_later"); d.turn("SELECT", 1, after=300); shot("8_row"); d.wait(1800); shot("9_row_later")
d.press("ENV", after=2200); shot("a_env"); d.turn("SELECT", 1, after=300); shot("b_env_row"); d.turn("SELECT", 1, after=300); shot("c_env_row"); d.wait(1800); shot("d_env_later")
was = part(0, 30, 200, 12); d.press("B10", after=900); ok("black 10: in", d.board()); d.press("B10", after=2500); shot("e_again"); ok("and out: the page one was on", not d.board() and part(0, 30, 200, 12) == was and loud() > 0)
d.press("HOME", after=700); shot("f_home"); ok("HOME: the four tracks", part(0, 175, 240, 65) != was and not d.board() and loud() > 0)
d.press("HOME", after=900); shot("g_levels"); d.press("HOME", after=900); d.turn("K2", 20, after=300); d.turn("K4", -25, after=300); shot("h_desk"); ok("HOME, HOME: the tracks' desk", loud() > 0)
v = loud(1500); d.press("B1", after=300); d.press("B2", after=300); d.press("B3", after=300); d.press("B4", after=900); shot("i_muted"); w = loud(1500); ok("black 1-4 mute (%d, %d)" % (v, w), w < v / 4); d.press("B1", after=300); d.press("B2", after=300); d.press("B3", after=300); d.press("B4", after=300)
d.quit(); log.close()
t = open(os.path.join(OUT, "emu.log"), errors="replace").read()
ok("no access an FM-1 faults on", "NULL-PAGE" not in t and "misaligned" not in t and "illegal" not in t)
print("bad", bad); sys.exit(bad > 0)
