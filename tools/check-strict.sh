#!/bin/sh
# A check (tools/check/*.py) in an emulator that says what an FM-1 faults on and the plain one lets pass: an access below 0x10000 (an empty pointer).
#   FW=build/check/muckefm-emu.fwsc tools/check-strict.sh tools/check/dice_board.py build/check/dice_board
# "NULL-PAGE" in the emulator's log is a crash on the device. Run it over every image before it goes to one. FM1_STRICT=1: misaligned accesses too (slower).
# The emulator is a copy of tools/fm1-emu in build/emu-null, the submodule stays as it is. Docker only.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SCRIPT="${1:-tools/check/dice_board.py}"; OUT="${2:-build/check/strict}"; FW="${FW:-build/check/muckefm-emu.fwsc}"
export MSYS_NO_PATHCONV=1
docker volume create fm1-live-cargo >/dev/null; docker volume create fm1-null-target >/dev/null
if ! docker run --rm -v fm1-null-target:/tgt alpine:3 test -x /tgt/release/fm1-live; then
  mkdir -p "$ROOT/build/emu-null"
  for d in crates isa Cargo.toml Cargo.lock; do cp -r "$ROOT/tools/fm1-emu/$d" "$ROOT/build/emu-null/"; done
  docker run --rm -i -v "$ROOT/build/emu-null:/e" python:3.12-slim python - <<'PY'
P='/e/crates/fm1-soc/src/lib.rs'; s=open(P,encoding='utf-8').read()
for f,k in (('    fn read32_slow(&mut self, addr: u32) -> u32 {\n','read'),('    fn write32_slow(&mut self, addr: u32, value: u32) {\n','write')):
    assert s.count(f)==1
    s=s.replace(f,f+'        if addr < 0x10000 { println!("NULL-PAGE %s at {addr:#07x}, {} cycles", self.periph.cycles); }\n'%k)
open(P,'w',encoding='utf-8').write(s)
PY
  docker run --rm -v "$ROOT/build/emu-null:/src" -v fm1-live-cargo:/usr/local/cargo/registry -v fm1-null-target:/tgt -e CARGO_TARGET_DIR=/tgt -w /src \
    mcr.microsoft.com/devcontainers/rust:1-bookworm sh -c 'apt-get update -qq >/dev/null &&
      apt-get install -y -qq pkg-config libasound2-dev libx11-dev libxkbcommon-dev libxcursor-dev libxrandr-dev libxi-dev >/dev/null 2>&1;
      cargo build --release -p fm1-live'
fi
mkdir -p "$ROOT/$OUT"
docker run --rm ${FM1_STRICT:+-e FM1_STRICT=1 -e FM1_STRICT_LOG=1} -v "$ROOT:/m" -v fm1-null-target:/tgt:ro -e PATH=/tgt/release:/usr/bin:/bin -w /m \
  muckefm/check python3 -u "$SCRIPT" "$FW" "$OUT"
