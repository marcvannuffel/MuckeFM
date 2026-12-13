#!/bin/sh
# Measure an engine's cost on fm1-emu, as Fune's own dev/emu_cost.py does: the app built for the emulator (boot check off),
# the plugin linked into the flash, the engine picked on track 1, six keys held (a mono engine sounds one voice).
#   tools/measure-plugin.sh dfam        -> measure/<name>.txt
# Leaves build/fune-src/build/fm1 with the DEVICE image again at the end.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
N="${1:?plugin name}"
E="$ROOT/tools/fm1-emu/target/release/fm1-emu"
[ -x "$E" ] || "$ROOT/tools/build-emu.sh"
W="$ROOT/build/emu"; rm -rf "$W"; mkdir -p "$W"
EMU=1 "$ROOT/tools/build-fm1.sh" >/dev/null
cp "$FUNE/build/fm1/kreisel.fwsc" "$FUNE/build/fm1/kreisel.bin" "$W/"
"$ROOT/tools/build-kpl.sh" "$N" >/dev/null
(cd "$W" && FM1_FWSC_XIP=xip.bin "$E" --fwsc kreisel.fwsc --ms 100 --quiet >/dev/null 2>&1 || true)
python3 "$FUNE/extern/fune-plugins/macro/dev/emu_flash.py" "$W/xip.bin" "$W/flash.bin" "$ROOT/build/kpl/$N.kpl"
# (MuckeFM) after the boot logo (~1.1 s): SEL, the engine picked, then SEQ: ROLL, where the lower keys play (elsewhere they are steps)
SEL="1500:SCL"; i=0; while [ $i -lt 16 ]; do SEL="$SEL,$((1700 + i * 100)):ALGORITHM:+1"; i=$((i + 1)); done; SEL="$SEL,3500:SEQ"
KEYS="3800-6000:k12,3800-6000:k14,3800-6000:k16,3800-6000:k17,3800-6000:k19,3800-6000:k21"
run() { d="$W/$1"; shift; mkdir -p "$d/work"; (cd "$d" && "$E" --bin ../kreisel.bin --entry 0x02000120 --flash ../flash.bin \
        --ms 6400 --steps 6000000000 --snap 4900 "$@" 2>&1 | grep -E 'ISR instructions'); }
S=$(run silent --keys "$SEL"); K=$(run keys --keys "$SEL,$KEYS")
"$ROOT/tools/build-fm1.sh" >/dev/null   # the device image back
python3 - "$N" "$S" "$K" "$ROOT/measure/$N.txt" <<'PY'
import re, sys
n, s, k, out = sys.argv[1:]
f = lambda t: float(re.search(r"\(([\d.]+) M ISR", t).group(1))
pct = float(re.search(r"([\d.]+)% in an ISR", s).group(1))
cap = f(s) / (pct / 100)
held = (f(k) - f(s)) * 6.4 / 2.2
blk = held * 1e6 / (44100 / 32)
us = blk / 320            # at 320 MHz, one instruction a cycle (a lower bound)
txt = (f"{n}: silent {f(s):.1f} M/s ({pct}% CPU0), keys {f(k):.1f} M/s\n"
       f"held: +{held:.1f} M instructions/s = {blk:.0f} instructions a 32-sample block, >= {us:.0f} us at 320 MHz\n"
       f"Retro voice for comparison (measure/RESULTS.md): 9.5 M/s, 6929 a block\n")
open(out, "w").write(txt); print(txt)
PY
