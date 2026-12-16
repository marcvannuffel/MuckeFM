// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The FM-1's console over WebUSB, for a browser that has no Web Serial for a cable (Chrome on Android before Android 17): the
// device's CDC-ACM serial function driven directly, as a port-like object with what transfer.js's Console uses (open, close,
// readable, writable, setSignals). Bulk endpoints for the data, SET_LINE_CODING and SET_CONTROL_LINE_STATE (DTR: the FM-1 speaks
// only while it is up) on the communication interface. Experimental: to be tried on a phone with an FM-1 (MuckeFM's phase 6).

// Which way to the FM-1's console: Web Serial on a computer; WebUSB on Android, where Chrome's Web Serial finds Bluetooth
// devices but not a USB cable (seen 2026-12-13: "no compatible devices"), and wherever there is no Web Serial at all.
export const preferUsb = () => !!navigator.usb && (!navigator.serial || /Android/i.test(navigator.userAgent));
export async function pickPort() { return preferUsb() ? UsbSerialPort.request() : navigator.serial.requestPort(); }
const FM1 = { vid: 0x1209, pid: 0x0001 };   // (chip/usb.c)
const fm1Of = (list, id) => { const own = list.filter((x) => { const i = id(x); return i.v === FM1.vid && i.p === FM1.pid; }); return own.length ? own[own.length - 1] : list.length === 1 ? list[0] : null; };
// the FM-1 this page was allowed to use before (no chooser), told by its USB id among other devices (listed twice: the newest); else
// the only port allowed; else null. A browser forgets the leave at the unplug when the FM-1 has no serial number (firmware before 0.3.0)
export async function knownPort() {
  try {
    if (preferUsb()) {
      const ds = (await navigator.usb.getDevices()).filter((d) => !d.configuration || d.configuration.interfaces.some((i) => i.alternates[0].interfaceClass === CDC_DATA));
      const d = fm1Of(ds, (x) => ({ v: x.vendorId, p: x.productId }));
      return d ? new UsbSerialPort(d) : null;
    }
    const ps = (navigator.serial ? await navigator.serial.getPorts() : []).filter((p) => p.connected !== false);
    return fm1Of(ps, (x) => { const i = x.getInfo ? x.getInfo() : {}; return { v: i.usbVendorId, p: i.usbProductId }; });
  } catch (_) { return null; }
}

// a device this page may use plugged in: plugged(); unplugged: unplugged(is), is(port) true for the port that went
export function onPlug(plugged, unplugged) {
  const on = preferUsb() ? navigator.usb : navigator.serial;
  if (!on) return;
  on.addEventListener("connect", () => plugged());
  on.addEventListener("disconnect", (e) => unplugged((port) => !!port && (port === e.target || port === e.port || (!!port.device && port.device === e.device))));
}

const CDC_COMM = 0x02, CDC_DATA = 0x0A, SET_LINE_CODING = 0x20, SET_CONTROL_LINE_STATE = 0x22;

export class UsbSerialPort {
  static async request() {   // the browser's device chooser, narrowed to devices with a CDC data interface
    const device = await navigator.usb.requestDevice({ filters: [{ classCode: CDC_DATA }, { classCode: CDC_COMM }] });
    return new UsbSerialPort(device);
  }
  constructor(device) { this.device = device; this.readable = null; this.writable = null; }
  findInterfaces() {
    const cfg = this.device.configuration;
    let comm = null, data = null;
    for (const itf of cfg.interfaces) {
      const alt = itf.alternates[0];
      if (alt.interfaceClass === CDC_COMM && comm === null) comm = itf;
      if (alt.interfaceClass === CDC_DATA && data === null && alt.endpoints.some((e) => e.direction === "in" && e.type === "bulk")) data = itf;
    }
    if (!data) throw Object.assign(new Error("notdevice"), { code: "notdevice" });
    const eps = data.alternates[0].endpoints;
    return { comm, data, epIn: eps.find((e) => e.direction === "in" && e.type === "bulk"), epOut: eps.find((e) => e.direction === "out" && e.type === "bulk") };
  }
  async control(request, value, data) {
    if (this.commIndex === null) return;
    await this.device.controlTransferOut({ requestType: "class", recipient: "interface", request, value, index: this.commIndex }, data);
  }
  async open({ baudRate = 115200 } = {}) {
    const d = this.device;
    await d.open();
    if (d.configuration === null) await d.selectConfiguration(1);
    const f = this.findInterfaces();
    this.commIndex = null;
    if (f.comm) { try { await d.claimInterface(f.comm.interfaceNumber); this.commIndex = f.comm.interfaceNumber; } catch (_) { /* (held elsewhere: the data alone) */ } }
    await d.claimInterface(f.data.interfaceNumber);
    const coding = new Uint8Array([baudRate & 255, (baudRate >> 8) & 255, (baudRate >> 16) & 255, (baudRate >>> 24) & 255, 0, 0, 8]);   // (1 stop bit, no parity, 8 bits)
    try { await this.control(SET_LINE_CODING, 0, coding); } catch (_) {}
    let stop = false;
    this.readable = new ReadableStream({
      pull: async (ctl) => {
        while (!stop) {
          const r = await d.transferIn(f.epIn.endpointNumber, f.epIn.packetSize || 64);
          if (r.status === "stall") { await d.clearHalt("in", f.epIn.endpointNumber); continue; }
          if (r.data && r.data.byteLength) { ctl.enqueue(new Uint8Array(r.data.buffer, r.data.byteOffset, r.data.byteLength)); return; }
        }
        ctl.close();
      },
      cancel: () => { stop = true; },
    });
    this.writable = new WritableStream({ write: async (chunk) => { await d.transferOut(f.epOut.endpointNumber, chunk); } });
    this.stop = () => { stop = true; };
  }
  async setSignals({ dataTerminalReady = true, requestToSend = false } = {}) {
    await this.control(SET_CONTROL_LINE_STATE, (dataTerminalReady ? 1 : 0) | (requestToSend ? 2 : 0));
  }
  async close() {
    if (this.stop) this.stop();
    try { await this.setSignals({ dataTerminalReady: false }); } catch (_) {}
    try { await this.device.close(); } catch (_) {}
  }
}
