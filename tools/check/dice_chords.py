"""The chords over the whole song (0.9.5): ARP in Song Dice and in the live mode, a chord played, two written into the part's bars. No gap.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/dice_chords.py build/check/dice_chords"""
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


def shot(n):
    d.lcd_png(os.path.join(OUT, n + ".png"))


def keys():
    hi = [0] * 16
    for _ in range(4):
        l = d.leds(); d.wait(40)
        hi = [max(hi[i], l["W%d" % (i + 1)]) for i in range(16)]
    return hi


def gap(ms):
    run = best = 0; d.peak()
    for _ in range(ms // 150):
        d.wait(150); run = run + 1 if d.peak() == 0 else 0; best = max(best, run)
    return best


d.press("HOME", after=200); d.hold("HOME", after=60); d.press("ARP", after=60); d.release("HOME", after=300)
d.press("W1", after=200)
for _ in range(3):
    d.press("SAVE", after=250)
d.wait(2500); d.press("ARP", after=300); d.press("W4", after=300); shot("1_dice"); k = keys()
ok("dice: the chord's key the brightest of the seven", k[3] > 2 * max(k[0:3] + k[4:7]))
ok("dice: ARP lit", d.leds()["ARP"] > .05)
d.press("W10", after=200); d.press("W6", after=200); d.press("W12", after=200); d.press("W6", after=200); shot("2_written"); ok("it plays on", gap(4000) < 2)
d.press("ARP", after=200); d.press("REC", after=300); d.press("B10", after=500); shot("3_out")
d.press("ARP", after=300); shot("4_live_chords"); d.press("W5", after=300); shot("5_live_chord"); ok("the live mode: it plays on", gap(1500) < 2)
d.press("ARP", after=300); d.press("SEL", after=400); d.hold("ARP", after=100); d.hold("W4", after=300); shot("6_sel_held"); d.release("W4", after=60); d.release("ARP", after=300); shot("7_sel")
d.quit()
sys.exit(bad > 0)
