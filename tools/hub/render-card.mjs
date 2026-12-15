import { chromium } from 'playwright';
const b = await chromium.launch(); const p = await b.newPage({ viewport: { width: 768, height: 768 } });
await p.goto('file:///m/build/hub/card.html'); await p.waitForTimeout(500);
await p.screenshot({ path: '/m/build/hub/card.png', clip: { x: 0, y: 0, width: 768, height: 768 } }); await b.close();
