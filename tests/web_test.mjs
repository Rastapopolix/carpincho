/* The site's WebAssembly in Node: it imports nothing, draws, plays and answers what the pages call. */
import { readFileSync } from "node:fs";
import assert from "node:assert";
const { instance: { exports: x } } = await WebAssembly.instantiate(readFileSync("build/carpincho.wasm"), {});
const sum = () => new Uint8Array(x.memory.buffer, x.screen(), 14400).reduce((a, b) => a + (b > 0), 0);
x.boot(48000); x.btn(6, 1); x.btn(6, 0); x.play(1); x.to(12, 9);
let pk = 0; for (let i = 0; i < 90; i++) { x.render(1600); x.draw(); for (const v of new Float32Array(x.memory.buffer, x.left(), 1600)) pk = Math.max(pk, Math.abs(v)); }
assert(pk > 0.05 && pk <= 1.01, "sound"); assert(sum() > 900, "the pond"); assert.equal(x.is_playing(), 1);
for (let v = 0; v < 8; v++) { x.view(v); x.prog(0.5, v & 1); x.draw(); assert(sum() > 100, "view " + v); }
for (const f of readFileSync("docs/pond.js", "utf8").matchAll(/\bx\.(\w+)\(/g)) assert(x[f[1]], "pond.js calls " + f[1]);
for (const f of readFileSync("web/pages/try.html", "utf8").matchAll(/\bx\.(\w+)\(/g)) assert(x[f[1]], "try calls " + f[1]);
console.log("ok   the site's WebAssembly");
