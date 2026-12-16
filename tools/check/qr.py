"""The Companion's QR code on the real firmware: after the boot logo for about 2 s, read back off the screen by a QR reader (zbarimg); a
key ends it at once; Settings > Display > Boot QR Off: the logo alone; > Companion: the code until a key.
  FW=build/check/muckefm-emu.fwsc tools/check.sh tools/check/qr.py build/check/qr"""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
URL = "https://marcvannuffel.github.io/MuckeFM/companion/"
os.makedirs(OUT, exist_ok=True)
FLASH = os.path.join(OUT, "flash.bin")
if os.path.exists(FLASH):
    os.remove(FLASH)
bad = 0


def check(name, ok, detail=""):
    global bad
    bad += not ok
    print(("ok   " if ok else "FAIL ") + name + (f"  ({detail})" if detail != "" else ""), flush=True)


def read(d, name="now"):
    p = os.path.join(OUT, name + ".png")
    d.lcd_png(p)
    return subprocess.run(["zbarimg", "-q", "--raw", p], capture_output=True, text=True).stdout.strip()


def boot_span(d, until=6000):
    """(first ms, last ms) the code was on the screen"""
    seen = []
    while d.ms() < until:
        t = d.ms()
        if read(d) == URL:
            if not seen:
                read(d, "boot_qr")
            seen.append(t)
        d.wait(40)
    return (seen[0], seen[-1]) if seen else None


d = FM1(FW, FLASH)
s = boot_span(d)
check("boot: the QR code after the logo, read back", s is not None, s)
check("boot: it stands about 2 s", s and 1700 <= s[1] - s[0] <= 2500, s and s[1] - s[0])
d.lcd_png(os.path.join(OUT, "after.png"))

d.hold("HOME", after=2600); d.release("HOME", after=300)
for _ in range(5):
    d.turn("SELECT", 1, after=250)
d.lcd_png(os.path.join(OUT, "row_bootqr.png"))
d.turn("K1", 1, after=300)
d.lcd_png(os.path.join(OUT, "row_bootqr_off.png"))
d.turn("SELECT", 1, after=300)
d.turn("K1", 1, after=700)
check("Settings > Companion: the code", read(d, "companion") == URL)
d.wait(5000)
check("it stays", read(d) == URL)
d.press("W1", after=300)
check("a key shuts it", read(d, "companion_shut") == "")
d.press("HOME", after=3000)            # the settings shut: kept (2 s)
d.quit()

d = FM1(FW, FLASH)
check("Boot QR Off, power off and on: no code", boot_span(d) is None)
d.quit()
os.remove(FLASH)

d = FM1(FW, FLASH)
while read(d) != URL and d.ms() < 6000:
    d.wait(40)
t = d.ms()
d.press("SEQ", ms=80, after=250)
check("boot: a key ends it at once, and does its own (ROLL)", read(d, "boot_key") == "", f"{d.ms() - t} ms")
d.quit()
sys.exit(bad > 0)
