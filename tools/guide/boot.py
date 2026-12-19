# tools/guide/boot.c's raw frames (a "W H" line, then RGB) -> PNG, beside the web shots. Run by tools/guide-shots.sh.
import sys, os
from PIL import Image
d = sys.argv[1]
for n in sys.argv[2:]:
    with open(os.path.join(d, n + '.rgb'), 'rb') as f:
        w, h = map(int, f.readline().split()); Image.frombytes('RGB', (w, h), f.read()).save(os.path.join(d, n + '.png'))
    os.remove(os.path.join(d, n + '.rgb')); print('shot', n)
