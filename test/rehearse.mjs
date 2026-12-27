/* the installer page's own code, cut out of the page as it is, against a make-believe FM-1: from another firmware, a pulled cable, the wrong model, and going back.
 *   node test/rehearse.mjs PAGE.html PACKAGE.fwsc [FROM-IDENTITY] */
import { readFileSync } from "node:fs";
import vm from "node:vm";
import { webcrypto as crypto } from "node:crypto";
const [page, pkg, from = "FM-1_950"] = process.argv.slice(2), html = readFileSync(page, "utf8"), raw = new Uint8Array(readFileSync(pkg)); let bad = 0;
const ok = (c, w) => { console.log(`  ${c ? "ok  " : "FAIL"} ${w}`); bad += !c; }, eq = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const js = [...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map((m) => m[1]).join("\n"), meta = JSON.parse(js.match(/^const meta = (\{.*\});$/m)[1]);
const end = js.indexOf("\n}\n", js.indexOf("class Updater")) + 3, code = js.slice(0, end).replace(/^const meta = .*$/m, "").replace(/^import .*$/gm, "").replace(/^export /gm, "");
const box = { checked: false }, quick = (f, ms) => setTimeout(f, ms > 100 ? ms / 40 : ms);                    // the page's waits, forty times as fast
const P = vm.runInNewContext(code + "\n;({ Updater, logicalImage, productOf, pack7, unpack7 })", { setTimeout: quick, clearTimeout, setInterval, clearInterval, console, TextEncoder, TextDecoder, Uint8Array, Date, navigator: {}, document: { getElementById: () => box }, window: {} });
const inside = new Uint8Array(Buffer.from(meta.pkg.split(",")[1], "base64")); ok(eq(inside, raw), "the page holds the package that was tested"); ok(P.productOf(raw) === meta.product, `package and page both say ${meta.product}`);
const image = P.logicalImage(raw), mine = Buffer.concat([...Array.from({ length: 20 }, (_, i) => raw.subarray(i * 48, i * 48 + 47)), raw.subarray(960)]); ok(eq(image, new Uint8Array(mine)), "it is unpacked as the packer packed it");
const HS = [0xF0, 0, 0x32, 0x45, 0, 0, 0, 0x40, 0x7F, 0xF7], WHOLE = [0xF0, ...P.pack7([0, 0x59, 0x11, 1, 0, 0, 1, 0xFE]), 0xF7], UP = [0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7], enc = (s) => [...new TextEncoder().encode(s)];
class Fake {
  constructor(id, to, model, pull = Infinity, name = "FM-1", takes = image) { Object.assign(this, { to, model, pull, name, takes, served: 0, bad: 0, got: new Uint8Array(takes.length), wrote: 0, access: { inputs: new Map(), outputs: new Map() } }); this.boot(id); }
  boot(id) {
    this.id = id; this.ask = null; this.q = [];
    for (const m of [this.access.inputs, this.access.outputs]) { for (const p of m.values()) p.state = "disconnected"; m.clear(); }
    const k = Math.random().toString(36).slice(2), name = id.startsWith("ota-") ? "FM-1 OTA" : this.name;
    this.i = { id: "i" + k, name, state: "connected", onmidimessage: null, open: async () => {} };
    this.o = { id: "o" + k, name, state: "connected", open: async () => {}, send: (d) => { if (this.o.state !== "connected") throw new Error("InvalidStateError"); setTimeout(() => this.rx([...d]), 0); } };
    this.access.inputs.set(this.i.id, this.i); this.access.outputs.set(this.o.id, this.o);
  }
  tx(b) { const i = this.i; setTimeout(() => i.state === "connected" && i.onmidimessage?.({ data: Uint8Array.from(b) }), 0); }
  rx(d) {
    const whole = eq(d, WHOLE), long = !this.id.startsWith("ota-") && /_\d{4,}$/.test(this.id);      // (a real one with a long number says three digits of it, and all of it only to whoever asks for that; the others don't answer that question)
    if (whole && !long) return;
    if (eq(d, HS) || whole) { const t = enc(whole || !long ? this.id : this.id.replace(/(_\d{3}).*/, "$1")), m = ([0xF0, ...P.pack7([0, 0x59, 0x11, 0, 0, 0, ...t, ...new Array(28 - t.length).fill(0).map((_, i, z) => (this.chip && i >= z.length - 4 && i < z.length - 1 ? [0xB3, 0x60, 0x14][i - z.length + 4] : 0))]), 0xF7]);
      if (whole && this.deaf) { this.deaf--; return; } this.tx(m); if (!whole && this.twice) this.tx(m); }
    else if (eq(d, UP)) {
      this.w = this.id.startsWith("ota-"); this.q = this.w ? [] : [[0, 64], [0x40, 160], [0x1000, 512], [0xE0000000, 8]];
      if (this.w) { for (let a = 0; a < this.takes.length; a += 512) this.q.push([a, Math.min(512, this.takes.length - a)]); this.q.push([0xF0000000, 8]); } this.next();
    } else if (this.ask) {
      const u = P.unpack7(d.slice(1, -1)), [a, n] = this.ask, fin = a >= 0xE0000000, g = u.slice(14, 14 + (fin ? 8 : n));
      if (!eq([...g], fin ? [...enc("success"), 0] : [...this.takes.subarray(a, a + n)])) this.bad++; else if (this.w && !fin) { this.got.set(g, a); this.wrote += n; }
      this.ask = null; if (++this.served >= this.pull) { this.i.state = this.o.state = "disconnected"; return; }
      if (a === 0xE0000000) setTimeout(() => this.boot("ota-" + this.model + "_950"), 8); else if (a === 0xF0000000) setTimeout(() => this.boot(this.to), 8); else this.next();
    }
  }
  next() { const r = this.q.shift(); if (!r) return; this.ask = r; const [a, n] = r, u = [0, 0x59, 0x30, 0, 0, 0, 0, a & 255, a >>> 8 & 255, a >>> 16 & 255, a >>> 24 & 255, n & 255, n >> 8, 0]; let s = 0; for (let i = 6; i < 14; i++) s += u[i]; u.push(~s & 255); this.tx([0xF0, ...P.pack7(u), 0xF7]); }
}
const go = (d, f = "install") => (f === "install" ? new P.Updater(d.access).install(image, meta.product) : new P.Updater(d.access).resume(image, null, meta.product)).then((x) => x, (e) => e);
const FROM = [["AMB-1", "FM-1_701", "AMB-1 FM-1"], ["Felucca", "FM-1_904", "Felucca"], ["a fork of Felucca", "FM-1_950", "Felucca"], ["an early COLD NEON", "FM-1_951", "AFTERIMAGE FM-1"], ["COLD NEON up to 0.29, with the old number", "FM-1_951", "COLD NEON FM-1"], ["COLD NEON itself", "FM-1_26536366", "COLD NEON FM-1"], ["M-VAVE's V15", "FM-1_015", "FM-1"], ["M-VAVE's V16", "FM-1_016", "SINCO"], ["one nobody knows", "FM-1_333", "USB-MIDI"]];
await Promise.all([
  ...FROM.map(async ([who, id, name]) => { const d = new Fake(id, meta.product, "FM-1", Infinity, name), r = await go(d); ok(r === meta.product && !d.bad && d.wrote === image.length && eq(d.got, image), `installed over ${who} (${id}, "${name}"): all ${d.wrote} bytes arrived as they are, and it reports ${r.message ?? r}`); }),
  (async () => { const d = new Fake(from, from, "FM-1"), r = await go(d); ok(r.code === "mismatch", "if the old firmware comes back, it says so"); })(),
  (async () => { const d = new Fake("FM-2_001", meta.product, "FM-2"), r = await go(d); ok(r.code === "model" && !d.served, "another model is refused before anything is sent"); })(),
  (async () => { const d = new Fake(from, meta.product, "FM-1", 3), r = await go(d); ok(r.code === "lost" || r.code === "noloader", `cable pulled before writing: ${r.message}`); })(),
  (async () => { const d = new Fake(from, meta.product, "FM-1", Infinity, "SHRUB"), r = await go(d); ok(r.code === "notfound" && !d.served, "a port with a name the page doesn't know is left alone until the box is ticked"); })(),
  (async () => { const d = new Fake(from, meta.product, "FM-1", 400), r = await go(d); ok(r.code === "lost", `cable pulled while writing: ${r.message}`); d.pull = Infinity; d.boot("ota-FM-1_950"); d.wrote = 0; const z = await go(d, "resume"); ok(z === true && eq(d.got, image) && d.wrote === image.length, "plugged in again, it starts the writing over and finishes"); })()]);
box.checked = true; { const d = new Fake(from, meta.product, "FM-1", Infinity, "SHRUB"), r = await go(d); ok(r === meta.product && eq(d.got, image), "with the box ticked it is found and installed over"); } box.checked = false;
/* the page as a whole: its buttons, on a make-believe screen */
async function whole(d, press, stock) {
  const els = {}, el = (id) => els[id] ??= { id, checked: false, dataset: {}, textContent: "", value: 0, files: [], on: {}, addEventListener(k, f) { this.on[k] = f; } }; let asked = 0;
  const doc = { getElementById: el, querySelectorAll: () => [], documentElement: {}, body: { append() {} }, createElement: () => ({ click() {}, remove() {} }) };
  vm.runInNewContext(js.replace(/^import .*$/gm, "").replace(/^export /gm, "") + "\n;setStock = (s) => { stock = s; };", Object.assign(globalThis.__c = { setStock: 0 }, { setTimeout: quick, clearTimeout, setInterval, clearInterval, console, TextEncoder, TextDecoder, Uint8Array, DataView, Date, crypto, Blob, URL, fetch, atob, btoa, navigator: { language: "en", requestMIDIAccess: async () => d.access }, document: doc, window: { addEventListener() {} }, confirm: () => (asked++, true) })); const c = globalThis.__c;
  for (let i = 0; i < 200 && el("go").disabled !== false; i++) await new Promise((r) => setTimeout(r, 10));
  if (stock) c.setStock(stock); await el(press).on.click(); return { says: el("status").textContent, asked, log: el("log").textContent };
}
{ const d = new Fake("FM-1_951", meta.product, "FM-1", Infinity, "COLD NEON FM-1"), r = await whole(d, "go"); ok(/^Done/.test(r.says) && eq(d.got, image), `the page's own Install button, a COLD NEON with the old number on it: "${r.says}"`); }
{ const d = new Fake(meta.product, meta.product, "FM-1", Infinity, "COLD NEON FM-1"), r = await whole(d, "go"); ok(/^Done/.test(r.says) && eq(d.got, image), `the same over COLD NEON itself: "${r.says}"`); }
{ const d = new Fake(from, meta.product, "FM-1"); d.deaf = 1; const r = await go(d); ok(r === meta.product, `one answer to the second question lost: ${r.message ?? r}`); }
{ const d = new Fake(from, meta.product, "FM-1"); d.twice = 1; const r = await go(d); ok(r === meta.product, `the first answer comes twice: ${r.message ?? r}`); }
{ const d = new Fake("FM-1_904", meta.product, "FM-1", Infinity, "Felucca"); d.chip = 1; const r = await go(d); ok(r === meta.product, `the flash ID stands behind the name: ${r.message ?? r}`); }
{ const d = new Fake("FM-1_701", "FM-1_015", "FM-1"), r = await whole(d, "stock-go", { product: "FM-1_015", image: image.slice().reverse() }); ok(/can't back up the firmware/.test(r.says) && !d.wrote, `back to the official firmware from one that knows no backup: "${r.says}"`); }
{ const d = new Fake(from, meta.product, "FM-1", Infinity, "SHRUB"), r = await whole(d, "go"); ok(/Tick the box/.test(r.says), "not found: it says to tick the box"); }
for (const old of [meta.product]) { const official = image.slice().reverse(), d = new Fake(old, "FM-1_015", "FM-1", Infinity, "COLD NEON FM-1", official), r = await whole(d, "stock-go", { product: "FM-1_015", image: official }); ok(/^Done/.test(r.says) && r.asked === 1 && eq(d.got, official), `from ${old} back to the official firmware, asked once, no Felucca in between: "${r.says}"`); }
console.log(bad ? `INSTALL REHEARSAL FAILED (${bad})` : "install rehearsal: all right"); process.exit(bad ? 1 : 0);
