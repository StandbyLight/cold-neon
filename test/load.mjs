// What load would the FM-1 report? The same browser build of 0.15 as ran on a real FM-1 (measured there: 40 % at rest, 50-67 % played, 75 % at worst) is the yardstick.
// Sound and picture are told apart by timing each 64-frame call: a call in which the screen was drawn has a picture in it.   node test/load.mjs yard.wasm other.wasm..
import fs from "fs";
const med = (a) => a.sort((x, y) => x - y)[a.length >> 1];
async function one(f, held, secs = 12) {
  const ex = (await WebAssembly.instantiate(fs.readFileSync(f), {})).instance.exports; ex._initialize(); ex.web_nor_erase?.(); ex.web_dm_seed?.(5); ex.web_boot();
  const N = 128; for (let i = 0; i < 25 * 44100 / N; i++) ex.web_render(N);
  if (held) ex.web_keys(held);
  for (let i = 0; i < 3 * 44100 / N; i++) ex.web_render(N);
  const snd = [], pic = []; let sum = 0;
  for (let i = 0; i < secs * 44100 / N; i++) { const d = ex.web_screen_draws(), t = performance.now(); ex.web_render(N); const e = performance.now() - t; (ex.web_screen_draws() === d ? snd : pic).push(e); }
  const s = [...snd].sort((a, b) => a - b).slice(0, Math.floor(snd.length * .97)).reduce((a, b) => a + b, 0) / Math.floor(snd.length * .97);
  return { sound: s * 44100 / N, frame: pic.length ? med(pic) - s : 0, fps: pic.length / secs };      // ms of work a second; ms a picture; pictures a second
}
const best = async (f, h) => { let b; for (let i = 0; i < 4; i++) { const r = await one(f, h); if (!b || r.sound < b.sound) b = { ...r, frame: Math.min(r.frame, b?.frame ?? 1e9) }; } return b; };
const [yard, ...rest] = process.argv.slice(2), y0 = await best(yard, 0), y1 = await best(yard, 0b1000100010001);
const k = 400 / y0.sound;                                                      // ms on the FM-1 for a ms here
console.log(`0.15 here: at rest ${y0.sound.toFixed(2)} ms a second, four keys ${y1.sound.toFixed(2)} (that would be ${(y1.sound * k / 10).toFixed(0)} % on the FM-1; it said 50-67) -> one ms here is ${k.toFixed(0)} ms there`);
for (const f of rest) { const a = await best(f, 0), b = await best(f, 0b1000100010001);
  console.log(`${f.split("/").slice(-3).join("/")}: sound at rest ${(a.sound * k / 10).toFixed(0)} %, four keys ${(b.sound * k / 10).toFixed(0)} %; a picture ${(a.frame * k).toFixed(0)} ms of the processor (here ${a.frame.toFixed(3)} ms, ${a.fps.toFixed(1)} a second)`); }
