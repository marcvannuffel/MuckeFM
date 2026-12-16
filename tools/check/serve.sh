#!/bin/sh
# The emulator as a service to play by hand or step by step (tools/check/cli.py), its LCD at http://localhost:8137
#   tools/check/serve.sh start [fresh]    (fresh: a new flash with MuckeFM's instruments)
#   tools/check/serve.sh stop             (saves the flash)
#   tools/check/serve.sh cli ARGS...      (cli.py's commands; screenshots in build/check/live)
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
FW="${FW:-build/check/muckefm-emu.fwsc}"; FLASH=build/check/live/flash.bin
mkdir -p "$ROOT/build/check/live"
case "$1" in
start)
  docker build -q -t muckefm/check -f "$ROOT/docker/check.Dockerfile" "$ROOT/docker" >/dev/null
  if [ "$2" = fresh ] || [ ! -f "$ROOT/$FLASH" ]; then
    MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/m" -v fm1-live-target:/tgt:ro -e PATH=/tgt/release:/usr/bin:/bin -w /m muckefm/check \
      sh -c "python3 tools/check/plugflash.py $FW $FLASH site/plugins/*.kpl"
  fi
  MSYS_NO_PATHCONV=1 docker run -d --rm --name muckefm-emu -p 127.0.0.1:8137:8137 -v "$ROOT:/m" -v fm1-live-target:/tgt:ro \
    -e PATH=/tgt/release:/usr/bin:/bin -w /m muckefm/check \
    fm1-live --fwsc "$FW" --headless --remote 8137 --host 0.0.0.0 --flash "$FLASH" --midi none >/dev/null
  echo "LCD: http://localhost:8137" ;;
stop)
  MSYS_NO_PATHCONV=1 docker exec -w /m muckefm-emu python3 tools/check/cli.py build/check/live quit || true
  docker wait muckefm-emu >/dev/null 2>&1 || true ;;
cli)
  shift; MSYS_NO_PATHCONV=1 docker exec -w /m muckefm-emu python3 tools/check/cli.py build/check/live "$@" ;;
esac
