"""(0.9.5) a song of the dice in no slot is there again after power-off; HOME goes to the last song kept; EDIT and SAVE from the board; an older firmware reads the same flash.
  FW=build/check/muckefm-emu.fwsc [OLD=build/check/emu-094.fwsc] tools/check-strict.sh tools/check/dice_note.py build/check/dice_note"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
OLD = os.environ.get("OLD", "build/check/emu-094.fwsc")   # (an EMU=1 build of it: a device package stops at the boot check)
os.makedirs(OUT, exist_ok=True)
fl = os.path.join(OUT, "flash.bin")
if os.path.exists(fl):
    os.remove(fl)
if os.path.exists(os.path.join(OUT, "emu.log")):
    os.remove(os.path.join(OUT, "emu.log"))
bad = 0


def ok(name, v):
    global bad
    bad += not v
    print(("ok   " if v else "FAIL ") + name, flush=True)


def start(fw=FW):
    d = FM1(fw, fl, log=open(os.path.join(OUT, "emu.log"), "a"))
    d.wait(5000 - d.ms()); d.press("B5", after=600)   # (the QR code of an emulator with no instruments goes)
    return d


def loud(d, ms=800):
    d.peak(); d.wait(50); d.peak(); m = 0
    for _ in range(ms // 100):
        d.wait(100); m = max(m, d.peak() or 0)
    return m


def shot(d, n):
    d.lcd_png(os.path.join(OUT, n + ".png"))


def foot(d):   # the genre and the tempo (the foot's right half changes by itself: what the keys do)
    return d.lcd_hash(x=0, y=214, w=100, h=24), d.lcd_hash(x=219, y=102, w=21, h=11)


d = start(); d.press("REC", after=200); d.press("W3", after=2500); d.press("SAVE", after=3000); ok("SAVE from the board: kept, it plays on", loud(d) > 0 and not d.board())
d.press("PLAY", after=3000); d.press("HOME", after=300); d.dice(); d.press("W9", after=2500); d.turn("K2", 1, after=1500); d.press("PLAY", after=4500); f = foot(d); shot(d, "1_rolled"); d.quit()
d = start(); ok("power-off: the throw is there", d.board() and foot(d) == f); shot(d, "2_again"); ok("silent", loud(d) == 0)
d.press("PLAY", after=1200); ok("PLAY: it plays", loud(d) > 0); d.press("EDIT", after=900); shot(d, "3_edit"); ok("EDIT from the board: out, it plays on", loud(d) > 0 and not d.board())
d.press("PLAY", after=4000); d.quit()
d = start(); ok("after EDIT too", d.board() and foot(d) == f); d.press("HOME", after=4000); shot(d, "4_home"); d.quit()
d = start(); ok("left with HOME: the last song kept", d.board() and foot(d) != f); shot(d, "5_last"); d.press("PLAY", after=1200); ok("it plays", loud(d) > 0); d.press("PLAY", after=2000)
d.dice(); d.press("W5", after=2500); d.press("PLAY", after=4500); d.quit()
def onto(fw, other):   # that firmware in a flash of its own, with the songs, presets and settings of the one at hand (the emulator starts what is in the flash)
    global fl
    keep = open(fl, "rb").read()[0xEA000:0xFC000]
    fl = os.path.join(OUT, other)
    if os.path.exists(fl):
        os.remove(fl)
    start(fw).quit(); b = bytearray(open(fl, "rb").read()); b[0xEA000:0xFC000] = keep; open(fl, "wb").write(b)


if os.path.exists(OLD):
    onto(OLD, "older.bin"); d = start(OLD); shot(d, "6_older"); ok("0.9.4 on it: not the board", not d.board())
    d.press("HOME", after=300); d.press("PLAY", after=1500); ok("0.9.4: the last song kept plays", loud(d) > 0); d.press("PLAY", after=2500); d.press("SAVE", after=900); shot(d, "7_older_slots")
    d.press("HOME", after=300); d.quit()
    onto(FW, "newer.bin"); d = start(); shot(d, "8_back"); ok("and the new one again: the board", d.board()); d.press("PLAY", after=1500); ok("it plays", loud(d) > 0); d.quit()
ok("no access an FM-1 faults on", "NULL-PAGE" not in open(os.path.join(OUT, "emu.log")).read())
print("bad", bad); sys.exit(bad > 0)
