// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The FM-1's USB audio taken straight from the cable (WebUSB bulk transfers), past the phone's audio system. Android's own
// path (getUserMedia, its USB audio HAL) gave the FM-1's sound in mono with 8-9 samples of silence every ~4 ms (13-14 Dec 2026),
// though the FM-1 sends every frame (checked in fm1-emu). Here the packets are the FM-1's own: 16-bit stereo, 44.1 kHz, as sent.
// Only where the browser reaches the FM-1 over WebUSB (Android: the Companion's console already does) and Android lets the
// audio interface be claimed; else the caller records the old way.

// the FM-1's Companion stream (its setting USB audio: Companion): a vendor interface (class 0xFF) with a BULK IN endpoint, 16-bit
// stereo frames, every one once. An audio class interface (class 1) is protected from WebUSB (SecurityError); the FM-1's earlier
// Companion stream was isochronous, and Chrome on Android closed at its first transfer: that firmware is named (old), not used.
export function findStream(device) {
  const cfg = device && device.configuration;
  if (!cfg) return null;
  let old = null;
  for (const itf of cfg.interfaces)
    for (const alt of itf.alternates)
      if (alt.interfaceClass === 0xff)
        for (const ep of alt.endpoints)
          if (ep.direction === "in" && ep.type === "bulk") return { ifn: itf.interfaceNumber, alt: alt.alternateSetting, ep: ep.endpointNumber };
          else if (ep.direction === "in" && ep.type === "isochronous") old = { old: true };
  return old;
}

// a crumb of where the recording's start is: Chrome closing at one of these steps, the Companion says which, next time. Kept in
// localStorage and, flushed to disk before the step goes on (a crash may lose localStorage's last write), in IndexedDB.
function idb() {
  return new Promise((ok, no) => { const q = indexedDB.open("muckefm-usbrec", 1); q.onupgradeneeded = () => q.result.createObjectStore("c"); q.onsuccess = () => ok(q.result); q.onerror = () => no(q.error); });
}
export async function crumb(step) {
  try { if (step) localStorage.setItem("muckefm-usbrec-step", step); else localStorage.removeItem("muckefm-usbrec-step"); } catch (_) {}
  try {
    const db = await idb();
    await new Promise((ok) => { const t = db.transaction("c", "readwrite", { durability: "strict" }); t.objectStore("c").put(step || "", "step"); t.oncomplete = t.onerror = t.onabort = () => ok(); });
    db.close();
  } catch (_) {}
}
export async function lastCrumb() {
  let c = "";
  try { c = localStorage.getItem("muckefm-usbrec-step") || ""; } catch (_) {}
  if (!c) try {
    const db = await idb();
    c = await new Promise((ok) => { const q = db.transaction("c").objectStore("c").get("step"); q.onsuccess = () => ok(q.result || ""); q.onerror = () => ok(""); });
    db.close();
  } catch (_) {}
  return c;
}

const SIZE = 8192;   // bytes a transfer (2048 frames, ~46 ms; full 64-byte packets: a transfer ends when full)

export class UsbRec {
  constructor(device) { this.dev = device; this.s = findStream(device); this.run = false; this.pending = []; this.packets = 0; this.empty = 0; this.bad = 0; this.carry = null; }
  get usable() { return !!this.s && !this.s.old; }
  get old() { return !!(this.s && this.s.old); }
  // onData(Int16Array interleaved L R) for each transfer's frames, in order
  async start(onData) {
    const { ifn, ep } = this.s, d = this.dev;
    await crumb("claim interface " + ifn);
    await d.claimInterface(ifn);
    await crumb("the first bulk transfer (EP " + ep + ")");
    this.run = true;
    const next = () => d.transferIn(ep, SIZE);
    for (let i = 0; i < 4; i++) this.pending.push(next());   // (four waiting: the FM-1 never waits on the phone)
    this.loop = (async () => {
      let firstDone = false;
      while (this.run || this.pending.length) {
        const p = this.pending.shift();
        if (!p) break;
        let r;
        try { r = await p; } catch (e) { if (this.run) { this.err = e; this.run = false; } continue; }
        if (!firstDone) { firstDone = true; crumb(""); }
        if (this.run) this.pending.push(next());
        this.packets++;
        if (r.status !== "ok") { this.bad++; if (r.status === "stall") try { await d.clearHalt("in", ep); } catch (_) {} continue; }
        const v = r.data, n = v ? v.byteLength : 0;
        if (!n) { this.empty++; continue; }
        let bytes = new Uint8Array(v.buffer, v.byteOffset, n);
        if (this.carry) { const b = new Uint8Array(this.carry.length + n); b.set(this.carry); b.set(bytes, this.carry.length); bytes = b; this.carry = null; }
        const whole = bytes.length & ~3;   // (whole frames; a split one waits for the next transfer)
        if (whole < bytes.length) this.carry = bytes.slice(whole);
        if (!whole) continue;
        const out = new Int16Array(whole >> 1);
        new Uint8Array(out.buffer).set(bytes.subarray(0, whole));   // (little endian, as the phone is)
        onData(out);
      }
    })();
  }
  async stop() {
    this.run = false;
    try { await this.loop; } catch (_) {}
    crumb("");
    try { await this.dev.releaseInterface(this.s.ifn); } catch (_) {}
  }
}
