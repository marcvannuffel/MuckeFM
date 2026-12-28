"""SAVE's Sounds: a song's sounds without the song, pressed on the emulated FM-1 with MuckeFM's instruments (Licht in slot 1, loaded; Brecher
in slot 2). One of its tracks onto track 2, undone, then all four: the instruments and the names change, the tempo and the steps do not.
  tools/check.sh tools/check/sounds.py build/check/sounds     (FW= an image built with EMU=1; pictures in the out folder for a look)
"""
import glob, os, struct, subprocess, sys, zlib
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

fw, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
flash = f"{out}/flash.bin"
subprocess.run([sys.executable, "tools/check/plugflash.py", fw, flash, *sorted(glob.glob("site/plugins/*.kpl"))], check=True, stdout=subprocess.DEVNULL)
mem = bytearray(open(flash, "rb").read())
for slot, (at, name) in enumerate([(0xF8000, "licht"), (0xFA000, "brecher")]):   # (the sectors of songs 1, 2; the newest is loaded at boot)
    song = open(f"web/demo/{name}.krs", "rb").read()
    h = struct.pack("<IHHIIIII", 0x5653524B, 1, slot << 1, 1001 - slot, len(song), zlib.crc32(song), 0xFFFFFFFF, 0xFFFFFFFF)
    mem[at:at + 0x1000] = (h + struct.pack("<I", zlib.crc32(h))).ljust(0x100, b"\xff") + song.ljust(0xF00, b"\xff")
open(flash, "wb").write(mem)
d = FM1(fw, flash)
bad = 0


def check(name, ok, why=""):
    global bad
    bad += not ok
    print(("ok   " if ok else "FAIL ") + name + (f"  ({why})" if why else ""), flush=True)


def home():   # HOME's mixer without a tip or a balloon: the picture, its names
    d.press("SEQ", after=200); d.press("HOME", after=5200)
    return [d.lcd_hash(x=32, y=y, w=86, h=16) for y in (37, 80, 123, 166)]   # (the four names)


def steps():
    d.press("SEL", after=200)
    s = [d.leds() for _ in range(5) if not d.wait(40)]
    return [k for k in range(1, 17) if sorted(x[f"W{k}"] for x in s)[2] > 0.04]   # (over the beats' faint breath)


def sounds(row):
    d.press("SEQ", after=200); d.press("SAVE", after=200); d.turn("SELECT", 1); d.press("SAVE", after=200); d.turn("SELECT", 1); d.turn("SELECT", 1)
    d.lcd_png(f"{out}/menu.png"); d.press("SAVE", after=250)
    for _ in range(row):
        d.turn("SELECT", 1)
    d.lcd_png(f"{out}/pick{row}.png"); d.press("SAVE", after=400)


d.wait(6000 - d.ms())
d.hold("HOME"); d.turn("SELECT", 1); d.release("HOME", after=300)   # track 2
was, st = home(), steps()
bpm = d.lcd_hash(x=95, y=2, w=50, h=20)
d.lcd_png(f"{out}/0.png")
sounds(3)
one = home(); d.lcd_png(f"{out}/1_one.png")
check("one of the song's tracks onto track 2: that one changed, the others not", [a == b for a, b in zip(was, one)] == [True, False, True, True], str([a == b for a, b in zip(was, one)]))
check("the steps as they were", steps() == st, f"{st}")
d.hold("HOME"); d.press("REC"); d.release("HOME", after=300)
check("HOME + REC: the old sound back", home() == was)
sounds(0)
allt = home(); d.lcd_png(f"{out}/2_all.png")
check("all tracks: every one changed", all(a != b for a, b in zip(was, allt)), str([a != b for a, b in zip(was, allt)]))
now = steps()
check("the steps and the tempo as they were", now == st and d.lcd_hash(x=95, y=2, w=50, h=20) == bpm, f"{now}")
d.press("SEQ", after=200); d.press("SAVE", after=200); d.turn("SELECT", 1)
row = lambda: d.lcd_hash(x=40, y=82, w=100, h=12)   # (slot 2's name)
old = row(); d.press("SAVE", after=200); d.press("SAVE", after=300); d.lcd_png(f"{out}/3_over.png")
d.press("HOME", after=300)
check("SAVE onto another song: asked, HOME keeps it", row() == old)
d.press("SAVE", after=200); d.press("SAVE", after=300); d.press("SAVE", after=1500); d.press("SAVE", after=300); d.lcd_png(f"{out}/4_saved.png")
check("SAVE again: overwritten, under the song's own name", row() != old)
d.press("HOME", after=200)
d.peak(); d.press("PLAY"); d.wait(4000)
check("it plays", d.peak() > 500)
d.quit()
sys.exit(1 if bad else 0)
