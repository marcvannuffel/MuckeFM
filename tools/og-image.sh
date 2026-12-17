#!/bin/sh
# Render the share preview web/og.png (1200x630) from web/og.html, in a container.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT/web:/web" mcr.microsoft.com/playwright:v1.49.1-jammy sh -c '
cd /tmp && npm init -y >/dev/null && npm i playwright@1.49.1 >/dev/null 2>&1 && node -e "
const { chromium } = require(\"playwright\");
(async () => { const b = await chromium.launch(); const p = await b.newPage({ viewport: { width: 1200, height: 630 } });
await p.goto(\"file:///web/og.html\"); await p.screenshot({ path: \"/web/og.png\" }); await b.close(); })();"'
echo "web/og.png"
