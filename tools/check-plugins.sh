#!/bin/sh
# Build our engines for the desktop and run Fune's fune-plugin-check on each (in Docker):
# a WAV, a JSON report and screenshots per plugin in build/check/<name>/.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
docker build -q $BUILD_ARGS -t muckefm/dev -f "$ROOT/docker/dev.Dockerfile" "$ROOT/docker" >/dev/null
mkdir -p "$ROOT/build"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  cmake -S extern/Fune -B build/fune -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/fune --target fune_plugin_check -j"$(nproc)" >/dev/null
  cmake -S plugins -B build/plugins -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build/plugins -j"$(nproc)"
  for so in build/plugins/plugins/*.so; do
    n=$(basename "$so" .so); mkdir -p build/check/$n
    build/fune/fune-plugin-check "$so" --src plugins/$n/$n.c --wav build/check/$n/$n.wav \
      --json build/check/$n/$n.json --shots build/check/$n || echo "CHECK FAILED: $n"
  done'
