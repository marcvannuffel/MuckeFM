#!/bin/sh
# Build each engine in plugins/ as an FM-1 plugin image (.kpl) with Fune's kpl_build.py, in Docker:
# build/kpl/<name>.kpl. Needs the JieLi toolchain (see tools/build-fm1.sh).
#   tools/build-kpl.sh [name]   one plugin only
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
TC="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
docker build -q $BUILD_ARGS -t fm1-live/build -f "$ROOT/docker/fm1-build.Dockerfile" "$ROOT/docker" >/dev/null
mkdir -p "$ROOT/build/kpl"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/m" -v "$TC:/opt/jieli:ro" -e JIELI_TOOLCHAIN=/opt/jieli -e JIELI_DOCKER=0 \
  -e ONLY="${1:-}" -w /m/build/fune-src fm1-live/build sh -c '
  for d in /m/plugins/*/; do n=$(basename "$d"); [ -f "$d/$n.c" ] || continue; [ -n "$ONLY" ] && [ "$n" != "$ONLY" ] && continue
    # built and checked inside the container, then copied out: a Windows share may show a file just written as empty for a while
    python3 tools/kpl_build.py "$d/$n.c" -o /tmp/$n.kpl && python3 tools/kpl_build.py --info /tmp/$n.kpl || exit 1
    i=0; while cp /tmp/$n.kpl /m/build/kpl/$n.kpl; ! cmp -s /tmp/$n.kpl /m/build/kpl/$n.kpl; do i=$((i+1)); [ $i -lt 15 ] || { echo "$n.kpl: not copied whole"; exit 1; }; sleep 1; done
  done'
