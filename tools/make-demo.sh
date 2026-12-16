#!/bin/sh
# MuckeFM's demo set "MUCKE ACID": built through Fune's API (tools/demo/acid_demo.c), saved as the FM-1 saves it, rendered to listen.
#   tools/make-demo.sh   ->  web/demo/mucke-acid.krs, vier-muetter.krs, mucke-techno.krs, mucke-hard.krs, licht.krs (in the repo), build/demo/*.wav
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
"$ROOT/tools/check-plugins.sh" >/dev/null   # (the plugins' .so, against the patched Fune)
mkdir -p "$ROOT/build/demo" "$ROOT/web/demo"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  [ -f build/fune-test/CMakeCache.txt ] || cmake -S build/fune-src -B build/fune-test -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/fune-test --target kreisel_core kreisel_plugin_load -j"$(nproc)" >/dev/null
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk tools/demo/acid_demo.c -o build/demo/acid_demo \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/demo/acid_demo web/demo/mucke-acid.krs build/demo/mucke-acid.wav build/plugins/plugins
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk tools/demo/mutter_demo.c -o build/demo/mutter_demo \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/demo/mutter_demo web/demo/vier-muetter.krs build/demo/vier-muetter.wav build/plugins/plugins'
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk tools/demo/techno_demo.c -o build/demo/techno_demo \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/demo/techno_demo web/demo/mucke-techno.krs build/demo/mucke-techno.wav build/plugins/plugins'
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk tools/demo/hard_demo.c -o build/demo/hard_demo \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/demo/hard_demo web/demo/mucke-hard.krs build/demo/mucke-hard.wav build/plugins/plugins'
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk -Itools/demo tools/demo/melodic_demo.c -o build/demo/melodic_demo \
     build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/demo/melodic_demo web/demo/licht.krs build/demo/licht.wav build/plugins/plugins'
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  for d in rost:web/demo/rost dnb:web/demo/brecher goa:build/demo/spirale; do n=${d%%:*}; o=${d#*:}
    cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/sdk -Itools/demo tools/demo/${n}_demo.c -o build/demo/${n}_demo \
       build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
    build/demo/${n}_demo $o.krs build/demo/${o##*/}.wav build/plugins/plugins
  done'   # (SPIRALE: not among the demo sets in web/demo yet)
