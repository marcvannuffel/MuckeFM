#!/bin/sh
# The installer's First songs step (installer_songs.mjs), on the built site; a picture of it in build/check. Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/docker-env.sh"
mkdir -p "$ROOT/build/check"
MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET -v "$ROOT:/m:ro" -v "$ROOT/build/check:/out" -w /tmp mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'mkdir t && cd t && npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/check/installer_songs.mjs . && node installer_songs.mjs /m/site'
