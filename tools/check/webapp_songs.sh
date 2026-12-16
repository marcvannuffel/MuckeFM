#!/bin/sh
# The browser FM-1's song bar (webapp_songs.mjs), on the built site; pictures in build/check/webapp. Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/docker-env.sh"
mkdir -p "$ROOT/build/check/webapp"
MSYS_NO_PATHCONV=1 docker run --rm -e APP $DOCKER_NET -v "$ROOT:/m:ro" -v "$ROOT/build/check:/out" -w /tmp mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'mkdir t && cd t && npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/check/webapp_songs.mjs . && node webapp_songs.mjs "${APP:-/m/site/app}"'
