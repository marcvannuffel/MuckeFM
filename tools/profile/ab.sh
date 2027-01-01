#!/bin/sh
# The same sound and the same pictures, bit for bit, of two Fune trees: tools/profile/ab.sh BASE_TREE [NEW_TREE]   (default: build/fune-src)
# Each is built with the FM-1's own settings (platforms/targets/fm1.toml) and plays the demo songs and ROUNDS (360) songs at random, the panel
# played too (ab.c). Needs build/plugins/plugins/*.so (tools/check-plugins.sh) and build/fune-src/build/fm1/gen (tools/build-fm1.sh).
set -e
cd "$(dirname "$0")/../.."
BASE=${1:?the base tree}; NEW=${2:-build/fune-src}; ROUNDS=${ROUNDS:-360}
MSYS_NO_PATHCONV=1 docker run --rm --cpus 4 -v "$(pwd -W 2>/dev/null || pwd):/work" -w /work muckefm/dev sh tools/profile/ab_in.sh "$BASE" "$NEW" "$ROUNDS"
