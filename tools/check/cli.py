"""Play a running emulator (tools/check/serve.sh) a step at a time:

  cli.py OUT press:SEQ hold:HOME press:W1 release:HOME turn:K1:+3 wait:500 shot:name leds

press:X[:ms] / hold:X / release:X a button or key (fm1.py's names), turn:ENC:N, wait:MS, shot:NAME (OUT/NAME.png), leds (the lit
ones), peak (the audio's peak since the last read).
"""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(__file__))
import fm1
import websocket


class Remote(fm1.FM1):
    def __init__(self, port=8137):
        self.ws = websocket.create_connection(f"ws://127.0.0.1:{port}", timeout=30)
        self.n = 0
        self.proc = None


out = sys.argv[1]
os.makedirs(out, exist_ok=True)
d = Remote()
for c in sys.argv[2:]:
    p = c.split(":")
    if p[0] == "press":
        d.press(p[1], ms=int(p[2]) if len(p) > 2 else 80)
    elif p[0] == "hold":
        d.hold(p[1])
    elif p[0] == "release":
        d.release(p[1])
    elif p[0] == "turn":
        d.turn(p[1], int(p[2]))
    elif p[0] == "wait":
        d.wait(int(p[1]))
    elif p[0] == "shot":
        d.lcd_png(os.path.join(out, p[1] + ".png"))
    elif p[0] == "top":   # the header and the first rows only (a smaller picture)
        r = d.call("FM1.getLcd", x=0, y=int(p[3]) if len(p) > 3 else 0, w=240, h=int(p[2]) if len(p) > 2 else 70)
        d._png(os.path.join(out, p[1] + ".png"), r)
    elif p[0] == "leds":
        l = d.leds()
        print("lit:", " ".join(k for k, v in l.items() if v > 0.02))
    elif p[0] == "peak":
        print("peak:", d.peak())
    elif p[0] == "quit":
        d.call("FM1.quit")
    else:
        raise SystemExit(f"? {c}")
d.ws.close()
