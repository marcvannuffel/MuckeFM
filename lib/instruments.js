// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// MuckeFM's instruments on a connected FM-1 against the website's (plugins/versions.json, written by tools/build-web.sh):
// each one's version there and here, so the Archiv and the Companion can say "Nebel 2 is out" as they say a firmware update.
import { PlugConsole, listPlugs } from "../app/fm1_plugins.js";
export { PlugConsole };

// con: a PlugConsole, open. -> [{ name, uid, latest, have (null: not on the FM-1), state, status: "ok"|"update"|"missing"|"off" }]
export async function instrumentStatus(con, base = new URL("../plugins/versions.json", import.meta.url)) {
  const site = await (await fetch(base, { cache: "no-store" })).json();
  const dev = await listPlugs({ run: (f) => f(), ask: (c, t) => con.ask(c, t), askLines: (c, m, t) => con.askLines(c, m, t) });
  return site.map((s) => {
    const mine = dev.plugs.filter((p) => p.uid === s.uid).sort((a, b) => b.v - a.v)[0];
    const have = mine ? mine.v : null;
    const status = !mine ? "missing" : mine.v < s.version ? "update" : mine.state === "off" || mine.state === "bad" ? "off" : "ok";
    return { name: s.name, uid: s.uid, latest: s.version, have, state: mine ? mine.state : null, status };
  });
}
// one line for a person: "Instruments: all 5 up to date" / "Instruments: Nebel v2 out (this FM-1: v1), Mops missing"
export function instrumentLine(list) {
  const bad = list.filter((x) => x.status !== "ok");
  if (!bad.length) return `Instruments: all ${list.length} up to date (${list.map((x) => `${x.name} v${x.have}`).join(", ")}).`;
  return "Instruments: " + bad.map((x) => x.status === "missing" ? `${x.name} not installed` : x.status === "update" ? `${x.name} v${x.latest} out (this FM-1: v${x.have})` : `${x.name} switched off`).join(", ") + ".";
}
