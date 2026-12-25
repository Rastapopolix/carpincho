/* The site's WebAssembly in Node: it imports nothing, draws, plays and answers what the pages call. */
import { readFileSync } from "node:fs";
import assert from "node:assert";
const { instance: { exports: x } } = await WebAssembly.instantiate(readFileSync("build/carpincho.wasm"), {});
const sum = () => new Uint8Array(x.memory.buffer, x.screen(), 14400).reduce((a, b) => a + (b > 0), 0);
x.boot(48000); x.btn(6, 1); x.btn(6, 0); x.play(1); x.to(12, 9);
let pk = 0; for (let i = 0; i < 90; i++) { x.render(1600); x.draw(); for (const v of new Float32Array(x.memory.buffer, x.left(), 1600)) pk = Math.max(pk, Math.abs(v)); }
assert(pk > 0.05 && pk <= 1.01, "sound"); assert(sum() > 900, "the pond"); assert.equal(x.is_playing(), 1);
for (let v = 0; v < 8; v++) { x.view(v); x.prog(0.5, v & 1); x.draw(); assert(sum() > 100, "view " + v); }
/* the install: the moon a crescent, full half way, the other crescent; by day the sun, no stars; at the end it stands */
{ const at = (px, py) => new Uint8Array(x.memory.buffer, x.screen(), 14400)[py * 120 + px], to = (p) => { x.prog(0, 0); x.draw(); x.prog(p, 0); for (let i = 0; i < 90; i++) x.draw(); };
  const lit = (p) => { to(p); const mx = 8 + Math.floor(p * 103), my = Math.floor(42 - 35 * Math.sin(Math.PI * p)); let l = 0, r = 0; for (let i = 2; i <= 4; i++) for (let j = -1; j <= 1; j++) { l += at(mx - i, my + j) === 1; r += at(mx + i, my + j) === 1; } return [l, r]; };
  x.view(3); x.ink(0); const [a, b, c] = [0.2, 0.5, 0.8].map(lit);
  assert(a[0] > a[1] + 2 && b[0] > 7 && b[1] > 7 && c[1] > c[0] + 2, "the moon's phases " + [a, b, c]);
  x.ink(7); to(0.5); assert(at(59, 7) === 0 && at(59, 3) + at(59, 11) > 0, "the sun is a ring"); let sky = 0; for (let i = 0; i < 120 * 30; i++) sky += (i % 120 < 45 || i % 120 > 73) && at(i % 120, Math.floor(i / 120)) > 0; assert.equal(sky, 0, "no stars by day"); x.ink(0);
  to(1); const swim = at(60, 50); for (let i = 0; i < 60; i++) x.draw(); assert(at(60, 50) === 1 && at(50, 60) === 1, "it stands up " + swim); }
for (const f of readFileSync("docs/pond.js", "utf8").matchAll(/\bx\.(\w+)\(/g)) assert(x[f[1]], "pond.js calls " + f[1]);
for (const f of readFileSync("web/pages/try.html", "utf8").matchAll(/\bx\.(\w+)\(/g)) assert(x[f[1]], "try calls " + f[1]);
console.log("ok   the site's WebAssembly");
