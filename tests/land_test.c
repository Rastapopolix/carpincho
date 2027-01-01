/* SPDX-License-Identifier: GPL-3.0-only
 * The far shore: the same places as Tessera's LANDSCAPE, and what moves it. The sums are of Tessera's own land_place and
 * land_sky (firmware/src/ui_land.c, develop 2026-12-31), compiled as they are: each shore's thing, where it stands, 120 heights. */
#include "ui.c"
#include "flash.h"
#include <stdio.h>
#include <string.h>
void host_midi(uint32_t p) { (void)p; }
static int bad; static int16_t mem[SYN_MEM / 2];
static void ok(const char *s, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", s); bad |= !v; }
static void run(int ms) { static int fr; for (ms = ms * 441 / 320; ms > 0; ms--) { run_block(32); if (++fr % 46 == 0) ui_draw(); } }
static int row(int y, int c) { int x, n = 0; for (x = 0; x < 120; x++) n += fb[y * 120 + x] == c; return n; }
static int sky(void) { int i, n = 0; for (i = 11 * 120; i < 30 * 120; i++) n += fb[i] != 0; return n; }
int main(void)
{
    static const struct { const char *n; uint32_t sum; } G[] = {{"ESTERO", 0x3C421D0Bu}, {"NIGHT SWIM", 0x33FE552Fu}, {"LONG REEDS", 0xDEBB484Fu}, {"WINTER YUZU", 0x917A131Fu}, {"FLAT WATER", 0x4709CA94u}, {"HERON BAY", 0x10C45614u}, {"MOSS TEMPLE", 0xF97524C2u}, };   /* the last: all land, the Buddha */
    uint32_t i, q, h; int x, same = 1, a, b;
    for (i = 0; i < sizeof G / sizeof *G; i++) {
        land_place(G[i].n); h = 2166136261u;
        for (q = 0; q < 4; q++) { h = (h ^ ld.el[q]) * 16777619u; h = (h ^ ld.gx[q]) * 16777619u; for (x = 0; x < 120; x++) h = (h ^ (uint8_t)land_sky(x, q)) * 16777619u; }
        same &= h == G[i].sum;
    }
    ok("a name's four shores are Tessera's", same);
    syn_boot(44100, mem, sizeof mem); run_boot(44100); eng_boot(); out_boot(); ui_boot(); ui_btn(B_HOME, 1); ui_btn(B_HOME, 0); run(300);
    ok("at home: the first shore, a torii", ld.sec == 0 && ld.el[0] == LE_TORII && row(50, 6) == 120);
    a = rd(sy(9)); show_t = 5; run(40); b = rd(sy(9)); ok("a knob turned: the dials take the sky, the water stays put", a == b && row(50, 6) == 120); show_t = 0;
    L.key = 7; run(3000); a = ld.sec; L.key = 2; run(3000); b = ld.sec; L.key = 7; run(3000); ok("a yuzu's key: along the coast, the same shore for the same key", a && ld.sec == a && b); L.key = 0; run(3000); ok("  home again: the torii", ld.sec == 0 && ld.way >= 120.f);
    run_cmd(C_TO | 15 << 6 | 9); run(4000); a = rd(ld_stars); for (i = 0; i < 40; i++) { run_cmd(C_TO | (i & 1 ? 3u : 18u) << 6 | 9); run(100); } b = rd(ld_stars); ok("the stars come when you stop steering", a >= 18 && b < 10);
    { float x0, x1; P.w[0].drift = 5; run_cmd(C_WAKE | 0u); if (!playing) run_cmd(C_PLAY); run(9000); x0 = ld_mx; a = ld_ph; run(24000); x1 = ld_mx; ok("the moon goes along with a drifting wake, and fills", x1 > x0 + 15.f && ld_ph > a); }
    P.day = 1; for (x = 0; x < 2; x++) { ld_stars = x ? 22.f : 4.f; for (h = q = 0; q < 1350; q += 9) { ld_cdr = (float)q; memset(fb, 0, sizeof fb); land_view(11, 50, 118); for (i = 11 * 120; i < 50 * 120; i++) h += fb[i] == 2; } if (x) b = (int)h; else a = (int)h; } ok("by day a sun, and clouds that gather when you stop steering", b > a + 1000); ld_cdr = 0;
    { float c0 = ld_cdr = 600.f, w0 = wx_; run(7000); ld_cdr += (wx_ - w0) * 0.2f; ok("  they drift as it plays, a dot each 0.7 s", ld_cdr > c0 + 8.f && ld_cdr < c0 + 12.f); if (playing) run_cmd(C_PLAY); run(200); c0 = ld_cdr; run(3000); ok("  and rest when it stops", ld_cdr == c0); }
    { int n = 0, behind = 0; for (q = 0; q < 1350; q++) { ld_cdr = (float)q; memset(fb, 0, sizeof fb); land_view(11, 50, 118); a = 0; for (i = 0; i < 81; i++) { int X = rd(ld_mx) - 4 + (int)i % 9, Y = 17 + rd(ld_my * 33.f / 34.f) - 4 + (int)i / 9; a += (unsigned)X < 120u && fb[Y * 120 + X] == 1; } n = a > n ? a : n; behind += a < n * 3 / 4; } ok("  the sun goes behind them and comes out again", n > 10 && behind > 0 && behind < 1200); }
    { uint32_t n = 0, last = 0; for (q = 1; q < 200; q++) { ui_stir(q * 24007u); ui_boot(); run(100); n += ld.seed != last; last = ld.seed; } ui_stir(77u); ui_btn(B_HOME, 1); ui_btn(B_HOME, 0); run(100); ok("each power-on has its own coast, and a press at its picture another", n == 199 && ld.seed != last);
      last = ld.seed; ui_stir(5u); ui_btn(B_HOME, 1); ui_btn(B_HOME, 0); run(100); ok("  the same till it goes off", ld.seed == last); }
    { float far, mid, x0 = 60; int gone = 0; L.key = 0; run(4000); P.w[0].n = 0; run_cmd(C_TO | 12u << 6 | 7); run(3000); far = wx_; mid = lag_; rg[0].on = 1; rg[0].v = V_BELL; rg[0].r = 1; rg[0].x = x0; rg[0].y = 80; L.key = 7; for (i = 0; i < 40; i++) { run(33); mid = lag_ < mid ? lag_ : mid; if (rg[0].x < x0 - 20.f) gone = 1; L.key = 7; }
      ok("the coast goes by: the water and what floats on it too, and the swimmer is carried back", wx_ > far + 20.f && gone && mid < -4.f);
      for (i = 0; i < 160; i++) { L.key = 7; run(33); } ok("  then it has swum to its place again", lag_ > -0.6f && lag_ < 0.6f && sw_[0].w[0].age > 0);
      far = wx_; for (i = 0; i < 90; i++) { L.key = 0; run(33); } ok("  and home is back the other way", wx_ < far - 100.f && ld.sec == 0); }
    { int n = 0; dir_ = 1; for (i = 0; i < 20; i++) { run(33); n += sw_[0].face == 1.f; } ok("a turn done, it stays as wide as it is", n > 12); }
    { int d; float open, shut; ui_btn(B_HOME, 1); ui_btn(B_HOME, 0); L.key = 0; L.wake = 0;
      for (d = 0; d < DEG; d++) { run_cmd(C_TO | (uint32_t)d << 6 | 8); run(900); if (L.chord[0] % notes_n() == 0) break; }
      run(3500); open = lo_; ok("the chord home: a lotus opens", d < DEG && open > 0.99f); run(8000); ok("left alone: a yuzu on its head", hdy_ > 1.f);
      run_cmd(C_TO | (uint32_t)(d + 2) << 6 | 8); run(300); ok("  it swims: off it falls", hdy_ <= 0 && hdf_ < 0.5f); run(2500); shut = lo_; ok("  and the lotus has closed", L.chord[0] % notes_n() && shut <= 0); }
    puts(bad ? "FAILED" : "the shore: all passed"); return bad;
}
