// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The FM-1 over its USB serial console (the same commands the Archiv and the Companion use: fm1_console.c), through Fune's
// transfer.js and fm1_plugins.js (vendor/, unchanged). One connection, opened when first needed, reopened when the cable was out.
import { SerialPort } from "serialport";
import { Console, listSlots, pull, push, crc32, fileInfo } from "../vendor/transfer/transfer.js";
import * as P from "../vendor/fm1_plugins.js";

const VID = "1209", PID = "0001";   // (the pid.codes pair Felucca's USB uses: chip/usb.c)
const err = (msg, extra = {}) => Object.assign(new Error(msg), { user: true, ...extra });

// a Node serial port as the port object Web Serial gives (what transfer.js's Console uses)
export function webPort(path) {
  let sp = null;
  return {
    path,
    async open() {
      sp = new SerialPort({ path, baudRate: 115200, autoOpen: false });
      await new Promise((ok, no) => sp.open((e) => (e ? no(e) : ok())));
      // the streams by hand, not Readable.toWeb / Writable.toWeb on the one duplex: on Windows that read side ended at once
      // (the console "lost" right after opening COM3, 2026-12-14). Data while nobody reads waits in the stream's queue
      let ended = false;
      this.readable = new ReadableStream({
        start(c) {
          sp.on("data", (d) => { if (!ended) c.enqueue(new Uint8Array(d)); });
          const end = () => { if (!ended) { ended = true; try { c.close(); } catch (_) {} } };
          sp.on("close", (e) => { if (e) console.error(`muckefm: ${path} closed: ${e.message}`); end(); });   // (stderr: the host's log)
          sp.on("error", (e) => { console.error(`muckefm: ${path}: ${e.message}`); end(); });
        },
        cancel() { ended = true; },
      });
      this.writable = new WritableStream({
        write(chunk) { return new Promise((ok, no) => sp.write(Buffer.from(chunk), (e) => (e ? no(e) : sp.drain(() => ok())))); },
      });
    },
    // DTR (the FM-1 speaks only while it is up). On Windows the port opens with DTR up already, and setting it again there
    // left the handle invalid (writes failed "GetOverlappedResult: Invalid handle", 2026-12-14): set only elsewhere
    async setSignals({ dataTerminalReady }) {
      if (process.platform === "win32" && dataTerminalReady) return;
      await new Promise((ok) => sp.set({ dtr: !!dataTerminalReady }, (e) => { if (e) console.error(`muckefm: ${path}: DTR: ${e.message}`); ok(); }));
    },
    async close() { if (sp && sp.isOpen) await new Promise((ok) => sp.close(() => ok())); },
  };
}

export async function findPorts() {
  let all = [];
  try { all = await SerialPort.list(); } catch (_) { return []; }   // (no port list on this system: MUCKEFM_PORT then)
  return all.filter((p) => (p.vendorId || "").toLowerCase() === VID && (p.productId || "").toLowerCase() === PID)
    .concat(all.filter((p) => /muckefm|felucca|fune/i.test(`${p.manufacturer} ${p.friendlyName || ""} ${p.pnpId || ""}`) && (p.vendorId || "").toLowerCase() !== VID));
}

