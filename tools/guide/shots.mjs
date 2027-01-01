// The user guide's screens (web/guide/img/*.png): the web app (build/webapp, tools/build-webapp.sh) in a headless browser, in its
// FM-1 view with Licht loaded (#demo), driven page by page through its own actions; each shot is the FM-1's 240 x 240 screen.
// Run by tools/guide-shots.sh (Docker, Playwright). Each page waits out its statuses and a knob's glow (4.6 s) before the shot.
import { createServer } from 'node:http';
import { readFileSync, existsSync, mkdirSync, writeFileSync } from 'node:fs';
import { join, extname } from 'node:path';
import { chromium } from 'playwright';

const [root, out] = process.argv.slice(2);
mkdirSync(out, { recursive: true });
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.png': 'image/png', '.svg': 'image/svg+xml', '.wasm': 'application/wasm', '.krs': 'application/octet-stream' };
const srv = createServer((q, r) => {
  const p = decodeURIComponent(new URL(q.url, 'http://x').pathname).replace(/\/$/, '/index.html');
  const f = join(root, p);
  if (!existsSync(f)) { r.writeHead(404); r.end(); return; }
  r.writeHead(200, { 'content-type': TYPES[extname(f)] || 'application/octet-stream' }); r.end(readFileSync(f));
}).listen(8650);

const browser = await chromium.launch();
const page = await browser.newPage({ viewport: { width: 1200, height: 800 } });
page.on('pageerror', e => console.log('page error:', e.message));
await page.goto('http://localhost:8650/#demo');
await page.waitForFunction(() => window.fune && window.fune.f && window.fune.f.page && window.fune.f.page() === 4, null, { timeout: 30000 });

// the page's helpers: a press of a page group (down, up), a hold, HOME, a key, a knob
await page.evaluate(() => {
  const f = window.fune.f, A = i => f.action_id(i), G = g => f.group_id(g), t = () => Math.floor(performance.now()) >>> 0;
  // (a redraw after each, as the page's own pointer does: the app draws only while dirty or busy, and a page at rest is neither)
  const act = (ty, a, b) => { f.action(ty, a, b, t()); window.fune.draw(); };
  window.G = {
    press: g => { act(A(12), G(g), 0); act(A(13), G(g), 0); },
    down: g => act(A(12), G(g), 0), up: g => act(A(13), G(g), 0),
    home: () => { act(A(23), 0, 0); act(A(24), 0, 0); }, homeDown: () => act(A(23), 0, 0), homeUp: () => act(A(24), 0, 0),
    key: (id, on) => act(A(22), id, on ? 1 | 100 << 8 : 0),
    track: d => act(A(9), d, 0), select: d => act(A(26), d, 0), algo: d => act(A(27), d, 0), knob: (k, d) => act(A(11), k, d),
    play: () => act(A(8), 0, 0), save: () => act(A(19), 0, 0), oct: d => act(A(17), d, 0), stage: on => { f.stage(on); window.fune.draw(); }, page: () => f.page(),
  };
});
const run = js => page.evaluate(js);
const wait = ms => page.waitForTimeout(ms);
const shot = async name => {
  const data = await page.evaluate(() => document.querySelector('#fm1 canvas').toDataURL('image/png'));
  writeFileSync(join(out, name + '.png'), Buffer.from(data.split(',')[1], 'base64'));
  console.log('shot', name, await run(() => G.page()));
};
// a part of the screen (x, y, w, h in the screen's 240 units) twice as large, its pixels kept sharp
const crop = async (name, x, y, w, h) => {
  const data = await page.evaluate(([x, y, w, h]) => {
    const src = document.querySelector('#fm1 canvas'), s = src.width / 240, c = document.createElement('canvas');
    c.width = w * s * 2; c.height = h * s * 2;
    const g = c.getContext('2d'); g.imageSmoothingEnabled = false; g.drawImage(src, x * s, y * s, w * s, h * s, 0, 0, c.width, c.height);
    return c.toDataURL('image/png');
  }, [x, y, w, h]);
  writeFileSync(join(out, name + '.png'), Buffer.from(data.split(',')[1], 'base64'));
  console.log('crop', name);
};
const TIP = 4600;

