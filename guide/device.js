// The FM-1 as a line drawing (our own, after the device's layout in millimetres, as the web app's FM-1 view places its controls),
// drawn into every <figure class="dev">. data-hold: the controls to hold (filled dark); data-hl: the ones to press or turn (lit);
// data-num: "w" numbers the lit white keys 1-16, "b" the lit black keys 1-11.
// Names: MASTER SELECT PRESETS ALGORITHM K1..K4 OCT- OCT+ FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC SCREEN,
// w1..w16 (white keys), b1..b11 (black keys); a range: w1-16, b6-9, K1-4.
(() => {
  const NS = 'http://www.w3.org/2000/svg';
  const WX = Array.from({ length: 16 }, (_, i) => 8.8 + i * 9.54), AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];
  const BXK = AFTER.map(i => (WX[i] + WX[i + 1]) / 2);
  const BX = [93.4, 103.7, 114.0, 124.4, 134.7, 145.1];
  const LEG = ['OP1', 'OP2', 'OP3', 'OP4', 'OP5', 'OP6', 'PIT', 'GLO', 'MONO', 'POLY', ''];

  function expand(list) {
    const out = new Set();
    for (const t of (list || '').split(/\s+/).filter(Boolean)) {
      const m = /^([wbK])(\d+)-(\d+)$/.exec(t);
      if (m) for (let i = +m[2]; i <= +m[3]; i++) out.add(m[1] + i);
      else out.add(t);
    }
    return out;
  }
  function el(name, attrs, parent, text) {
    const e = document.createElementNS(NS, name);
    for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
    if (text !== undefined) e.textContent = text;
    if (parent) parent.appendChild(e);
    return e;
  }
  function draw(fig) {
    const hold = expand(fig.dataset.hold), hl = expand(fig.dataset.hl), num = fig.dataset.num || '';
    const cls = id => hold.has(id) ? 'c hold' : hl.has(id) ? 'c lit' : 'c';
    const svg = el('svg', { viewBox: '-2 -2 165.5 100.5', role: 'img', 'aria-label': fig.getAttribute('aria-label') || 'FM-1' });
    el('rect', { x: 0, y: 0, width: 161.5, height: 96.5, rx: 6, class: 'body' }, svg);
    for (const [x, y, w, h] of [[6, 39.8, 29, 8.6], [88.2, 25.4, 68.8, 21.6], [2.6, 54, 156.3, 40.3]]) el('rect', { x, y, width: w, height: h, rx: 2.2, class: 'tray' }, svg);
    el('rect', { x: 40.4, y: 4, width: 34.6, height: 34.6, rx: 2, class: hl.has('SCREEN') ? 'screen lit' : 'screen' }, svg);
    el('text', { x: 57.7, y: 43, class: 'brand' }, svg, 'FM-1');
    const knob = (x, y, id, label) => {
      const g = el('g', { class: cls(id) }, svg);
      el('circle', { cx: x, cy: y, r: 4 }, g);
      el('line', { x1: x, y1: y - 1.2, x2: x, y2: y - 3.4, class: 'tick' }, g);
      el('text', { x, y: y - 5.6, class: 'lab' }, svg, label);
    };
    knob(10.6, 11.9, 'MASTER', 'MASTER'); knob(28.3, 11.9, 'SELECT', 'SELECT');
    knob(10.6, 29.8, 'PRESETS', 'PRESETS'); knob(28.3, 29.8, 'ALGORITHM', 'ALGORITHM');
    [90.8, 109.3, 128.2, 146.8].forEach((x, i) => knob(x, 11.9, 'K' + (i + 1), 'K' + (i + 1)));
    const btn = (x, y, w, h, id) => {
      const g = el('g', { class: cls(id) }, svg);
      el('rect', { x: x - w / 2, y: y - h / 2, width: w, height: h, rx: 1.4 }, g);
      el('text', { x, y: y + 0.6, class: 'bt' }, g, id);
    };
    btn(13.6, 44.1, 11, 4.6, 'OCT-'); btn(27.4, 44.1, 11, 4.6, 'OCT+');
    ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO'].forEach((n, i) => btn(BX[i], 30.6, 8.6, 7.6, n));
    ['HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'].forEach((n, i) => btn(BX[i], 41.4, 8.6, 7.6, n));
    const pill = (x, y, w, h, id, n, kind) => {
      const g = el('g', { class: cls(id) + ' key' }, svg);
      el('rect', { x: x - w / 2, y, width: w, height: h, rx: w / 2 }, g);
      if (num.includes(kind) && (hl.has(id) || hold.has(id))) el('text', { x, y: y + h / 2 + 1, class: 'kn' }, g, String(n));
    };
    WX.forEach((x, i) => pill(x, 72.6, 6.6, 17.2, 'w' + (i + 1), i + 1, 'w'));
    BXK.forEach((x, i) => { pill(x, 57.4, 6.6, 13, 'b' + (i + 1), i + 1, 'b'); el('text', { x, y: 72, class: 'silk' }, svg, LEG[i]); });
    fig.prepend(svg);
  }
  document.querySelectorAll('figure.dev').forEach(draw);
})();
