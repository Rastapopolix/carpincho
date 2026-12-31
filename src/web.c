/* SPDX-License-Identifier: GPL-3.0-only
 * The browser's host. The output layer runs as on the FM-1 (a crow always "connected"), so the page can show the lines
 * and MIDI it would send; every note is heard on the FM-1's voice too (CP_MONITOR). */
#include "out.h"
#include "ui.h"
#define X(n) __attribute__((export_name(#n), used))
static float Lf[2048], Rf[2048];
static int16_t mem[SYN_MEM / 2u];
static uint32_t mq[64], mw; static uint8_t cb[256];
void *memset(void *d, int c, __SIZE_TYPE__ n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
void host_midi(uint32_t p) { if (mw < 64u) mq[mw++] = p; }
/* the FM-1's flash sector, here: the page fills it before boot and keeps it when saved() moves on */
static uint8_t sector[4096]; static uint32_t saves;
int kp_read(uint8_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) b[i] = sector[i]; return 1; }
int kp_write(const uint8_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) sector[i] = b[i]; for (i = 0; i < SC_LEN; i++) sector[SC_AT + i] = sc_im[i]; saves++; return 1; }
int sc_read(uint8_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) b[i] = sector[SC_AT + i]; return 1; }
X(store) uint8_t *store(void) { return sector; }
X(saved) uint32_t saved(void) { return saves; }
X(rate) void rate_(float r) { syn_boot(r, mem, sizeof mem); run_boot(r); }
X(stir) void stir_(uint32_t t) { ui_stir(t); }
X(boot) void boot(float r) { rate_(r); eng_boot(); out_boot(); crow_here = 1; ui_boot(); }
X(render) void render(uint32_t n)
{
    uint32_t at, k;
    if (n > 2048u) n = 2048u;
    for (at = 0; at < n; at += k) { k = n - at < 32u ? n - at : 32u; run_block(k); syn_run(Lf + at, Rf + at, k, run_step_frames); }
}
X(key) void key(int k, int d) { ui_key(k, d); }
X(btn) void btn(int b, int d) { ui_btn(b, d); }
X(enc) void enc(int e, int d) { ui_enc(e, d); host_on = host_wants; }
X(draw) void draw(void) { ui_draw(); }
X(pal) uint32_t pal(int i) { return ui_pal(i); }
X(left) float *left(void) { return Lf; }
X(right) float *right(void) { return Rf; }
X(screen) uint8_t *screen(void) { return fb; }
X(keys) uint8_t *keys(void) { return led_key; }
X(btns) uint8_t *btns(void) { return led_btn; }
X(pond) pond_t *pond(void) { return &P; }
X(pondsize) uint32_t pondsize(void) { return sizeof(pond_t); }
X(preset) void preset(int n) { ui_pond(n); }
X(view) void view(int v) { ui_view = (uint8_t)v; }
X(prog) void prog(float p, int fail) { ui_prog = p; ui_fail = (uint8_t)fail; }
X(to) void to(int x, int y) { run_cmd(C_TO | (uint32_t)(x < 0 ? 63 : x) << 6 | (uint32_t)(y < 0 ? 63 : y)); }
X(point) void point(float x, float y) { ui_point(x, y); }
X(wake) void wake(int k) { run_cmd(C_WAKE | (uint32_t)k); }
X(play) void play(int on) { if (!playing == !!on) run_cmd(C_PLAY); }
X(is_playing) int is_playing(void) { return playing; }
X(ink) void ink(int i) { P.ink = (uint8_t)i; }                   /* INK_ (ui.c) */
X(day) void day(int d) { P.day = d != 0; }
X(twin) void twin(int t) { P.twin = (uint8_t)t; }
X(how) void how(int h) { P.how = (uint8_t)h; }
X(dive) void dive(int d) { P.dive = (uint8_t)d; }
X(crow_text) uint32_t crow_text(void) { return crow_take_(cb, 256); }
X(crow_buf) uint8_t *crow_buf(void) { return cb; }
X(midi_n) uint32_t midi_n(void) { uint32_t n = mw; mw = 0; return n; }
X(midi_buf) uint32_t *midi_buf(void) { return mq; }
