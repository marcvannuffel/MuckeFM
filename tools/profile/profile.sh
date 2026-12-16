#!/bin/sh
# Where the FM-1's time goes: a demo song's scene in the emulator with the chip's measured costs and its flash cache (FM1_STRICT), the time and
# the cache misses a block (725 us) by function. It shows what to put into RAM (build/fune-src/platforms/fm1hw/hot.txt); how much a song
# takes is for the FM-1 itself to say (tools/device/scenes.sh): there everything takes about twice as long.
#   tools/profile/profile.sh SONG SCENE [FROM_MS TO_MS]     e.g. mucke-hard 8     (web/demo/SONG.krs; the scene from 1)
# Builds the emulator's image (EMU=1) first and leaves it in build/fune-src/build/fm1: build the FM-1's again before a release.
# Needs build/kpl built once (tools/build-kpl.sh: the instruments' symbols) and site/plugins; tools/check.sh run once (the emulator).
set -e
cd "$(dirname "$0")/../.."; export MSYS_NO_PATHCONV=1
A=${3:-6000}; B=${4:-6600}; mkdir -p build/profile; O=build/profile/$1-$2.txt
EMU=1 sh tools/build-fm1.sh > build/profile/build.log 2>&1 || { tail -5 build/profile/build.log; exit 1; }
K=$(echo 14 16 18 20 21 23 25 26 28 30 32 33 35 37 38 40 | cut -d' ' -f"$2")   # the scene's white key (GLO held), as fm1-live numbers them
docker run --rm -v "$(pwd -W 2>/dev/null || pwd):/m" -v fm1-live-target:/tgt:ro -e PATH=/tgt/release:/usr/bin:/bin -w /m muckefm/check sh -c "
  S=build/fune-src/build/fm1; python3 tools/profile/flash.py \$S/kreisel.fwsc web/demo/$1.krs /tmp/f.bin >/dev/null; mkdir -p /tmp/w/work; cd /tmp/w
  FM1_STRICT=1 FM1_LCD_INSTANT=1 FM1_TPROF=/m/$O,$A,$B FM1_BENCH_KEYS='3000:7,3150:$K,3300:$K^,3450:7^,3700:12,3850:12^' \
    fm1-live --fwsc /m/\$S/kreisel.fwsc --flash /tmp/f.bin --mhz 320 --midi none --shot $((B + 100)) >/dev/null
  cd /m; python3 tools/profile/misses.py $O \$S/kreisel.sym 50 $((B - A))"
