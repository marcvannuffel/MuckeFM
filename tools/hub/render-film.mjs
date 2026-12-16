// the film's cards (film.html) as PNGs: open, one a song (its instruments lit), end.   render-film.mjs DIR   (DIR/N/info: the bar's length, the four engines)
import { chromium } from "playwright"; import { readFileSync } from "node:fs";
const dir = process.argv[2], rows = readFileSync("/m/tools/hub/songs.txt", "utf8").split("\n").filter((l) => l && l[0] !== "#").map((l) => l.split("|"));
const uses = rows.map((_, i) => readFileSync(`${dir}/${i}/info`, "utf8").toUpperCase());
const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 720, height: 720 } });
await p.goto("file:///m/build/hub/film.html");
for (const [id, i] of [["open", -1], ...rows.map((_, k) => ["song", k]), ["end", -1]]) {
  await p.evaluate(([id, i, rows, use]) => {
    document.querySelectorAll(".card").forEach((c) => c.classList.toggle("show", c.id === id)); if (i < 0) return;
    document.querySelector("#name").textContent = rows[i][1]; document.querySelector("#what").textContent = rows[i][2];
    document.querySelectorAll(".inst li").forEach((l) => l.classList.toggle("on", use.includes(l.querySelector("b").textContent.toUpperCase())));
    document.querySelector(".list").replaceChildren(...rows.map((r, k) => { const l = document.createElement("li"); l.textContent = r[1]; if (k === i) l.className = "on"; return l; }));
  }, [id, i, rows, i < 0 ? "" : uses[i]]);
  await p.screenshot({ path: `${dir}/card_${i < 0 ? id : i}.png` });
}
await b.close();
