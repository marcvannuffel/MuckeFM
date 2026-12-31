"""The emulated FM-1, played over fm1-live's remote control (tools/fm1-emu README: Remote control).

Starts `fm1-live --fwsc FW --headless --remote PORT --flash FILE`, then: press / hold / release a button or key by
its name, turn an encoder, read the 41 LEDs and the LCD (saved as PNG for a look). Times are the emulator's own
(uptime_ms), so a check does not depend on how fast the computer is.
"""
import json, os, struct, subprocess, time, zlib
import websocket

# fm1-live's ids: the buttons 0..13, the keys 14..40 (F3..G5, a semitone each)
BUTTONS = ["OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]
ENCODERS = ["SELECT", "ALGORITHM", "K1", "K2", "K3", "K4", "PRESETS"]
_BLACK_PC = {1, 3, 5, 8, 10}
# the core's key ids (white 0..15 left to right, black 16..26) -> fm1-live's id (fm1_main.c keymap_init)
WHITE, BLACK = [], []
for n in range(27):
    (BLACK if n % 12 in _BLACK_PC else WHITE).append(14 + n)


def bid(name):
    """A button by name, 'W1'..'W16' a white key, 'B1'..'B11' a black one (left to right)."""
    if name in BUTTONS:
        return BUTTONS.index(name)
    if name[0] == "W":
        return WHITE[int(name[1:]) - 1]
    if name[0] == "B":
        return BLACK[int(name[1:]) - 1]
    raise KeyError(name)


class FM1:
    def __init__(self, fw, flash, port=8137, log=None):
        self.proc = subprocess.Popen(["fm1-live", "--fwsc", fw, "--headless", "--remote", str(port), "--flash", flash,
                                      "--midi", "none"], stdout=log or subprocess.DEVNULL, stderr=subprocess.STDOUT)
        for _ in range(100):
            try:
                self.ws = websocket.create_connection(f"ws://127.0.0.1:{port}", timeout=30)
                break
            except OSError:
                time.sleep(0.1)
        else:
            raise RuntimeError("fm1-live did not answer")
        self.n = 0

    def call(self, method, **params):
        self.n += 1
        self.ws.send(json.dumps({"jsonrpc": "2.0", "id": self.n, "method": method, "params": params}))
        while True:
            m = self.ws.recv()
            if isinstance(m, bytes):
                continue
            r = json.loads(m)
            if r.get("id") == self.n:
                break
        if "error" in r:
            raise RuntimeError(f"{method}: {r['error']}")
        return r["result"]

    def ms(self):
        return self.call("FM1.getInfo")["uptime_ms"]

    def wait(self, ms):
        """until the emulator has run ms more of its own milliseconds"""
        end = self.ms() + ms
        while self.ms() < end:
            time.sleep(0.005)

    def press(self, name, ms=80, after=150):
        self.call("FM1.pressButton", id=bid(name), ms=ms)
        self.wait(ms + after)

    def hold(self, name, after=60):
        self.ws.send(json.dumps({"type": "key", "id": bid(name), "down": True}))
        self.wait(after)

    def release(self, name, after=120):
        self.ws.send(json.dumps({"type": "key", "id": bid(name), "down": False}))
        self.wait(after)

    def turn(self, enc, clicks, after=150):
        self.call("FM1.turnEncoder", encoder=ENCODERS.index(enc), clicks=clicks)
        self.wait(after)

    def pixel(self, x, y):
        import base64
        r = self.call("FM1.getLcd"); i = (y * r["w"] + x) * 4
        return tuple(base64.b64decode(r["data"])[i:i + 3])

    def board(self):   # (0.9.5) Song Dice's board is up (it is after power-on; a QR code over it goes with the first key): its green
        r, g, b = self.pixel(1, 150)
        return r < 8 and 20 < g < 40 and 8 < b < 28

    def dice(self, g=None, live=False):   # (0.9.5) HOME + ARP: the board; g: a genre (0 Techno ..) picked and rolled, on to its song (OCT+)
        if not self.board():
            self.hold("HOME", after=60); self.press("ARP", after=60); self.release("HOME", after=300)
        p = self.pixel(3, 8)
        if live != (p[0] > p[2]):   # (the sign: red LIVE, blue PRODUCTION; it stays from one time to the next)
            self.press("REC", after=200)
        if g is not None:
            for _ in range(g + 1):
                self.turn("SELECT", 1, after=80)
            self.press("OCT+", after=2800)

    def leds(self):
        """{name: level 0..1} for the buttons, W1..W16 and B1..B11"""
        v = self.call("FM1.getLeds")["leds"]
        out = {b: v[i] for i, b in enumerate(BUTTONS)}
        out.update({f"W{i+1}": v[k] for i, k in enumerate(WHITE)})
        out.update({f"B{i+1}": v[k] for i, k in enumerate(BLACK)})
        return out

    def lit(self, prefix="W", over=0.0175, n=3):   # (0.8.54: a step set 0.019, one that blinks 0.016 at most, an empty quarter 0.010)
        """the keys of a row (W or B) that are lit, as 1-based numbers"""
        s = [self.leds()]    # (n readings, the middle one: a dim light read once lies up to a tenth off)
        for _ in range(n - 1):
            self.wait(30); s.append(self.leds())
        return [int(k[1:]) for k in s[0] if k[0] == prefix and k[1:].isdigit() and sorted(x[k] for x in s)[n // 2] > over]

    def lcd_png(self, path):
        self._png(path, self.call("FM1.getLcd"))

    def _png(self, path, r):
        import base64
        raw = base64.b64decode(r["data"])
        w, h = r["w"], r["h"]
        rows = b"".join(b"\x00" + raw[y * w * 4:(y + 1) * w * 4] for y in range(h))

        def chunk(t, d):
            c = struct.pack(">I", len(d)) + t + d
            return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
        png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + \
            chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b"")
        with open(path, "wb") as f:
            f.write(png)

    def lcd_hash(self, **part):
        return self.call("FM1.lcdHash", **part)["hash"]

    def peak(self):
        return self.call("FM1.getAudioMetrics")["peak"]

    def quit(self):
        try:
            self.call("FM1.quit")
        except Exception:
            pass
        self.proc.wait(timeout=20)
