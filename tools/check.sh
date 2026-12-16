#!/bin/sh
# The operation check: the real firmware (site/demo/firmware/muckefm.fwsc, or $FW) in the emulator, played by a script.
#   tools/check.sh [script.py] [out-dir]     (default: tools/check/run.py, build/check/run)
# Builds fm1-live (tools/fm1-emu) into a Docker volume the first time. Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
SCRIPT="${1:-tools/check/run.py}"; OUT="${2:-build/check/run}"; FW="${FW:-site/demo/firmware/muckefm.fwsc}"
docker volume create fm1-live-cargo >/dev/null; docker volume create fm1-live-target >/dev/null
if ! docker run --rm -v fm1-live-target:/tgt alpine:3 test -x /tgt/release/fm1-live; then
  MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET $DOCKER_ENV $DOCKER_CA -v "$ROOT/tools/fm1-emu:/src" \
    -v fm1-live-cargo:/usr/local/cargo/registry -v fm1-live-target:/tgt -e CARGO_TARGET_DIR=/tgt -w /src \
    mcr.microsoft.com/devcontainers/rust:1-bookworm sh -c 'apt-get update -qq >/dev/null &&
      apt-get install -y -qq pkg-config libasound2-dev libx11-dev libxkbcommon-dev libxcursor-dev libxrandr-dev libxi-dev >/dev/null 2>&1;
      cargo build --release -p fm1-live'
fi
docker build -q $BUILD_ARGS -t muckefm/check -f "$ROOT/docker/check.Dockerfile" "$ROOT/docker" >/dev/null
mkdir -p "$ROOT/$OUT"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/m" -v fm1-live-target:/tgt:ro -e PATH=/tgt/release:/usr/bin:/bin -w /m \
  muckefm/check python3 -u "$SCRIPT" "$FW" "$OUT"
