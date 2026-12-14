#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The MCP server as a Claude Desktop extension: build/mcpb/muckefm.mcpb (one file; Claude Desktop brings its own Node.js).
# Runs in a container (node:20-slim); the packer is @anthropic-ai/mcpb, pinned here.
#   tools/build-mcpb.sh
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
MCPB_VERSION=2.1.2
mkdir -p "$ROOT/build/mcpb"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/work" -w /tmp node:20-slim sh -ec "
  mkdir b && cd b
  cp -r /work/mcp/src /work/mcp/vendor /work/mcp/dist /work/mcp/docs /work/mcp/package.json /work/mcp/package-lock.json /work/mcp/README.md /work/mcp/manifest.json .
  cp /work/web/icon-512.png icon.png
  cp /work/LICENSE . 2>/dev/null || true
  npm ci --omit=dev --no-audit --no-fund --loglevel=error
  # the serial port's prebuilt parts for the computers Claude Desktop runs on
  for p in win32-x64/node.napi darwin-x64+arm64/node.napi linux-x64/node.napi.glibc; do test -f node_modules/@serialport/bindings-cpp/prebuilds/\$p.node || { echo \"missing prebuild \$p\"; exit 1; }; done
  npx -y @anthropic-ai/mcpb@$MCPB_VERSION validate manifest.json
  npx -y @anthropic-ai/mcpb@$MCPB_VERSION pack . /tmp/muckefm.mcpb
  cp /tmp/muckefm.mcpb /work/build/mcpb/muckefm.mcpb
"
ls -l "$ROOT/build/mcpb/muckefm.mcpb"
