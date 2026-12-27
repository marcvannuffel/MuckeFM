#!/usr/bin/env python3
"""Give Fune's web installer our own name (Fune's TRADEMARK.md: a build of its code gets its own name and logo).
   rebrand_installer.py SITE/install"""
import json, os, re, sys
d = sys.argv[1]
p = os.path.join(d, "index.html")
s = open(p, encoding="utf-8").read()
for a, b in [
    ("<title>Fune Installer</title>", "<title>MuckeFM Installer</title>"),
    ('<link rel="icon" href="icon-192.png">', '<link rel="icon" href="../icon-192.png">'),   # (Fune's mark goes, below: the site's own icon)
    ("</head>", '<link rel="stylesheet" href="mucke.css">\n</head>'),   # (MuckeFM's look: web/install/mucke.css, after Fune's own styles)
    ('content="Install Fune, a small music studio for multiple platforms, on an M-VAVE FM-1 or SMK-37 over USB."',
     'content="Install MuckeFM, a live firmware based on Fune, on an M-VAVE FM-1 over USB."'),
    ('<meta property="og:title" content="Fune Installer">', '<meta property="og:title" content="MuckeFM Installer">'),
    ('<img src="icon-192.png" alt=""><b>Fune</b>', '<a href="../"><b>MUCKE FM / FM-1</b></a>'),
    ('<span class="tag">FM-1 and SMK-37</span>', '<span class="tag">Einlass</span>'),
    ('<p class="lead">Install Fune</p>', '<img class="mlogo" src="logo.svg" alt="MUCKE FM" width="470" height="90"><h1 class="lead">Install.<span>Four steps.</span>One cable.</h1><p class="hw"><b>For the old and the new M-VAVE FM-1</b> – both hardware versions. Chrome or Edge, a USB data cable, about five minutes.</p>'
     '<p class="topnav"><a href="../">Website</a> · <a href="./" aria-current="page">Installer</a> · <a href="../companion/">Companion</a> · <a href="../archiv/">Archiv</a> · '
     '<a href="../cheatsheet.html">Cheatsheet</a> · <a href="https://github.com/marcvannuffel/MuckeFM">GitHub</a></p>'),
    # (Install everything: steps 1 to 3 in one go, web/install/all.js; the steps one by one stay below)
    ('<ol class="steps" id="steps">',
     '<section class="panel" id="sall">\n    <h2><i>1–3</i>All at once</h2>\n'
     '    <p>The firmware (skipped when the FM-1 already runs it), the instruments, the first songs ticked in step 3: one button, about five minutes. '
     'Leave the FM-1 plugged in and not playing; between the steps it restarts by itself. Stopped? Press it again: it goes on where it stopped. The steps one by one are below.</p>\n'
     '    <label class="agree"><input type="checkbox" id="agreeall"><span>At my own risk</span></label>\n'
     '    <p><button class="primary" id="all" disabled>Install everything</button></p>\n'
     '    <progress id="barall" max="100" value="0" hidden></progress>\n    <div id="statusall" role="status" aria-live="polite"></div>\n  </section>\n'
     '  <ol class="steps" id="steps">'),
    ('<p><a href="transfer/">Songs and presets</a>',
     '<p><a href="../companion/#songs">Songs</a> (the Companion) · <a href="../archiv/">presets</a>'),
    ('<div id="status" role="status" aria-live="polite"></div>\n    </div>\n  </section>',
     '<div id="status" role="status" aria-live="polite"></div>\n    </div>\n  </section>\n\n'
     '  <section class="panel" id="s3">\n    <h2><i>02</i>The instruments</h2>\n'
     '    <p id="s3hint">Mutter, Stier, Kiesel, Mops, Nebel: all at once, about a minute. Older versions go out; ours come first. To make room for ours, plugins not from MuckeFM (the three extras, or ones you put on from Fune) may be switched off and erased; then the FM-1 restarts by itself. Where there is room left, three from Fune: Acid (a 303), Macro (eight models after Plaits), Vector (wavetable pads). After step 1 the FM-1 restarts: leave it plugged in, not playing.</p>\n'
     '    <p><button class="primary" id="ins">Install the instruments</button></p>\n'
     '    <progress id="bar2" max="100" value="0" hidden></progress>\n    <div id="status2" role="status" aria-live="polite"></div>\n  </section>\n\n'
     '  <section class="panel" id="s4">\n    <h2><i>03</i>First songs</h2>\n'
     '    <p>Listen, and pick the ones you want. Each goes into a free song slot (the FM-1 has six; nothing is overwritten unless you tick the box under them); the first one is loaded: press PLAY on the FM-1. All played by the instruments of step 2.</p>\n'
     '    <div class="songs">\n'
     + "".join(f'      <div class="songpick"><label><input type="checkbox" class="pick" value="{f}" data-name="{n}" data-slot="{s}"{" checked" if on else ""}> <b>{n}</b> – {w}</label><audio controls preload="none" src="../demo-set/{f}.mp3"></audio></div>\n' for f, n, s, on, w in [
         ("licht", "Licht", "LICHT", 1, "melodic techno, 124 BPM: a rumble, a roller, a build, the drop"),
         ("rost", "Rost", "ROST", 1, "slow, dark and dusty, 74 BPM: a warm dub bass, a thin voice, a record’s crackle"),
         ("brecher", "Brecher", "BRECHER", 1, "drum and bass, 174 BPM: a bass that talks, two drops"),
         ("spirale", "Spirale", "SPIRALE", 1, "modular, progressive goa, 142 BPM: a rolling bass, twelve steps against sixteen"),
         ("mucke-hard", "Beton", "BETON", 1, "hard industrial techno, 146 BPM: a driven kick, the rumble running through"),
         ("vier-muetter", "Vier Mütter", "4 MUETTER", 0, "four djembes at the lake, 112 BPM: a solo that is never the same twice"),
         ("keller", "Keller", "KELLER", 0, "techno, 125 BPM: a dub bass that comes and goes, tuned wood, a wide pad"),
         ("rauch", "Rauch", "RAUCH", 0, "smoky trip hop, 80 BPM: a dusty break, a reed voice, slow strings"),
         ("mucke-techno", "Nachtzug", "NACHTZUG", 0, "techno, 130 BPM: a fat kick, a full rolling bass, a pad, the pump")]) +
     '    </div>\n'
     '    <p class="songfresh"><label><input type="checkbox" id="fresh"> Replace the ones the FM-1 already has with the originals (changes of yours in them are lost; your own songs stay)</label></p>\n'
     '    <p><button class="primary" id="song">Put the songs on the FM-1</button></p>\n'
     '    <div id="status3" role="status" aria-live="polite"></div>\n  </section>\n\n'
     '  <section class="panel" id="s5">\n    <h2><i>04</i>The Companion</h2>\n'
     '    <p>On this phone or computer: help that follows the page you are on, and a recorder with mastering. It connects to the FM-1 by itself.</p>\n'
     '    <p><a class="primary golink" href="../companion/">Open the Companion →</a></p>\n  </section>'),
    ('<section class="panel" id="s1">\n    <p><button', '<section class="panel" id="s1">\n    <h2><i>01</i>The firmware</h2>\n    <p><button'),
    ("</body>", '<script src="next.js"></script>\n<script src="../app/mfm_plugins.js"></script>\n<script type="module" src="instruments.js"></script>\n</body>'),
    ("<p>© 2026 HÜGELTON INSTRUMENTS</p>", "<p>The installer is Fune's, © 2026 Hügelton Instruments, MPL-2.0. MuckeFM is not made or endorsed by Hügelton Instruments or M-VAVE.</p>"),
    ("#status { margin-top: 10px;", "#status, #status2, #status3, #statusall { margin-top: 10px;"),
    ("#status.ok { color: var(--go); } #status.bad { color: var(--stop); }", "#status.ok, #status2.ok, #status3.ok, #statusall.ok { color: var(--go); } #status.bad, #status2.bad, #status3.bad, #statusall.bad { color: var(--stop); } .golink { display: inline-flex; align-items: center; text-decoration: none; font-weight: 600; } #s3.now, #s4.now, #s5.now { border-color: var(--go); box-shadow: 0 0 0 2px var(--go); }"),
    ("<p>Fune is custom firmware (CFW).", "<p>MuckeFM is custom firmware (CFW), based on Fune by Hügelton Instruments; it is not made or endorsed by them."),
]:
    if a not in s:
        sys.exit(f"rebrand: not found: {a[:60]}")
    s = s.replace(a, b)
