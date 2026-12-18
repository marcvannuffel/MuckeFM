// The cheatsheet's QR code to the guide, baked as SVG (the cheatsheet runs no scripts): prints the <svg>, to put into
// web/cheatsheet.html's <div class="qrc">. Run in the playwright image with the qrcode package:
//   npm i qrcode@1.5.4 && node tools/cheatsheet-qr.mjs
import QR from 'qrcode';

const svg = await QR.toString('https://marcvannuffel.github.io/MuckeFM/guide/', { type: 'svg', margin: 0, errorCorrectionLevel: 'M' });
console.log(svg.replace('<svg ', '<svg role="img" aria-label="QR code: the guide" ').trim());
