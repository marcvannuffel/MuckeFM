// The song tool: Nachtzug read, changed and written, then read back as the FM-1 would load it.
import { readFileSync } from "node:fs";
import * as S from "../src/song.js";
let fails = 0;
const check = (ok, what) => { console.log(`${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const throws = (f, re, what) => { try { f(); check(false, what + ": no error"); } catch (e) { check(re.test(e.message), `${what} (${e.message})`); } };

const nacht = new Uint8Array(readFileSync(new URL("../../web/demo/mucke-techno.krs", import.meta.url)));
let s = await S.open(nacht);
let d = s.describe(true);
check(d.name === "NACHTZUG" && d.bpm === 130, `read: ${d.name} ${d.bpm} BPM`);
check(d.tracks.map((t) => t.engine).join() === "Kiesel,Stier,Mutter,Nebel", `engines: ${d.tracks.map((t) => t.engine).join(" ")}`);
check(d.tracks[0].patterns.A[1] === "X...X...X...X...", "Kiesel BD lane of A");
check(d.tracks[1].patterns.A[0].name === "F1", `Stier's first note ${d.tracks[1].patterns.A[0].name}`);
check(d.scenes.length === 7 && d.chain.length === 10 && d.chain_loop, "scenes and chain");
check(S.noteNumber("C4") === 60 && S.noteNumber("F#2") === 42 && S.noteName(29) === "F1", "note names");

// change it
s.setName("mcp test"); s.setTempo(132, 10);
s.set(2, "sound", "CUT", 70); s.set(2, "sound", "WAVE", "Sqr");
s.set(4, "mixer", "LEVEL", 60); s.set(1, "fx", "FX1", "DLY");
s.setEngine(4, "Mops"); s.setTrackName(4, "lead");
s.notes(4, "A", [{ step: 1, note: "C3", len: 2, vel: 120 }, { step: 5, note: "Eb3" }, { step: 9, note: "G3", len: 4 }]);
s.lanes(1, "B", { BD: "X..xX...X..xX...", CH: "xxxxxxxxxxxxxxxx" });
s.notes(2, "F", [{ step: 3, note: "A2", len: 2 }]); s.lanes(1, "G", { BD: "X...X...X...X..." });   // (eight patterns: E .. H)
s.setLength(3, 5); s.scene(8, "GF--"); s.scene(7, "BBA-"); s.chain([{ scene: 1, bars: 2 }, { scene: 7, bars: 4 }], false);
throws(() => s.set(2, "sound", "NOPE", 1), /no NOPE/, "an unknown value");
throws(() => s.set(2, "sound", "WAVE", "Wobble"), /one of/, "an unknown name");
throws(() => s.notes(1, "A", [{ step: 1, note: 36 }]), /drum track/, "notes on a drum track");
throws(() => s.lanes(1, "A", { ZZ: "x...............".padEnd(16, ".") }), /no lane ZZ/, "an unknown lane");
const bytes = s.bytes();
check(bytes.length > 500 && bytes.length <= 3584, `saved: ${bytes.length} bytes (a slot holds 3584)`);

// read back
s = await S.open(bytes);
d = s.describe(true);
check(d.name === "MCP TEST" && d.bpm === 132 && d.swing === 10, `back: ${d.name} ${d.bpm}/${d.swing}`);
check(s.params(2, "sound").find((p) => p.label === "CUT").value === 70, "Stier CUT 70");
check(s.params(2, "sound").find((p) => p.label === "WAVE").value === 2, "Stier WAVE Sqr");
check(s.params(4, "mixer").find((p) => p.label === "LEVEL").value === 60, "track 4 level");
check(s.params(1, "fx").find((p) => p.label === "FX1").value === 3, "track 1 insert 1 DLY");
check(d.tracks[3].engine === "Mops" && d.tracks[3].preset === "LEAD", `track 4 ${d.tracks[3].engine} ${d.tracks[3].preset}`);
check(d.tracks[3].patterns.A.map((n) => n.name + "@" + n.step + "/" + n.len).join(" ") === "C3@1/2 D#3@5/1 G3@9/4", `notes ${d.tracks[3].patterns.A.map((n) => n.name + "@" + n.step).join(" ")}`);
check(d.tracks[0].patterns.B[0] === "X..xX...X..xX..." && d.tracks[0].patterns.B[4] === "xxxxxxxxxxxxxxxx" && d.tracks[0].patterns.B[2] === "................", "Kiesel B lanes replaced");
check(d.tracks[1].patterns.F.map((n) => n.name + "@" + n.step).join() === "A2@3" && d.tracks[0].patterns.G[0] === "X...X...X...X..." && !d.tracks[0].patterns.H, "patterns F and G kept, H (empty) not listed");
check(d.scenes.find((x) => x.scene === 8)?.tracks === "GF--", `scene 8 ${JSON.stringify(d.scenes.find((x) => x.scene === 8))}`);
check(d.tracks[0].patterns.A[1] === "X...X...X...X...", "Kiesel A untouched: " + d.tracks[0].patterns.A.join(" "));
check(d.tracks[2].length === 5, "track 3 five steps");
check(d.scenes.some((x) => x.scene === 7 && x.tracks === "BBA-") && d.chain.length === 2 && !d.chain_loop, "scene 7, chain of 2, not looping");
// a song with what 0.8.41 to 0.8.43 added (a pattern's own sound, a lane's way out, a hit's): not a byte of it lost by reading and
// writing it. When this fails after the firmware learnt something new: mcp/build-songtool.sh
const lw = new Uint8Array(readFileSync(new URL("./lane-way.krs", import.meta.url)));
s = await S.open(lw);
check(Buffer.compare(Buffer.from(s.bytes()), Buffer.from(lw)) === 0, "a song of 0.8.43 through the song tool: the same bytes");
const val = (ps, l) => ps.find((x) => x.label === l)?.value;
check(val(s.params(1, "edit", "BD"), "FX") === 2 && val(s.params(1, "edit", 3), "BUS1") === 40 && val(s.params(1, "edit", 3), "BUS2") === 33, "a lane's way out, read");
s.set(1, "edit", "FX", "2", "BD"); s.set(1, "edit", "BUS2", 60, 2); s.set(1, "bus2", "TIME", 50); s.set(1, "bus1", "SIZE", 70);
s = await S.open(s.bytes());
check(val(s.params(1, "edit", 2), "BUS2") === 60 && val(s.params(1, "bus1"), "SIZE") === 70 && s.params(1, "bus2").find((x) => x.label === "TIME").is === "1/8D", "a lane's send, the reverb and the delay, set");
const empty = await S.open(null);
check(empty.describe().tracks.length === 4, "the empty song");
console.log(fails ? `${fails} failed` : "all passed");
process.exit(fails ? 1 : 0);
