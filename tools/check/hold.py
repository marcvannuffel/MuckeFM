"""A step held, on every page, stopped and playing, the tracker seen in between: a later step sets its length, held again the length is
lit, held long its menu opens (on STEP, since 0.8.47: nothing opens, let go it is still on, and SELECT opens it), K3 there sets the length; still on.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/hold.py build/check/hold"""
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
PAGES = {"HOME": ["HOME"], "STEP": ["HOME", "SEQ", "SEQ"], "tracker": ["HOME", "SEQ", "SEQ", "SEQ"], "SONG": ["HOME", "GLO"], "SEL": ["HOME", "SEL"],
         "EDIT": ["HOME", "EDIT"], "ENV": ["HOME", "ENV"], "LFO": ["HOME", "LFO"], "FX": ["HOME", "FX"], "ARP": ["HOME", "ARP"],
         "SCL": ["HOME", "ARP", "ARP"], "STEP again": ["HOME", "SEQ", "SEQ"]}
bad = 0


def most():
    """the keys lit most of the time (playing, the playhead passes, and a key it leaves reads dark for a moment)"""
    s = [set(d.lit("W")) for _ in range(9) if not d.wait(45)]
    return {k for k in range(1, 17) if sum(k in x for x in s) >= 6}


def lit(n):
    k = most()
    return k >= set(range(1, n + 1)) and n + 1 not in k


for playing in (False, True):
    if playing:
        d.press("HOME"); d.press("PLAY")
    for name, keys in PAGES.items():
        for k in keys:
            d.press(k, after=120)
        d.hold("W1", after=100); d.press("W3", after=80); a = lit(3); d.release("W1", after=250)
        d.hold("W1", after=60); b = lit(3)
        before = d.lcd_hash(x=20, y=60, w=200, h=120); d.wait(900)
        menu = os.path.join(OUT, f"{'play' if playing else 'stop'}_{name.replace(' ', '_')}.png")
        if name.startswith("STEP"):
            quiet = d.lcd_hash(x=20, y=60, w=200, h=120) == before
            d.release("W1", after=200); b = b and (quiet or playing) and 1 in most(); before = d.lcd_hash(x=20, y=60, w=200, h=120); d.turn("SELECT", 1, after=250)
        d.turn("K3", -1, after=250); d.lcd_png(menu); opened = d.lcd_hash(x=20, y=60, w=200, h=120) != before
        if not name.startswith("STEP"):
            d.release("W1", after=200)
        d.press("SAVE", after=200)
        d.hold("W1", after=150); c = lit(2); d.wait(50); d.release("W1", after=200); on = 1 in most()
        ok = a and b and opened and c and on
        bad += not ok
        print(("ok   " if ok else "FAIL ") + f"{'playing' if playing else 'stopped'} {name}: later step {a}, length lit {b}, menu {opened}, K3 sets it {c}, still on {on}", flush=True)
d.press("PLAY")
d.quit()
sys.exit(bad > 0)
