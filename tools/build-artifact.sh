#!/bin/sh
# The web app as a claude.ai artifact (build/webapp-artifact): build/webapp (tools/build-webapp.sh) with the FM-1 view and the demo
# sets always on (an artifact's page gets no query), the demo songs inside the page (it cannot fetch its own .krs files: MFM_DEMOS),
# no service worker or manifest.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
A="$ROOT/build/webapp-artifact"
rm -rf "$A" && cp -r "$ROOT/build/webapp" "$A" && rm -f "$A/sw.js" "$A/manifest.webmanifest" && rm -rf "$A/demo"
python3 - "$A/index.html" "$ROOT/web/demo" <<'PY'
import sys, base64, pathlib, json
p, d = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
s = p.read_text()
demos = {"demo/" + f.name: base64.b64encode(f.read_bytes()).decode() for f in sorted(d.glob("*.krs"))}
s = s.replace("location.hash === '#demo' ? 'song=", "true ? 'song=", 1)
s = s.replace("location.hash === '#demo' ? Promise.all", "true ? Promise.all", 1)
s = s.replace("const FM1 = location.hash === '#fm1'", "const FM1 = true || location.hash === '#fm1'", 1)
s = s.replace("<script src=\"dist/kreisel_audio.js\"></script>", "<script>window.MFM_DEMOS = " + json.dumps(demos) + ";</script>\n<script src=\"dist/kreisel_audio.js\"></script>", 1)
assert s.count("true ? ") >= 2 and "MFM_DEMOS = {" in s and "const FM1 = true" in s
p.write_text(s)
PY
echo "build/webapp-artifact"
