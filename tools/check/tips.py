"""Every tip of a page, one after the other (a page opened again after 21 s shows its next tip): NN_tip.png for a look.
  tools/check.sh tools/check/tips.py build/check/tips    (PAGE=ROLL: SEQ once; the count: N=5)"""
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
for i in range(int(os.environ.get("N", "5"))):
    d.press("SEQ", after=400)
    d.lcd_png(os.path.join(OUT, f"{i:02d}_tip.png"))
    d.press("HOME", after=200)
    d.wait(21000)
d.quit()
