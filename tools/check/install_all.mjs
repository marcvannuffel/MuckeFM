// The installer's "Install everything" (web/install/all.js, the code the page runs) with stand-ins for the steps: the order, step 1
// skipped when the FM-1 already runs the firmware, the FM-1 waited for after each restart, a stop names its step and its reason and
// leaves the rest alone, and a second press goes on (each step does only what is missing). Step 1 starts before anything is awaited
// (the browser's MIDI request needs the click's user activation).
//   tools/check/install_all.sh
import { join } from "node:path";
const ROOT = process.argv[2] || "/m";
const { installEverything } = await import(join(ROOT, "web/install/all.js"));
let bad = 0;
const check = (name, ok, why = "") => { console.log((ok ? "ok   " : "FAIL ") + name + (ok ? "" : "  " + why)); bad += !ok; };

// a stand-in FM-1: what is on it, what each step does to it
function fm1(o = {}) {
  const st = { fw: o.fw || "stock", plugins: !!o.plugins, songs: !!o.songs, log: [], lines: [] };
  const s = {
    firmware: async () => { st.log.push("firmware");
      if (o.fwFail) return { ok: false, why: "Disconnected. Replug and press Install again." };
      if (st.fw === "new") return { ok: true, skipped: true, name: "MuckeFM 0.8.1" };
      st.fw = "new"; return { ok: true, name: "MuckeFM 0.8.1" }; },
    back: async (fresh) => { st.log.push(fresh ? "back+" : "back"); if (o.gone === st.log.filter((x) => x.startsWith("back")).length) return null;
      return { port: "port", io: { close: async () => st.log.push("close") } }; },
    instruments: async (l) => { st.log.push("instruments");
      if (!l || l.port !== "port") return { ok: false, why: "no link" };
      if (o.insThrow) { o.insThrow = false; throw new Error("line gone"); }
      if (o.insFail) { o.insFail = false; return { ok: false, why: "The FM-1 is playing: press STOP, then again." }; }
      const fresh = !st.plugins; st.plugins = true;
      return { ok: true, names: ["Mutter", "Stier", "Kiesel", "Mops", "Nebel", "Acid (303)"], restarted: fresh }; },
    songs: async (port) => { st.log.push("songs");
      if (port !== "port") return { ok: false, why: "no port" };
      if (o.songFail) return { ok: false, why: "The FM-1 is playing: press STOP, then again." };
      st.songs = true; return { ok: true, where: "Licht (1), Rost (2)", loaded: "Licht" }; },
  };
  const tell = (n, t, c) => st.lines.push({ n, t, c });
  return { st, s, tell, last: () => st.lines[st.lines.length - 1] };
}

