#!/bin/sh
# The user guide's screens: web/guide/img/*.png, taken from the web app (build/webapp: run tools/build-webapp.sh first) in a
# headless browser (Docker, Playwright). tools/guide/shots.mjs says which page each one is. Then the screens the web app cannot
# show (it always has our instruments): the boot's ADD and UPDATE THE INSTRUMENTS and SEL with none, drawn natively by
# tools/guide/boot.c (muckefm/dev, build/fune-test; needs build/plugins: tools/check-plugins.sh).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
[ -f "$ROOT/build/webapp/index.html" ] || { echo "no build/webapp: tools/build-webapp.sh first"; exit 1; }
MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET -v "$ROOT:/m" -w /tmp/shots mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/guide/shots.mjs . && node shots.mjs /m/build/webapp /m/web/guide/img'
MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e; [ -f build/fune-test/CMakeCache.txt ] || cmake -S build/fune-src -B build/fune-test -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/fune-test --target kreisel_ui kreisel_core kreisel_plugin_load -j"$(nproc)" >/dev/null 2>&1
  cc -O1 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/src/ui -Ibuild/fune-src/sdk tools/guide/boot.c -o build/fune-test/guide-boot \
    build/fune-test/libkreisel_plugin_load.a build/fune-test/libkreisel_ui.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  build/fune-test/guide-boot build/plugins/plugins web/guide/img && python3 tools/guide/boot.py web/guide/img boot-add boot-update no-instruments'
