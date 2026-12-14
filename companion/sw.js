// MUCKE FM Companion: works offline once seen (network first, the cache when there is none)
const C = "muckefm-companion-14";
self.addEventListener("install", (e) => { e.waitUntil(caches.open(C).then((c) => c.addAll(["./", "companion.js", "tap.js", "transfer.js", "usbserial.js", "usbrec.js", "manifest.webmanifest", "../lib/store.js", "../lib/audio.js", "../lib/lame.min.js", "../lib/instruments.js", "../lib/handoff.js", "../app/fm1_plugins.js", "../app/transfer/transfer.js"]))); self.skipWaiting(); });
self.addEventListener("activate", (e) => e.waitUntil(   // (the older caches go)
  caches.keys().then((ks) => Promise.all(ks.filter((k) => k.startsWith("muckefm-companion-") && k !== C).map((k) => caches.delete(k)))).then(() => self.clients.claim())));
self.addEventListener("fetch", (e) => {
  if (e.request.method !== "GET" || new URL(e.request.url).origin !== location.origin) return;
  e.respondWith(fetch(e.request, { cache: "no-cache" }).then((r) => {
    if (r.ok && r.status === 200 && r.type === "basic") { const k = r.clone(); caches.open(C).then((c) => c.put(e.request, k)).catch(() => {}); }   // (only good copies kept)
    return r;
  }).catch(() => caches.match(e.request)));
});
