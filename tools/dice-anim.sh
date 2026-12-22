#!/bin/sh
# Song Dice's pictures for the website, drawn by the firmware's own code: web/dice.webp (the nine names moving), web/dice-still.png, the
# guide's screens. Needs the native build's image (tools/dev); in a container.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/work" -w /work/build/fune-src muckefm/dev sh -c '
cmake --build build/native -j8 --target kreisel_shots >/dev/null && mkdir -p /tmp/f /tmp/s &&
KREISEL_DICE_FRAMES=${FRAMES:-32} ./build/native/kreisel_shots /tmp/f && KREISEL_DICE_SHOTS=1 ./build/native/kreisel_shots /tmp/s &&
python3 - <<PY
from PIL import Image
import glob
W, T, B = 240, 45, 169          # a name: the screen between its first line and the keys
n = len(glob.glob("/tmp/f/dice_0_*.png")); fr = []
for f in range(n):
    im = Image.new("RGB", (3 * W, 3 * (B - T)))
    for g in range(9): im.paste(Image.open("/tmp/f/dice_%d_%03d.png" % (g, f)).convert("RGB").crop((0, T, W, B)), (g % 3 * W, g // 3 * (B - T)))
    fr.append(im)
fr[0].save("/work/web/dice.webp", save_all=True, append_images=fr[1:], duration=80, loop=0, lossless=True, quality=90, method=5)
fr[0].save("/work/web/dice-still.png", optimize=True)
for name, st in (("type", 7), ("tap", 19), ("whistle", 20), ("song", 23)):
    Image.open("/tmp/s/fm1_dice_%02d.png" % st).convert("RGB").resize((480, 480), 0).save("/work/web/guide/img/dice-%s.png" % name, optimize=True)
PY'
ls -la "$ROOT/web/dice.webp" "$ROOT/web/dice-still.png"
