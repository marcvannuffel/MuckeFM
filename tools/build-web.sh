#!/bin/sh
# Build the static website in site/: the web demo (fm1-emu in the browser, running our firmware)
# and the web installer. Builds the device image first (tools/build-fm1.sh).
#   tools/build-web.sh && (cd site && python3 -m http.server 8642)
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
# always the device image (boot check on): never ship an EMU=1 build
EMU=0 "$ROOT/tools/build-fm1.sh"
FWSC="$ROOT/extern/Fune/build/fm1/kreisel.fwsc"
rm -rf "$ROOT/site" && mkdir -p "$ROOT/site"
# demo: the emulator's page built to WebAssembly, with our catalog and package
docker volume create fm1-live-cargo >/dev/null
docker run --rm $DOCKER_NET $DOCKER_ENV $DOCKER_CA -v "$ROOT/tools/fm1-emu:/src" -v "$ROOT/site:/site" \
  -v fm1-live-cargo:/usr/local/cargo/registry -w /src mcr.microsoft.com/devcontainers/rust:1-bookworm \
  sh -c 'rustup target add wasm32-unknown-unknown >/dev/null 2>&1; bash web/build.sh /site/demo'
mkdir -p "$ROOT/site/demo/firmware"
cp "$ROOT/web/demo-firmwares.json" "$ROOT/site/demo/firmwares.json"
cp "$FWSC" "$ROOT/site/demo/firmware/muckefm.fwsc"
# installer: Fune's web installer with our package (rebranding follows once the name is fixed)
docker build -q $BUILD_ARGS -t fm1-live/build -f "$ROOT/docker/fm1-build.Dockerfile" "$ROOT/docker" >/dev/null
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT/extern/Fune:/work" -v "$ROOT/site:/site" \
  fm1-live/build bash platforms/web/installer/build.sh /site/install
python3 "$ROOT/tools/rebrand_installer.py" "$ROOT/site/install"
cp "$ROOT/web/index.html" "$ROOT/site/index.html"
echo "site/: demo/ (web demo), install/ (installer)"
