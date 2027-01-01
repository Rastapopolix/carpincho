#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The site's pictures, drawn by the firmware's own code: docs/img/screen-*.png, the hub's card, the link
preview; and build/sheet.png, all of them side by side, to look over."""
import pathlib, subprocess
from PIL import Image
R = pathlib.Path(__file__).resolve().parents[1]; B = R / "build"; (B / "shots").mkdir(parents=True, exist_ok=True)
C = r'''
#include "out.h"
#include "ui.h"
#include "../tests/flash.h"
#include <stdio.h>
static int16_t mem[SYN_MEM / 2]; void host_midi(uint32_t p) { (void)p; }
static int fr, day;                                     /* day: a second run, the same by day, in sepia */
static void go(int ms) { for (ms = ms * 441 / 320; ms > 0; ms--) { run_block(32); if (++fr % 46 == 0) ui_draw(); } }
static void shot(const char *n) { char p[99]; int i, w = ui_view == UV_WIDE ? 240 : 120, h = ui_view == UV_WIDE ? 100 : 120; FILE *f; uint32_t c; ui_draw(); sprintf(p, day ? "build/shots/%s-day.ppm" : "build/shots/%s.ppm", n); f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", w, h);
  for (i = 0; i < w * h; i++) { c = ui_rgb(fb[i]); fputc(c >> 16, f); fputc(c >> 8 & 255, f); fputc(c & 255, f); } fclose(f); }
static void press(int b) { ui_btn(b, 1); ui_btn(b, 0); }
static void at(int x, int y) { run_cmd(C_TO | (uint32_t)x << 6 | (uint32_t)y); }
static void line(void) { press(B_SEL); press(B_HOME); if (!playing) press(B_PLAY); P.how = H_LINE; at(8, 12); press(B_HOME); go(1500); ui_enc(K_1, 3); ui_enc(K_2, 1); go(1600); shot("screen-line"); }
static void calm(void) { press(B_PLAY); press(B_SEL); press(B_HOME); ui_pond(0); P.calm = 1; P.bpm = 200; at(9, 11); press(B_PLAY); go(5200); shot("screen-calm"); P.calm = 0; P.bpm = 92; P.twin = TW_LATE; at(4, 15); go(3000); at(9, 9); go(500); at(16, 6); go(700); shot("screen-late"); P.twin = 0; }
int main(int argc, char **argv)
{
    syn_boot(44100, mem, sizeof mem); run_boot(44100); eng_boot(); out_boot(); crow_here = 1; ui_boot(); (void)argv; day = argc > 1; if (day) P.ink = P.day = 1;
    { int i; for (i = 0; i < 8; i++) ui_draw(); shot("boot-1"); for (i = 0; i < 32; i++) ui_draw(); shot("boot-2"); for (i = 0; i < 15; i++) ui_draw(); shot("boot-3"); for (i = 0; i < 38; i++) ui_draw(); shot("screen-boot"); }
    press(B_HOME); press(B_PLAY); at(9, 12); go(2300); at(12, 9); go(700); shot("screen-pond");
    ui_enc(K_2, -1); go(300); shot("screen-dials"); ui_enc(K_2, 1); ui_btn(B_OCTU, 1); go(600); shot("screen-help"); ui_enc(K_4, 1); shot("help-knob"); ui_btn(B_OCTU, 0); go(2400);
    press(B_SEL); go(1500); shot("screen-harmony"); { const int s_ = P.scale; press(B_SEL); P.scale = 3; go(300); shot("screen-scale"); P.scale = (uint8_t)s_; press(B_SEL); }
    press(B_SEQ); ui_key(20, 1); go(3300); shot("screen-wake"); ui_key(20, 1); go(300);
    press(B_ARP); go(600); shot("screen-yuzu"); press(B_ARP); go(400); shot("yuzu-2");
    P.o[0].out = P.o[1].out = O_JF; P.o[2].out = O_WS; P.o[3].out = O_CROW; press(B_ENV); press(B_ENV); press(B_ENV); press(B_ENV); go(900); shot("screen-out");
    press(B_HOME); go(2500); P.twin = TW_SIDE; at(6, 14); go(500); shot("screen-twin"); P.twin = TW_DEEP; go(900); shot("twin-deep"); P.twin = 0;
    at(14, 10); go(900); ui_key(1, 1); go(800); shot("screen-dive"); ui_key(1, 0); go(900);
    press(B_EDIT); go(300); shot("screen-voice"); press(B_EDIT); press(B_EDIT); { uint8_t was = P.snd[1]; ui_enc(K_2, 2); go(300); shot("screen-sound"); P.snd[1] = was; } press(B_FX); go(300); shot("screen-water"); press(B_GLO); go(300); shot("screen-clock"); { extern pond_t sc_buf; static const int K_[5] = {0, 2, 4, 6, 7}; const pond_t w_ = P; int i, d_ = P.day, k_ = P.ink; if (!playing) press(B_PLAY); go(100); press(B_GLO); for (i = 0; i < 5; i++) { ui_pond(i); ui_btn(B_SAVE, 1); ui_key(K_[i], 1); ui_key(K_[i], 0); ui_btn(B_SAVE, 0); } ui_key(4, 1); ui_key(4, 0); go(4000); (void)d_; (void)k_; shot("screen-scenes"); P = w_; go(300); press(B_GLO); } ui_btn(B_HOME, 1); go(600); ui_btn(B_HOME, 0); go(300); shot("screen-settings"); for (int i = 0; i < 8; i++) ui_enc(K_1, 1); press(B_OCTU); { extern void ui_cc(int from, int cc, int v); static pond_t was; was = P; ui_cc(0, 40, 88); go(40); ui_cc(0, 41, 64); go(3000); shot("screen-faders"); P = was; } press(B_OCTD); ui_enc(K_1, 1); press(B_OCTU); host_on = 1; run_heard(0x90, 60, 99); crow_in_((const uint8_t *)"^^change(1,1)\n", 14); shot("screen-monitor"); press(B_OCTD); ui_enc(K_1, -1); ui_enc(K_1, -1); press(B_OCTU); for (int i = 0; i < 4; i++) ui_enc(K_1, 1); for (int i = 0; i < 4; i++) P.o[i] = (dest_t){O_FM1, 0, 6, 84}; P.o[0] = (dest_t){O_CROW, CR_12, 6, 96}; P.cclk = 4; shot("screen-crow"); P.cclk = 0; P.o[0] = (dest_t){O_FM1, 0, 6, 84}; host_on = 0; press(B_HOME); P.ink = day ? 0 : 11; go(900); if (!day) { ui_btn(B_HOME, 1); go(600); ui_btn(B_HOME, 0); shot("settings-ocean"); press(B_HOME); } P.ink = day;
    ui_btn(B_SAVE, 1); press(B_HOME); ui_btn(B_SAVE, 0); host_cpu = 31; shot("screen-about"); ui_enc(K_1, 1); shot("about-qr"); ui_enc(K_1, 1); shot("mark"); if (day) { line(); calm(); return 0; }
    press(B_HOME); P.ink = 9; go(2000); shot("screen-mosaic"); press(B_SEL); go(900); shot("mosaic-harmony"); press(B_ENV); go(900); shot("mosaic-out"); press(B_HOME); P.ink = P.day = 1; go(900); shot("screen-day"); P.ink = P.day = 0;
    ui_view = UV_WIDE; go(900); shot("wide"); ui_view = UV_BARE; go(300); shot("bare"); ui_view = UV_INSTALL; ui_prog = .45f; shot("install"); ui_fail = 1; shot("install-fail"); ui_view = UV_HUB; shot("hub"); ui_view = UV_LOGO; shot("logo"); ui_view = 0;
    press(B_PLAY); go(63000); shot("still-1"); go(5000); shot("still-2"); go(4500); shot("still-3"); line(); calm();
    return 0;
}
'''
(B / "shots.c").write_text(C)
SRC = [str(R / "src" / f) for f in ("engine.c", "synth.c", "out.c", "run.c", "ui.c")]
subprocess.run(["gcc", "-g", "-w", "-DCP_WIDE", "-I" + str(R / "src"), "-fsanitize=address,undefined", str(B / "shots.c"), *SRC, "-o", str(B / "shots_")], check=True)
subprocess.run([str(B / "shots_")], check=True, cwd=R)
subprocess.run([str(B / "shots_"), "day"], check=True, cwd=R)
im = {p.stem: Image.open(p).convert("RGB") for p in sorted((B / "shots").glob("*.ppm"))}
D = R / "docs/img"; D.mkdir(parents=True, exist_ok=True)
for n, i in im.items():
    if n.startswith("screen-"): i.quantize(16).save(D / f"{n}.png", optimize=True)
big = lambda i, k: i.resize((i.width * k, i.height * k), 0)
im["mark"].quantize(8).save(D / "mark.png", optimize=True); im["mark-day"].quantize(8).save(D / "mark-day.png", optimize=True)
big(im["hub"], 8).quantize(8).save(D / "hub-card.png", optimize=True)
o = Image.new("RGB", (1200, 630)); w = big(im["wide"], 5); o.paste(w.crop((0, 0, 1200, 500)), (0, 65)); o.quantize(8).save(D / "og.png", optimize=True)
s = Image.new("RGB", (8 * 250, (len(im) + 7) // 8 * 262), (60, 60, 60))
for k, (n, i) in enumerate(im.items()): s.paste(i.resize((240, 240 * i.height // i.width), 0), (k % 8 * 250 + 5, k // 8 * 262 + 5))
s.save(B / "sheet.png"); print(" ".join(im))
