#!/bin/sh
# Measure an engine's cost on fm1-emu, as Fune's own dev/emu_cost.py does: the app built for the emulator (boot check off),
# the plugin linked into the flash, the engine picked on track 1, six keys held (a mono engine sounds one voice).
#   tools/measure-plugin.sh dfam        -> measure/<name>.txt
# Leaves extern/Fune/build/fm1 with the DEVICE image again at the end.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
N="${1:?plugin name}"
E="$ROOT/tools/fm1-emu/target/release/fm1-emu"
[ -x "$E" ] || "$ROOT/tools/build-emu.sh"
W="$ROOT/build/emu"; rm -rf "$W"; mkdir -p "$W"
EMU=1 "$ROOT/tools/build-fm1.sh" >/dev/null
cp "$ROOT/extern/Fune/build/fm1/kreisel.fwsc" "$ROOT/extern/Fune/build/fm1/kreisel.bin" "$W/"
"$ROOT/tools/build-kpl.sh" "$N" >/dev/null
(cd "$W" && FM1_FWSC_XIP=xip.bin "$E" --fwsc kreisel.fwsc --ms 100 --quiet >/dev/null 2>&1 || true)
python3 "$ROOT/extern/Fune/extern/fune-plugins/macro/dev/emu_flash.py" "$W/xip.bin" "$W/flash.bin" "$ROOT/build/kpl/$N.kpl"
SEL="300:SCL"; i=0; while [ $i -lt 16 ]; do SEL="$SEL,$((500 + i * 100)):ALGORITHM:+1"; i=$((i + 1)); done
KEYS="2600-4800:k12,2600-4800:k14,2600-4800:k16,2600-4800:k17,2600-4800:k19,2600-4800:k21"
run() { d="$W/$1"; shift; mkdir -p "$d/work"; (cd "$d" && "$E" --bin ../kreisel.bin --entry 0x02000120 --flash ../flash.bin \
        --ms 5200 --steps 4000000000 --snap 3700 "$@" 2>&1 | grep -E 'ISR instructions'); }
S=$(run silent --keys "$SEL"); K=$(run keys --keys "$SEL,$KEYS")
"$ROOT/tools/build-fm1.sh" >/dev/null   # the device image back
python3 - "$N" "$S" "$K" "$ROOT/measure/$N.txt" <<'PY'
import re, sys
n, s, k, out = sys.argv[1:]
f = lambda t: float(re.search(r"\(([\d.]+) M ISR", t).group(1))
pct = float(re.search(r"([\d.]+)% in an ISR", s).group(1))
cap = f(s) / (pct / 100)
held = (f(k) - f(s)) * 5.2 / 2.2
blk = held * 1e6 / (44100 / 32)
us = blk / 320            # at 320 MHz, one instruction a cycle (a lower bound)
txt = (f"{n}: silent {f(s):.1f} M/s ({pct}% CPU0), keys {f(k):.1f} M/s\n"
       f"held: +{held:.1f} M instructions/s = {blk:.0f} instructions a 32-sample block, >= {us:.0f} us at 320 MHz\n"
       f"Retro voice for comparison (measure/RESULTS.md): 9.5 M/s, 6929 a block\n")
open(out, "w").write(txt); print(txt)
PY
