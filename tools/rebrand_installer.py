#!/usr/bin/env python3
"""Give Fune's web installer our own name (Fune's TRADEMARK.md: a build of its code gets its own name and logo).
   rebrand_installer.py SITE/install"""
import json, os, re, sys
d = sys.argv[1]
p = os.path.join(d, "index.html")
s = open(p, encoding="utf-8").read()
for a, b in [
    ("<title>Fune Installer</title>", "<title>MuckeFM Installer</title>"),
    ("</head>", "<style>:root { --go: #c8ff00; --bg: #000; } .bar b { letter-spacing: .12em; text-transform: uppercase; }</style>\n</head>"),
    ('content="Install Fune, a small music studio for multiple platforms, on an M-VAVE FM-1 or SMK-37 over USB."',
     'content="Install MuckeFM, a live firmware based on Fune, on an M-VAVE FM-1 over USB."'),
    ('<meta property="og:title" content="Fune Installer">', '<meta property="og:title" content="MuckeFM Installer">'),
    ('<img src="icon-192.png" alt=""><b>Fune</b>', '<b>MuckeFM</b>'),
    ('<p class="lead">Install Fune</p>', '<p class="lead">Install MuckeFM</p><p><b>For the old and the new M-VAVE FM-1</b> – both hardware versions.</p>'),
    ('<p><a href="transfer/">Songs and presets</a>',
     '<p class="lead" style="font-size:1rem;margin-top:24px">Next: <a href="../app/#plugins-alle">step 2 – install all engines (Mutter, Stier, Kiesel, Mops, Nebel)</a></p>\n    <p><a href="../archiv/">Songs and presets</a>'),
    ("<p>Fune is custom firmware (CFW).", "<p>MuckeFM is custom firmware (CFW), based on Fune by Hügelton Instruments; it is not made or endorsed by them."),
]:
    if a not in s:
        sys.exit(f"rebrand: not found: {a[:60]}")
    s = s.replace(a, b)
s = re.sub(r'\s*<img class="hero" src="screens.jpg"[^>]*>', "", s)   # Fune's own screenshots
open(p, "w", encoding="utf-8").write(s)
for f in ("icon-192.png", "screens.jpg"):
    if os.path.exists(os.path.join(d, f)):
        os.remove(os.path.join(d, f))
pj = os.path.join(d, "packages.json")
pk = json.load(open(pj))
items = pk if isinstance(pk, list) else pk.get("packages", [])
for it in items:
    if it.get("file", "").startswith("fune-"):
        new = "muckefm-" + it["file"][len("fune-"):]
        os.rename(os.path.join(d, it["file"]), os.path.join(d, new))
        it["file"] = new
json.dump(pk, open(pj, "w"), indent=1, ensure_ascii=False)
left = [l for l in s.splitlines() if "Fune" in l and "based on Fune" not in l]
print("rebranded; lines still naming Fune:", len(left))
