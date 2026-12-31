"""Song Dice with MuckeFM's instruments in the flash (0.9.5): a genre and its kind picked on the board, thrown a few times: each throw plays without a gap at
the kind's own tempo; then EDIT and HOME, a picture of its four sounds to look at.  Needs the .kpl of tools/build-kpl.sh.
  GENRE=7 KIND=0 THROWS=3 FW=build/check/muckefm-emu.fwsc sh tools/check-strict.sh tools/check/dice_instruments.py build/check/dice_instruments
(GENRE 0 Techno, 2 Goa Prog, 3 EDM, 7 Industrial; KIND as PRESETS turns)"""
import glob, os, subprocess, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
G, K, N = (int(os.environ.get(k, v)) for k, v in (("GENRE", "7"), ("KIND", "0"), ("THROWS", "3")))
os.makedirs(OUT, exist_ok=True)
kpl = [k for n in ("dfam", "taurus", "plaits", "mops", "nebel") for k in glob.glob(f"build/kpl/{n}.kpl")]
assert len(kpl) == 5
fl = os.path.join(OUT, "flash.bin")
subprocess.run([sys.executable, "tools/check/plugflash.py", FW, fl, *kpl], check=True, stdout=subprocess.DEVNULL)
bad = 0


def say(ok, t):
    global bad
    bad += not ok
    print(("ok   " if ok else "FAIL ") + t, flush=True)


log = open(os.path.join(OUT, "emu.log"), "w")
d = FM1(FW, fl, log=log)
d.wait(6000 - d.ms())
d.press("HOME", after=300)
empty = d.lcd_hash(x=180, y=2, w=44, h=20)
d.dice()
for _ in range(G + 1):
    d.turn("SELECT", 1, after=80)
for _ in range(K):
    d.turn("PRESETS", 1, after=120)
for r in range(N):
    d.press("W%d" % (2 + 4 * r), after=2600)
    run = best = 0; d.peak()
    for _ in range(16):
        d.wait(150); run = run + 1 if d.peak() == 0 else 0; best = max(best, run)
    say(best <= 2, "genre %d, %d on, throw %d: no gap (%d)" % (G, K, r + 1, best))
d.lcd_png(os.path.join(OUT, "board.png"))
d.press("EDIT", after=900); d.press("HOME", after=5200); d.lcd_png(os.path.join(OUT, "names.png"))
say(d.lcd_hash(x=180, y=2, w=44, h=20) != empty, "a song of its own is up (its tempo)")
d.quit(); log.close()
n = open(os.path.join(OUT, "emu.log"), errors="replace").read().count("NULL-PAGE")
say(n == 0, "nothing an FM-1 faults on (%d)" % n)
sys.exit(bad > 0)
