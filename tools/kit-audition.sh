#!/bin/sh
# Kiesel's kits, each with Groove's main part of its style (tools/demo/kit_audition.c)  ->  build/kits/*.wav and one MP3 of all.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
"$ROOT/tools/check-plugins.sh" >/dev/null   # (the plugins' .so, against the patched Fune)
rm -rf "$ROOT/build/kits"; mkdir -p "$ROOT/build/kits"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  [ -f build/fune-test/CMakeCache.txt ] || cmake -S build/fune-src -B build/fune-test -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/fune-test --target kreisel_core kreisel_plugin_load -j"$(nproc)" >/dev/null
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk -Itools/demo tools/demo/kit_audition.c -o build/kits/kit_audition \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/kits/kit_audition build/kits build/plugins/plugins'
# one MP3 a kit, and all of them in a row (a second apart)
docker run --rm -v "$ROOT:/m" -w /m/build/kits --entrypoint sh jrottenberg/ffmpeg:6.1-alpine -c '
  for f in kiesel-*.wav; do ffmpeg -loglevel error -y -i "$f" -b:a 192k "${f%.wav}.mp3"; done
  ls kiesel-*.wav | while read f; do echo "file $f"; echo "file gap.wav"; done > list.txt
  ffmpeg -loglevel error -y -f lavfi -i anullsrc=r=44100:cl=stereo -t 1 gap.wav
  ffmpeg -loglevel error -y -f concat -i list.txt -b:a 192k kiesel-kits.mp3'
