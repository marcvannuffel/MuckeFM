#!/bin/sh
# The Firmware Hub's card docs/hub/card.png (768 x 768): tools/hub/card.html with three of the guide's screens (web/guide/img: run
# tools/guide-shots.sh first) as S1-S3, rendered in a headless browser (Docker, Playwright) by render-card.mjs.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
. "$ROOT/tools/docker-env.sh"; export MSYS_NO_PATHCONV=1
mkdir -p build/hub/out
cp tools/hub/card.html tools/hub/card.css build/hub/; cp web/install/logo.svg build/hub/
cp web/guide/img/sound.png build/hub/out/S1.png; cp web/guide/img/livefx.png build/hub/out/S2.png; cp web/guide/img/live.png build/hub/out/S3.png
docker run --rm $DOCKER_NET -v "$ROOT:/m" -w /tmp/c mcr.microsoft.com/playwright:v1.49.1-noble \
  sh -c 'npm init -y >/dev/null && npm i -s playwright@1.49.1 >/dev/null && cp /m/tools/hub/render-card.mjs . && node render-card.mjs'
cp build/hub/card.png docs/hub/card.png
echo docs/hub/card.png
