// how long a minute takes, next to another build that is known to run on the FM-1: node test/speed.mjs a.wasm b.wasm
import fs from "fs";
for (const f of process.argv.slice(2)) {
  const ex = (await WebAssembly.instantiate(fs.readFileSync(f), {})).instance.exports; ex._initialize(); ex.web_nor_erase(); if (ex.web_dm_seed) ex.web_dm_seed(5); ex.web_boot();
  const run = (s) => { const t = performance.now(); for (let i = 0; i < s * 44100 / 128; i++) ex.web_render(128); return performance.now() - t; };
  run(20); const d0 = ex.web_screen_draws(), t = Math.min(run(20), run(20), run(20));
  ex.web_keys(0b1000100010001); const k = Math.min(run(5), run(5)) * 4;
  console.log(f, `20 s in ${t.toFixed(0)} ms; with four keys down ${k.toFixed(0)} ms; pictures a second ${((ex.web_screen_draws() - d0) / 70).toFixed(1)}`);
}
