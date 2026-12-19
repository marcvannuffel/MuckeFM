#!/bin/sh
# The installer's step 2 (web/install/pass.js) on a simulated FM-1, every install history of the published plugin sets: no run may
# stop with "no room" while room could be made (plugin_room.mjs). Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/docker-env.sh"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/m:ro" -w /m node:22-bookworm node tools/check/plugin_room.mjs /m
