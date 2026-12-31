// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
// The installer's "Install everything": step 1 (the firmware; skipped when the FM-1 already runs it), the FM-1 found again after its
// restart, step 2 (the instruments), step 3 (the first songs), told in one line. Every step does only what is missing, so after a stop
// the same button goes on where it stopped. No page here: the steps come in (instruments.js wires them to the page;
// tools/check/install_all.mjs to stand-ins).
//   s.firmware()       -> { ok, skipped, name, why }   (name: what the FM-1 runs afterwards, e.g. "MuckeFM 0.8.1")
//   s.back(restarted)  -> { port, io } | null          (the FM-1 on its console again; restarted: it is coming back from a restart)
//   s.instruments(l)   -> { ok, why, names, restarted, note }
//   s.songs(port)      -> { ok, why, where, loaded }
//   tell(step, text, cls)   step 1..3, cls "" | "ok" | "bad"
export const STEP = { 1: "the firmware", 2: "the instruments", 3: "the first songs" };

export async function installEverything(s, tell) {
  const stop = (n, why) => {
    tell(n, `Stopped at step ${n} (${STEP[n]}): ${why || "it did not finish."} Then press Install everything again: it goes on where it stopped.`, "bad");
    return { ok: false, step: n };
  };
  const run = async (n, f) => { try { return await f(); } catch (e) { return { ok: false, why: e && e.message || String(e) }; } };
  tell(1, "Connecting…");
  const fw = await run(1, () => s.firmware());
  if (!fw.ok) return stop(1, fw.why);
  if (fw.skipped) tell(1, `This FM-1 already runs ${fw.name || "the current firmware"}: step 1 skipped.`);
  tell(2, fw.skipped ? "Connecting…" : "The FM-1 restarts with the new firmware: waiting for it (~10 s)…");
  let link = await run(2, () => s.back(!fw.skipped));
  if (!link || link.ok === false) return stop(2, "The FM-1 did not come back: unplug it, plug it in, wait for the MUCKE FM logo.");
  const ins = await run(2, () => s.instruments(link));
  if (!ins.ok) return stop(2, ins.why);
  tell(3, ins.restarted ? "The FM-1 restarts so the instruments go live: waiting for it (~10 s)…" : "Connecting…");
  link = await run(3, () => s.back(!!ins.restarted));
  if (!link || link.ok === false) return stop(3, "The FM-1 did not come back: unplug it, plug it in, wait for the MUCKE FM logo.");
  if (link.io) try { await link.io.close(); } catch (_) {}   // (step 3 opens its own line)
  const so = await run(3, () => s.songs(link.port));
  if (!so.ok) return stop(3, so.why);
  const text = `Done. On the FM-1 now: ${fw.name || "MuckeFM"}; the instruments ${(ins.names || []).join(", ")}; the songs ${so.where}.` +
               (so.loaded ? ` ${so.loaded} is loaded: press PLAY.` : "") + (ins.note ? ` ${ins.note}` : "");
  tell(3, text, "ok");
  return { ok: true, text };
}
