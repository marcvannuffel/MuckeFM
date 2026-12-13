// SPDX-License-Identifier: MPL-2.0
// MUCKE FM's store in this browser (IndexedDB, one per site): "files" (songs and presets: the Archiv) and "takes" (recordings,
// each filed under the song it was made with: the Companion). Nothing leaves the device unless shared or downloaded.
let dbp = null;
export function db() {
  if (!dbp) dbp = new Promise((ok, no) => {
    const r = indexedDB.open("muckefm-archiv", 2);
    r.onupgradeneeded = () => {
      const d = r.result;
      if (!d.objectStoreNames.contains("files")) d.createObjectStore("files", { keyPath: "id", autoIncrement: true });
      if (!d.objectStoreNames.contains("takes")) d.createObjectStore("takes", { keyPath: "id", autoIncrement: true });
    };
    r.onsuccess = () => ok(r.result); r.onerror = () => no(r.error);
  });
  return dbp;
}
async function tx(store, mode, f) {
  const d = await db();
  return new Promise((ok, no) => { const t = d.transaction(store, mode), r = f(t.objectStore(store)); t.oncomplete = () => ok(r && r.result); t.onerror = () => no(t.error); });
}
const api = (store) => ({
  all: () => tx(store, "readonly", (s) => s.getAll()),
  add: (e) => tx(store, "readwrite", (s) => s.add(e)),
  put: (e) => tx(store, "readwrite", (s) => s.put(e)),
  del: (id) => tx(store, "readwrite", (s) => s.delete(id)),
});
export const files = api("files"), takes = api("takes");
export const songKey = (name) => (name || "").trim().toUpperCase().replace(/_/g, " ") || "—";   // (a take's song and a file's name meet here)
export async function migrateCompanion() {   // the first Companion kept its takes in a database of its own: moved here once
  if (!indexedDB.databases) return;
  const ds = await indexedDB.databases();
  if (!ds.some((d) => d.name === "muckefm-companion")) return;
  const old = await new Promise((ok) => { const r = indexedDB.open("muckefm-companion"); r.onsuccess = () => ok(r.result); r.onerror = () => ok(null); });
  if (old && old.objectStoreNames.contains("takes")) {
    const all = await new Promise((ok) => { const q = old.transaction("takes").objectStore("takes").getAll(); q.onsuccess = () => ok(q.result); q.onerror = () => ok([]); });
    for (const t of all) { delete t.id; t.song = t.song || "—"; await takes.add(t); }
  }
  if (old) old.close();
  indexedDB.deleteDatabase("muckefm-companion");
}
