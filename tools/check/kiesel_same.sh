#!/bin/sh
# Kiesel against an earlier one: the same sound, bit for bit (tools/check/kiesel_same.c).  From the repo's root, in muckefm/dev:
#   tools/check/kiesel_same.sh OLD.c [RUNS]     OLD.c: e.g. git show v0.8.26:plugins/plaits/plaits.c > build/kiesel/old.c
set -e
O=/tmp/kiesel; mkdir -p $O; I="-Ibuild/fune-src/sdk -Ibuild/fune-src/src -Iplugins/plaits -Iplugins/common"
cp "$1" plugins/plaits/.old.c; trap 'rm -f plugins/plaits/.old.c' EXIT
cc -O2 -std=gnu11 -fwrapv -shared -fPIC $I plugins/plaits/.old.c -o $O/old.so &
cc -O2 -std=gnu11 -fwrapv -shared -fPIC $I plugins/plaits/plaits.c -o $O/new.so &
cc -O2 -std=gnu11 -Wall -Wextra $I tools/check/kiesel_same.c -o $O/same -ldl &
wait
P=; for s in 1 2 3 4 5 6 7 8; do $O/same $O/old.so $O/new.so $s "${2:-400}" & P="$P $!"; done
r=0; for p in $P; do wait $p || r=1; done
[ $r = 0 ] && echo "KIESEL SAME" || { echo "KIESEL DIFFERS"; exit 1; }
