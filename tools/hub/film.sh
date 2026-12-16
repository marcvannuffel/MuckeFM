#!/bin/sh
# The Firmware Hub's film: all the demo songs, an excerpt each, the FM-1's screen with them, then where to get it -> build/hub/tour.mp4 (720 x 720, about 60 s);
# looked at and heard, it goes to docs/hub/tour.mp4. songs.txt says what is played and shown. Docker only; needs build/fune-test and build/plugins
# (tools/make-demo.sh) and build/hub/logo.svg.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
. "$ROOT/tools/docker-env.sh"; export MSYS_NO_PATHCONV=1
mkdir -p build/hub/film; cp tools/hub/film.html tools/hub/film.css build/hub/; grep -v '^#' tools/hub/songs.txt > build/hub/film/songs
docker run --rm $DOCKER_NET -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e; cmake --build build/fune-test --target kreisel_ui kreisel_core kreisel_plugin_load -j"$(nproc)" >/dev/null
  cc -O2 -std=gnu11 -Ibuild/fune-src/src -Ibuild/fune-src/src/ui -Ibuild/fune-src/sdk tools/hub/film.c -o build/hub/film/film build/fune-test/libkreisel_plugin_load.a \
    build/fune-test/libkreisel_ui.a build/fune-test/libkreisel_core.a build/fune-test/libkreisel_sample.a -ldl -lm
  i=0; while IFS="|" read -r f n w sc warm bars st; do d=build/hub/film/$i; mkdir -p $d; build/hub/film/film build/plugins/plugins web/demo/$f.krs $d $sc $warm $bars "$st" > $d/info; echo "$n: $(cat $d/info)"; i=$((i+1)); done < build/hub/film/songs'
docker run --rm $DOCKER_NET -v "$ROOT:/m" -w /tmp/f mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/hub/render-film.mjs . && node render-film.mjs /m/build/hub/film'
docker run --rm -v "$ROOT:/m" -w /m/build/hub/film --entrypoint sh jrottenberg/ffmpeg:6.1-alpine /m/tools/hub/film-cut.sh
ls -l build/hub/tour.mp4
