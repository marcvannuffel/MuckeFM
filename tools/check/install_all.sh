#!/bin/sh
# The installer's "Install everything" sequence (web/install/all.js) against stand-ins for its steps (install_all.mjs). Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/docker-env.sh"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/m:ro" -w /m node:22-bookworm node tools/check/install_all.mjs /m
