/* The pond, its outputs, its clock and its panel, on their own:
 * gcc -Isrc -fsanitize=address,undefined tests/test.c src/[a-u]*.c (test.sh) */
#include "out.h"
#include "ui.h"
#include "flash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int16_t mem[SYN_MEM / 2];
static char lg[90000]; static int bad, fuzz, nnote, heard_v[5], last_m[5];
static int sg_on_; static void sg_put(uint32_t p);
void host_midi(uint32_t p) { char b[32]; if (sg_on_) { sg_put(p); return; } if (fuzz) return; sprintf(b, "%02X.%d.%d ", p >> 8 & 255, p >> 16 & 127, p >> 24); strcat(lg, b); }
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static void is(const char *n, const char *w) { int g = !strcmp(lg, w); ok(n, g); if (!g) printf("  got  %s\n  want %s\n", lg, w); }
static void out(int v, int m, int vel) { (void)vel; nnote++; heard_v[v]++; last_m[v] = m; }
static void ms(int n) { for (n = n * 441 / 320; n > 0; n--) run_block(32); }
static void crow(void) { uint8_t b[65]; uint32_t n; lg[0] = 0; while ((n = crow_take_(b, 64))) { b[n] = 0; strcat(lg, (char *)b); } }
static void fresh(void) { eng_boot(); out_boot(); ui_boot(); ui_pond(4); memset(heard_v, 0, sizeof heard_v); nnote = 0; }
static void settle(void) { int i; for (i = 0; i < 3000; i++) eng_run(.001f, 1, out); }
extern uint8_t row_at(void);
static int sets_(void) { int i, n = 0; ui_draw(); for (i = 0; i < 9; i++) n += fb[120 * (11 + 11 * i)] == 7 && fb[120 * (11 + 11 * i) + 1] == 7; return n == 1; }   /* one row of the settings is chosen */
static void row(int r) { int i; for (i = 0; i < 20; i++) ui_enc(K_1, -1); if (r < SU_HOST) { while (row_at() != r) ui_enc(K_1, 1); return; } while (row_at() != SU_WIRES) ui_enc(K_1, 1); ui_enc(K_2, 1); while (row_at() != r) ui_enc(K_1, 1); }
static void press(int b) { ui_btn(b, 1); ui_btn(b, 0); }
static int in_scale(int m) { int i, r = (m - 36 - P.root - L.key + 120) % 12; const uint8_t *s = scale_(); for (i = 0; i < s[0]; i++) if (s[1 + i] == r) return 1; return 0; }
#define row_ row_at()
static int rd_t(float v) { return (int)(v + .5f); }
extern int ui_t_page(void), ui_t_ln(void);
#define ln_t() ui_t_ln()
static void ok_midi_(int on[16][128], const char *s) { unsigned st, a, v; int n; while (sscanf(s, " %2X.%u.%u%n", &st, &a, &v, &n) == 3) { if ((st & 0xF0) == 0x90 && v) on[st & 15][a & 127] = 1; else if ((st & 0xF0) == 0x80 || (st & 0xF0) == 0x90) on[st & 15][a & 127] = 0; s += n; } }
static void tapped(void) { int i; ui_btn(B_SAVE, 1); ui_draw(); ui_btn(B_SAVE, 0); for (i = 0; i < 4; i++) ui_draw(); }
/* the kinds of sound: heard, about as loud as each other, never past full; the pages that choose them; a save from before them */
static void sound_test(void)
{
    static pond_t was; static float a[32], b[32]; float e[SD_COUNT]; int i, k, j, fine = 1; char n[48]; was = P;
    if (playing) run_cmd(C_PLAY);
    run_block(32);
    for (k = 0; k < SD_COUNT; k++) for (j = 0, e[k] = 0; j < 25; j++) {
        float s = 0; P.snd[0] = P.snd[1] = (uint8_t)k; P.tone[1] = (uint8_t)(j % 5 * 25); P.ratio[1] = (uint8_t)(j / 5); P.atk[1] = 0; P.dec[1] = 60; P.dive = P.echo = P.rvrb = 0; syn_off(); for (i = 0; i < 700; i++) syn_run(a, b, 32, 5000);
        syn_note(V_YOU, 67, 110, .5f); for (i = 0; i < 700; i++) { int q; syn_run(a, b, 32, 5000); for (q = 0; q < 32; q++) { s += a[q] * a[q]; fine &= a[q] > -1.f && a[q] < 1.f; } } if (s < 1.f) fine = 0; e[k] += s;
    }
    for (k = 1; k < SD_COUNT; k++) { sprintf(n, "sound %d: as loud as FM, within a half", k); ok(n, e[k] > e[0] * .4f && e[k] < e[0] * 2.3f); } ok("every tone and ratio sounds, and none past full", fine); P = was; syn_off();
    press(B_HOME); for (i = 0; i < 3; i++) { press(B_EDIT); ui_enc(K_1, 1); k = P.snd[0] != was.snd[0]; P = was; if (k) break; }   /* (it goes on from the one the hands above left it at) */
    ui_enc(K_1, 1); ui_enc(K_2, 1); ui_enc(K_2, 1); ok("EDIT, within three times: what kind", P.snd[0] == SD_FLUTE && P.snd[1] == SD_REED && P.tone[0] == was.tone[0]);
    ui_enc(K_3, 5); ui_enc(K_4, 5); ui_draw(); ok("  the other two knobs do nothing", !memcmp(P.atk, was.atk, 4)); press(B_EDIT); ui_enc(K_1, 1); ok("  and round to the birds", P.tone[0] != was.tone[0]); P = was; press(B_HOME);
}
/* SAVE tapped: kept over a power-on; what is damaged, or another firmware's, is never read */
static void kept_test(void)
{
    static pond_t was, now; static unsigned char good[4096]; int i, j, k, fine; unsigned q = 9;
    memset(fl_, 255, sizeof fl_); fl_n = 0; if (playing) run_cmd(C_PLAY); run_block(32); fresh(); L.rec = L.wake = 0; ui_pond(3);
    P.bpm = 133; P.root = 4; P.scale = 17; P.stack = 2; P.lead = 0; P.how = H_ROAM; P.dive = 40; P.octs = 2; P.order = 3; P.on[1] = 0; P.echo = 12; P.ink = 10; P.day = 1; P.mclk = 1; P.cclk = 3; P.cin = 1; P.snd[0] = SD_REED; P.snd[1] = SD_FLUTE;
    P.scale = SC_USER; Own.user[0] = 0x91; Own.user[1] = 4; Own.accel = 0; Own.lights = 3; Own.dark = 2; Own.idle = 1; Own.kin = 1; Own.kch = 7; Own.glide = 35; Own.zero = 60; Own.in2 = 2; P.o[1].out = O_MIDI; P.o[1].och = 9; P.o[1].len = 5; P.o[1].vel = 44; P.w[0].rec = WMAX; P.w[0].n = WMAX; P.w[2].rec = 16; P.w[2].n = 24; P.w[2].drift = 6; P.w[2].pull = 70; P.w[2].fade = 8;
    for (i = 0; i < WMAX; i++) for (k = 0; k < 2; k++) { P.w[0].xy[i][k] = (uint8_t)(rand() % DEG); if (i < 16) P.w[2].xy[i][k] = (uint8_t)(rand() % DEG); }
    was = P; ui_btn(B_SAVE, 1); for (i = 0; i < 30; i++) ui_draw(); ui_btn(B_SAVE, 0); for (i = 0; i < 9; i++) ui_draw(); ok("SAVE held and let go: nothing kept", !fl_n);
    tapped(); ok("SAVE tapped: kept", fl_n == 1 && !memcmp(fl_, "CAR1", 4)); memset(&P, 0, sizeof P); eng_boot(); ui_boot();
    for (fine = 1, i = 0; i < NYZ; i++) fine &= was.z[i].on == P.z[i].on && (!P.z[i].on || !memcmp(&was.z[i], &P.z[i], sizeof(yuzu_t)));
    for (i = 0; i < NWK; i++) fine &= was.w[i].rec == P.w[i].rec && (!P.w[i].rec || (was.w[i].n == P.w[i].n && was.w[i].drift == P.w[i].drift && was.w[i].pull == P.w[i].pull && was.w[i].fade == P.w[i].fade && !memcmp(was.w[i].xy, P.w[i].xy, 2u * P.w[i].rec)));
    now = P; memcpy(now.z, was.z, sizeof was.z); memcpy(now.w, was.w, sizeof was.w); now.ver = was.ver; ok("  power-on: the pond, its wakes, yuzu, outputs and settings are back", fine && !memcmp(&now, &was, sizeof now)); ok("    and the FM-1's own, and USER", !Own.accel && Own.lights == 3 && Own.dark == 2 && Own.idle && Own.kin && Own.kch == 7 && Own.glide == 35 && Own.zero == 60 && Own.in2 == 2 && scale_()[0] == 4 && scale_()[4] == 10); own_boot(); scale_user(0xAB5);
    run_cmd(C_PLAY); run_block(32); tapped(); for (i = 0; i < 90; i++) ui_draw(); ok("while it plays: it waits", playing && fl_n == 1); run_cmd(C_PLAY); run_block(32); for (i = 0; i < 30; i++) ui_draw(); ok("  not at once after a stop", fl_n == 1); for (i = 0; i < 30; i++) ui_draw(); ok("  then written", fl_n == 2);
    memcpy(good, fl_, sizeof good); for (i = k = 0; i < 1024; i++) { memcpy(fl_, good, sizeof good); fl_[i] ^= (unsigned char)(1 << (i & 7)); memset(&P, 0, sizeof P); ui_boot(); k += P.bpm == 133; } ok("any damaged byte: not read", !k);
    memset(fl_, 0, sizeof fl_); memcpy(fl_, "FER1", 4); fl_[9] = 9; ui_boot(); fl_n = 0; tapped(); fine = !fl_n; tapped(); ok("another firmware's save: only over it at a second tap", fine && fl_n == 1);
    for (fine = 1, j = 0; j < 3000; j++) {                     /* parts of noise: every value held to its range, and it plays and draws */
        uint32_t c = ~0u, n = 12; int tag; memset(fl_, 0, 1024); memcpy(fl_, "CAR1", 4);
        for (tag = 1; tag < 6; tag++) { static const int LEN[6] = {0, 35, 16, 48, 261, 90}; if (tag == 5 && j % 3 == 0) { fl_[n] = 5; fl_[n + 2] = 11; for (i = 0; i < 11; i++) { q = q * 1103515245u + 12345u; fl_[n + 4 + i] = (unsigned char)(q >> 16); } n += 15; } int m = LEN[tag] - (j & 1 ? rand() % 9 : 0); fl_[n] = (unsigned char)(tag == 5 ? 4 : tag); fl_[n + 2] = (unsigned char)m; fl_[n + 3] = (unsigned char)(m >> 8); for (i = 0; i < m; i++) { q = q * 1103515245u + 12345u; fl_[n + 4 + i] = (unsigned char)(q >> 16); } n += 4 + m; }
        for (i = 0; i < 1024; i++) { c ^= i >= 4 && i < 8 ? 0u : fl_[i]; for (k = 0; k < 8; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); } c = ~c; for (i = 0; i < 4; i++) fl_[4 + i] = (unsigned char)(c >> 8 * i);
        memset(&P, 0, sizeof P); eng_boot(); ui_boot(); fine &= P.bpm >= 40 && P.bpm <= 220 && P.scale < NSCALES && P.snd[0] < SD_COUNT && P.snd[1] < SD_COUNT && P.octs >= 1 && P.octs <= 2; for (i = 0; i < NWK; i++) { fine &= P.w[i].rec <= WMAX && P.w[i].n <= WMAX; for (k = 0; k < P.w[i].rec; k++) fine &= P.w[i].xy[k][0] < DEG && P.w[i].xy[k][1] < DEG; }
        if (j % 10 == 0) { run_cmd(C_WAKE | (uint32_t)(j / 10 % 3)); run_cmd(C_PLAY); fuzz = 1; for (i = 0; i < 300; i++) run_block(32); for (i = 0; i < 3; i++) { ui_enc(K_SELECT, 1); ui_draw(); } run_cmd(C_PLAY); run_block(32); fuzz = 0; lg[0] = 0; }
    }
    ok("3000 saves of noise: every value in its range, and it plays", fine);
    fl_bad = 1; memset(fl_, 255, sizeof fl_); ui_boot(); tapped(); fl_bad = 0; ok("a chip that takes nothing: nothing breaks", 1); memset(fl_, 255, sizeof fl_);
}
/* SWING: where the notes, their ends and the clock's pulses fall, in frames (a block is 32, and each may be up to one early) */
static long sg_t; static struct { long t; uint32_t st; } sg_e[4000]; static int sg_n_;
static void sg_play(long frames) { long to = sg_t + frames; while (sg_t < to) { run_block(32); sg_t += 32; } }
static int sg_near(long a, float b) { return a > b - 70 && a < b + 40; }
static void sg_put(uint32_t p) { const uint32_t s = p >> 8 & 255u; if (sg_n_ < 4000) { sg_e[sg_n_].t = sg_t; sg_e[sg_n_++].st = s >= 0xF0u ? s : p >> 24 && (s & 0xF0u) == 0x90u ? 0x90u : 0x80u; } }
/* the k-th note on, off or pulse is where the swing has it */
static int sg_fine(int sw, float s, int len)
{
    int i, on = 0, off = 0, pl = 0, good = 1; const float h = (float)sw * .02f;
    for (i = 0; i < sg_n_; i++) {
        if (sg_e[i].st == 0x90) { good &= sg_near(sg_e[i].t, s * ((float)on + (on & 1 ? h : 0))); on++; }
        else if (sg_e[i].st == 0x80) { const int e = off + len; const float d = (float)sg_e[i].t - s * ((float)e + (e & 1 ? h : 0)); good &= d < 40 && d > s * -.12f; off++; }
        else if (sg_e[i].st == 0xF8) { good &= sg_near(sg_e[i].t, s * (float)pl / 6.f); pl++; }
    }
    return good && on > 60 && off > 58 && pl > 380;
}
static void swing_test(void)
{
    static const uint8_t SW[5] = {0, 1, 8, 16, 25}; int i, k, good, a, b; float per;
    for (k = 0, good = 1; k < 5; k++) { fresh(); P.root = 0; crow_here = 0; for (i = 0; i < 3; i++) P.on[i] = 0; P.how = H_CHORD; P.rate = 4; P.bpm = 60; P.o[3] = (dest_t){O_MIDI, 1, 1, 127}; run_block(32); lg[0] = 0; eng_to(3, 7); P.mclk = 1; P.bpm = (uint8_t)(60 + 30 * k); P.swing = SW[k]; run_block(32); sg_n_ = 0; sg_t = 0; sg_on_ = 1; run_cmd(C_PLAY); per = 44100.f * 15.f / (float)P.bpm; sg_play((long)(per * 65.f)); sg_on_ = 0;
        good &= sg_fine(SW[k], per, 1); run_cmd(C_PLAY); run_block(32); }
    ok("SWING: every other 16th late by as much as it says, the clock out even", good);
    /* a clock in: the same, by its pulses; Stop between a pulse and its late note, Continue: none lost */
    fresh(); P.root = 0; crow_here = 0; for (i = 0; i < 3; i++) P.on[i] = 0; P.how = H_CHORD; P.rate = 4; P.bpm = 60; P.o[3] = (dest_t){O_MIDI, 1, 1, 127}; run_block(32); lg[0] = 0; eng_to(3, 7); P.swing = 25; sg_n_ = 0; sg_t = 0; sg_on_ = 1; run_start_in(1); for (i = 0; i < 6 * 32; i++) { run_pulse_in((uint32_t)(5000 + i * 21)); sg_play(926); if (i == 6 * 9) { run_stop_in(); sg_play(4000); run_start_in(0); } }
    for (i = a = b = 0; i < sg_n_; i++) if (sg_e[i].st == 0x90) a++; ok("  a MIDI clock in: 32 notes in 32 16ths, one Stop and Continue among them", a >= 32 && a <= 33);
    { long w0 = 0, w1 = 0, was = -1; int c = 0; for (i = 0; i < sg_n_; i++) if (sg_e[i].st == 0x90) { if (c > 13) { if (c & 1) w0 += sg_e[i].t - was; else w1 += sg_e[i].t - was; } was = sg_e[i].t; c++; } ok("  long, short, long, short", (float)w0 > (float)w1 * 2.5f && (float)w0 < (float)w1 * 3.6f); }
    run_stop_in(); sg_on_ = 0; run_block(32); ms(700);
    /* from the top again while one waits: it does not sound late over the start */
    fresh(); P.root = 0; crow_here = 0; for (i = 0; i < 3; i++) P.on[i] = 0; P.how = H_CHORD; P.rate = 4; P.bpm = 60; P.o[3] = (dest_t){O_MIDI, 1, 1, 127}; run_block(32); lg[0] = 0; eng_to(3, 7); P.swing = 25; run_cmd(C_PLAY); ms(300); run_crow_reset(); sg_n_ = 0; sg_t = 0; sg_on_ = 1; sg_play(11025); for (i = a = 0; i < sg_n_; i++) a += sg_e[i].st == 0x90; ok("  back to the top: one note in the first 16th", a == 1); run_cmd(C_PLAY); run_block(32); sg_on_ = 0;
    /* what the picture is moved by: on through each step, never back but at a new one */
    fresh(); P.root = 0; crow_here = 0; for (i = 0; i < 3; i++) P.on[i] = 0; P.how = H_CHORD; P.rate = 4; P.bpm = 60; P.o[3] = (dest_t){O_MIDI, 1, 1, 127}; run_block(32); lg[0] = 0; eng_to(3, 7); P.swing = 20; run_cmd(C_PLAY); run_block(32); { int was = run_phase(), n = 0; for (i = 0, good = 1; i < 11025 * 8 / 32; i++) { run_block(32); k = run_phase(); if (k < was - 2) { n++; good &= was > 240 && k < 12; } was = k; } ok("  the step's place runs evenly from one note to the next", good && n >= 7 && n <= 8); } run_cmd(C_PLAY); run_block(32); P.swing = 0; P.mclk = 0;
}