{ // a stock FM-1: everything, in order, the FM-1 waited for after both restarts
  const d = fm1(); const r = await installEverything(d.s, d.tell);
  check("stock: all three steps, done", r.ok && d.last().c === "ok", JSON.stringify(d.last()));
  check("stock: order", d.st.log.join(" ") === "firmware back+ instruments back+ close songs", d.st.log.join(" "));
  check("stock: done names firmware, instruments, songs", /MuckeFM 0\.8\.1/.test(r.text) && /Mutter, Stier, Kiesel, Mops, Nebel/.test(r.text) && /Licht \(1\), Rost \(2\)/.test(r.text) && /press PLAY/.test(r.text), r.text);
  check("stock: steps told in order", /^1+2+3+$/.test(d.st.lines.map((l) => l.n).join("")), d.st.lines.map((l) => l.n).join(""));
}
{ // already on the firmware, instruments there: step 1 skipped and said, no waiting for restarts
  const d = fm1({ fw: "new", plugins: true }); const r = await installEverything(d.s, d.tell);
  check("current: done", r.ok);
  check("current: step 1 skipped and said", d.st.lines.some((l) => l.n === 1 && /already runs MuckeFM 0\.8\.1: step 1 skipped/.test(l.t)));
  check("current: no restart waits", d.st.log.join(" ") === "firmware back instruments back close songs", d.st.log.join(" "));
}
{ // step 1 stops: its own message, nothing else runs
  const d = fm1({ fwFail: true }); const r = await installEverything(d.s, d.tell);
  check("fw fails: stops at 1", !r.ok && r.step === 1 && d.last().c === "bad" && /Stopped at step 1 \(the firmware\): Disconnected\. Replug/.test(d.last().t), d.last().t);
  check("fw fails: nothing more", d.st.log.join(" ") === "firmware", d.st.log.join(" "));
}
{ // the FM-1 does not come back after step 1
  const d = fm1({ gone: 1 }); const r = await installEverything(d.s, d.tell);
  check("gone: stops at 2", !r.ok && r.step === 2 && /did not come back/.test(d.last().t), d.last().t);
  check("gone: no instruments", !d.st.log.includes("instruments"));
}
{ // step 2 stops (playing), then Install everything again goes on: step 1 skipped, the rest done
  const d = fm1({ insFail: true }); let r = await installEverything(d.s, d.tell);
  check("ins fails: stops at 2 with its message", !r.ok && r.step === 2 && /step 2 \(the instruments\): The FM-1 is playing/.test(d.last().t) && /again/.test(d.last().t), d.last().t);
  check("ins fails: no songs", !d.st.log.includes("songs"));
  d.st.log.length = 0; r = await installEverything(d.s, d.tell);
  check("resume: done", r.ok && d.st.fw === "new" && d.st.plugins && d.st.songs);
  check("resume: firmware skipped", d.st.lines.some((l) => /step 1 skipped/.test(l.t)) && d.st.log[1] === "back", d.st.log.join(" "));
}
{ // a step that throws stops as one that says no
  const d = fm1({ insThrow: true }); const r = await installEverything(d.s, d.tell);
  check("throw: stops at 2 with the error", !r.ok && r.step === 2 && /line gone/.test(d.last().t), d.last().t);
}
{ // step 3 stops; the FM-1 not back before step 3
  const d = fm1({ songFail: true }); let r = await installEverything(d.s, d.tell);
  check("songs fail: stops at 3", !r.ok && r.step === 3 && /step 3 \(the first songs\): The FM-1 is playing/.test(d.last().t), d.last().t);
  const e = fm1({ gone: 2 }); r = await installEverything(e.s, e.tell);
  check("gone before songs: stops at 3", !r.ok && r.step === 3 && !e.st.log.includes("songs"));
}
{ // step 1 is asked for in the click itself, before anything is awaited
  const d = fm1(); const p = installEverything(d.s, d.tell);
  check("firmware asked synchronously", d.st.log[0] === "firmware", d.st.log.join(" "));
  await p;
}
{ // instruments.js (needs a browser: checked in its source): the single steps are locked while Install everything runs, an early return lets go of the link, the tap button comes early on a computer that never allowed the port
  const { readFileSync } = await import("node:fs");
  const src = readFileSync(join(ROOT, "web/install/instruments.js"), "utf8");
  check("locked: clicks on ins/song/find/go swallowed while running", /running && e\.target\.closest\("#ins, #song, #find, #go"\)\) \{ e\.preventDefault\(\); e\.stopImmediatePropagation\(\)/.test(src));
  check("locked: ins and song disabled for the run, kept so by their own finally", /running = true; \$\("ins"\)\.disabled = true; \$\("song"\)\.disabled = true/.test(src) && /\$\("ins"\)\.disabled = running/.test(src) && /\$\("song"\)\.disabled = running/.test(src));
  check("locked: lifted when the run ends", /running = false; \$\("ins"\)\.disabled = false; \$\("song"\)\.disabled = false/.test(src));
  check("busy early return closes link.io", /if \(busy\) \{ if \(link && link\.io\) link\.io\.close\(\)/.test(src));
  check("tap button after NEVER_TRIES failed tries (computer, never seen)", /NEVER_TRIES = 4/.test(src) && /tap && !seen && !preferUsb\(\) && t \+ 1 >= NEVER_TRIES\) break/.test(src));
  const pass = readFileSync(join(ROOT, "web/install/pass.js"), "utf8");
  check("MAX_RESTARTS is 4", /^const MAX_RESTARTS = 4;/m.test(pass));
}
console.log(bad ? `${bad} FAILED` : "all ok");
process.exit(bad ? 1 : 0);
