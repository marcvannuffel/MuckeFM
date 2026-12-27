#!/bin/sh
# Build the static website in site/: the web demo (fm1-emu in the browser, running our firmware)
# and the web installer. Builds the device image first (tools/build-fm1.sh).
#   tools/build-web.sh && (cd site && python3 -m http.server 8642)
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
# the Python and Node steps in a container too (this machine has neither): ROOT as /m
inbox() { docker run --rm -i $DOCKER_NET $DOCKER_ENV -v "$ROOT:/m" -w /m node:22-bookworm "$@"; }
# always the device image (boot check on): never ship an EMU=1 build
EMU=0 "$ROOT/tools/build-fm1.sh"
FWSC="$FUNE/build/fm1/kreisel.fwsc"
rm -rf "$ROOT/site" && mkdir -p "$ROOT/site"
# demo: the emulator's page built to WebAssembly, with our catalog and package
docker volume create fm1-live-cargo >/dev/null
docker run --rm $DOCKER_NET $DOCKER_ENV $DOCKER_CA -v "$ROOT/tools/fm1-emu:/src" -v "$ROOT/site:/site" \
  -v fm1-live-cargo:/usr/local/cargo/registry -w /src mcr.microsoft.com/devcontainers/rust:1-bookworm \
  sh -c 'rustup target add wasm32-unknown-unknown >/dev/null 2>&1; bash web/build.sh /site/demo'
mkdir -p "$ROOT/site/demo/firmware"
cp "$ROOT/web/demo-firmwares.json" "$ROOT/site/demo/firmwares.json"
cp "$FWSC" "$ROOT/site/demo/firmware/muckefm.fwsc"
# (FM-1 SID is a submodule the emulator's build leaves out: its links go to the emulator's own site)
sed -i 's#href="fm1-sid/"#href="https://joakimeriksson.github.io/fm1-emu/fm1-sid/"#g' "$ROOT/site/demo/index.html"
# installer: Fune's web installer with our package (rebranding follows once the name is fixed)
docker build -q $BUILD_ARGS -t fm1-live/build -f "$ROOT/docker/fm1-build.Dockerfile" "$ROOT/docker" >/dev/null
docker run --rm $DOCKER_NET $DOCKER_ENV -v "$FUNE:/work" -v "$ROOT/site:/site" \
  fm1-live/build bash platforms/web/installer/build.sh /site/install
