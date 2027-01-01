# (ab.sh's part inside the container) ab_in.sh BASE NEW ROUNDS
set -e
O=/work/build/ab-out; mkdir -p $O; GEN=/work/build/fune-src/build/fm1/gen
make_one() {   # TREE NAME
  cd /work/$1; G=$GEN; [ -d /work/$1/gen ] && G=/work/$1/gen   # (a tree with its own generated headers)
  python3 tools/kbuild.py fm1 sources | tr ' ' '\n' | grep '\.c$' | grep -v platforms/ > /tmp/src.$2
  D=$(python3 tools/kbuild.py fm1 defines)
  mkdir -p /tmp/o.$2; for f in $(cat /tmp/src.$2) src/kreisel_plugin_load.c /work/tools/profile/ab.c; do echo $f; done |
    xargs -P 4 -I{} sh -c "gcc -O2 -ffunction-sections -fdata-sections -fwrapv -w -std=gnu11 -D_GNU_SOURCE -DK_ONLY_FM1=1 -DKREISEL_FM1_AUDIO=1 $(echo "$D" | sed 's/"/\\"/g') -Isrc -Isrc/ui -Ithird_party/pendel-dsp -I$G -c {} -o /tmp/o.$2/\$(basename {} .c).o"
  gcc -Wl,--gc-sections /tmp/o.$2/*.o -o /tmp/ab.$2 -ldl -lm
  cd /work
}
make_one "$1" base; make_one "$2" new
P=build/plugins/plugins
for w in base new; do
  /tmp/ab.$w $P songs web/demo/*.krs > $O/$w.songs 2> $O/$w.err &
  for q in 0 1 2; do /tmp/ab.$w $P fuzz $((q * $3 / 3)) $(($3 / 3)) > $O/$w.$q 2>> $O/$w.err & done
  /tmp/ab.$w $P board 0 24 > $O/$w.board 2>> $O/$w.err & wait
  cat $O/$w.songs $O/$w.0 $O/$w.1 $O/$w.2 $O/$w.board > $O/$w.txt
done
tail -4 $O/new.err; wc -l < $O/new.txt
if cmp -s $O/base.txt $O/new.txt; then echo "the same: $(awk '{for(i=1;i<=NF;i++) if($i=="pictures)") p+=$(i-1)} END {print p}' $O/new.txt) pictures, every sample"; else diff $O/base.txt $O/new.txt | head -20; exit 1; fi
