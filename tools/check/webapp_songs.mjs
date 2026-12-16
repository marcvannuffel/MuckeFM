// The browser FM-1's song bar (site/app): every demo song opens on a click and plays from SONG's chain, its button lit; again: stopped; another: changes over.
//   tools/check/webapp_songs.sh     (build/webapp served inside the Playwright container)
import { chromium } from "playwright";
import http from "node:http"; import { readFileSync } from "node:fs";
const T = { js: "text/javascript", html: "text/html", svg: "image/svg+xml", png: "image/png", webmanifest: "application/json" };
http.createServer((q, r) => { let p = q.url.split(/[?#]/)[0]; if (p.endsWith("/")) p += "index.html"; try { const b = readFileSync((process.argv[2] || "/m/build/webapp") + p); r.setHeader("content-type", T[p.split(".").pop()] || "application/octet-stream"); r.end(b); } catch { r.statusCode = 404; r.end(); } }).listen(8643);
const b = await chromium.launch({ args: ["--autoplay-policy=user-gesture-required"] });
let bad = 0; const ok = (t, v, w = "") => { if (!v) bad++; console.log((v ? "ok   " : "FAIL ") + t + (w ? `  (${w})` : "")); };
const p = await b.newPage({ viewport: { width: 1280, height: 800 } }); const errs = []; p.on("pageerror", (e) => errs.push(e.message));
await p.addInitScript(() => { const C = window.AudioContext, N = AudioNode.prototype.connect; AudioNode.prototype.connect = function (d, ...a) { if (d === this.context.destination && !window.__an) { window.__an = this.context.createAnalyser(); window.__an.fftSize = 8192; N.call(this, window.__an); } return N.call(this, d, ...a); }; });
await p.goto("http://localhost:8643/"); await p.waitForTimeout(3500);
const peak = () => p.evaluate(() => { if (!window.__an) return 0; const d = new Float32Array(window.__an.fftSize); window.__an.getFloatTimeDomainData(d); return Math.max(...d.map(Math.abs)); });
const loud = async (ms) => { let m = 0; for (let t = 0; t < ms; t += 120) { m = Math.max(m, await peak()); await p.waitForTimeout(120); } return m; };
const btns = p.locator("#fm1songs button"); ok("eight songs over the FM-1", (await btns.count()) === 8);
await p.screenshot({ path: "/out/webapp/1_open.png" });
for (let i = 0; i < 8; i++) {
  await btns.nth(i).click(); await p.waitForTimeout(700);
  const name = (await btns.nth(i).innerText()).split("\n")[0].slice(2), said = await p.locator("#toast").innerText();
  const on = await p.locator("#fm1songs button.on").allInnerTexts(), m = await loud(i === 3 ? 9000 : 5000);
  ok(`${name}: opened, plays, its button alone lit`, on.length === 1 && on[0].includes(name) && m > 0.02, `${said}, peak ${m.toFixed(2)}`);
  if (i === 0) await p.screenshot({ path: "/out/webapp/2_beton.png" });
}
await btns.nth(7).click(); await p.waitForTimeout(1500); ok("the playing one clicked: stopped", (await p.locator("#fm1songs button.on").count()) === 0 && (await p.locator("#fm1 .btn.play.on").count()) === 0);
await btns.nth(0).click(); await btns.nth(1).click(); await p.waitForTimeout(900); const on2 = await p.locator("#fm1songs button.on").allInnerTexts(); ok("two clicked fast: the last one plays", on2.length === 1 && on2[0].includes("Licht"), on2.join());
const over = (q) => q.evaluate(() => { const r = (s) => document.querySelector(s).getBoundingClientRect(), d = r("#fm1"), t = r("#fm1songs"), l = r("#fm1links"); return d.top >= t.bottom - 1 && d.bottom <= l.top + 1; });
ok("the device clear of both rows", await over(p));
for (const [n, w, h] of [["phone", 812, 375], ["upright", 390, 844]]) { const q = await b.newPage({ viewport: { width: w, height: h } }); await q.goto("http://localhost:8643/"); await q.waitForTimeout(3000); ok(`${n}: the device clear of both rows`, await over(q)); await q.screenshot({ path: `/out/webapp/3_${n}.png` }); await q.close(); }
const q = await b.newPage(); await q.goto("http://localhost:8643/?fm1=1&song=demo/licht.krs"); await q.waitForTimeout(2500); ok("another address: no bar", (await q.locator("#fm1songs").count()) === 0);
ok("no script errors", !errs.length, errs.join("; ")); await b.close(); process.exit(bad ? 1 : 0);
