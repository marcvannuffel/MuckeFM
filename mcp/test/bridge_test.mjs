// SPDX-License-Identifier: MPL-2.0
// The Companion as the way to the FM-1 (src/bridge.js): a fake Companion over the WebSocket answers like the FM-1's console.
import assert from "node:assert/strict";
import WebSocket from "ws";
import { Bridge } from "../src/bridge.js";
import { FM1 } from "../src/fm1.js";

const ok = (m) => console.log("ok  ", m);
const PORT = 47466 + Math.floor(Math.random() * 1000);
const b = new Bridge(PORT);
assert.equal(await b.start(), true); ok("listens on 127.0.0.1");
assert.equal(await new Bridge(PORT).start(), false); ok("a second server: the port taken, no crash");

const open = (origin) => new Promise((r) => { const ws = new WebSocket(`ws://127.0.0.1:${PORT}`, { origin }); ws.on("open", () => r(ws)); ws.on("error", () => r(null)); ws.on("unexpected-response", () => r(null)); });
assert.equal(await open("https://evil.example"), null); ok("another site is not let in");

const fm1 = new FM1({ bridge: b, portFactory: () => { throw new Error("no cable here"); } });
await assert.rejects(fm1.status(), /No FM-1 found|not answering/); ok("no Companion: the cable (here none)");

const ws = await open("https://marcvannuffel.github.io");
assert.ok(ws); ws.send(JSON.stringify({ hello: "muckefm-companion" }));
const seen = [];
ws.on("message", (m) => {
  const o = JSON.parse(String(m)); seen.push(o.op + " " + o.cmd);
  const r = o.cmd === "ver" ? "ver 0.0.3 Alpha muckefm=0.1.0-test" : o.cmd === "stat" ? "stat stage=9 page=0:X track=2 playing=0 bpm=130 slot=2 song=NACHTZUG"
    : o.cmd === "slots" ? "ok s1=MUCKE_ACID s2=NACHTZUG s3=- s4=- s5=- s6=- " + Array.from({ length: 24 }, (_, i) => `p${i + 1}=-`).join(" ")
    : o.cmd === "plugs" ? ["plugs n=1 live=1 free=1 ram=0 pool=1 boot=ok", "plug 0 at=0x97000 bytes=6400 uid=mutr v=6 kind=0 ram=0 state=live on=1 name=Mutter"] : null;
  ws.send(JSON.stringify(r === null ? { id: o.id, code: "noreply", message: "?" } : { id: o.id, r }));
});
await new Promise((r) => setTimeout(r, 50));
const st = await fm1.status();
assert.equal(st.port, "via the Companion"); assert.equal(st.song, "NACHTZUG"); assert.equal(st.track, 2); ok("status through the Companion");
assert.deepEqual((await fm1.slots()).song.slice(0, 3), ["MUCKE ACID", "NACHTZUG", null]); ok("slots through the Companion");
const pl = await fm1.instruments(); assert.equal(pl.plugs[0].uid, "mutr"); assert.ok(seen.includes("lines plugs")); ok("plugs (several lines) through the Companion");
ws.close(); await new Promise((r) => setTimeout(r, 100));
await assert.rejects(fm1.status(), /went away|No FM-1|not answering/); ok("Companion closed: a clear error, then the cable again");
await b.close();
console.log("all passed");
process.exit(0);
