// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The FM-1's USB audio taken straight from the cable (WebUSB isochronous transfers), past the phone's audio system. Android's own
// path (getUserMedia, its USB audio HAL) gave the FM-1's sound in mono with 8-9 samples of silence every ~4 ms (13-14 Dec 2026),
// though the FM-1 sends every frame (checked in fm1-emu). Here the packets are the FM-1's own: 16-bit stereo, 44.1 kHz, as sent.
// Only where the browser reaches the FM-1 over WebUSB (Android: the Companion's console already does) and Android lets the
// audio interface be claimed; else the caller records the old way.

// the audio streaming interface: its setting with an isochronous IN endpoint (UAC 1.0 or 2.0: class 1, subclass 2; or the vendor
// stream of MuckeFM's setting USB audio: Companion, class 0xFF)
export function findStream(device) {
  const cfg = device && device.configuration;
  if (!cfg) return null;
  for (const itf of cfg.interfaces)
    for (const alt of itf.alternates)
      if ((alt.interfaceClass === 1 && alt.interfaceSubclass === 2) || alt.interfaceClass === 0xff)   // (0xFF: the FM-1's Companion stream,
                                                 // setting USB audio: Companion – an audio class interface is protected from WebUSB)
        for (const ep of alt.endpoints)
          if (ep.direction === "in" && ep.type === "isochronous")
            return { ifn: itf.interfaceNumber, alt: alt.alternateSetting, ep: ep.endpointNumber, size: ep.packetSize || 184 };
  return null;
}

// a crumb of where the recording's start is (localStorage): Chrome closing at one of these steps, the Companion says which, next time
export function crumb(step) { try { if (step) localStorage.setItem("muckefm-usbrec-step", step); else localStorage.removeItem("muckefm-usbrec-step"); } catch (_) {} }
export function lastCrumb() { try { return localStorage.getItem("muckefm-usbrec-step") || ""; } catch (_) { return ""; } }

export class UsbRec {
  constructor(device) { this.dev = device; this.s = findStream(device); this.run = false; this.pending = []; this.packets = 0; this.empty = 0; this.bad = 0; }
  get usable() { return !!this.s; }
  // onData(Int16Array interleaved L R) for each transfer's frames, in order
  async start(onData) {
    const { ifn, alt, ep, size } = this.s, d = this.dev;
    crumb("claim interface " + ifn);
    await d.claimInterface(ifn);   // (refused where Android's audio driver holds it: the caller falls back)
    crumb("select its setting " + alt);
    await d.selectAlternateInterface(ifn, alt);
    crumb("the first isochronous transfer (EP " + ep + ", 8 x " + size + " B)");
    const first = await d.isochronousTransferIn(ep, [size]);   // (one alone first: where Chrome falls over, the crumb says this step)
    crumb("");
    this.first = first.packets.map((k) => k.status + ":" + (k.data ? k.data.byteLength : 0)).join(",");
    this.run = true;
    const lens = new Array(8).fill(size);   // (8 ms a transfer, four in flight: the host polls every frame)
    const next = () => d.isochronousTransferIn(ep, lens);
    for (let i = 0; i < 4; i++) this.pending.push(next());
    this.loop = (async () => {
      while (this.run || this.pending.length) {
        const p = this.pending.shift();
        if (!p) break;
        let r;
        try { r = await p; } catch (e) { if (this.run) { this.err = e; this.run = false; } continue; }
        if (this.run) this.pending.push(next());
        let n = 0;
        for (const k of r.packets) { this.packets++; if (k.status !== "ok") this.bad++; else if (!k.data || !k.data.byteLength) this.empty++; else n += k.data.byteLength; }
        if (!n) continue;
        const out = new Int16Array(n >> 1);
        let o = 0;
        for (const k of r.packets) if (k.status === "ok" && k.data && k.data.byteLength) {
          if (!(k.data.byteOffset & 1)) { const v = new Int16Array(k.data.buffer, k.data.byteOffset, k.data.byteLength >> 1); out.set(v, o); o += v.length; }
          else for (let j = 0; j + 1 < k.data.byteLength; j += 2) out[o++] = k.data.getInt16(j, true);   // (an odd offset: by hand)
        }
        onData(out);
      }
    })();
  }
  async stop() {
    this.run = false;
    try { await this.loop; } catch (_) {}
    try { await this.dev.selectAlternateInterface(this.s.ifn, 0); } catch (_) {}
    try { await this.dev.releaseInterface(this.s.ifn); } catch (_) {}
  }
}
