#!/bin/sh
# The user guide's screens: web/guide/img/*.png, taken from the web app (build/webapp: run tools/build-webapp.sh first) in a
# headless browser (Docker, Playwright). tools/guide/shots.mjs says which page each one is.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
[ -f "$ROOT/build/webapp/index.html" ] || { echo "no build/webapp: tools/build-webapp.sh first"; exit 1; }
MSYS_NO_PATHCONV=1 docker run --rm $DOCKER_NET -v "$ROOT:/m" -w /tmp/shots mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/guide/shots.mjs . && node shots.mjs /m/build/webapp /m/web/guide/img'
