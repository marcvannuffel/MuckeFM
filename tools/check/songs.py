"""The demo songs on the emulated FM-1: each written into song slot 1 (its sector as fm1_store.c writes it), loaded at boot, played. Per song: it
is there and sounds, and HOME, SONG and track 1's FX page for a look (NO CPU / NO ROOM would stand there).

  tools/check.sh tools/check/songs.py build/check/songs     (FW= an image built with EMU=1; the instruments from site/plugins)
"""
import glob, os, shutil, struct, subprocess, sys, zlib
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

fw, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
base, flash = f"{out}/base.bin", f"{out}/flash.bin"
subprocess.run([sys.executable, "tools/check/plugflash.py", fw, base, *sorted(glob.glob("site/plugins/*.kpl"))], check=True, stdout=subprocess.DEVNULL)
bad = 0
for name in ["licht", "rost", "brecher", "spirale", "mucke-hard", "vier-muetter", "keller", "rauch"]:
    song = open(f"web/demo/{name}.krs", "rb").read()
    mem = bytearray(open(base, "rb").read())
    h = struct.pack("<IHHIIIII", 0x5653524B, 1, 0, 1000, len(song), zlib.crc32(song), 0xFFFFFFFF, 0xFFFFFFFF)
    mem[0xF8000:0xF9000] = (h + struct.pack("<I", zlib.crc32(h))).ljust(0x100, b"\xff") + song.ljust(0xF00, b"\xff")
    open(flash, "wb").write(mem)
    d = FM1(fw, flash)
    d.wait(6000 - d.ms())
    d.press("HOME")
    d.lcd_png(f"{out}/{name}_1home.png")
    d.press("GLO", after=300)
    d.lcd_png(f"{out}/{name}_2song.png")
    d.peak()
    d.press("PLAY")
    peaks = []
    for _ in range(12):
        d.wait(2000)
        peaks.append(d.peak())
    d.press("FX", after=400)
    d.lcd_png(f"{out}/{name}_3fx1.png")
    ok = min(peaks[3:]) > 500
    bad += not ok
    print(("ok   " if ok else "FAIL ") + f"{name}: peaks {peaks}", flush=True)
    d.quit()
sys.exit(1 if bad else 0)
