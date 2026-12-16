#!/bin/sh
# The Companion connects by itself when the FM-1 is plugged in (companion_plug.mjs), on the built site. Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/docker-env.sh"
MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET -v "$ROOT:/m:ro" -w /tmp mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'mkdir t && cd t && npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/check/companion_plug.mjs . && node companion_plug.mjs /m/site'
