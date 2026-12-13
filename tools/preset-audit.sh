#!/bin/sh
# Every factory preset of MuckeFM's instruments, played alone and measured (tools/demo/preset_audit.c).
#   tools/preset-audit.sh  ->  build/presets/*.wav, and a line a preset (RMS, peak, low and high share)
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
"$ROOT/tools/check-plugins.sh" >/dev/null   # (the plugins' .so, against the patched Fune)
rm -rf "$ROOT/build/presets"; mkdir -p "$ROOT/build/presets"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  [ -f build/fune-test/CMakeCache.txt ] || cmake -S build/fune-src -B build/fune-test -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/fune-test --target kreisel_core kreisel_plugin_load -j"$(nproc)" >/dev/null
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk -Itools/demo tools/demo/preset_audit.c -o build/presets/preset_audit \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/presets/preset_audit build/presets build/plugins/plugins'
