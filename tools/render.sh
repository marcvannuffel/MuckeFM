#!/bin/sh
# Render an engine with chosen parameters and notes (Docker; see tools/render/render.c):
#   tools/render.sh dfam out.wav 600 "0:33:127:100" EG1=40 VDCY=67
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
N="$1"; shift
docker run --rm -v "$ROOT:/work" -w /work muckefm/dev bash -c "
  mkdir -p build/render && cc -O2 -std=gnu11 -Ibuild/fune-src/sdk -Ibuild/fune-src/src -Iplugins/$N \
    -DPLUGIN_C='\"/work/plugins/$N/$N.c\"' tools/render/render.c -o build/render/$N -lm &&
  build/render/$N $(printf "%q " "$@")"   # (%q: a value with a quote, OCT1=8')
