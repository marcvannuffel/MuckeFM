#!/bin/sh
# A song, a user preset and step locks written with our instruments as a git ref built them load with the same values under the
# work tree's (tools/check/song_order.c: values found by their label, whatever their order or page). In Docker (muckefm/dev).
#   tools/check/song_order.sh [ref]     ref: the old build (default 92bd7fd: the values in their order before 0.8.0's regrouping;
#                                       HEAD would compare the work tree with itself)
# Output: build/song-order/ (the old sources, both plugin builds, the files written).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
REF="${1:-92bd7fd}"
O="$ROOT/build/song-order"
rm -rf "$O" && mkdir -p "$O/old" "$O/files"
git -C "$ROOT" archive "$REF" plugins | tar -x -C "$O/old"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/work" -w /work muckefm/dev sh -c '
  set -e
  S=build/fune-src; B=$S/build/native; O=build/song-order
  cmake --build $B -j"$(nproc)" >/dev/null
  mkdir -p $O/pl-old $O/pl-new
  for p in mops nebel dfam plaits taurus; do
    cc -O1 -std=gnu11 -shared -fPIC -fvisibility=hidden -I$S/sdk -I$S/src -I$O/old/plugins/$p $O/old/plugins/$p/$p.c -o $O/pl-old/$p.so -lm
    cc -O1 -std=gnu11 -shared -fPIC -fvisibility=hidden -I$S/sdk -I$S/src -Iplugins/$p plugins/$p/$p.c -o $O/pl-new/$p.so -lm
  done
  cc -O1 -std=gnu11 -Wall -I$S/src -I$B/gen tools/check/song_order.c -o $O/song-order \
    -Wl,--start-group $B/libkreisel_core.a $B/libkreisel_plugin_load.a $B/libkreisel_plugin_image.a $B/libkreisel_sample.a -Wl,--end-group -lm -ldl -lpthread
  $O/song-order save $O/pl-old $O/files
  $O/song-order load $O/pl-new $O/files'
