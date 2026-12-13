#!/bin/sh
# The MCP server's song tool: Fune's core (build/fune-src, our patches in) and MuckeFM's five instruments as one WebAssembly
# module for Node (mcp/dist/songtool.mjs, the wasm inside). Needs Docker (emscripten/emsdk).
#   mcp/build-songtool.sh
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh" 2>/dev/null || true
[ -d "$ROOT/build/fune-src/src" ] || "$ROOT/tools/fune-src.sh"
docker run --rm $DOCKER_NET -v "$ROOT:/work" -w /work/build/fune-src emscripten/emsdk:latest sh -c '
  set -e
  [ -f build/gen/pd_tables.h ] || { echo "no build/gen/pd_tables.h: run the native build once (tools/fune-src.sh, cmake)" >&2; exit 1; }
  SRC=$(python3 -I tools/kbuild.py web_audio sources | tr " " "\n" | grep -v "platforms/web/" | tr "\n" " ")
  DEF=$(python3 -I tools/kbuild.py web_audio defines)
  mkdir -p /work/build/songtool
  OBJ=""
  for p in dfam taurus plaits mops nebel; do
    emcc -O2 -std=gnu11 -c -Isdk -Isrc -I/work/plugins/$p -Dkreisel_plugin=kplug_x_$p /work/plugins/$p/$p.c -o /work/build/songtool/$p.o
    OBJ="$OBJ /work/build/songtool/$p.o"
  done
  EXPORTS=$(grep -o "EMSCRIPTEN_KEEPALIVE [a-z0-9_ *]*st_[a-z0-9_]*" /work/mcp/songtool/songtool.c | sed "s/.* \**//" | sed "s/^/_/" | paste -sd, -),_malloc,_free
  emcc -O2 -std=gnu11 -Isrc -Ibuild/gen -Ithird_party/pendel-dsp $DEF $SRC $OBJ /work/mcp/songtool/songtool.c \
    -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=SongTool -sSINGLE_FILE=1 -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1 \
    -sEXPORTED_FUNCTIONS="$EXPORTS" -sEXPORTED_RUNTIME_METHODS=cwrap,UTF8ToString,HEAPU8 \
    -o /work/mcp/dist/songtool.mjs
'
echo "built mcp/dist/songtool.mjs"
