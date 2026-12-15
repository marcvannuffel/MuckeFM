#!/bin/sh
# MuckeFM in the browser: Fune's web app (platforms/web, WebAssembly) built from build/fune-src (our patches) with our plugins
# built in (EXTRA_PLUGINS) -> build/webapp/ (app.html as index.html, dist/, the demo set). Docker: muckefm/dev for the fonts and
# tables (native), emscripten/emsdk for the module.
#   tools/build-webapp.sh && (cd build/webapp && python3 -m http.server 8643)   then /?song=demo/mucke-acid.krs&live=1
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work/build/fune-src muckefm/dev sh -c '
  cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build build/native --target kreisel_fonts kreisel_fx_tables -j"$(nproc)" >/dev/null
  mkdir -p build/gen && cp -r build/native/gen/. build/gen/'
EXTRA="dfam=/work/plugins/dfam/dfam.c taurus=/work/plugins/taurus/taurus.c plaits=/work/plugins/plaits/plaits.c mops=/work/plugins/mops/mops.c nebel=/work/plugins/nebel/nebel.c"
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$ROOT:/work" -w /work/build/fune-src -e EXTRA_PLUGINS="$EXTRA" emscripten/emsdk:latest \
  sh -c 'sh platforms/web/build.sh'
W="$ROOT/build/webapp"
rm -rf "$W" && mkdir -p "$W/dist" "$W/demo" "$W/transfer"
cp "$FUNE"/platforms/web/dist/kreisel.js "$FUNE"/platforms/web/dist/kreisel_audio.js "$FUNE"/platforms/web/dist/version.js "$W/dist/"
for f in manifest.webmanifest icon.svg icon-180.png icon-192.png icon-512.png sw.js fm1_plugins_sheet.js fm1_plugins.js fune_library.js; do cp "$FUNE/platforms/web/$f" "$W/"; done
cp "$FUNE"/platforms/web/transfer/*.js "$W/transfer/"
sed 's|<title>Fune</title>|<title>MuckeFM</title>\n<meta name="claude:search" content="MuckeFM, a live firmware for the M-VAVE FM-1 groovebox, running in the browser: four tracks with a drum synth, acid bass line, bass and drums, a live mode to launch scenes, mute tracks and turn macros, an on-screen keyboard. A groovebox or sequencer app in a dark studio look.">|' "$FUNE/platforms/web/app.html" > "$W/index.html"
cp "$ROOT"/web/demo/*.krs "$W/demo/"
echo "build/webapp: index.html (#demo, or ?song=demo/licht.krs&page=song)"
