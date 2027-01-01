#!/bin/sh
# One of our instruments against an earlier one over minutes of playing with rests, levels at 0, steals, presets, stops: the same sound and state,
# bit for bit (tools/check/plugin_same.c).  From the repo's root, in muckefm/dev:
#   tools/check/plugin_same.sh NAME OLD_PLUGINS_DIR [RUNS]     OLD_PLUGINS_DIR: a whole plugins/ folder (its common/ too), e.g. of git worktree
set -e
N="$1"; O="/tmp/psame-$N"; mkdir -p "$O"; I="-Ibuild/fune-src/sdk -Ibuild/fune-src/src"; F="-O2 -std=gnu11 -fwrapv -shared -fPIC"
cc $F $I "$2/$N/$N.c" -o "$O/old.so"; cc $F $I "plugins/$N/$N.c" -o "$O/new.so"
cc -O2 -std=gnu11 -Wall -Wextra $I tools/check/plugin_same.c -o "$O/same" -ldl
P=; for s in 1 2 3 4; do "$O/same" "$O/old.so" "$O/new.so" $s "${3:-20}" & P="$P $!"; done
r=0; for p in $P; do wait $p || r=1; done
[ $r = 0 ] && echo "$N SAME" || { echo "$N DIFFERS"; exit 1; }
