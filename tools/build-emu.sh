#!/bin/sh
# Build the fm1-emu command-line emulator in Docker (Rust): tools/fm1-emu/target/release/fm1-emu
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/docker-env.sh"
docker volume create fm1-live-cargo >/dev/null
docker run --rm $DOCKER_NET $DOCKER_ENV $DOCKER_CA -v "$ROOT/tools/fm1-emu:/src" \
  -v fm1-live-cargo:/usr/local/cargo/registry -w /src \
  mcr.microsoft.com/devcontainers/rust:1-bookworm cargo build --release -p fm1-emu