// GLO: SONG (Licht's chain), playing
await run(() => G.play()); await wait(TIP); await shot('song');
// GLO held: the strip of scenes and mutes
await run(() => G.down(1)); await wait(1600); await shot('glo-held'); await run(() => G.up(1)); await wait(300);
// HOME: the mixer, then its EQ on the knobs
await run(() => G.home()); await wait(TIP); await shot('mixer');
await run(() => G.home()); await wait(TIP); await shot('mixer-eq');
await run(() => { G.home(); G.home(); G.home(); });
// track 1 (Kiesel): SEQ = DRUM
await run(() => G.press(0)); await wait(TIP); await shot('drum');
// track 2 (Stier): SEQ goes round ROLL (3), STEP (1), the tracker
const seqTo = async want => { for (let i = 0; i < 4 && await run(() => G.page()) !== want; i++) { await run(() => G.press(0)); await wait(200); } };
await run(() => G.track(1)); await wait(300);
await seqTo(3); await wait(TIP); await shot('roll');
await seqTo(1); await wait(TIP); await shot('step');
// the step menu: a step's key held long
await run(() => G.key(2, 1)); await wait(1800); await shot('stepmenu'); await run(() => G.key(2, 0)); await wait(200); await run(() => G.home());
await seqTo(1); await run(() => G.press(0)); await wait(TIP); await shot('tracker');
await wait(400);
// the sound pages of Stier
await run(() => G.press(2)); await wait(TIP); await shot('sound'); await crop('chain', 146, 30, 94, 158);
// (chain: its right side close up, the signal chain and the stage's name with the row dots)
// what is what: the same page with K1 just turned (its glow) and a status above the band (OCT+: Oct +1); then all back
await run(() => { G.knob(0, 3); G.oct(1); }); await wait(250); await shot('anatomy');
await run(() => { G.oct(-1); G.knob(0, -3); }); await wait(TIP);
await run(() => G.press(5)); await wait(TIP); await shot('edit');
await run(() => G.press(3)); await wait(TIP); await shot('env');
await run(() => G.press(6)); await wait(TIP); await shot('lfo');
// FX: its second slot (KANL, the channel strip) chosen, then back to the first
await run(() => { G.press(4); G.select(1); }); await wait(TIP); await shot('fx'); await run(() => G.select(-1));
await run(() => G.press(7)); await wait(TIP); await shot('arp');
await run(() => G.press(7)); await wait(TIP); await shot('scl');
// its second row: LEN, SPD (at 1/4 for the picture, then back)
await run(() => G.select(1)); await run(() => G.knob(1, 1)); await run(() => G.knob(1, 1)); await wait(TIP); await shot('scl-spd');
await run(() => G.knob(1, -1)); await run(() => G.knob(1, -1)); await run(() => G.select(-1));
// track 1 (Kiesel): its sound page
await run(() => G.track(-1)); await run(() => G.press(2)); await wait(TIP); await shot('sound-kiesel');
// track 4 (Nebel)
await run(() => G.track(3)); await wait(TIP); await shot('sound-nebel');
await run(() => G.track(-3));
// GLO: BUS 1, BUS 2
await run(() => G.press(1)); await wait(300); await run(() => G.press(1)); await wait(TIP); await shot('bus1');
await run(() => G.press(1)); await wait(TIP); await shot('bus2');
await run(() => G.select(1)); await wait(600); await shot('bus-sends'); await run(() => G.select(-1)); await wait(300);
// a page's tools: SEQ held + SELECT
await run(() => G.press(0)); await wait(400);
await run(() => { G.down(0); G.select(1); }); await wait(TIP); await shot('tools'); await run(() => { G.up(0); G.home(); });
await wait(400);
// FX held + white key 16: Live FX
await run(() => { G.down(4); G.key(15, 1); }); await wait(900); await shot('livefx'); await run(() => { G.key(15, 0); G.up(4); });
await wait(400);
// the live mode
await run(() => G.stage(1)); await wait(TIP); await shot('live');
await run(() => G.stage(0)); await wait(400);
// SAVE: the slots
await run(() => G.save()); await wait(TIP); await shot('save');
// ... a song's sounds: Rost, its menu, Sounds, the third of its tracks
await run(() => { G.select(1); G.save(); G.select(1); G.select(1); G.save(); G.select(1); G.select(1); G.select(1); }); await wait(400); await shot('sounds');
await run(() => { G.home(); G.home(); G.home(); });
await run(() => G.home());
// HOME held: the strip
await run(() => G.homeDown()); await wait(1000); await shot('home-held'); await run(() => G.homeUp());

await browser.close(); srv.close();
