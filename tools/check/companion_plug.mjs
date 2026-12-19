// The Companion connects by itself: the page (site/) in a headless Chromium with an FM-1 played by a stand-in for Web Serial (a
// computer) or WebUSB (Android). Plugged in with the page open, unplugged, plugged in again, beside another device, with the installer open.
//   tools/check/companion_plug.sh        (after tools/build-web.sh)
import { createServer } from 'node:http';
import { readFileSync, existsSync } from 'node:fs';
import { join, extname } from 'node:path';
import { chromium } from 'playwright';
const root = process.argv[2], TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.json': 'application/json', '.webmanifest': 'application/manifest+json' };
createServer((q, r) => {
  const f = join(root, decodeURIComponent(new URL(q.url, 'http://x').pathname).replace(/\/$/, '/index.html'));
  if (!existsSync(f)) { r.writeHead(404); r.end(); return; }
  r.writeHead(200, { 'content-type': TYPES[extname(f)] || 'application/octet-stream' }); r.end(readFileSync(f));
}).listen(8651);

function standIn(usb) {
  const enc = new TextEncoder(), dec = new TextDecoder();
  const answer = (c) => c === 'ver' ? 'fune 0.0.3 muckefm=0.3.0-test' : c === 'stat' ? 'stat page=0 track=1 playing=0 bpm=120 song=-' : c === 'usbaudio' ? 'usbaudio standard' : c === 'plugs' && window.plugsReply ? window.plugsReply : 'err';
  const bus = new EventTarget(), list = [];
  let wait = [], out = [];
  const push = (s) => { const b = enc.encode(s); if (wait.length) wait.shift()(b); else out.push(b); };
  const hear = (chunk, st) => { st.in += dec.decode(chunk); let i; while ((i = st.in.indexOf('\r')) >= 0) { const c = st.in.slice(0, i).trim(); st.in = st.in.slice(i + 1); window.asked.push(c); push(answer(c) + '\r\n'); } };
  window.asked = [];
  const serialPort = (vid, pid) => Object.assign(new EventTarget(), { connected: true, getInfo: () => ({ usbVendorId: vid, usbProductId: pid }),
    async open() { if (!this.connected || vid !== 0x1209) throw new Error('no'); const st = { in: '' }; wait = []; out = [];
      this.readable = new ReadableStream({ pull: (c) => new Promise((r) => { if (out.length) r(out.shift()); else wait.push(r); this.drop = () => r(null); }).then((b) => b ? c.enqueue(b) : c.close()) });
      this.writable = new WritableStream({ write: (c) => hear(c, st) }); },
    async setSignals() {}, async close() {} });
  const ep = (n, direction) => ({ endpointNumber: n, direction, type: 'bulk', packetSize: 64 });
  const usbDev = (vid, pid) => ({ vendorId: vid, productId: pid, connected: true, configuration: { interfaces: [{ interfaceNumber: 2, alternates: [{ interfaceClass: 2, endpoints: [] }] }, { interfaceNumber: 3, alternates: [{ interfaceClass: 10, endpoints: [ep(3, 'in'), ep(3, 'out')] }] }] },
    st: { in: '' }, async open() { if (!this.connected || vid !== 0x1209) throw new Error('no'); wait = []; out = []; this.st.in = ''; }, async claimInterface() {}, async controlTransferOut() {}, async close() {},
    transferIn() { return new Promise((res, rej) => { this.drop = () => rej(new Error('gone')); const go = (b) => res({ status: 'ok', data: new DataView(b.buffer) }); if (out.length) go(out.shift()); else wait.push(go); }); },
    async transferOut(n, c) { hear(c, this.st); } });
  const make = usb ? usbDev : serialPort;
  bus.getPorts = async () => list.slice(); bus.getDevices = async () => list.slice();
  window.plug = (vid = 0x1209, pid = 1) => { const p = make(vid, pid); list.push(p); const e = new Event('connect'); e.device = p; bus.dispatchEvent(e); return list.length - 1; };
  window.unplug = (i) => { const p = list.splice(i, 1)[0]; p.connected = false; if (p.drop) p.drop(); const e = new Event('disconnect'); Object.defineProperty(e, usb ? 'device' : 'port', { value: p }); bus.dispatchEvent(e); };
  Object.defineProperty(navigator, 'serial', { value: usb ? undefined : bus, configurable: true });
  Object.defineProperty(navigator, 'usb', { value: usb ? bus : undefined, configurable: true });
}
const browser = await chromium.launch();
let bad = 0;
for (const usb of [false, true]) {
  const how = usb ? 'WebUSB (Android)' : 'Web Serial (computer)';
  const check = (n, ok, d = '') => { bad += !ok; console.log(`${ok ? 'ok  ' : 'FAIL'} ${how}: ${n}${d ? `  (${d})` : ''}`); };
  const ctx = await browser.newContext(), page = await ctx.newPage(), errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.addInitScript(standIn, usb);
  await page.goto('http://localhost:8651/companion/'); await page.waitForTimeout(800);
  const led = () => page.textContent('#ledtxt'), on = async (ms = 5000) => { for (const t = Date.now(); Date.now() - t < ms;) { if (/\bon\b/.test(await page.getAttribute('#led', 'class'))) return true; await page.waitForTimeout(50); } return false; };   // (no waitForFunction: the page's CSP)
  check('nothing plugged in: offline', /offline/.test(await led()));
  await page.evaluate(() => { window.plug(0x2341, 0x43); window.plug(); });
  check('plugged in with the page open, beside another device: connected', await on(), await led());
  await page.click('#tabs button[data-tab="songs"]');
  await page.evaluate(() => window.unplug(1)); await page.waitForTimeout(300);
  check('unplugged: offline at once', /offline/.test(await led()), await page.textContent('#status'));
  await page.evaluate(() => window.plug());
  check('plugged in again: connected, the tab stays', await on() && await page.evaluate(() => document.querySelector('.panel[data-tab="songs"]').classList.contains('sel')));
  await page.click('#tabs button[data-tab="connect"]'); await page.click('#connect'); await page.waitForTimeout(2500);
  check('Disconnect tapped: it stays off', /offline/.test(await led()));
  const inst = await ctx.newPage(); await inst.goto('http://localhost:8651/version.json');
  await inst.evaluate(() => { window.ch = new BroadcastChannel('muckefm-fm1'); window.ch.postMessage({ want: 'installer' }); }); await page.waitForTimeout(200);
  await page.evaluate(() => { window.unplug(1); window.plug(); }); await page.waitForTimeout(3000);
  check('the installer has it: left alone', /offline/.test(await led()));
  await inst.evaluate(() => window.ch.postMessage({ free: 'installer' })); await page.waitForTimeout(200);
  await page.evaluate(() => { window.unplug(1); window.plug(); });
  check('the installer done: connected again', await on());
  check('no page errors', !errors.length, errors.join(' | '));
  await ctx.close();
}
// the instrument banner: none of ours / one old and one missing / all current (the stand-in answers `plugs`; the versions are the site's)
const sv = await (await fetch('http://localhost:8651/plugins/versions.json')).json();
const ver = (name) => sv.find((x) => x.name === name);
for (const [name, have, want] of [
  ['none installed', {}, /Add the instruments/],
  ['one old, one missing', { Mutter: 0, Stier: 0, Kiesel: 0, Mops: -1 }, /Update the instruments[\s\S]*Mops \d+ → \d+, Nebel missing/],
  ['all current', { Mutter: 0, Stier: 0, Kiesel: 0, Mops: 0, Nebel: 0 }, null]]) {
  const check = (n, ok, d = '') => { bad += !ok; console.log(`${ok ? 'ok  ' : 'FAIL'} banner (${name}): ${n}${d ? `  (${d})` : ''}`); };
  const rows = Object.entries(have).map(([nm, d], i) => `plug ${i} at=0 bytes=1 uid=${ver(nm).uid} v=${ver(nm).version + d} kind=0 ram=0 state=live on=1`);
  const reply = `plugs n=${rows.length} live=0 free=0 ram=0 pool=0\r\n` + rows.join('\r\n');
  const ctx = await browser.newContext(), page = await ctx.newPage(), errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.addInitScript(standIn, false);
  await page.addInitScript((r) => { window.plugsReply = r; }, reply);
  await page.goto('http://localhost:8651/companion/'); await page.waitForTimeout(500);
  check('hub line before connecting', await page.isVisible('#hubline'));
  await page.evaluate(() => window.plug()); await page.waitForTimeout(2500);
  const txt = (await page.isVisible('#insbanner')) ? await page.textContent('#insbanner') : '';
  check(want ? 'banner shown' : 'no banner', want ? want.test(txt) : !txt, txt);
  check('hub line gone when connected', !(await page.isVisible('#hubline')));
  check('no page errors', !errors.length, errors.join(' | '));
  await ctx.close();
}
await browser.close(); process.exit(bad ? 1 : 0);
