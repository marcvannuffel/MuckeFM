// The installer's step 3 (First songs): the page (site/) in a headless Chromium, the FM-1 played by a stand-in for transfer.js. What is
// picked goes into free slots, a full FM-1 and a song already there ask first, the first one picked is loaded.
//   tools/check/installer_songs.sh        (after tools/build-web.sh)
import { createServer } from 'node:http';
import { readFileSync, existsSync } from 'node:fs';
import { join, extname } from 'node:path';
import { chromium } from 'playwright';
const root = process.argv[2], TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.json': 'application/json', '.css': 'text/css' };
createServer((q, r) => {
  const f = join(root, decodeURIComponent(new URL(q.url, 'http://x').pathname).replace(/\/$/, '/index.html'));
  if (!existsSync(f)) { r.writeHead(404); r.end(); return; }
  r.writeHead(200, { 'content-type': TYPES[extname(f)] || 'application/octet-stream' }); r.end(readFileSync(f));
}).listen(8652);
const STUB = `export const crc32 = () => 0; export class Console { constructor(p) {} async open() {} async close() {} async ask(c) { window.log.push(c); return 'ok'; } }
export async function listSlots() { return { song: window.slots.slice(), preset: [] }; }
export async function push(con, kind, n, data) { window.log.push(kind + ' ' + n + ' ' + data.length); window.slots[n - 1] = 'X'; return {}; }`;
const browser = await chromium.launch();
let bad = 0;
const check = (name, ok, why = '') => { console.log((ok ? 'ok   ' : 'FAIL ') + name + (ok ? '' : '  ' + why)); bad += !ok; };
async function run(slots, unpick = [], yes = true) {
  const page = await (await browser.newContext()).newPage(), asked = [];
  page.on('pageerror', (e) => console.log('     page: ' + e.message)); page.on('console', (m) => { if (m.type() === 'error') console.log('     console: ' + m.text()); });
  page.on('dialog', (d) => { asked.push(d.message()); yes ? d.accept() : d.dismiss(); });
  await page.addInitScript((s) => { window.log = []; window.slots = s; const p = Object.assign(new EventTarget(), { connected: true, getInfo: () => ({ usbVendorId: 0x1209, usbProductId: 1 }) });
    Object.defineProperty(navigator, 'serial', { value: Object.assign(new EventTarget(), { getPorts: async () => [p], requestPort: async () => p }), configurable: true }); }, slots);
  await page.route('**/transfer/transfer.js', (r) => r.fulfill({ contentType: 'text/javascript', body: STUB }));
  await page.goto('http://localhost:8652/install/');
  for (const u of unpick) await page.uncheck(`.pick[value="${u}"]`);
  await page.click('#song');
  for (let i = 0; i < 50; i++) { await page.waitForTimeout(100); if (await page.evaluate(() => /ok|bad/.test(document.getElementById('status3').className))) break; }
  const o = { log: await page.evaluate(() => window.log), say: await page.textContent('#status3'), asked, picks: await page.locator('.pick').count() };
  if (slots.length === 6 && !unpick.length && slots.every((x) => x === null)) { await page.setViewportSize({ width: 900, height: 1000 }); await page.locator('#s4').screenshot({ path: '/out/installer_songs.png' }); }
  await page.context().close();
  return o;
}
const N = null, size = (f) => readFileSync(join(root, 'demo-set', f + '.krs')).length;
let o = await run([N, N, N, N, N, N]);
check('seven songs to pick, five of them ticked, each into a free slot, the first loaded', o.picks === 7 && o.log.length === 6 && o.log[0] === `song 1 ${size('licht')}` && o.log[4] === `song 5 ${size('mucke-hard')}` && o.log[5] === 'load 1' && !o.asked.length, JSON.stringify(o));
o = await run(['MINE', N, 'OTHER', N, N, N], ['licht', 'mucke-hard', 'brecher']);
check('only those picked, the used slots left alone', o.log.join() === `song 2 ${size('rost')},song 4 ${size('spirale')},load 2` && !o.asked.length, JSON.stringify(o));
o = await run(['A', 'B', 'C', 'D', N, 'F']);
check('one free slot: the first in it, the others named, nothing replaced', o.log.join() === `song 5 ${size('licht')},load 5` && !o.asked.length && /No free slot for Rost, Brecher, Spirale, Beton/.test(o.say), JSON.stringify(o));
o = await run(['A', 'BETON', N, N, N, N], ['licht', 'rost', 'brecher', 'spirale'], false);
check('a song already there: asked, and kept on No', o.asked.length === 1 && o.log.join() === 'load 2', JSON.stringify(o));
o = await run(['A', 'B', 'C', 'D', 'E', 'F'], [], false);
check('all six used: asked once, nothing written on No', o.asked.length === 1 && !o.log.length && /Nothing changed/.test(o.say), JSON.stringify(o));
o = await run([N, N, N, N, N, N], ['licht', 'rost', 'brecher', 'spirale', 'mucke-hard']);
check('none picked: said', !o.log.length && /Pick a song/.test(o.say), JSON.stringify(o));
await browser.close(); process.exit(bad ? 1 : 0);
