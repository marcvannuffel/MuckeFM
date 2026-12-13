// MUCKE FM Companion: works offline once seen (network first, the cache when there is none)
const C = "muckefm-companion-2";
self.addEventListener("install", (e) => { e.waitUntil(caches.open(C).then((c) => c.addAll(["./", "companion.js", "transfer.js", "usbserial.js", "manifest.webmanifest", "../lib/store.js", "../lib/audio.js", "../lib/lame.min.js"]))); self.skipWaiting(); });
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("fetch", (e) => {
  if (e.request.method !== "GET") return;
  e.respondWith(fetch(e.request).then((r) => { const k = r.clone(); caches.open(C).then((c) => c.put(e.request, k)); return r; }).catch(() => caches.match(e.request)));
});
