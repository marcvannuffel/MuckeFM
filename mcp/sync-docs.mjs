// SPDX-License-Identifier: MPL-2.0
// The documentation the MCP server answers from (mcp/docs/), gathered from the repository: MuckeFM's help, the manual (only what is
// true on the FM-1: the sections for a computer, the handhelds and Ableton Link left out), the cheatsheet as text, the instruments.
//   node mcp/sync-docs.mjs      (needs build/fune-src: tools/fune-src.sh)
import { readFileSync, writeFileSync, readdirSync, existsSync } from "node:fs";
const R = new URL("../", import.meta.url), at = (p) => new URL(p, R), out = (n, t) => writeFileSync(new URL(`docs/${n}`, import.meta.url), t);

out("help.md", readFileSync(at("docs/HELP.md"), "utf8"));
out("versions.md", readFileSync(at("docs/VERSIONS.md"), "utf8"));

// the manual, by its ## sections; the ones not about the FM-1 dropped (with their ### parts)
const DROP = [/^## Ableton Link/, /^## On a computer/, /^## On the Cardputer/];
const man = readFileSync(at("build/fune-src/docs/MANUAL.md"), "utf8").split(/\n(?=## )/);
out("manual.md", man.filter((s) => !DROP.some((d) => d.test(s))).join("\n"));

// the cheatsheet: its headings and rows as lines
const html = readFileSync(at("web/cheatsheet.html"), "utf8").replace(/<style[\s\S]*?<\/style>/g, "").replace(/<script[\s\S]*?<\/script>/g, "");
const text = html.replace(/<h1[^>]*>/g, "\n# ").replace(/<h2[^>]*>/g, "\n## ").replace(/<h3[^>]*>/g, "\n### ")
  .replace(/<tr[^>]*>/g, "\n- ").replace(/<\/td>\s*<td[^>]*>/g, ": ").replace(/<(p|li|div class="rule")[^>]*>/g, "\n")
  .replace(/<br\s*\/?>/g, " ").replace(/<[^>]+>/g, "").replace(/&nbsp;/g, " ").replace(/&amp;/g, "&").replace(/&lt;/g, "<").replace(/&gt;/g, ">")
  .replace(/&[a-z]+;/g, "").replace(/[ \t]+/g, " ").replace(/\n\s*\n+/g, "\n").trim();
out("cheatsheet.md", "# Cheatsheet (MuckeFM)\n" + text.slice(text.indexOf("\n")) + "\n");

// the instruments' own notes (German)
const ins = ["dfam", "taurus", "plaits", "mops", "nebel"].filter((p) => existsSync(at(`plugins/${p}/README.md`)))
  .map((p) => readFileSync(at(`plugins/${p}/README.md`), "utf8").replace(/^# /m, "## "));
out("instruments.md", "# The instruments (their notes, in German)\n\n" + ins.join("\n\n"));
console.log("mcp/docs:", readdirSync(new URL("docs/", import.meta.url)).join(" "));
