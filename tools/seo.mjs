// The website's search and share data, set after the build (tools/build-web.sh): a title, a description,
// a canonical address and the share preview (Open Graph, Twitter) on every page, also on the pages that come
// from Fune and the emulator (their tags point to their own sites); then sitemap.xml, llms.txt and llms-full.txt.
//   node tools/seo.mjs site
import { readFileSync, writeFileSync, existsSync, copyFileSync } from "node:fs";
import { join } from "node:path";

const SITE = process.argv[2] || "site";
const BASE = "https://marcvannuffel.github.io/MuckeFM/";
const IMAGE = BASE + "og.png";
const VERSION = readFileSync("VERSION", "utf8").trim();

// path in site/ -> its address, title, description; index: in the sitemap
const PAGES = [
  { file: "index.html", url: "", index: 1,
    title: "MuckeFM – live groovebox firmware for the M-VAVE FM-1",
    desc: "Free, open-source live firmware for the M-VAVE FM-1 pocket synth: four tracks, five synth and drum engines, scenes, a song chain, Song Dice and a live mode. Flash it from the browser over USB." },
  { file: "install/index.html", url: "install/", index: 1,
    title: "Install MuckeFM on the M-VAVE FM-1 – web installer",
    desc: "Flash MuckeFM onto the old or the new M-VAVE FM-1 from Chrome or Edge over USB, then add the five instruments and the demo songs. Nothing to download." },
  { file: "guide/index.html", url: "guide/", index: 1,
    title: "MuckeFM user guide – every page and key on the FM-1",
    desc: "The MuckeFM user guide: every page, key and combination of the live firmware for the M-VAVE FM-1, with screens." },
  { file: "guide/song.html", url: "guide/song.html", index: 1,
    title: "A song from scratch on the FM-1 – MuckeFM user guide",
    desc: "How to make a whole song on the M-VAVE FM-1 with MuckeFM: a skeleton from Groove, your own parts, scenes and the chain, the mix and a recording." },
  { file: "cheatsheet.html", url: "cheatsheet.html", index: 1,
    title: "MuckeFM cheatsheet – every key combination of the FM-1 firmware",
    desc: "The printable MuckeFM cheatsheet for the M-VAVE FM-1: pages, keys and combinations, live mode, scenes, patterns and the song chain." },
  { file: "companion/index.html", url: "companion/", index: 1,
    title: "MuckeFM Companion – help, recording and songs beside the FM-1",
    desc: "A web app beside the M-VAVE FM-1: help for the page you are on, stereo recording over USB, mastering and sharing, the song slots, updates, and Claude to build songs." },
  { file: "archiv/index.html", url: "archiv/", index: 1,
    title: "MuckeFM Archiv – songs and presets of the FM-1",
    desc: "Back up, load and share the songs and presets of your M-VAVE FM-1 from the browser, over USB, also from a phone." },
  { file: "app/index.html", url: "app/", index: 1,
    title: "MuckeFM in the browser – play the FM-1 firmware without a device",
    desc: "The MuckeFM firmware running in the browser: the demo songs, the five instruments, scenes and the live mode, played with the keyboard." },
  { file: "demo/index.html", url: "demo/", index: 1,
    title: "FM-1 emulator running MuckeFM",
    desc: "The M-VAVE FM-1 emulated in the browser (fm1-emu), its CPU, screen and audio in WebAssembly, running the MuckeFM firmware unchanged." },
  // helper pages: kept out of the search results
  { file: "install/transfer/index.html", url: "install/transfer/", noindex: 1 },
  { file: "demo/dev/index.html", url: "demo/dev/", noindex: 1 },
  { file: "demo/smk37/index.html", url: "demo/smk37/", noindex: 1 },
];

const esc = (s) => s.replace(/&/g, "&amp;").replace(/"/g, "&quot;").replace(/</g, "&lt;");
const DROP = [
  /[ \t]*<meta\s+name="description"[^>]*>\s*/gi,
  /[ \t]*<meta\s+name="robots"[^>]*>\s*/gi,
  /[ \t]*<meta\s+property="og:[^"]*"[^>]*>\s*/gi,
  /[ \t]*<meta\s+name="twitter:[^"]*"[^>]*>\s*/gi,
  /[ \t]*<link\s+rel="canonical"[^>]*>\s*/gi,
];

