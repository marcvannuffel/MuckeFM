"""Power-on (0.9.5): on the board, LIVE, silent; a key: a song; the old song with PLAY, and with HOME; a song kept is there at the next start."""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
fl = os.path.join(OUT, "flash.bin")
if os.path.exists(fl):
    os.remove(fl)
bad = 0


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


def start(tag):
    d = FM1(FW, fl, log=open(os.path.join(OUT, "emu.log"), "a"))
    for t in (1500, 3000, 6000, 9000):
        d.wait(max(1, t - d.ms())); d.lcd_png(os.path.join(OUT, "%s_%d.png" % (tag, t)))
    return d


def loud(d, ms=800):
    m = 0
    d.peak(); d.wait(50); d.peak()
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def shot(d, n):
    d.lcd_png(os.path.join(OUT, n + ".png"))


d = start("a")
d.press("PLAY", after=600)   # (no instruments in the emulator: the QR code, a key ends it)
ok("silent, on the board", loud(d) == 0 and d.board()); shot(d, "a_board")
d.press("W5", after=2000); shot(d, "b_key"); ok("the first key: a song", loud(d) > 0)
d.press("B11", after=500); d.press("B11", after=500); shot(d, "c_coming"); g = 0
for _ in range(60):
    g += loud(d, 200) == 0
ok("LIVE: the next one comes, never a gap", g == 0); shot(d, "d_there")
d.press("B2", after=300); shot(d, "e_track"); d.wait(4000); d.press("OCT+", after=400); shot(d, "f_roll"); d.press("OCT-", after=400); shot(d, "g_board")
d.press("REC", after=300); shot(d, "h_production"); d.press("W3", after=2500); d.press("SAVE", after=3000); shot(d, "i_saved"); ok("saved, it plays on", loud(d) > 0)
d.press("PLAY", after=1500); d.quit()
d = start("j"); ok("the next start: silent", loud(d) == 0); d.press("PLAY", after=600); ok("on the board", d.board()); shot(d, "j_board"); d.press("PLAY", after=1500); shot(d, "k_old"); ok("PLAY: the song kept", loud(d) > 0)
d.press("HOME", after=600); shot(d, "l_home"); ok("HOME: it plays on", loud(d) > 0); d.press("PLAY", after=600); q = [loud(d, 400) for _ in range(20)]; print("     the tail", q); ok("and stops (its echoes run out)", q[-1] < 40 and max(q[14:]) <= max(q[:4]))
d.quit()
ok("no access an FM-1 faults on", "NULL-PAGE" not in open(os.path.join(OUT, "emu.log")).read())
print("bad", bad); sys.exit(bad > 0)
