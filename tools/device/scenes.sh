#!/bin/sh
# The load of each scene of a song on a real FM-1, through the MCP server (HANDOFF.md 6.0). Writes nothing to a slot; what the FM-1 has in hand and
# did not save is gone (a slot is loaded). Needs an HTTP door to the server: URL, POST {"name","args"}, with fm1_diag taking any command.
#   URL=http://127.0.0.1:7477/call tools/device/scenes.sh SLOT ["SCENE SCENE ..." from 0]
C(){ curl -s -m 40 -X POST "${URL:-http://127.0.0.1:7477/call}" -d "$1"; }
raw(){ C "{\"name\":\"fm1_diag\",\"args\":{\"commands\":[\"$1\"]}}"; }
P(){ C "{\"name\":\"fm1_play\",\"args\":{\"play\":$1}}" >/dev/null; }
P false; sleep 1; echo "== slot $1: $(C "{\"name\":\"fm1_load_slot\",\"args\":{\"slot\":$1}}" | head -1)"; sleep 4
for s in ${2:-0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15}; do
  P false; sleep 0.5; raw "act 33 $s 0" >/dev/null; sleep 0.5; P true; sleep 2
  C '{"name":"fm1_diag","args":{"commands":["stat"],"measure_s":5}}' | grep '^stat' | tr ' ' '\n' | grep -E '^(song|scene|audio_max_us|vcap|lean|audio_offs|audio_over|audio_same_half|p_blk|p_t|p_wait|p_mix|p_bus|p_split)=' | tr '\n' ' '; echo
done
P false
