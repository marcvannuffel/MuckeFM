// SPDX-License-Identifier: MPL-2.0
// The Companion's recorder tap (an AudioWorklet): each block of the input, both channels, to the page.
class Tap extends AudioWorkletProcessor {
  process(i) { const a = i[0]; if (a && a.length) this.port.postMessage([a[0].slice(), (a[1] || a[0]).slice()]); return true; }
}
registerProcessor("tap", Tap);
