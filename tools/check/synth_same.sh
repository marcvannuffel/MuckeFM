#!/bin/sh
# One of our mono synths against an earlier one: the same sound, bit for bit (tools/check/synth_same.c).  From the repo's root, in muckefm/dev:
#   tools/check/synth_same.sh NAME OLD.c [RUNS]     NAME: taurus (Stier), mops, dfam (Mutter); OLD.c: e.g. git show v0.8.26:plugins/mops/mops.c > old.c
# (OLD.c is built with the headers as they are now: a change in plugins/common reaches both sides unless OLD.c brings its own)
set -e
N="$1"; O="/tmp/same-$N"; rm -rf "$O"; mkdir -p "$O/plugins"; cp -r plugins/common "plugins/$N" "$O/plugins/"; cp "$2" "$O/plugins/$N/$N.c"
I="-Ibuild/fune-src/sdk -Ibuild/fune-src/src"; F="-O2 -std=gnu11 -fwrapv -shared -fPIC"
cc $F $I "$O/plugins/$N/$N.c" -o "$O/old.so" & A=$!
cc $F $I "plugins/$N/$N.c" -o "$O/new.so" & B=$!
cc -O2 -std=gnu11 -Wall -Wextra $I tools/check/synth_same.c -o "$O/same" -ldl & C=$!
wait $A && wait $B && wait $C
P=; for s in 1 2 3 4 5 6 7 8; do "$O/same" "$O/old.so" "$O/new.so" $s "${3:-200}" & P="$P $!"; done
r=0; for p in $P; do wait $p || r=1; done
[ $r = 0 ] && echo "$N SAME" || { echo "$N DIFFERS"; exit 1; }
