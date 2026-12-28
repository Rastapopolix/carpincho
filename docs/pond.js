/* SPDX-License-Identifier: GPL-3.0-only
 * The site's ponds: the firmware's own C (carpincho.wasm), one for each canvas with data-pond; by day (theme.js) in
 * the firmware's own day look. */
const VIEW = { panel: 0, bare: 1, wide: 2, install: 3, boot: 4, mark: 5, logo: 6, hub: 7 };
const still = matchMedia("(prefers-reduced-motion: reduce)");
export const look = (x) => { const day = document.documentElement.classList.contains("day"); x.ink(day ? 1 : 0); x.day(day ? 1 : 0); };   /* INK_YELLOW, sepia on paper; INK_BLUE (src/ui.c) */
let mod;
export const load = () => mod ??= fetch(new URL("carpincho.wasm", import.meta.url)).then((r) => { if (!r.ok) throw new Error(`HTTP ${r.status}`); return r.arrayBuffer(); }).then((b) => WebAssembly.compile(b));
const rgba = (v) => { const r = v >> 11, g = v >> 5 & 63, b = v & 31; return (0xff000000 | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)) >>> 0; };
export const css = (v) => { const c = rgba(v); return `rgb(${c & 255} ${c >> 8 & 255} ${c >> 16 & 255})`; };
export function painter(x, cv, w = 120, h = 120) {
  cv.width = w; cv.height = h;
  const cx = cv.getContext("2d"), im = cx.createImageData(w, h), px = new Uint32Array(im.data.buffer);
  return () => { const p = Array.from({ length: 8 }, (_, i) => rgba(x.pal(i))), f = new Uint8Array(x.memory.buffer, x.screen(), w * h); for (let i = 0; i < px.length; i++) px[i] = p[f[i]]; cx.putImageData(im, 0, 0); };
}
/* where a hand might go: [column, row], one every half second */
const HAND = [[4, 8], [4, 10], [7, 12], [9, 11], [9, 9], [11, 7], [8, 6], [6, 9], [3, 12], [3, 14], [6, 15], [8, 13], [12, 10], [13, 8], [10, 6], [7, 5]];
const swing = (n, a) => Math.round(10.5 + a * Math.sin(n / 2.5));
const DO = {
  idle: (x, n) => x.to(...HAND[n % 16]), across: (x, n) => x.to(swing(n, 9), 9), depth: (x, n) => x.to(10, swing(n, 9)),
  dive: (x, n) => { x.to(...HAND[n % 16]); x.dive(n % 16 > 8 ? 100 : 0); }, wake: (x, n) => { if (!n) x.wake(0); },
  out: (x, n) => { if (!n) { x.btn(2, 1); x.btn(2, 0); for (const [v, o] of [[0, 3], [1, 3], [2, 4], [3, 2]]) { x.enc(3, o); x.btn(2, 1); x.btn(2, 0); } } x.to(...HAND[n % 16]); },
  none: () => {},
};
export async function pond(cv) {
  const { exports: x } = await WebAssembly.instantiate(await load(), {});
  const v = VIEW[cv.dataset.pond] ?? 0, wide = v === 2, run = DO[cv.dataset.do || "none"], paint = painter(x, cv, wide ? 240 : 120, wide ? 100 : 120);
  x.stir(crypto.getRandomValues(new Uint32Array(1))[0]);      /* (its own coast, another at each visit: as the FM-1's power-ons) */
  x.boot(44100); look(x); x.view(v); x.btn(6, 1); x.btn(6, 0); if (v < 3) x.play(1);
  let t = 0, n = -1, last = 0, seen = true;
  const step = (dt) => { t += dt; while (n < Math.floor(t * 2)) run(x, ++n); for (let m = Math.round(dt * 44100); m > 0; m -= 2048) x.render(Math.min(m, 2048)); x.draw(); };
  for (let i = 0; i < 75; i++) step(1 / 30);                   /* (a pond already in use, also where nothing may move) */
  paint();
  addEventListener("themechange", () => { look(x); paint(); });
  new IntersectionObserver((e) => { seen = e[0].isIntersecting; }).observe(cv);
  const frame = (now) => { requestAnimationFrame(frame); if (still.matches && v !== 3 || !seen || now - last < 32) return; step(Math.min((now - last) / 1000, 0.1)); last = now; paint(); };
  requestAnimationFrame(frame);
  return x;
}
for (const cv of document.querySelectorAll("canvas[data-pond]")) cv.pond = pond(cv).catch(() => {});
