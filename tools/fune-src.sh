#!/bin/sh
# The Fune tree we build: extern/Fune (unchanged, the submodule) with our patches (patches/fune/*.patch, in order) applied,
# as a git checkout in build/fune-src. Work on Fune there (commit), then export with:
#   tools/fune-src.sh export      -> patches/fune/NNNN-*.patch (git format-patch from the submodule's commit)
#   tools/fune-src.sh             -> (re)create build/fune-src from the submodule + patches
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT/build/fune-src"
BASE="$(git -C "$ROOT/extern/Fune" rev-parse HEAD)"
if [ "${1:-}" = export ]; then
  rm -f "$ROOT"/patches/fune/*.patch
  git -C "$SRC" format-patch -q --no-signature -o "$ROOT/patches/fune" "$BASE"..HEAD
  ls "$ROOT/patches/fune"; exit 0
fi
rm -rf "$SRC"
git clone -q --no-checkout -c core.autocrlf=false -c core.eol=lf "$ROOT/extern/Fune" "$SRC"   # (LF on Windows too: built in Linux containers)
git -C "$SRC" checkout -q "$BASE"
git -C "$SRC" submodule -q update --init --recursive 2>/dev/null || true
d=extern/fune-plugins   # (a submodule of Fune's: from our checkout where the network gave none, as committed: LF on Windows too)
if [ -d "$ROOT/extern/Fune/$d" ] && [ -z "$(ls -A "$SRC/$d" 2>/dev/null)" ]; then
  mkdir -p "$SRC/$d" && git -C "$ROOT/extern/Fune/$d" -c core.autocrlf=false -c core.eol=lf archive HEAD | tar -x -C "$SRC/$d"
fi
for p in "$ROOT"/patches/fune/*.patch; do [ -f "$p" ] && git -C "$SRC" -c user.email=build@muckefm -c user.name=build am -q "$p"; done
echo "build/fune-src: Fune $(git -C "$SRC" rev-parse --short "$BASE") + $(ls "$ROOT"/patches/fune/*.patch 2>/dev/null | wc -l) patch(es)"