s = re.sub(r'\s*<img class="hero" src="screens.jpg"[^>]*>', "", s)   # Fune's own screenshots
# (the big step-2 button: shown once the install is done, the bar full and the status "ok")
open(os.path.join(d, "next.js"), "w").write("""// MuckeFM: once the firmware is in, step 2 (the instruments) lit and in view
(function () {
  var st = document.getElementById("status"), bar = document.getElementById("bar");
  new MutationObserver(function () {
    if (st.className === "ok" && bar && !document.documentElement.classList.contains("allrun") && +bar.value >= +bar.max) {
      var s3 = document.getElementById("s3"); s3.classList.add("now"); s3.scrollIntoView({ behavior: "smooth", block: "center" });
    }
  }).observe(st, { childList: true, characterData: true, subtree: true, attributes: true });
})();
""")
# the package shown as MuckeFM and its version (its identity FM-1_6633AABBCC: version AA.BB.CC), not a build number
pj_ = os.path.join(d, "page.js"); ps = open(pj_, encoding="utf-8").read()
a = "build: (n) => ` → build ${n}`,"
if a not in ps: sys.exit("rebrand: page.js build line not found")
ps = ps.replace(a, "build: (n) => /^6633\\d{6}$/.test(n) ? ` → MuckeFM ${+n.slice(4, 6)}.${+n.slice(6, 8)}.${+n.slice(8)}` : ` → build ${n}`,", 1)
# what the FM-1 runs now beside what is to come (its identity, as the update loader reads it): an update said as one
b = '$("found").append(d, chosen ? T.build(chosen.product.split("_").pop()) : "");'
if b not in ps: sys.exit("rebrand: page.js found line not found")
ps = ps.replace(b, b + """
  { const now = (dev.id.text || "").split("_").pop(), mf = (n) => /^6633\\d{6}$/.test(n) ? `MuckeFM ${+n.slice(4, 6)}.${+n.slice(6, 8)}.${+n.slice(8)}` : null;   /* (MuckeFM) */
    const s = document.createElement("small"); s.className = "nowfw";
    s.textContent = chosen && now === chosen.product.split("_").pop() ? "This FM-1 already runs it: install again only to repair."
      : mf(now) ? `This FM-1 runs ${mf(now)} – an update.` : `This FM-1 runs another firmware (${dev.id.text || "unknown"}).`;
    $("found").dataset.fw = chosen && now === chosen.product.split("_").pop() ? "current" : "other";   /* (Install everything skips step 1) */
    $("found").dataset.name = chosen ? mf(chosen.product.split("_").pop()) || "" : "";
    $("found").append(s); }""", 1)
c = '"No device. Check the cable, close other MIDI apps, Connect again."'
if c not in ps: sys.exit("rebrand: page.js notfound line not found")
ps = ps.replace(c, '"No device. Check the cable; close the Companion and Archiv tabs and other MIDI apps, then Connect again. Android: unplug and plug in once."', 1)
c = '"Allow MIDI access, then Connect again."'
if c not in ps: sys.exit("rebrand: page.js allow line not found")
ps = ps.replace(c, '"The browser blocks MIDI for this page (asked a few times and closed, Chrome blocks it for a while). Tap the icon left of the address, Permissions (Site settings): MIDI devices → Allow, or Reset permissions. Reload, then Connect."', 1)
open(pj_, "w", encoding="utf-8").write(ps)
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
    it["version"] = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "VERSION")).read().strip() + " Alpha"   # (MuckeFM's number, not Fune's)
json.dump(pk, open(pj, "w"), indent=1, ensure_ascii=False)
left = [l for l in s.splitlines() if "Fune" in l and "based on Fune" not in l]
print("rebranded; lines still naming Fune:", len(left))
