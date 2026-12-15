#!/bin/sh
# Build Fune's FM-1 image in Docker.
#   tools/build-fm1.sh            image for a real FM-1
#   EMU=1 tools/build-fm1.sh      image for fm1-emu (boot check off: never install on a device)
# Needs the JieLi Linux toolchain in $JIELI_TOOLCHAIN (default ~/.jieli/toolchain)
# and, for the installable .fwsc, the JieLi AC79 SDK in $AC79_SDK (default ~/.jieli/ac79-sdk).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
TC="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
[ -f "$TC/pi32v2/bin/clang" ] || { echo "no JieLi toolchain in $TC"; exit 1; }
SDK="${AC79_SDK:-$HOME/.jieli/ac79-sdk}"
SDKV=""; [ -d "$SDK" ] && SDKV="-v $SDK:/opt/ac79-sdk:ro -e AC79_SDK=/opt/ac79-sdk"
docker build -q $BUILD_ARGS -t fm1-live/build -f "$ROOT/docker/fm1-build.Dockerfile" "$ROOT/docker" >/dev/null
# (MuckeFM) the build's name (the console's ver, the website's version.json: the Archiv offers an update when they differ) and the
# WebUSB landing page a browser offers when the FM-1 is plugged in
# MuckeFM's version: the file VERSION (semver: a fix the last number, new things the middle one, a break such as a new song
# format the first). The build's name carries it: 0.1.0-2026.12.13-abc1234
MUCKEFM_VERSION="$(tr -d ' \r\n' < "$ROOT/VERSION")"
# The date and commit are those of the last change in build/fune-src to what goes into the image (not the website's, the docs' or
# the web app's), so a new website alone offers no update; uncommitted changes there add -dirty
FWPATHS="src third_party platforms/fm1hw platforms/fm1 platforms/targets platforms/platforms.toml tools assets plugins extern sdk CMakeLists.txt"
FWREV="$(git -C "$FUNE" log -1 --format=%cd-%h --date=format:%Y.%m.%d -- $FWPATHS 2>/dev/null || true)"
[ -n "$FWREV" ] && [ -n "$(git -C "$FUNE" status --porcelain --untracked-files=no -- $FWPATHS 2>/dev/null)" ] && FWREV="$FWREV-dirty"
MUCKEFM_BUILD="${MUCKEFM_BUILD:-$MUCKEFM_VERSION-${FWREV:-$(date +%Y.%m.%d)}}"
MUCKEFM_WEBUSB_URL="${MUCKEFM_WEBUSB_URL-marcvannuffel.github.io/MuckeFM/companion/}"   # (desktop Chrome offers the Companion when the FM-1 is plugged in; MUCKEFM_WEBUSB_URL= turns it off)
MUCKEFM_PRODUCT="${MUCKEFM_PRODUCT:-FM-1_6633$(echo "$MUCKEFM_VERSION" | awk -F. '{printf "%02d%02d%02d", $1, $2, $3}')}"   # the package's identity: FM-1_6633 + the version (0.1.0 = 000100), no other firmware's (Firmware Hub catalog, 2026-12-13)
MUCKEFM_USB_NAME="${MUCKEFM_USB_NAME:-MuckeFM}"   # the name phones and computers show for the FM-1 on USB (one word: no spaces)
mkdir -p "$ROOT/build"; printf '%s\n' "$MUCKEFM_BUILD" > "$ROOT/build/fm1-build.txt"
docker run --rm $DOCKER_NET $DOCKER_ENV \
  -e MUCKEFM_BUILD="$MUCKEFM_BUILD" -e MUCKEFM_VERSION="$MUCKEFM_VERSION" -e MUCKEFM_PRODUCT="$MUCKEFM_PRODUCT" -e MUCKEFM_USB_NAME="$MUCKEFM_USB_NAME" -e MUCKEFM_WEBUSB_URL="$MUCKEFM_WEBUSB_URL" \
  -v "$FUNE:/work" -v "$TC:/opt/jieli:ro" \
  -e JIELI_TOOLCHAIN=/opt/jieli -e JIELI_DOCKER=0 $SDKV \
  -e MUCKEFM_DUAL -e MUCKEFM_CPU1_TEST -e MUCKEFM_CLOCK_320 -e MUCKEFM_CPU1_AUDIO -e MUCKEFM_AUDIO_PROF -e FM1_CPU1_USTACK_BYTES -e KREISEL_FM1_BOOTCHECK="$([ "${EMU:-0}" = 1 ] && echo 0 || echo 1)" \
  fm1-live/build sh platforms/fm1hw/build.sh
