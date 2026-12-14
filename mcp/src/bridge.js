// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The Companion as the way to the FM-1: one page holds the USB cable, so while the Companion is open the server asks the FM-1
// through it. A WebSocket on this computer only (127.0.0.1); the Companion connects to it when "Claude" is switched on there.
// Each console command goes as { id, op: "ask" | "lines", cmd, t }, the Companion answers { id, r } or { id, code, message }.
// Only pages from the MuckeFM site (or one served on this computer) are let in.
import { WebSocketServer } from "ws";

export const BRIDGE_PORT = Number(process.env.MUCKEFM_BRIDGE_PORT ?? 7466);
const ORIGINS = [/^https:\/\/marcvannuffel\.github\.io$/, /^https?:\/\/(localhost|127\.0\.0\.1)(:\d+)?$/,
  ...String(process.env.MUCKEFM_ORIGINS || "").split(",").filter(Boolean).map((o) => new RegExp("^" + o.trim().replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "$"))];
const err = (code, message) => Object.assign(new Error(message), { code });

export class Bridge {
  constructor(port = BRIDGE_PORT) { this.port = port; this.ws = null; this.pending = new Map(); this.next = 1; this.hello = null; this.queue = Promise.resolve(); }
  // listen; false when the port is taken (another server) or switched off (port 0)
  start() {
    if (!this.port) return Promise.resolve(false);
    return new Promise((ok) => {
      // MUCKEFM_BRIDGE_HOST: only for a server in a container (0.0.0.0 there, published on the computer's 127.0.0.1 only)
      const wss = new WebSocketServer({ host: process.env.MUCKEFM_BRIDGE_HOST || "127.0.0.1", port: this.port, maxPayload: 64 * 1024,
        verifyClient: ({ origin }) => ORIGINS.some((o) => o.test(origin || "")) });
      wss.on("listening", () => { this.wss = wss; ok(true); });
      wss.on("error", () => ok(false));
      wss.on("connection", (ws) => {
        if (this.ws) { const old = this.ws; this.ws = null; this.drop("lost", "Another Companion took over."); try { old.close(); } catch (_) {} }
        this.ws = ws; this.hello = null;
        ws.on("message", (m) => {
          let o; try { o = JSON.parse(String(m)); } catch (_) { return; }
          if (o.hello) { this.hello = o; return; }
          const p = this.pending.get(o.id); if (!p) return;
          this.pending.delete(o.id); clearTimeout(p.timer);
          if (o.code) p.no(err(o.code, o.message || o.code)); else p.ok(o.r);
        });
        ws.on("close", () => { if (this.ws === ws) { this.ws = null; this.drop("lost", "The Companion closed."); } });
      });
    });
  }
  get connected() { return !!(this.ws && this.ws.readyState === 1); }
  drop(code, msg) { for (const p of this.pending.values()) { clearTimeout(p.timer); p.no(err(code, msg)); } this.pending.clear(); }
  send(op, cmd, t = 1500) {
    if (!this.connected) return Promise.reject(err("lost", "The Companion is not connected."));
    const id = this.next++;
    return new Promise((ok, no) => {
      const timer = setTimeout(() => { this.pending.delete(id); no(err("noreply", `no answer to ${cmd.split(" ")[0]}`)); }, t + 4000);   // (the Companion's own wait, and the way)
      this.pending.set(id, { ok, no, timer });
      this.ws.send(JSON.stringify({ id, op, cmd, t }));
    });
  }
  // the console as transfer.js and fm1_plugins.js want it (askLines: the first line's n= says how many follow: plugs)
  io() {
    return { ask: (c, t) => this.send("ask", c, t), askLines: (c, more, t) => this.send("lines", c, t), run: (fn) => fn(), close: async () => {}, via: "companion" };
  }
  async close() { this.drop("lost", "closed"); if (this.wss) await new Promise((r) => this.wss.close(() => r())); }
}