inbox python3 tools/rebrand_installer.py site/install
cp "$ROOT/web/install/instruments.js" "$ROOT/web/install/pass.js" "$ROOT/web/install/all.js" "$ROOT/web/install/mucke.css" "$ROOT/web/install/logo.svg" "$ROOT/site/install/"   # (step 2 on the installer page: the instruments)
cp "$ROOT/web/index.html" "$ROOT/web/cheatsheet.html" "$ROOT/web/dice.webp" "$ROOT/web/dice-still.png" "$ROOT/site/"
sed -i -E "s/(\"softwareVersion\": \")[0-9.]+/\1$(cat "$ROOT/VERSION")/" "$ROOT/site/index.html"   # (what search engines read)
mkdir -p "$ROOT/site/films" && cp "$ROOT/docs/hub/hochofen.mp4" "$ROOT/docs/hub/patina.mp4" "$ROOT/docs/hub/song-dice.mp4" "$ROOT"/docs/hub/how-to-*.mp4 "$ROOT"/web/films/*.webp "$ROOT/site/films/"   # (the films, to link and to watch in the browser)
mkdir -p "$ROOT/site/schemes" && cp "$ROOT"/web/schemes/*.svg "$ROOT/site/schemes/"   # (tools/schemes.sh)
mkdir -p "$ROOT/site/guide" && cp -r "$ROOT"/web/guide/. "$ROOT/site/guide/"   # (the user guide; its screens: tools/guide-shots.sh)
# the firmware's build, for the Archiv's update check (the console's ver says the FM-1's)
printf '{"build": "%s"}\n' "$(cat "$ROOT/build/fm1-build.txt")" > "$ROOT/site/version.json"
# archive: Fune's transfer page (slots <-> files; MuckeFM: while playing, and over WebUSB on a phone)
mkdir -p "$ROOT/site/archiv" "$ROOT/site/plugins" "$ROOT/site/demo-set"
# the Archiv: our page (web/archiv: the FM-1 and a library kept in this browser, share / download) on Fune's transfer.js
cp "$FUNE"/platforms/web/transfer/transfer.js "$FUNE"/platforms/web/transfer/usbserial.js "$ROOT"/web/archiv/* "$ROOT/site/archiv/"
cp "$ROOT/web/icon-192.png" "$ROOT/web/icon-512.png" "$ROOT/site/"   # (our own: Fune's mark is Fune's)
# the companion (web/companion: live help over the console, recording, master, share; a PWA) on Fune's transfer.js
mkdir -p "$ROOT/site/companion" "$ROOT/site/lib"
cp "$ROOT"/web/lib/* "$ROOT/site/lib/"   # (the store and the audio the Archiv and the Companion share; LAME for MP3, LGPL)
cp "$FUNE"/platforms/web/transfer/transfer.js "$FUNE"/platforms/web/transfer/usbserial.js "$ROOT"/web/companion/* "$ROOT/site/companion/"
sed -i "s|src=\"companion.js\"|src=\"companion.js?v=$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || date +%s)\"|" "$ROOT/site/companion/index.html"   # (a new build: a new script address, no stale copy)
# the guide says the firmware's version
sed -i -E "s/firmware [0-9.]+ alpha/firmware $(cat "$ROOT/VERSION") alpha/g" "$ROOT"/site/guide/*.html
# the plugins and the demo set
"$ROOT/tools/build-kpl.sh" >/dev/null
cp "$ROOT"/build/kpl/*.kpl "$ROOT/site/plugins/"
cp "$ROOT"/web/demo/*.krs "$ROOT"/web/demo/*.mp3 "$ROOT/site/demo-set/"
# the app: Fune's web app with MuckeFM (tools/build-webapp.sh)
"$ROOT/tools/build-webapp.sh" >/dev/null
cp -r "$ROOT/build/webapp" "$ROOT/site/app"
# extras from Fune's catalog the installer puts on after ours, where there is room: the ones that make sense for MuckeFM (Acid, a 303;
# Macro, Plaits' eight models for stabs, chords, FM, noise; Vector, moving wavetable pads). Mini and Ensemble would double Mops and Nebel,
# and E.Piano was too tame for it.
mkdir -p "$ROOT/site/plugins/extra"
for e in acid-2 macro-3 vector-3; do cp "$FUNE/extern/fune-plugins/catalog/kpl/$e.kpl" "$ROOT/site/plugins/extra/${e%-*}.kpl"; done
# the app's Plugins sheet (app/#plugins) offers our plugins with one click each: window.MFM_PLUGINS
inbox python3 - site <<'PY'
import json, os, sys
names = {"dfam": "Mutter", "taurus": "Stier", "plaits": "Kiesel", "mops": "Mops", "nebel": "Nebel"}
site = sys.argv[1]
ks = [k for k in ("dfam", "taurus", "plaits", "mops", "nebel") if os.path.exists(os.path.join(site, "plugins", k + ".kpl"))]
lst = [{"name": names.get(k, k), "url": "../plugins/%s.kpl" % k} for k in ks]
open(os.path.join(site, "app", "mfm_plugins.js"), "w").write("window.MFM_PLUGINS = %s;\n" % json.dumps(lst, ensure_ascii=False))
PY
# the instruments' versions (plugins/versions.json), read from the .kpl headers: the Archiv and the Companion compare them with the FM-1's
inbox node --input-type=module -e '
import { readFileSync, writeFileSync } from "node:fs";
const P = await import(process.argv[1] + "/app/fm1_plugins.js");
const names = { dfam: "Mutter", taurus: "Stier", plaits: "Kiesel", mops: "Mops", nebel: "Nebel" };
const out = Object.entries(names).map(([f, name]) => { const k = P.parseKpl(readFileSync(process.argv[1] + "/plugins/" + f + ".kpl")); return { name, file: f + ".kpl", uid: k.uidText, version: k.version }; });
writeFileSync(process.argv[1] + "/plugins/versions.json", JSON.stringify(out, null, 1) + "\n");
console.log("plugins/versions.json: " + out.map((x) => x.name + " v" + x.version).join(", "));
' /m/site
sh "$ROOT/mcp/build-songtool.sh" >/dev/null 2>&1 || { echo "mcp/build-songtool.sh failed" >&2; exit 1; }   # (the MCP server's song core: the firmware's own, or it drops what it does not know from a song)
inbox node mcp/sync-docs.mjs >/dev/null   # (the MCP server's docs, from the same sources)
# the MCP server as a Claude Desktop extension (the Companion's tab 6 links it), after the docs above
sh "$ROOT/tools/build-mcpb.sh" >/dev/null
mkdir -p "$ROOT/site/mcp" && cp "$ROOT/build/mcpb/muckefm.mcpb" "$ROOT/site/mcp/"
cp "$ROOT/web/og.png" "$ROOT/site/"   # (the share preview; its source: web/og.html, tools/og-image.sh)
inbox node tools/seo.mjs site   # (titles, descriptions, share previews, sitemap.xml, llms.txt)
echo "site/: app/ (MuckeFM in the browser), demo/ (web demo), install/ (installer), archiv/ (transfer), plugins/, demo-set/"
