// The cheatsheet's key pictures (it runs no scripts, so they are baked in): the FM-1 with the page keys lit (from
// web/guide/device.js, the guide's drawing), and for each page key a small map of the twelve buttons with that one lit.
//   run in the playwright image: node tools/cheatsheet-keys.mjs > build/cheatsheet-keys.html   (then paste into web/cheatsheet.html)
import { chromium } from 'playwright';
import { readFileSync } from 'node:fs';

const PAGE = ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ'];
const b = await chromium.launch(), p = await b.newPage();
await p.setContent(`<figure class="dev" data-hl="${PAGE.join(' ')}" aria-label="The page keys, lit: FX SEL ENV LFO EDIT GLO, HOME SAVE ARP SEQ"></figure>`);
await p.addScriptTag({ content: readFileSync('web/guide/device.js', 'utf8') });
const big = await p.$eval('figure.dev svg', s => { s.setAttribute('class', 'dev'); return s.outerHTML; });
await b.close();

const BX = [93.4, 103.7, 114.0, 124.4, 134.7, 145.1], ROWS = [['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO'], ['HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC']];
const r1 = v => Math.round(v * 10) / 10;
function mini(key) {
  let s = `<svg class="loc" viewBox="88.6 26.3 61.3 19.4" role="img" aria-label="${key}: where it is">`;
  ROWS.forEach((row, j) => row.forEach((n, i) => {
    s += `<rect x="${r1(BX[i] - 4.3)}" y="${r1([30.6, 41.4][j] - 3.8)}" width="8.6" height="7.6" rx="1.4"${n === key ? ' class="lit"' : ''}/>`;
  }));
  return s + '</svg>';
}
console.log('<!-- big -->\n' + big);
for (const k of PAGE) console.log(`<!-- ${k} -->\n` + mini(k));