for (const p of PAGES) {
  const path = join(SITE, p.file);
  if (!existsSync(path)) { console.error("seo: missing " + p.file); process.exit(1); }
  let html = readFileSync(path, "utf8");
  html = html.replace(/"softwareVersion": "[^"]*"/, `"softwareVersion": "${VERSION}"`);   // (the start page's structured data)
  for (const re of DROP) html = html.replace(re, "");
  let head;
  if (p.noindex) {
    head = '<meta name="robots" content="noindex">';
  } else {
    const url = BASE + p.url;
    head = [
      `<meta name="description" content="${esc(p.desc)}">`,
      `<link rel="canonical" href="${url}">`,
      `<meta property="og:type" content="website">`,
      `<meta property="og:site_name" content="MuckeFM">`,
      `<meta property="og:title" content="${esc(p.title)}">`,
      `<meta property="og:description" content="${esc(p.desc)}">`,
      `<meta property="og:url" content="${url}">`,
      `<meta property="og:image" content="${IMAGE}">`,
      `<meta property="og:image:width" content="1200">`,
      `<meta property="og:image:height" content="630">`,
      `<meta property="og:image:alt" content="MuckeFM, live firmware for the M-VAVE FM-1">`,
      `<meta name="twitter:card" content="summary_large_image">`,
    ].join("\n");
  }
  if (!/<title>[^<]*<\/title>/.test(html)) { console.error("seo: no <title> in " + p.file); process.exit(1); }
  html = html.replace(/<title>[^<]*<\/title>/, (t) => (p.title ? `<title>${esc(p.title)}</title>` : t) + "\n" + head);
  writeFileSync(path, html);
}

const day = new Date().toISOString().slice(0, 10);
writeFileSync(join(SITE, "sitemap.xml"),
  '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' +
  PAGES.filter((p) => p.index).map((p) => `  <url><loc>${BASE + p.url}</loc><lastmod>${day}</lastmod></url>`).join("\n") +
  "\n</urlset>\n");

// for language models: what it is and where to read on (llmstxt.org); the full answers: HELP.md
writeFileSync(join(SITE, "llms.txt"), `# MuckeFM

> Free, open-source live groovebox firmware for the M-VAVE FM-1 pocket synth (old and new model), version ${VERSION}. Built on Fune by Hügelton Instruments. Unofficial: not a product of M-VAVE or Hügelton Instruments.

MuckeFM turns the FM-1 into a four-track groovebox for playing live: any of five instruments on any track, eight patterns (A–H) per track, sixteen scenes, a song chain of up to 64 steps, a live mode (scenes on the white keys, mutes, macros), live effects, per-step chance and parameter locks, MIDI with a channel and CCs per track. Every sound is computed live on the device, nothing is sampled. It is installed from the browser (Chrome or Edge, on a computer or an Android phone, over a USB data cable) and can be removed again with the M-VAVE updater. Licence: Mozilla Public License 2.0.

The five instruments: Stier (bass, after the Moog Taurus), Mops (after the Minimoog Model D), Mutter (analogue drum synth, after the Moog DFAM), Kiesel (eight drum lanes, after the drum models of Mutable Instruments Plaits), Nebel (polyphonic strings, after the string machines of the late 1970s).

## Start

- [Installer](${BASE}install/): flash the firmware, add the instruments and the demo songs
- [User guide](${BASE}guide/): every page, key and combination, with screens
- [A song from scratch](${BASE}guide/song.html): Groove writes the skeleton, then arrange, mix and record
- [Cheatsheet](${BASE}cheatsheet.html): all key combinations, printable
- [Questions and answers](${BASE}llms-full.txt): the full help text, also used by the Companion and the MCP server

## Tools

- [Companion](${BASE}companion/): web app beside the FM-1: live help, stereo recording over USB, mastering, song slots, updates
- [Archiv](${BASE}archiv/): back up and share songs and presets
- [MuckeFM in the browser](${BASE}app/): play the firmware without a device
- [MCP server](https://github.com/marcvannuffel/MuckeFM/tree/main/mcp): lets Claude talk to the FM-1 over the Companion: build and save songs, set MIDI channels and CCs

## Source

- [GitHub](https://github.com/marcvannuffel/MuckeFM): source, releases and changes
- [Releases](https://github.com/marcvannuffel/MuckeFM/releases)
`);
copyFileSync("docs/HELP.md", join(SITE, "llms-full.txt"));
console.log("seo: " + PAGES.length + " pages, sitemap.xml, llms.txt, llms-full.txt");
