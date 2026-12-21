// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// One page at a time holds the FM-1 (on Android the whole device: no MIDI for the installer either). The installer asks this
// site's other tabs (the Companion, the Archiv) to let it go, and says when it is done, so they can take it again.
const ch = typeof BroadcastChannel === "function" ? new BroadcastChannel("muckefm-fm1") : null;
// ask the others to let go; resolves once they had a moment to close
export function want(who) { if (ch) ch.postMessage({ want: who }); return new Promise((r) => setTimeout(r, ch ? 400 : 0)); }
export function free(who) { if (ch) ch.postMessage({ free: who }); }
export function onWant(f) { if (ch) ch.addEventListener("message", (e) => { if (e.data && e.data.want) f(e.data.want); }); }
export function onFree(f) { if (ch) ch.addEventListener("message", (e) => { if (e.data && e.data.free) f(e.data.free); }); }
