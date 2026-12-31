"""Song Dice's nine genres (0.9.5): each picked, its name on the screen, rolled: it plays without a gap.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_genres.py build/check/dice_genres"""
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
d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
for g in range(1, 10):   # the names, before the dice
    d.press("W%d" % g, after=700); d.lcd_png(os.path.join(OUT, "n%d.png" % g))
for _ in range(3):
    d.press("SAVE", after=250)
d.wait(2500)
for g in (3, 4, 8):      # the new ones: another style while it plays (studio mode: heard at once)
    d.press("W%d" % (g + 7), after=2600); d.lcd_png(os.path.join(OUT, "p%d.png" % g)); d.peak()
    run = best = 0
    for _ in range(24):
        d.wait(150); run = run + 1 if d.peak() == 0 else 0; best = max(best, run)
    bad += best > 2; print(("ok   " if best <= 2 else "FAIL ") + "genre %d plays (gap %d)" % (g, best), flush=True)
d.press("W8", after=2600)   # Techno, by PRESETS once round: its five kinds (the four others and Belgian), each plays
for i in range(5):
    d.turn("PRESETS", 1, after=900); d.lcd_png(os.path.join(OUT, "t%d.png" % i)); d.wait(1500); run = best = 0; d.peak()
    for _ in range(12):
        d.wait(150); run = run + 1 if d.peak() == 0 else 0; best = max(best, run)
    bad += best > 2; print(("ok   " if best <= 2 else "FAIL ") + "Techno kind %d plays (gap %d)" % (i + 1, best), flush=True)
d.quit()
sys.exit(bad > 0)