/* a save made before there was CALM or LATE, by the firmware of then; and what each pond plays, by one hand */
#include "old_save.h"
static uint32_t oh_; static void old_ev(int v, int m, int vel) { oh_ = (oh_ ^ (uint32_t)(v | m << 8 | vel << 16)) * 16777619u; }
static uint32_t old_plays(void)
{
    int i, k, j; oh_ = 2166136261u;
    for (k = 0; k < 4; k++) { eng_boot(); P.how = (uint8_t)k; P.octs = (uint8_t)(1 + (k & 1)); eng_start(); for (i = 0; i < 300; i++) { if (i % 23 == 5) eng_nudge(i % 5 - 2, i % 3 - 1); if (i % 70 == 9) eng_to(i * 7 % 22, i * 5 % 22); if (i == 40 || i == 200) eng_wake(0); eng_step(old_ev); for (j = 0; j < 20; j++) eng_run(.006f, 1, old_ev); } }
    return oh_;
}
uint32_t ui_t_len(int i); int ui_t_now(void);
static void go_(int i);
static void old_test(void)
{
    static unsigned char was[4096]; int i, k; if (playing) run_cmd(C_PLAY); run_block(32);
    memset(fl_, 255, sizeof fl_); memset(fl_, 0, 3840); memcpy(fl_, OLD_SAVE, sizeof OLD_SAVE); memcpy(was, fl_, sizeof was); eng_boot(); ui_boot();
    ok("a save from before: its pond, and no CALM", P.home == 2 && P.swing == 14 && P.twin == TW_DEEP && !P.calm && ui_t_len(0) && ui_t_len(1) && ui_t_len(2) && !ui_t_len(3));
    for (i = 0; i < 130; i++) ui_draw();
    tapped(); for (i = 0; i < 90; i++) ui_draw(); memcpy(fl_ + 8, was + 8, 4); memcpy(fl_ + 4, was + 4, 4); ok("  saved again: the same bytes, but the count", !memcmp(fl_, was, 3840));
    press(B_GLO); if (ui_t_page() != 9) press(B_GLO); P.calm = 4; for (k = 0, i = 1; k < 3; k++) { go_(k); i &= P.home == k && P.twin == k && !P.calm; } ok("  its scenes come in, and leave no CALM of the pond before", i);
    for (k = 0, i = 1; k < 5; k++) { ui_pond(k); i &= old_plays() == OLD_PLAYS[k]; } ok("  the five ponds play what they did, note for note", i);
    memset(fl_, 255, sizeof fl_); fresh();
}
/* CALM: a bird lands for each so long in one place; startled they scatter */
static int bn_, bv_[2000], bm_[2000], bs_[2000], now_s; static void birds_(int v, int m, int vel) { (void)vel; if (bn_ < 2000) { bv_[bn_] = v; bm_[bn_] = m; bs_[bn_++] = now_s; } }
static void stay(int n) { int i, j; for (i = 0; i < n; i++, now_s++) { eng_step(birds_); for (j = 0; j < 20; j++) eng_run(.006f, 1, birds_); } }
static int at_step(int s) { int i, n = 0; for (i = 0; i < bn_; i++) n += bs_[i] == s; return n; }
static void calm_test(void)
{
    int i, j, k, fine, n; fresh(); ui_pond(4); P.rate = 4; P.how = H_CHORD; eng_boot(); eng_to(8, 9); stay(20); eng_start(); now_s = bn_ = 0;
    stay(100); ok("CALM off: nobody comes", !L.flock && L.near == 255);
    P.calm = 1; eng_start(); now_s = bn_ = 0; stay(16); i = L.flock; stay(1); k = L.flock; ok("CALM a bar: the first lands after a bar", i == 1 || (!i && k == 1)); stay(16); i = L.flock; stay(16); k = L.flock; stay(64); ok("  another after each bar more, three at most", i == 2 && k == 3 && L.flock == 3);
    n = now_s & ~1; bn_ = 0; now_s = n; if (n & 1) stay(1); bn_ = 0; stay(2); ok("  each adds a note to the chord", at_step(n) + at_step(n + 1) == 8);
    for (i = 0, fine = 1; i < bn_; i++) for (j = 0; j < i; j++) fine &= bs_[i] != bs_[j] || bm_[i] != bm_[j]; ok("    a different one each", fine);
    for (i = 0, fine = 1; i < 3; i++) { int in = 0; for (j = 0; j < 3; j++) in |= (L.gm[i] - L.midi[j]) % 12 == 0; fine &= in; } ok("    of the chord", fine);
    P.on[1] = 0; stay(1); ok("  a bird that is off: the first takes its note", L.gm[0] == L.midi[1] && L.gof[0] == 1); P.on[1] = 1;
    /* gently */
    for (i = 0; i < 6; i++) { eng_nudge(1, 0); stay(4); } ok("  moving gently they stay on, and follow the chord", L.flock == 3 && rd_t(L.x) == 14); for (i = 0, fine = 1; i < 3; i++) { int in = 0; for (j = 0; j < 3; j++) in |= (L.gm[i] - L.midi[j]) % 12 == 0; fine &= in; } ok("    their notes with it", fine);
    eng_nudge(0, 9); stay(3); ok("  near and far is not a fright", L.flock == 3);
    /* suddenly */
    for (i = 0; i < 4; i++) P.on[i] = 0; eng_nudge(-4, 0); bn_ = 0; stay(1); ok("four columns in a beat: they are off", !L.flock && L.off); stay(3); for (i = 1, fine = 1; i < bn_; i += 2) fine &= bm_[i] == bm_[i - 1] + 12; ok("  six quick notes, and then nothing", bn_ == 6 && fine && !L.off); stay(8); fine = bn_ == 6; for (i = 0; i < 4; i++) P.on[i] = 1; ok("    no more", fine);
    stay(60); eng_nudge(2, 0); stay(1); eng_nudge(2, 0); stay(1); ok("  two and two in the same beat too", !L.flock); stay(60); n = L.flock; eng_nudge(3, 0); stay(5); eng_nudge(-3, 0); stay(5); ok("  three is not", n == 3 && L.flock == 3);
    P.calm = 0; bn_ = 0; stay(1); ok("  CALM off: they go, with no fright", !L.flock && !L.off); P.calm = 1;
    /* every PLAY, and every one of them at the full: the notes come, and in range */
    for (k = 0, fine = 1; k < H_COUNT; k++) for (j = 1; j < 3; j++) { int got[8] = {0}; P.how = (uint8_t)k; P.octs = (uint8_t)j; P.order = (uint8_t)(k + j); eng_start(); stay(70); bn_ = 0; stay(48); for (i = 0; i < bn_; i++) { fine &= bm_[i] >= 24 && bm_[i] <= 120; for (n = 0; n < 3; n++) got[n] |= bm_[i] % 12 == L.gm[n] % 12 && bm_[i] >= L.gm[n]; } fine &= got[0] && got[1] && got[2]; } ok("CHORD, SPILL, LINE and ROAM: all three are heard", fine);
    P.how = H_CHORD; P.octs = 1; P.o[0].out = O_CROW; P.o[1].out = O_CROW; P.o[2].out = O_CROW; eng_start(); stay(60); bn_ = 0; stay(2); ok("  on crow, one voice an output: the chord is the three's own", bn_ == 5); for (i = 0; i < 3; i++) P.o[i].out = O_FM1;
    /* MIDI: every note that begins ends, over a fright, a stop in the middle of it, a scene and CALM turned off */
    { static int on[16][128]; int c, hung = 0, began = 0; fresh(); ui_pond(4); for (i = 0; i < 4; i++) P.o[i] = (dest_t){O_MIDI, (uint8_t)(1 + i / 2), 9, 90, 0}; P.rate = 4; P.calm = 1; P.bpm = 200; memset(on, 0, sizeof on); lg[0] = 0; run_cmd(C_TO | 8u << 6 | 9u);
      for (k = 0; k < 6; k++) { run_cmd(C_PLAY); for (i = 0; i < 14; i++) { ms(400); ok_midi_(on, lg); lg[0] = 0; } run_cmd(C_NUDGE | (uint32_t)(32 + (k & 1 ? -9 : 9)) << 6 | 32u); ms(k == 2 ? 60 : 700); if (k == 4) P.calm = 0; if (k == 3) eng_scene(0, 0); began |= L.flock == 0; run_cmd(C_PLAY); ms(1500); ok_midi_(on, lg); lg[0] = 0; }
      for (c = 0; c < 16; c++) for (i = 0; i < 128; i++) hung += on[c][i] != 0; ok("MIDI: no note hangs over a fright, a stop in it, or a scene", !hung && began); }
    { int jf[7] = {0}, hung = 0, struck = 0, a; float vo, l; const char *q; fresh(); ui_pond(4); crow_here = 1; for (i = 0; i < 4; i++) P.o[i] = (dest_t){O_JF, 0, 9, 90, 0}; P.rate = 4; P.calm = 1; P.bpm = 200; run_cmd(C_TO | 8u << 6 | 9u); ms(100); crow();
      for (k = 0; k < 3; k++) { run_cmd(C_PLAY); for (j = 0; j < 640; j++) { if (j == 560) run_cmd(C_NUDGE | (uint32_t)(32 + (k & 1 ? -9 : 9)) << 6 | 32u); if (j == 562 + 30 * k) run_cmd(C_PLAY); ms(10); crow(); for (q = lg; (q = strstr(q, "ii.jf.play_voice(")) != 0; q += 5) if (sscanf(q, "ii.jf.play_voice(%d,%f,%f)", &a, &vo, &l) == 3 && a > 0 && a < 7) { jf[a] = l > 0; struck += l > 0; } } }
      for (i = 1; i < 7; i++) hung += jf[i]; ok("  Just Friends: every voice let go", !hung && struck > 60); crow_here = 0; }
    fresh();
    /* the panel: LINE's KNOB 4, kept, and in a scene */
    for (i = 0; i < 130; i++) ui_draw(); press(B_HOME); if (!ln_t()) press(B_HOME); k = P.octs; ui_enc(K_3, 2); fine = !P.calm; ui_enc(K_4, 9); ui_draw(); ok("KNOB 4 on LINE: CALM", fine && P.calm == NCALM - 1 && P.octs == k); ui_enc(K_4, -2);
    tapped(); for (i = 0; i < 90; i++) ui_draw(); memset(&P, 0, sizeof P); ui_boot(); ok("  kept", P.calm == 2); for (i = 0; i < 130; i++) ui_draw(); press(B_GLO); if (ui_t_page() != 9) press(B_GLO); ui_btn(B_SAVE, 1); ui_key(0, 1); ui_key(0, 0); ui_btn(B_SAVE, 0); P.calm = 0; go_(0); ok("  and in a scene", P.calm == 2);
    memset(fl_, 255, sizeof fl_); fresh();
}
/* TWIN on LATE: the chords are those of a bar ago, by hand and by a wake */
static int cols_[400][3], cn_; static void walk_(int n, int by) { int i, j; for (i = 0; i < n; i++) { if (by && i % 5 == 3) eng_to((i * 7 + 3) % 22, (i * 3) % 22); eng_step(birds_); for (j = 0; j < 3; j++) cols_[cn_][j] = L.chord[j]; cn_++; for (j = 0; j < 20; j++) eng_run(.006f, 1, birds_); } }
static int melody(int *m) { int i, n = 0; for (i = 0; i < bn_; i++) if (bv_[i] == V_YOU) m[n++] = bm_[i]; return n; }
static void late_test(void)
{
    static int off[400][3], m0[400], m1[400]; int i, j, k, fine, n0, n1, w;
    for (w = 0; w < 3; w++) {                                  /* by hand; by a wake; by one that drifts */
        fresh(); ui_pond(0); P.how = H_CHORD; P.rate = 4; for (i = 0; i < NYZ; i++) P.z[i].on = 0; P.w[0].drift = w == 2 ? 7 : 4; eng_boot(); eng_start(); if (w) eng_wake(0); cn_ = bn_ = 0; walk_(120, !w); memcpy(off, cols_, sizeof off); n0 = melody(m0);
        P.twin = TW_LATE; eng_boot(); eng_start(); if (w) eng_wake(0); cn_ = bn_ = 0; walk_(120, !w); n1 = melody(m1);
        for (i = 16, fine = 1; i < 120; i++) for (j = 0; j < 3; j++) fine &= cols_[i][j] == off[i - 16][j]; for (i = k = 0; i < 100; i++) k += off[i][0] != off[i + 1][0];
        ok(w == 0 ? "TWIN on LATE: each chord is the one you were at a bar ago" : w == 1 ? "  behind a wake too" : "  and one that drifts", fine && k > 9);
        ok("    your melody is your own", n0 == n1 && n0 == 120 && !memcmp(m0, m1, 120 * sizeof *m0));
    }
    fresh(); ui_pond(4); P.how = H_CHORD; P.twin = TW_LATE; eng_boot(); eng_start(); cn_ = 0; walk_(16, 1); for (i = 1, fine = 1; i < 16; i++) fine &= cols_[i][0] == cols_[0][0]; ok("  for the first bar it waits where PLAY was", fine);
    eng_to(18, 4); walk_(30, 0); ok("  then it is where you are", rd_t(L.wx) == 18 && rd_t(L.wy) == 4);
    P.twin = TW_OFF; eng_to(2, 4); walk_(20, 0); eng_to(12, 4); walk_(8, 0); P.twin = TW_LATE; cn_ = 0; walk_(1, 0); ok("  turned on as you go: your path is there already", cols_[0][0] == 2);
    mv[MV_TWIN] = 1; cn_ = 0; walk_(1, 0); ok("  its key held: no twin", cols_[0][0] == 12); mv[MV_TWIN] = 0; mv[MV_HOLD] = 1; cn_ = 0; walk_(20, 0); ok("  HOLD keeps its chord", cols_[19][0] == 2); mv[MV_HOLD] = 0;
    for (i = 0; i < 40; i++) eng_run(.03f, 0, birds_); bn_ = 0; eng_to(6, 9); for (i = 0; i < 100; i++) eng_run(.006f, 0, birds_); ok("  stopped: with you, and you hear where you are", bn_ >= 4 && L.chord[0] == 6);
    for (i = 0; i < 130; i++) ui_draw(); if (ui_t_ln() || ui_t_page()) { press(B_HOME); if (ui_t_ln()) press(B_HOME); } P.twin = 0; ui_enc(K_3, 3); ui_draw(); ok("  KNOB 3 on POND, after DEEP", P.twin == TW_LATE);
    tapped(); for (i = 0; i < 90; i++) ui_draw(); memset(&P, 0, sizeof P); ui_boot(); ok("  kept", P.twin == TW_LATE); memset(fl_, 255, sizeof fl_); fresh();
}
/* SCENES: kept with SAVE + a white key, brought in by the key, on the bar */
uint32_t ui_t_len(int i), ui_t_all(void); int ui_t_now(void), ui_t_page(void);
static const int WK_[8] = {0, 2, 4, 6, 7, 9, 11, 12};
static void keep_(int i) { ui_btn(B_SAVE, 1); ui_key(WK_[i], 1); ui_key(WK_[i], 0); ui_btn(B_SAVE, 0); for (i = 0; i < 4; i++) ui_draw(); }
static void go_(int i) { ui_key(WK_[i], 1); ui_key(WK_[i], 0); run_block(32); ui_draw(); }
static void turns(int n) { int g = 0; uint32_t e = 0; while (n && g++ < 2000000) { static int was; const int p = run_phase(); run_block(32); if (p > 200 && run_phase() < 60) { n--; } was = p; if (++e % 40 == 0) ui_draw(); } (void)0; }
static int like(const pond_t *a, const pond_t *b)              /* the same scene: all but what one leaves alone */
{
    pond_t x = *a, y = *b; int i; for (i = 0; i < NYZ; i++) { if (!x.z[i].on) memset(&x.z[i], 0, sizeof x.z[i]); if (!y.z[i].on) memset(&y.z[i], 0, sizeof y.z[i]); }
    for (i = 0; i < NWK; i++) { memset(x.w[i].xy + x.w[i].rec, 0, 2u * (WMAX - x.w[i].rec)); memset(y.w[i].xy + y.w[i].rec, 0, 2u * (WMAX - y.w[i].rec)); if (!x.w[i].rec && !y.w[i].rec) x.w[i] = y.w[i]; }
    y.ver = x.ver; y.bpm = x.bpm; y.ink = x.ink; y.day = x.day; y.mclk = x.mclk; y.cclk = x.cclk; y.cin = x.cin; for (i = 0; i < 4; i++) { y.o[i].out = x.o[i].out; y.o[i].och = x.o[i].och; y.o[i].dev = x.o[i].dev; }
    return !memcmp(&x, &y, sizeof x);
}
static void hand(wake_t *w, int n) { float x = 10, y = 10, vx = 0, vy = 0; int i; for (i = 0; i < n; i++) { if (rand() % 6 == 0) { vx = (float)(rand() % 200 - 100) * .012f; vy = (float)(rand() % 200 - 100) * .012f; } x += vx; y += vy; if (rand() % 24 == 0) x = (float)(rand() % DEG); x = x < 0 ? 0 : x > 21 ? 21 : x; y = y < 0 ? 0 : y > 21 ? 21 : y; w->xy[i][0] = (uint8_t)x; w->xy[i][1] = (uint8_t)y; } w->rec = w->n = (uint8_t)n; }
static void scene_test(void)
{
    static pond_t a[8], was; static unsigned char good[4096]; int i, k, n, fine, x; char t[80];
    if (playing) run_cmd(C_PLAY);
    run_block(32); memset(fl_, 255, sizeof fl_); fresh(); run_block(32); L.rec = L.wake = 0; crow_here = 0; for (i = 0; i < 40; i++) ui_draw();
    press(B_HOME); press(B_GLO); press(B_GLO); ok("GLO again: SCENES", ui_t_page() == 9 && led_btn[B_GLO]);
    x = L.tx; go_(3); ok("an empty one does nothing, and the animal stays", !ui_t_now() && L.tx == x);
    for (i = 0; i < 5; i++) { ui_pond(i); P.o[1].vel = (uint8_t)(40 + 4 * i); P.root = (uint8_t)i; if (i == 2) P.how = H_ROAM; a[i] = P; keep_(i); }
    ok("SAVE + a white key: kept, five of them", ui_t_len(4) && !ui_t_len(5) && ui_t_now() == 5 && L.tx == x); printf("     the five ponds as scenes: %d %d %d %d %d bytes\n", (int)ui_t_len(0), (int)ui_t_len(1), (int)ui_t_len(2), (int)ui_t_len(3), (int)ui_t_len(4));
    P.bpm = 151; P.ink = 6; P.o[2].out = O_MIDI; P.o[2].och = 4; for (i = 0, fine = 1; i < 5; i++) { go_(i); fine &= like(&a[i], &P) && ui_t_now() == i + 1; } ok("  stopped, each comes in at once, whole", fine);
    ok("  the tempo, the colours and where they play are left alone", P.bpm == 151 && P.ink == 6 && P.o[2].out == O_MIDI && P.o[2].och == 4 && P.o[1].vel == 56);
    /* on the bar */
    P.o[2].out = O_FM1; P.o[2].och = 0; go_(0); P.w[0].rec = 0; run_cmd(C_PLAY); turns(5); go_(1); ok("while it plays: it waits", !like(&a[1], &P)); turns(9); ok("  till the bar", !like(&a[1], &P)); turns(4); ok("  then it is there", like(&a[1], &P) && ui_t_now() == 2);
    ui_enc(K_1, 1); go_(2); turns(17); ok("WHEN at 2 bars: not after one", !like(&a[2], &P)); turns(17); ok("  after two", like(&a[2], &P)); ui_enc(K_1, -1);
    /* a wake and the moves come with it */
    run_cmd(C_PLAY); run_block(32); ui_draw(); ui_pond(0); run_cmd(C_WAKE | 1); mv[MV_TWIN] = 1; run_block(32); keep_(5); a[5] = P; run_cmd(C_WAKE | 1); mv[MV_TWIN] = 0; run_block(32); ui_draw(); go_(1); ok("a scene without a wake: it swims no more", !L.wake); go_(5); ok("  one with: it swims, and the twin is there", L.wake == 2 && mv[MV_TWIN]); mv[MV_TWIN] = 0; run_cmd(C_WAKE | 1); run_block(32); go_(4);
    /* undo */
    P.dive = 0; ui_btn(B_GLO, 1); press(B_FX); n = P.echo; ui_enc(K_1, 3); was = P; press(B_GLO); press(B_GLO); go_(1); ok("a pond you had changed goes", like(&a[1], &P) && was.echo != n); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  SAVE + OCT- has it back, and which it was", !memcmp(&was, &P, sizeof was) && ui_t_now() == 5);
    go_(1); go_(2); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  one not changed takes no step of UNDO", !memcmp(&was, &P, sizeof was)); go_(2);
    k = (int)ui_t_len(0); keep_(0); go_(0); ok("kept over another", like(&a[2], &P)); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  SAVE + OCT-: the one before", (int)ui_t_len(0) == k); go_(0); ok("    as it was", like(&a[0], &P));
    ui_enc(K_4, 1); ok("CLR asks", ui_t_len(0)); for (i = 0; i < 20; i++) ui_draw(); ui_enc(K_4, 1); ok("  and again: empty", !ui_t_len(0) && !ui_t_now()); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  SAVE + OCT-: back", (int)ui_t_len(0) == k); go_(0); go_(3); for (i = 1, fine = 1; i < 6; i++) { go_(i); fine &= like(&a[i], &P); } ok("  the others never touched", fine);
    /* recording */
    run_cmd(C_PLAY); run_block(32); go_(2); press(B_REC); turns(20); ok("while you record none comes in", L.rec && !like(&a[2], &P)); press(B_REC); turns(17); ok("  on the bar after it", !L.rec && like(&a[2], &P)); run_cmd(C_PLAY); run_block(32);
    /* over a power-on; an older Carpincho's part of the sector is as it was */
    P.bpm = 99; go_(3); tapped(); for (i = 0; i < 60; i++) ui_draw(); memcpy(good, fl_, sizeof good); memset(&P, 0, sizeof P); eng_boot(); ui_boot(); for (i = 0; i < 130; i++) ui_draw(); ok("power-on: the pond as it was", like(&a[3], &P) && P.bpm == 99 && !ui_t_now()); press(B_GLO); press(B_GLO); for (i = 1, fine = 1; i < 6; i++) { go_(i); fine &= like(&a[i], &P); } ok("  and the scenes", fine);
    { uint32_t c = ~0u; for (i = 0; i < 1024; i++) { c ^= i >= 4 && i < 8 ? 0u : good[i]; for (k = 0; k < 8; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); } c = ~c; ok("  the first 1024 bytes stand alone, for an older one", !memcmp(good, "CAR1", 4) && !memcmp(good + 4, &c, 4)); ok("  the last 256 stay erased", good[3840] == 255 && good[4095] == 255); }
    for (i = 1024, n = 0; i < 3840; i++) { memcpy(fl_, good, sizeof good); fl_[i] ^= (unsigned char)(1 << (i & 7)); memset(&P, 0, sizeof P); ui_boot(); n += ui_t_len(1) != 0 || P.bpm != 99; } ok("  any damaged byte of the scenes: none read, the pond is", !n);
    memcpy(fl_, good, sizeof good); memset(fl_ + 1024, 255, 2816); ui_boot(); ok("  a save from before the scenes: the pond, no scenes", P.bpm == 99 && !ui_t_len(1));
    /* how many fit */
    srand(7); fl_n = 0; fresh(); for (i = 0; i < 130; i++) ui_draw(); press(B_GLO); if (ui_t_page() != 9) press(B_GLO);
    for (n = 0, x = 0; n < 8; n++) { for (i = 0; i < NWK; i++) hand(&P.w[i], WMAX); for (i = 0; i < NYZ; i++) { P.z[i].on = 1; P.z[i].x = (uint8_t)(rand() % DEG); P.z[i].y = (uint8_t)(rand() % DEG); P.z[i].note = (uint8_t)(rand() % 28); P.z[i].by = 5; P.z[i].vel = 80; } a[n] = P; keep_(n); if (!ui_t_len(n)) break; x += (int)ui_t_len(n); }
    sprintf(t, "eight scenes of three full 8-bar swims by hand, six yuzu: %d bytes, all fit", x); ok(t, n == 8); for (i = 0, fine = 1; i < n; i++) { go_(i); fine &= like(&a[i], &P); } ok("  each back, step for step", fine);
    for (i = 0; i < SC_N; i++) { go_(i); ui_enc(K_4, 1); for (k = 0; k < 20; k++) ui_draw(); ui_enc(K_4, 1); for (k = 0; k < 70; k++) ui_draw(); }
    for (n = 0; n < 8; n++) { for (i = 0; i < NWK; i++) { P.w[i].rec = P.w[i].n = WMAX; for (k = 0; k < WMAX; k++) { P.w[i].xy[k][0] = (uint8_t)(rand() % DEG); P.w[i].xy[k][1] = (uint8_t)(rand() % DEG); } } a[n] = P; keep_(n); if (!ui_t_len(n)) break; } printf("     of the worst there can be, all noise: %d fit, %d bytes each\n", n, (int)ui_t_len(0)); for (i = 0, fine = n >= 5; i < n; i++) { go_(i); fine &= like(&a[i], &P); } ok("  a full sector says so, and the others are whole", fine && n < 8);
    /* anything at all */
    { int bad_ = 0; fuzz = 1; for (i = 0; i < 40000; i++) { k = rand() % 60; if (k < 7) ui_enc(k, rand() % 5 - 2); else if (k < 21) { ui_btn(k - 7, 1); if (rand() % 3) ui_btn(k - 7, 0); } else if (k < 35) { ui_btn(k - 21, 0); } else if (k < 50) { const int q = rand() % 27; ui_key(q, 1); ui_key(q, 0); } else if (k == 50 && !playing) run_cmd(C_PLAY); else if (k == 51) { fl_[0] = fl_[0]; ui_draw(); } if (rand() % 3 == 0) ui_draw(); for (n = rand() % 200; n > 0; n--) run_block(32);
        if (ui_t_page() != 9 && rand() % 9 == 0) { ui_btn(B_SAVE, 0); press(B_GLO); } bad_ += P.scale >= NSCALES || P.bpm < 40 || P.bpm > 220 || L.wake > NWK || ui_t_all() > SC_LEN; for (n = 0; n < NWK; n++) bad_ += P.w[n].rec > WMAX; } fuzz = 0; for (i = 0; i < B_COUNT; i++) ui_btn(i, 0); for (i = 0; i < 27; i++) ui_key(i, 0); if (L.rec) press(B_REC); run_block(32); if (playing) run_cmd(C_PLAY); run_block(32); ok("40000 random touches with scenes: all in range", !bad_); }
    memset(fl_, 255, sizeof fl_); fresh(); host_wants = 0; lg[0] = 0;
}
int main(void)
{
    int i, k, n; char nm[8]; static float a[512], b[512];
    syn_boot(44100, mem, sizeof mem); run_boot(44100);
    /* harmony: C major, thirds */
    fresh(); eng_to(0, 0); settle(); eng_step(out); chord_name(nm); ok("column 1 of C major is C", !strcmp(nm, "C"));
    ok("  the melody an octave over the bottom row", L.midi[V_YOU] == 48);
    eng_to(1, 3); settle(); eng_step(out); chord_name(nm); ok("a column along is DM, whatever the row", !strcmp(nm, "DM"));
    eng_to(6, -1); settle(); eng_step(out); chord_name(nm); ok("BDIM on the seventh; -1 leaves the row", !strcmp(nm, "BDIM") && L.ty == 3);
    n = 0; k = 0;
    for (P.scale = 0; P.scale < NSCALE; P.scale++) for (P.stack = 0; P.stack < NSTACK; P.stack++) for (i = 0; i < DEG; i++) {
        int j, was[3], sum = 0; for (j = 0; j < 3; j++) was[j] = L.midi[j];
        eng_to(i, DEG - 1 - i); settle(); eng_step(out);
        for (j = 0; j < 3; j++) { if (!in_scale(L.midi[j]) || L.midi[j] < 48 || L.midi[j] > 79) n++; if (i) sum += abs(L.midi[j] - was[j]); }
        if (!in_scale(L.midi[V_YOU])) n++;
        if (P.stack == 0 && scale_()[0] == 7 && sum > k) k = sum;
    }
    ok("every column, scale and stack: in the scale, in the birds' range", !n);
    printf("     LEAD, thirds in the seven-note scales: a column moves the three birds %d semitones in all at most\n", k); ok("  and never far (a turn back at the edge of their range counts)", k <= 9);
    fresh(); P.lead = 0; eng_to(4, 4); settle(); eng_step(out); ok("LEAD off: the chord as it is stacked", L.midi[0] == 43 && L.midi[1] == 47 && L.midi[2] == 50);
    /* the twins, the moves */
    P.twin = TW_SIDE; eng_step(out); ok("TWIN at your SIDE: the chord is on its column", L.chord[0] == 17);
    P.twin = TW_DEEP; eng_to(2, 4); settle(); eng_step(out); n = L.midi[V_YOU]; eng_to(5, 4); settle(); eng_step(out); ok("TWIN in the DEEP: swim right and the melody falls", L.midi[V_YOU] < n);
    P.twin = 0; eng_to(3, 3); settle(); eng_step(out); mv[MV_HOLD] = 1; eng_step(out); eng_to(9, 9); settle(); eng_step(out); ok("HOLD: the chord stays, the melody goes on", L.chord[0] == 3 && L.midi[V_YOU] == note_midi(16)); mv[MV_HOLD] = 0; eng_step(out); ok("  let go: the chord catches up", L.chord[0] == 9);
    /* how it plays: 32 sixteenths standing still, RATE 1/8 */
    { static const int W[H_COUNT][4] = {{8, 8, 8, 16}, {4, 4, 4, 16}, {4, 4, 4, 4}, {-1, -1, -1, -1}};
      for (k = 0; k < H_COUNT; k++) { char t[64]; int g = 1; fresh(); P.how = k; eng_start(); for (i = 0; i < 32; i++) eng_step(out); for (i = 0; i < 4; i++) g &= W[k][i] < 0 ? 1 : heard_v[i] == W[k][i]; sprintf(t, "PLAY %d: the birds' and your notes", k); ok(t, g && nnote > 4); if (!g) printf("  %d %d %d %d\n", heard_v[0], heard_v[1], heard_v[2], heard_v[3]); } }
    /* LINE: its order and octaves, standing still on C E G */
    { static const char *const ON[OR_COUNT] = {"BIRDS", "UP", "DOWN", "U+D", "RAND"}; int o, oc;
      for (oc = 1; oc < 3; oc++) for (o = 0; o < OR_COUNT; o++) {
        int got[28], g = 1, q, j, len = o == OR_UD ? 8 * oc - 2 : 4 * oc, lo = 999, hi = 0, seen = 0; char t[64];
        fresh(); P.how = H_LINE; P.order = (uint8_t)o; P.octs = (uint8_t)oc; P.rate = 4; P.lead = 0; eng_to(0, 9); settle(); eng_start();
        for (i = 0; i < 28; i++) { nnote = 0; for (j = 0; j < 5; j++) last_m[j] = -1; eng_step(out); g &= nnote == 1; for (q = -1, j = 0; j < 5; j++) if (last_m[j] >= 0) q = last_m[j]; got[i] = q; if (q < lo) lo = q; if (q > hi) hi = q; }
        if (o != OR_RAND) for (i = len; i < 28; i++) g &= got[i] == got[i - len];
        for (i = 1; i < 4 * oc; i++) { if (o == OR_UP || o == OR_UD) g &= got[i] > got[i - 1]; if (o == OR_DOWN) g &= got[i] < got[i - 1]; }
        if (o == OR_UD) for (i = 4 * oc; i < len; i++) g &= got[i] < got[i - 1];
        if (o == OR_RAND) for (i = 1; i < 28; i++) { g &= got[i] != got[i - 1]; seen |= got[i] != got[i % 4]; }
        if (o == OR_RAND) g &= seen;
        g &= hi == L.midi[V_YOU] + 12 * (oc - 1) && lo == L.midi[0];
        if (o == OR_BIRDS) for (i = 0; i < 4 * oc; i++) g &= got[i] == L.midi[i & 3] + 12 * (i >> 2);
        sprintf(t, "LINE, %s, %d octave%s: one note a turn, in its order", ON[o], oc, oc > 1 ? "s" : ""); ok(t, g); if (!g) { for (i = 0; i < 28; i++) printf(" %d", got[i]); puts(""); } }
      fresh(); P.how = H_LINE; P.order = OR_UP; mv[MV_HOLD] = 1; eng_to(3, 3); settle(); eng_step(out); i = L.chord[0]; eng_to(9, 12); settle(); eng_step(out); ok("LINE with HOLD: the chord stays, yours moves", L.chord[0] == i && L.midi[V_YOU] == note_midi(19)); mv[MV_HOLD] = 0; }
    fresh(); P.on[1] = 0; for (i = 0; i < 16; i++) eng_step(out); ok("a bird sent off is silent", !heard_v[1] && heard_v[0] && heard_v[2]);
    /* wakes */
    fresh(); eng_rec(0); for (i = 0; i < 13; i++) { eng_to(i, 4); eng_step(out); } eng_rec(0);
    ok("a recorded swim closes on the half bar", P.w[0].n == 16 && P.w[0].xy[12][0] == 12 && P.w[0].xy[15][0] == 12 && L.wake == 1);
    P.w[0].drift = 6; for (i = 0; i < 17; i++) eng_step(out); ok("  the second time round it is DRFT along the bank", L.tx == 2);
    P.w[0].drift = 4; P.w[0].pull = 0; eng_wake(0); eng_wake(0); eng_step(out); eng_nudge(3, 0); for (i = 0; i < 40; i++) eng_step(out); ok("  steered, PULL 0: it stays moved", L.tx == P.w[0].xy[8][0] + 3);
    P.w[0].pull = 100; for (i = 0; i < 40; i++) eng_step(out); ok("  PULL 100: it goes back to its own way", L.tx - P.w[0].xy[0][0] < .1f || L.tx - 12 < .1f);
    P.w[0].fade = 2; eng_wake(0); eng_wake(0); for (i = 0; i < 32; i++) eng_step(out); ok("  FADE 2: still there in the second round", L.wake); eng_step(out); ok("  then the water is flat", !L.wake);
    fresh(); eng_rec(2); for (i = 0; i < 128; i++) eng_step(out); ok("a wake closes itself at 8 bars", !L.rec && P.w[2].n == 128 && L.wake == 3);
    /* yuzu */
    fresh(); eng_to(3, 3); settle(); P.z[0] = (yuzu_t){1, 10, 10, 1, 0, 17, 0, 96}; P.z[1] = (yuzu_t){1, 16, 10, 0, 9, 12, 0, 96}; eng_step(out);
    eng_to(10, 10); settle(); eng_step(out); eng_step(out); eng_step(out); ok("a KEY yuzu moves the key once, by BY", L.key == 5); eng_to(16, 10); settle(); eng_step(out); eng_step(out); ok("a BELL rings once", heard_v[V_BELL] == 1);
    eng_start(); ok("PLAY starts in the pond's own key", L.key == 0);
    /* the outputs: one voice, 60 BPM, a 16th = 250 ms */
#define ONE(o_, k_) fresh(); P.bpm = 60; P.root = 0; crow_here = 0; for (i = 0; i < 3; i++) P.on[i] = 0; P.rate = 0; P.o[3] = (dest_t){o_, k_, 2, 127}; run_block(32); lg[0] = 0; eng_to(3, 7); ms(3000); lg[0] = 0
    ONE(O_MIDI, 3); run_cmd(C_PLAY); ms(400); is("MIDI on, channel 3", "92.60.127 "); lg[0] = 0; ms(200); is("  let go after LEN 2 = 500 ms", "82.60.0 "); run_cmd(C_PLAY); ms(5);
    P.mclk = 1; lg[0] = 0; run_cmd(C_PLAY); ms(200); run_cmd(C_PLAY); ms(5); is("MCLK: start, 5 pulses, stop, the note let go", "FA.0.0 F8.0.0 92.60.127 F8.0.0 F8.0.0 F8.0.0 F8.0.0 82.60.0 FC.0.0 "); P.mclk = 0;
    ONE(O_CROW, CR_12); ms(30); crow(); is("no crow: nothing kept for it", ""); crow_here = 1; ms(30); crow(); is("crow used: its own script stops", "crow.reset()\n");
    run_cmd(C_PLAY); ms(20); crow(); is("crow 1/2: pitch, then a pulse", "output[1].volts=1 output[2].action=pulse(0.01,5) output[2]()\n"); run_cmd(C_PLAY); ms(5);
    P.o[3].out = O_JF; P.o[3].och = 0; ms(30); crow(); is("Just Friends: synth mode", "ii.pullup(true) ii.jf.mode(1)\n"); run_cmd(C_PLAY); ms(200); crow(); is("  a note: not while it wakes, 0.3 s", ""); ms(100); crow(); is("  then, still held", "ii.jf.play_voice(1,1,5)\n"); ms(600); crow(); is("  let go, at its pitch", "ii.jf.play_voice(1,1,0)\n"); run_cmd(C_PLAY); ms(5);
    P.o[3].out = O_WS; P.o[3].och = 2; ms(30); crow(); run_cmd(C_PLAY); ms(20); crow(); is("W/", "ii.wsyn.play_voice(2,1,5)\n"); run_cmd(C_PLAY); ms(5);
    P.on[0] = P.on[1] = P.on[2] = 1; for (i = 0; i < 3; i++) P.o[i] = (dest_t){O_JF, 0, 2, 100}; P.o[3].out = O_FM1; ms(400); crow(); run_cmd(C_PLAY); ms(20); crow(); ok("a chord on Just Friends: three voices at once", strstr(lg, "voice(2,") && strstr(lg, "voice(3,") && strstr(lg, "voice(4,")); run_cmd(C_PLAY); ms(5);
    ONE(O_MIDI, 1); P.rate = 4; { int now = 1000; run_start_in(1); lg[0] = 0; for (i = 0; i < 25; i++) { run_pulse_in(now); ms(21); now += 21; } n = 0; { char *q = lg; while ((q = strstr(q, "90."))) { n++; q++; } } ok("MIDI clock in: five 16ths in 25 pulses", n == 5); run_stop_in(); }
    /* the panel */
    fresh(); run_block(32); ui_key(1, 1); ui_key(1, 0); ok("DIVE tapped: it stays under", mv[MV_DIVE]); ui_key(1, 1); ui_key(1, 0); ok("  tapped again: up", !mv[MV_DIVE]);
    ui_key(1, 1); for (i = 0; i < 20; i++) ui_draw(); ok("DIVE held: under", mv[MV_DIVE]); ui_key(1, 0); ok("  let go: up", !mv[MV_DIVE]);
    ui_enc(K_PRESETS, 3); run_block(32); ok("PRESETS swims across", L.tx == 10); ui_enc(K_ALGO, -2); run_block(32); ok("ALGORITHM near and far", L.ty == 7);
    press(B_SEL); ui_enc(K_1, 2); ui_enc(K_1, 2); ok("SEL, KNOB 1: ROOT", P.root == 4); ui_btn(B_SAVE, 1); ui_btn(B_OCTD, 1); ui_btn(B_OCTD, 0); ui_btn(B_SAVE, 0); ok("SAVE and OCT-: one undo for one turn of a knob", P.root == 0);
#define ON(b) (ui_draw(), led_btn[b] == 2)                      /* its page is up */
    { int x = L.tx, h = P.home; press(B_HOME); ui_enc(K_SELECT, 1); k = P.octs; ui_enc(K_2, 1); ok("SELECT: LINE, on HOME", ON(B_HOME) && P.octs == k + 1); ui_enc(K_2, -1); ui_enc(K_SELECT, 1); run_block(32); ok("  the next page, the animal stays", ON(B_SEQ) && L.tx == x && P.home == h); ui_enc(K_SELECT, 1); ok("  then YUZU", ON(B_ARP));
      ui_enc(K_SELECT, 21); ok("  it stops at the last, CLOCK", ON(B_GLO)); ui_enc(K_PRESETS, 1); run_block(32); ok("  PRESETS steers there too", ON(B_GLO) && L.tx == x + 1); ui_enc(K_SELECT, -21); ok("  and at the first, POND", ON(B_HOME)); }
    { pond_t was; int x, j, up, ty; press(B_HOME); press(B_SEL); run_block(32); was = P; x = L.tx; ty = L.ty; up = playing;   /* help: OCT+ held: what is touched does nothing */
      ui_btn(B_OCTU, 1); for (j = 0; j < 20; j++) ui_draw(); for (j = 0; j < 7; j++) ui_enc(j, 3); for (j = 0; j < B_COUNT; j++) if (j != B_OCTU) press(j); for (j = 0; j < 27; j++) { ui_key(j, 1); ui_key(j, 0); }
      ui_key(1, 1); ui_btn(B_REC, 1); ui_btn(B_OCTU, 0); ui_key(1, 0); ui_btn(B_REC, 0); run_block(32);
      ok("OCT+ held: nothing touched does anything", !memcmp(&was, &P, sizeof P) && L.tx == x && L.ty == ty && playing == up && !L.rec && !mv[MV_DIVE] && ON(B_SEL));
      ui_key(0, 1); run_block(32); j = L.tx; press(B_OCTU); ui_key(0, 1); run_block(32); ok("  tapped: the keys a step along", L.tx == j + 1); press(B_OCTD); ui_key(0, 1); run_block(32); ok("  OCT-: back", L.tx == j);
      ui_btn(B_SAVE, 1); ui_enc(K_SELECT, 1); ui_btn(B_SAVE, 0); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  and SAVE is whole after it", P.home == was.home); ui_enc(K_PRESETS, x - L.tx); ui_enc(K_ALGO, ty - L.ty); run_block(32); }
    press(B_SEL); press(B_HOME); n = P.how; ui_enc(K_1, 1); ok("HOME: KNOB 1 is PLAY", P.how == (n + 1) % H_COUNT); ui_enc(K_1, -1);
    press(B_HOME); ui_enc(K_1, 1); ui_enc(K_2, 5); ok("HOME again: LINE's ORDR and OCTS, PLAY as it was", P.order == OR_UP && P.octs == 2 && P.how == n && ON(B_HOME)); k = P.dive; ui_enc(K_4, 3); ok("  KNOB 4 does nothing there", P.dive == k);
    press(B_HOME); ui_enc(K_4, 1); ok("  HOME a third time: the pond's own", P.dive == k + 4); ui_enc(K_4, -1); press(B_HOME); ui_btn(B_SAVE, 1); press(B_HOME); ui_btn(B_SAVE, 0); press(B_HOME); ui_enc(K_4, 1); ok("  back from ABOUT: the pond's own", P.dive == k + 4); ui_enc(K_4, -1); P.order = OR_BIRDS; P.octs = 1;
    press(B_LFO); ok("LFO drops a yuzu where it swims", P.z[0].on && P.z[0].y == 9); run_cmd(C_TO | 7 << 6 | 9); ms(3000); press(B_LFO); ok("  and takes it out again", !P.z[0].on);
    P.ink = 9; P.o[1].out = O_WS; ui_btn(B_SAVE, 1); ui_enc(K_SELECT, 1); ui_btn(B_SAVE, 0); ok("SAVE held, SELECT: another pond, the ink and the outputs as they were", P.home == 0 && P.ink == 9 && P.o[1].out == O_WS && ON(B_HOME));
    /* the colours: Tessera's inks, or a shade of one over its ground */
    { static const uint32_t T[] = {0xFFD020, 0xF0F0F0, 0x60FF80, 0x88C0FF, 0xFF7064, 0xFF9028, 0xFFB0D8, 0xFF58B0, 0xC096FF, 0x40E0D0, 0x00E6FF, 0xFF5AE6, 0xB4FF00, 0xFF8C00,
          0x222222, 0x643C08, 0x105422, 0x1E328C, 0x8C102E, 0x642882, 0x005054, 0x000000}; int odd = 0, j, q, pc, was = P.ink;
      for (P.day = 0; P.day < 2; P.day++) for (P.ink = 0; P.ink < 13; P.ink++) { uint32_t g = ui_rgb(0); if (g != (P.day ? 0xECE8DC : 0)) odd++;
          for (i = 1; i < 8; i++) { int hit = 0; for (j = 0; j < (int)(sizeof T / sizeof *T); j++) for (pc = i == 2 || i == 3 ? 30 : 100; pc <= 100; pc++) { int m = 0;
              for (q = 0; q < 24; q += 8) { int d = (int)(ui_rgb(i) >> q & 255) - (int)((T[j] >> q & 255) * pc + (g >> q & 255) * (100 - pc) + 50) / 100; m |= d > 1 || d < -1; } hit |= !m; } if (!hit) { odd++; printf("  ink %d, %d: %06X\n", P.ink, i, ui_rgb(i)); } } }
      P.day = 0; P.ink = was; ok("every colour is one of Tessera's, or its shade", !odd); }
    /* the settings, HOME held */
#define HOLD(b) do { ui_btn(b, 1); for (i = 0; i < 14; i++) ui_draw(); ui_btn(b, 0); } while (0)
#define SETS() sets_()
    { pond_t was; int x, ty; press(B_SEL); was = P; HOLD(B_HOME); ok("HOME held, on any page: the settings", SETS() && ON(B_HOME) && !ON(B_SEL)); x = L.tx; ty = L.ty; ui_enc(K_ALGO, 3); ui_enc(K_3, 3); ui_enc(K_4, 3); run_block(32); ok("  the other knobs do nothing there", !memcmp(&was, &P, sizeof P) && L.tx == x && L.ty == ty);
      press(B_OCTD); ok("  OCT-: back to the page", ON(B_SEL) && !SETS()); HOLD(B_HOME); HOLD(B_HOME); ok("  held again: back too", ON(B_SEL)); HOLD(B_HOME); press(B_HOME); ok("  tapped: the pond", ON(B_HOME) && !SETS()); HOLD(B_HOME); press(B_EDIT); ok("  a page's button: its page", ON(B_EDIT) && !SETS());
      HOLD(B_HOME); P.ink = 0; for (i = 0; i < 13; i++) ui_enc(K_2, 1); ok("  COLOR: thirteen, and round", P.ink == 0); ui_enc(K_1, 1); ui_enc(K_2, 1); ok("  day", P.day && ui_rgb(0) == 0xECE8DC); ui_enc(K_1, -1); for (n = 0; !n || P.ink; n++) ui_enc(K_2, 1); ok("  by day, the ten that differ", n == 10); ui_enc(K_1, 1); press(B_OCTU); ok("  OCT+: the next value, night", !P.day);
      row(SU_HOST); ui_enc(K_2, 1); ok("  USB HOST is asked for, in MIDI + CROW", host_wants == 1 && SETS()); ui_enc(K_2, -1); ui_enc(K_PRESETS, 1); ui_enc(K_2, 1); press(B_OCTD); row(SU_CCLK); ui_enc(K_2, 1); press(B_OCTD); row(SU_IN1); ui_enc(K_2, 1); ok("  the clocks", !host_wants && P.mclk == 1 && P.cclk == 1 && P.cin == 1); ui_btn(B_SAVE, 1); press(B_OCTD); ui_btn(B_SAVE, 0); ok("  undo in there: a row's turn is a step", !P.cin && P.cclk == 1);
      press(B_OCTD); ok("  OCT-: the first list", SETS() && row_at() == SU_WIRES);
      { static const struct { uint8_t r, n; uint8_t *v; } V[] = {{SU_ACCEL, 2, &Own.accel}, {SU_LIGHTS, 7, &Own.lights}, {SU_DARK, 5, &Own.dark}, {SU_IDLE, 2, &Own.idle}, {SU_KIN, 2, &Own.kin}, {SU_KCH, 17, &Own.kch}, {SU_GLIDE, 21, &Own.glide}, {SU_ZERO, 61, &Own.zero}, {SU_IN1, 4, &P.cin}, {SU_IN2, 4, &Own.in2}, {SU_CCLK, 5, &P.cclk}, {SU_MCLK, 2, &P.mclk}}; int fine = 1, q, was_, top; for (q = 0; q < 12; q++) { row(V[q].r); was_ = *V[q].v; for (i = 0; i < 70; i++) ui_enc(K_2, -1); for (i = 0; i < V[q].n - 1; i++) { ui_enc(K_2, 1); ui_draw(); } top = *V[q].v; ui_enc(K_2, 1); fine &= *V[q].v == top; ui_enc(K_2, -1); fine &= *V[q].v != top; if (V[q].r != SU_ZERO) { for (i = 0; i < V[q].n; i++) { ui_btn(B_OCTU, 1); ui_btn(B_OCTU, 0); } fine &= *V[q].v == (top - (V[q].r == SU_GLIDE ? 5 : 1)); } for (i = 0; i < 70; i++) ui_enc(K_2, -1); while (*V[q].v != was_) ui_enc(K_2, 1); if (V[q].r >= SU_HOST) press(B_OCTD); if (!fine) { printf("     row %d\n", V[q].r); break; } } ok("  every row: its ends, and round by OCT+", fine); }
      row(SU_MON); ui_enc(K_2, 1); ui_draw(); ok("  MONITOR", !SETS() && fb[9 * 120] == 1); ui_enc(K_2, 1); ui_enc(K_1, 3); press(B_OCTD); ok("    and back", SETS() && row_at() == SU_MON);
      row(SU_ABOUT); press(B_OCTU); for (i = 0; i < 90; i++) ui_draw(); ok("  ABOUT", !SETS() && !ON(B_HOME)); press(B_OCTD); ok("    OCT-: back in the list", SETS()); press(B_HOME); P.mclk = P.cclk = P.cin = 0;
      ui_btn(B_SAVE, 1); press(B_GLO); ui_btn(B_SAVE, 0); ok("SAVE + GLO: day", P.day); ui_btn(B_SAVE, 1); press(B_GLO); press(B_OCTU); ui_btn(B_SAVE, 0); ok("  SAVE + OCT+: the next colour", !P.day && P.ink == 1); P.ink = 0; }
    /* the scales: Tessera's twenty-three, once round the knob */
    { uint32_t seen_ = 0; press(B_SEL); for (i = 0; i < NSCALES; i++) { seen_ |= 1u << P.scale; ui_enc(K_2, 1); } ok("SEL, KNOB 2: twenty-three scales and USER, each once", seen_ == (1u << NSCALES) - 1u);
      { int x = L.tx, n = 0, was_ = P.scale; P.scale = SC_USER; P.root = 2; ok("  USER: MAJOR to begin with", scale_()[0] == 7 && scale_()[7] == 11); ui_key(9, 1); ui_key(9, 0); ok("    its own root stays", scale_()[0] == 7); ui_key(12, 1); ui_key(12, 0); run_block(32); ok("    a key puts a note in, and the animal stays", scale_()[0] == 8 && scale_()[3] == 3 && L.tx == x); ui_draw(); ok("    the keys show them", led_key[9] == 2 && led_key[12] == 1 && !led_key[10]); for (i = 0; i < 12; i++) if (i != 9) { ui_key(i, 1); ui_key(i, 0); } for (i = 0; i < 12; i++) if (i != 9 && led_key[i]) n++; for (i = 0; i < 40; i++) { ui_key(rand() % 27, 1); eng_run(.01f, 1, out); for (k = 0; k < 60; k++) if (note_midi(k) > 127) n = -999; } ok("    any of them, down to the root alone: it plays", n >= 0 && scale_()[0] >= 1); own_boot(); scale_user(0xAB5); P.scale = (uint8_t)was_; }
      { static const uint8_t G[4] = {2, 11, 17, SC_USER}; uint32_t s2 = 0; int fine = 1, q, was_ = P.scale, r_ = P.root; press(B_HOME); press(B_SEL); press(B_SEL); P.scale = SC_USER; P.root = 0; for (q = 0; q < 4; q++) ui_enc(K_1, -1);
        for (q = 0; q < 4; q++) { fine &= P.scale == G[q]; ui_enc(K_1, 1); } ok("SEL again, SCALE: the groups, each from its first", fine && P.scale == SC_USER); ui_key(13, 1); ui_key(13, 0); ok("  USER: the keys work here too", scale_()[0] == 8); ui_key(13, 1); ui_key(13, 0);
        for (q = 0; q < NSCALES; q++) { int n1 = 0; s2 |= 1u << P.scale; ui_draw(); for (k = 0; k < 7; k++) n1 += fb[(13 + 9 * k) * 120 + 49] == 1; fine &= n1 == 1; ui_enc(K_2, 1); } ok("  KNOB 2: every one, its row lit", fine && s2 == (1u << NSCALES) - 1u); P.scale = (uint8_t)was_; P.root = (uint8_t)r_; }
      press(B_HOME); }
    { int k0, n0 = 0; ui_enc(K_1, -1); press(B_GLO); P.bpm = 100; ui_spin = 5; ui_enc(K_1, 2); ok("KNOB ACCEL: a fast turn goes further on BPM", P.bpm == 110); press(B_SEL); k0 = P.root; ui_enc(K_1, 1); ok("  and is one step on a list", P.root == (k0 + 1) % 12); ui_enc(K_1, -1); ui_spin = 1;
      if (playing) run_cmd(C_PLAY); run_block(32); L.rec = L.wake = 0; Own.idle = 1; for (i = 0; i < 31 * 60; i++) ui_draw(); ok("IDLE: the pond after a minute", ON(B_HOME)); k0 = P.root; ui_enc(K_1, 3); ok("  a knob only takes it away", ON(B_SEL) && P.root == k0); for (i = 0; i < 31 * 60; i++) ui_draw(); press(B_EDIT); ok("  and a page's button", ON(B_SEL)); for (i = 0; i < 31 * 60; i++) ui_draw(); press(B_PLAY); run_block(32); ok("  PLAY plays", ON(B_SEL) && playing); run_cmd(C_PLAY); run_block(32); Own.idle = 0; (void)n0;
      ui_power(1); ui_power(0); ui_draw(); ui_power(4); press(B_HOME); }
    /* crow's glide, its 0 V, its inputs; MIDI in */
    { const uint8_t C1[] = "^^change(1,1)\n\r", C2[] = "^^change(2,1)\n\r"; int was_ = P.bpm; ONE(O_CROW, CR_12); crow_here = 1; ms(60); crow(); Own.glide = 50; run_cmd(C_PLAY); ms(300); crow(); ok("CROW GLIDE: sent once, before the pitch", strstr(lg, "output[1].slew=0.25 output[1].volts=") != 0); ms(4000); crow(); ok("  and not again", !strstr(lg, "slew")); run_cmd(C_PLAY); ms(20); Own.glide = 0;
      { float v0 = 0, v1 = 0; run_cmd(C_PLAY); ms(4000); crow(); { char *q = strstr(lg, ".volts="); if (q) v0 = (float)atof(q + 7); } run_cmd(C_PLAY); ms(20); Own.zero = 60; run_cmd(C_PLAY); ms(4000); crow(); { char *q = strstr(lg, ".volts="); if (q) v1 = (float)atof(q + 7); } run_cmd(C_PLAY); ms(20); ok("CROW 0 VOLTS: an octave up, a volt down", v0 - v1 > .99f && v0 - v1 < 1.01f); Own.zero = 48; }
      Own.in2 = IN_RESET; P.cin = IN_KEY; ms(60); crow(); ok("IN 1 on KEY, IN 2 on RESET", strstr(lg, "input[1].mode('stream',0.05)\n") && strstr(lg, "input[2].mode('change',1,0.1,'rising')\n")); P.root = 0; { static const struct { const char *v; int r; } K[] = {{"0.5833", 7}, {"0.62", 7}, {"0.6667", 8}, {"-0.0833", 11}, {"-1.25", 9}, {"4.99", 0}, {"", 0}, {"99999999999", 0}}; int fine = 1; char t[60]; for (i = 0; i < 7; i++) { sprintf(t, "^^stream(1,%s)\r\n", K[i].v); crow_in_((const uint8_t *)t, (uint32_t)strlen(t)); ms(5); if (P.root != K[i].r) { fine = 0; printf("     %s: %d\n", K[i].v, P.root); } } sprintf(t, "^^stream(1,%s)\n", K[7].v); crow_in_((const uint8_t *)t, (uint32_t)strlen(t)); ms(5); ok("  volts are the key, steady between two notes", fine && P.root < 12); }
      run_cmd(C_PLAY); ms(900); crow_in_(C2, 15); ms(2); ok("  a pulse on 2: from the top", run_phase() < 30); run_cmd(C_PLAY); ms(20); P.cin = IN_OFF; Own.in2 = IN_CLOCK; ms(60); crow(); run_cmd(C_PLAY); nnote = 0; ms(900); crow(); ok("IN 2 on CLOCK: it waits", !strstr(lg, "volts")); crow_in_(C2, 15); ms(10); crow(); ok("  a pulse is a step", strstr(lg, "output[2]()") != 0); crow_in_(C1, 15); run_cmd(C_PLAY); ms(20); Own.in2 = 0; ms(60); crow();
      P.root = 0; run_heard(0x92, 69, 100); ok("a note in: nothing, unless asked", P.root == 0); Own.kin = 1; run_heard(0x92, 69, 100); ok("MIDI SETS KEY", P.root == 9); Own.kch = 1; run_heard(0x92, 60, 100); ok("  on its channel alone", P.root == 9); run_heard(0x90, 60, 100); ok("    there", P.root == 0); own_boot(); scale_user(0xAB5); crow_here = 0; P.bpm = (uint8_t)was_; fresh(); }

    /* anything at all */
    fuzz = 1; srand(1); { float pk = 0; int nan = 0, off = 0; crow_here = 1;
      for (i = 0; i < 400000; i++) {
        int r = rand() % 20; if (i % 97 == 0) { ui_btn(B_HOME, 1); for (k = 0; k < 13; k++) ui_draw(); } { const int q = rand(), w = rand(); if (r < 8) ui_key(w % 28 - 1, q & 1); else if (r < 13) ui_btn(w % 15, q & 1); else ui_enc(w % 8, q % 61 - 30); }   /* (drawn one by one: a call's arguments may be worked out in any order, and gcc and clang differ) */
        if (i % 7 == 0) crow_here = rand() % 9 > 0;
        if (i % 50 == 0) run_pulse_in(i);
        if (i % 3 == 0) run_block(32 * (1 + rand() % 200));
        if (i % 5 == 0) { uint8_t c[64]; crow_take_(c, 64); }
        if (i % 40 == 0) { ui_draw(); for (k = 0; k < 14400; k++) if (fb[k] > 7) off = 1; }
        if (i % 100 == 0) { syn_run(a, b, 512, run_step_frames); for (k = 0; k < 512; k++) { float q = a[k] < 0 ? -a[k] : a[k]; if (q > pk) pk = q; if (!(q <= 1.01f) || !(b[k] >= -1.01f && b[k] <= 1.01f)) nan = 1; } }
        if (L.tx < 0 || L.tx > 21 || L.ty < 0 || L.ty > 21 || L.wake > 3 || L.rec > 3 || P.bpm < 40 || P.bpm > 220) { puts("FAIL out of the pond"); return 1; }
      }
      ok("400000 random moves: the sound stays whole", !nan && pk > .05f); ok("  and the picture", !off); printf("     peak %.2f, pond_t %zu B\n", pk, sizeof(pond_t)); }
    for (i = 0; i < B_COUNT; i++) ui_btn(i, 0);
    for (i = 0; i < 27; i++) ui_key(i, 0);
    if (L.rec) press(B_REC);                                   /* (hands off: one left on OCT+ or SAVE makes EDIT mean something else) */
    sound_test();
    kept_test(); old_test(); calm_test(); late_test(); scene_test();
    /* another host's rate (Andamento: 48 kHz): a step's length in ms the same */
    swing_test();
    run_boot(48000); P.bpm = 60; run_block(32); ok("48 kHz: a 16th at 60 BPM is still 250 ms", out_step_ms() == 250u);
    run_boot(44100); P.bpm = 60; run_block(32); ok("  and at 44.1 kHz", out_step_ms() == 250u);
    puts(bad ? "FAILED" : "all passed"); return bad;
}