export class FM1 {
  constructor({ path, portFactory, bridge } = {}) { this.path = path || process.env.MUCKEFM_PORT || null; this.portFactory = portFactory || webPort; this.bridge = bridge || null; this.con = null; }
  async connect() {
    // the Companion open (and Claude switched on there): through it, it holds the cable; else the cable itself
    if (this.con && this.via !== "companion" && this.bridge && this.bridge.connected && !this.path) await this.close();
    if (this.con) return this.con;
    if (this.bridge && this.bridge.connected && !this.path) {
      const con = this.bridge.io();
      let v;
      try { v = await con.ask("ver", 2000); } catch (e) { throw err(`The Companion is open but the FM-1 does not answer through it (${e.message}). Connect the FM-1 in the Companion (tab 1).`); }
      if (!/^ver /.test(v)) throw err(`The Companion answered: ${v}`);
      this.version = v.slice(4); this.con = con; this.port = "via the Companion"; this.via = "companion";
      return con;
    }
    let path = this.path;
    if (!path) {
      const ps = await findPorts();
      if (!ps.length) throw err("No FM-1 found on USB. Plug it in (a data cable), wait for the MUCKE FM logo, then try again. Or open the Companion in Chrome and switch Claude on there (tab 6).");
      path = ps[0].path;
    }
    let con = null;
    try { con = await P.consoleIo(this.portFactory(path)); const v = await con.ask("ver", 2000); if (!/^ver /.test(v)) throw new Error(v); this.version = v.slice(4); }
    catch (e) { try { con && await con.close(); } catch (_) {} throw err(`${path} is not answering as an FM-1 (${e.message}). Is the Companion or the Archiv holding it? Switch Claude on in the Companion (tab 6), or close those pages.`); }
    this.con = con; this.port = path; this.via = "usb";
    return con;
  }
  async close() { if (this.con) { try { await this.con.close(); } catch (_) {} this.con = null; } }
  async ask(cmd, timeout) {
    const con = await this.connect();
    try { return await con.ask(cmd, timeout); }
    catch (e) {
      if (e.code === "lost" || e.code === "noreply") { await this.close(); throw err(e.code === "lost" ? "The FM-1 went away (cable?). Plug it in and try again." : `No answer from the FM-1 to "${cmd.split(" ")[0]}". Try again.`); }
      throw e;
    }
  }
  // stat as an object: page, track, playing, step, bpm, live, rec, eng, slot, song ...
  async status() {
    const r = await this.ask("stat", 2000), o = {};
    for (const m of r.matchAll(/(\w+)=(\S+)/g)) o[m[1]] = /^-?\d+(\.\d+)?$/.test(m[2]) ? Number(m[2]) : m[2];
    if (typeof o.song === "string") o.song = o.song === "-" ? "" : o.song.replace(/_/g, " ");
    return { version: this.version, port: this.port, ...o };
  }
  async slots() { await this.connect(); return listSlots(this.con); }
  async readSlot(n) { await this.connect(); return (await pull(this.con, "song", n)).data; }
  // the song as it is in the FM-1's memory now (with what was turned since the last save)
  async readCurrent() {
    let r = await this.ask("songget", 3000);
    let m = r.match(/^ok bytes=(\d+) crc=0x([0-9A-Fa-f]{8})/);
    if (!m) throw err(`songget: ${r}`);
    const total = +m[1], crc = parseInt(m[2], 16);
    if (total > 65536) throw err(`songget: ${r}`);
    const data = new Uint8Array(total);
    let got = 0;
    while (got < total) {
      r = await this.ask(`slotdata ${got}`);
      m = r.match(/^ok (\d+) ([0-9A-Fa-f]+)$/);
      if (!m || +m[1] !== got) throw err(`slotdata: ${r}`);
      for (let i = 0; i < m[2].length && got < total; i += 2) data[got++] = parseInt(m[2].slice(i, i + 2), 16);
    }
    if (crc32(data) !== crc) throw err("the song came over garbled: try again");
    return data;
  }
  // a song into the FM-1's memory and loaded there (it plays at once if playing); not saved to a slot
  async writeCurrent(bytes) {
    if (fileInfo(bytes).kind !== "song") throw err("not a song file");
    let r = await this.ask(`songput ${bytes.length}`);
    if (r !== "ok") throw err(`songput: ${r}`);
    for (let i = 0; i < bytes.length; i += 24) {
      const part = Array.from(bytes.subarray(i, i + 24), (x) => x.toString(16).padStart(2, "0")).join("");
      r = await this.ask("songdata " + part);
      if (r !== `ok n=${Math.min(i + 24, bytes.length)}`) throw err(`songdata: ${r}`);
    }
    r = await this.ask("songload", 4000);
    if (!r.startsWith("ok")) throw err(`The FM-1 refused the song: ${r}`);
    return r;
  }
  async writeSlot(n, bytes) {
    await this.connect();
    try { return await push(this.con, "song", n, bytes); }
    catch (e) { throw err({ playing: "The FM-1 is playing: stop it first.", busy: "The FM-1 is still writing another file.", garbled: "Garbled on the way: try again." }[e.code] || `slot ${n}: ${e.reply || e.message}`); }
  }
  async save(n) { const r = await this.ask(`save ${n}`, 6000); if (!r.startsWith("ok")) throw err(`save ${n}: ${r}`); return r; }
  async load(n) { const r = await this.ask(`load ${n}`, 4000); if (!r.startsWith("ok")) throw err(`load ${n}: ${r}`); return r; }
  async play(on) {
    const s = await this.status();
    if (!!s.playing !== !!on) await this.ask("play");
    return (await this.status()).playing;
  }
  async instruments() { return P.listPlugs(await this.connect()); }
  async installInstrument(bytes, progress) { return P.install(await this.connect(), bytes, progress); }
}
