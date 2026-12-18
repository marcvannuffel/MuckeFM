"""Preview of the header's pill: Nachtzug in slot 1, its song chain playing (SONG page, PLAY), the screen at a few moments, on track 1 and 2.
  tools/check.sh tools/check/pill_preview.py build/check/pill     (FW= an EMU=1 image)
"""
import glob, os, struct, subprocess, sys, zlib
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1
fw, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
base, flash = f"{out}/base.bin", f"{out}/flash.bin"
subprocess.run([sys.executable, "tools/check/plugflash.py", fw, base, *sorted(glob.glob("site/plugins/*.kpl"))], check=True, stdout=subprocess.DEVNULL)
song = open("web/demo/mucke-techno.krs", "rb").read()
mem = bytearray(open(base, "rb").read())
h = struct.pack("<IHHIIIII", 0x5653524B, 1, 0, 1000, len(song), zlib.crc32(song), 0xFFFFFFFF, 0xFFFFFFFF)
mem[0xF8000:0xF9000] = (h + struct.pack("<I", zlib.crc32(h))).ljust(0x100, b"\xff") + song.ljust(0xF00, b"\xff")
open(flash, "wb").write(mem)
d = FM1(fw, flash)
d.wait(6000 - d.ms())
d.press("HOME", after=300)
d.press("GLO", after=300)
d.press("PLAY", after=1500)
d.lcd_png(f"{out}/1_song_start.png")
d.press("HOME", after=1500)
d.lcd_png(f"{out}/2_home_t1.png")
d.wait(14000)
d.lcd_png(f"{out}/3_home_later.png")
d.hold("HOME", after=80); d.press("GLO"); d.release("HOME", after=800)   # live mode
d.lcd_png(f"{out}/4_live_t1.png")
d.press("B6", after=800)   # track 2
d.lcd_png(f"{out}/5_live_t2.png")
d.wait(9000)
d.lcd_png(f"{out}/4_after.png")
d.press("HOME", after=600)   # out of the live mode
d.press("PLAY", after=800)   # stop
d.hold("GLO", after=80); d.press("OCT+"); d.release("GLO", after=400)   # the next song step
d.press("PLAY", after=1200)   # loop it
d.press("ARP", after=900)
d.lcd_png(f"{out}/6_loop_arp_a.png")
d.wait(450)
d.lcd_png(f"{out}/7_loop_arp_b.png")
d.press("PLAY", after=600)
d.lcd_png(f"{out}/8_stopped_arp.png")
d.press("HOME", after=600)
d.lcd_png(f"{out}/9_home_stopped.png")
d.press("PLAY", after=1000)   # a pattern alone, not the song
d.lcd_png(f"{out}/10_pattern_play_a.png")
d.wait(400)
d.lcd_png(f"{out}/11_pattern_play_b.png")
d.quit()
print("ok   shots", flush=True)
