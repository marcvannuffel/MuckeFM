#!/bin/sh
# Build our engines for the desktop and run Fune's fune-plugin-check on each (in Docker).
#   tools/check-plugins.sh            all plugins
#   tools/check-plugins.sh taurus     one plugin (its own build folder: safe to run beside another)
# Output: build/check/<name>/ (WAV, JSON report, screenshots).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
ONLY="${1:-}"
docker build -q $BUILD_ARGS -t muckefm/dev -f "$ROOT/docker/dev.Dockerfile" "$ROOT/docker" >/dev/null
mkdir -p "$ROOT/build"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work -e ONLY="$ONLY" muckefm/dev sh -c '
  set -e
  {   # (rebuilt each time: incremental; from build/fune-src, our patches in)
    cmake -S build/fune-src -B build/fune -DCMAKE_BUILD_TYPE=Release >/dev/null
    cmake --build build/fune --target fune_plugin_check -j"$(nproc)" >/dev/null
  }
  B=build/plugins${ONLY:+-$ONLY}
  cmake -S plugins -B $B -DCMAKE_BUILD_TYPE=Release -DFUNE_DIR=/work/build/fune-src ${ONLY:+-DONLY=$ONLY} >/dev/null
  cmake --build $B -j"$(nproc)"
  for so in $B/plugins/*.so; do
    n=$(basename "$so" .so); [ -n "$ONLY" ] && [ "$n" != "$ONLY" ] && continue
    mkdir -p build/check/$n
    build/fune/fune-plugin-check "$so" --src plugins/$n/$n.c --wav build/check/$n/$n.wav \
      --json build/check/$n/$n.json --shots build/check/$n || echo "CHECK FAILED: $n"
  done
  # our instruments on the FM-1 frame: tables for the square screen, named rows of four, a picture (tools/check/plugin_frame.c)
  cc -O1 -std=gnu11 -Wall -Wextra -Ibuild/fune-src/sdk -Ibuild/fune-src/src tools/check/plugin_frame.c -o $B/plugin-frame -ldl
  $B/plugin-frame $B/plugins/*.so || echo "CHECK FAILED: plugin-frame"
  # our instruments, their DSP played directly: the ladder DC and tail, the knob smoothing (tools/check/plugin_dsp.c)
  cc -O1 -std=gnu11 -Wall -Wextra -Ibuild/fune-src/sdk -Ibuild/fune-src/src tools/check/plugin_dsp.c -o $B/plugin-dsp -ldl -lm
  $B/plugin-dsp $B/plugins/*.so || echo "CHECK FAILED: plugin-dsp"'
