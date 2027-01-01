/* SPDX-License-Identifier: GPL-3.0-only
 * The FM-1's panel and its screen. PRESETS swims across, ALGORITHM near and far (side by side on the panel), on every page; SELECT turns the pages, SAVE held the ponds; KNOB 1-4 set what the
 * screen shows. HOME held: the settings (menu.c). Only the main loop calls in here: it asks the audio through run_cmd. */
#include "out.h"
#include "ui.h"
#ifndef CP_POOL
#define CP_POOL
#endif
/* Tessera's nine inks, its own first, and its four sets, a colour a bird; all of them on black or on paper (P.day) */
enum { INK_BLUE, INK_YELLOW, INK_WHITE, INK_GREEN, INK_RED, INK_ORANGE, INK_PINK, INK_HOT, INK_LILAC, INK_MOSAIC, INK_SUNSET, INK_OCEAN, INK_NEON, NINK };
static const char *const INKN[NINK] = {"BLUE", "YELLOW", "WHITE", "GREEN", "RED", "ORANGE", "PINK", "HOT PINK", "LILAC", "MOSAIC", "SUNSET", "OCEAN", "NEON"};
static const uint8_t INK_AS[NINK] = {INK_BLUE, INK_YELLOW, INK_WHITE, INK_GREEN, INK_PINK, INK_YELLOW, INK_PINK, INK_PINK, INK_LILAC, INK_MOSAIC, INK_SUNSET, INK_OCEAN, INK_NEON};   /* on paper some are the same: the one that stands for it */
static float save_t;
static uint8_t save_on, save_used;                             /* SAVE held; something done with it */
#include "draw.c"
enum { PG_POND, PG_WAKE, PG_YUZU, PG_HARM, PG_SCL, PG_VOICE, PG_WATER, PG_OUT, PG_CLOCK, PG_SCENE, PG_ABOUT };
#define ON_KEYS ((page == PG_HARM || page == PG_SCL) && P.scale == SC_USER)      /* the keys are USER's notes */
uint8_t led_key[27], led_btn[B_COUNT];                         /* 0 off, 1 dim, 2 lit */
uint8_t host_on, host_wants, host_cpu;                         /* the host's: USB HOST running, asked for; the audio's load, % */
uint8_t ui_view;                                               /* the site's: UV_ in ui.h; the FM-1's is UV_PANEL */
float ui_prog; uint8_t ui_fail;
static int page, ln, ws, zs, os, vs, keys_at;                  /* the page; POND: LINE's knobs; the wake, yuzu, output and voice in hand; the keys' first column */
static float home_t, show_t, msg_t, boot_t, idle_t;
static uint8_t menu_, row_, home_on, about_back, rest_; static float hold_t, alone_;   /* the settings, their row; HOME held; ABOUT was opened from them */
static uint8_t about_n;                                 /* ABOUT: 0 the build and who made it, 1 the manual's code, 2 the mark */
static const char *msg;
static uint8_t octu_, help_; static float octu_t;         /* OCT+ held (help.c): the card, 0 the page's; how long */
static uint32_t hk_, hb_;                               /* the keys and buttons pressed while it was: letting them go is nothing either */
#define H_WAIT 0.4f
static uint8_t mv_was; static float mv_t[MV_COUNT];
static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

static int lim(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int turn(int v, int d, int n) { return ((v + d) % n + n) % n; }
static void say(const char *s) { msg = s; msg_t = 1.4f; }

/* ---- undo: whole ponds, the last eight changes; one knob's turn counts once ---- */
#define NUNDO 8
static pond_t undo[NUNDO] CP_POOL;
static uint32_t un_n, un_at, un_key, rd_n; static float un_t;
static uint8_t un_sc[NUNDO], un_ed[NUNDO];                     /* which scene that pond was (+ 1), and changed since */
static uint8_t sc_now, sc_ed, sc_und;                          /* the same of P; what UNDO on the SCENES page takes back, a keep or a clear: 1 undo, 2 redo */
static void change(uint32_t key)                               /* before a change; key 0 never joins the last one */
{
    if (key && key == un_key && un_t > 0) { un_t = 1.5f; return; }
    rd_n = 0; undo[un_at] = P; un_sc[un_at] = sc_now; un_ed[un_at] = sc_ed; sc_ed = 1; sc_und = 0; un_at = (un_at + 1u) % NUNDO; if (un_n < NUNDO) un_n++;
    un_key = key; un_t = 1.5f;
}
/* a step taken back changes places with what there was, so the ring holds both: un_n steps to undo behind un_at, rd_n to redo from it on, till something else changes */
static void swap_(void *a, void *b, unsigned long n) { unsigned char *x = a, *y = b; while (n--) { const unsigned char t = *x; *x++ = *y; *y++ = t; } }
static void un_swap(void) { swap_(&P, &undo[un_at], sizeof P); swap_(&sc_now, &un_sc[un_at], 1); swap_(&sc_ed, &un_ed[un_at], 1); }
static void do_undo(void)
{
    if (!un_n) { say("NO UNDO LEFT"); return; }
    if (L.rec) { say("RECORDING"); return; }
    un_at = (un_at + NUNDO - 1u) % NUNDO; un_n--; rd_n++; un_key = 0;
    un_swap(); say("UNDONE");
}
static void do_redo(void)
{
    if (!rd_n) { say("NOTHING TO REDO"); return; }
    if (L.rec) { say("RECORDING"); return; }
    un_swap(); un_at = (un_at + 1u) % NUNDO; un_n++; rd_n--; un_key = 0; say("REDONE");
}
#include "tap.c"
static float ui_t;                                             /* seconds, by the frames: the browser's clock; the FM-1 has its own */
#ifndef UI_MS
#define UI_MS() (uint32_t)(ui_t * 1000.f)
#endif
static void tap_tempo(void)                                    /* SAVE + REC. A run of taps is one step of undo */
{
    static char b[8]; int v, i = 3;
    if (run_ext()) { say("FOLLOWS A CLOCK"); return; }
    v = tap_(UI_MS());
    if (v) { change(0xC002u); P.bpm = (uint8_t)(v < 40 ? 40 : v > 220 ? 220 : v); }
    b[0] = 'T'; b[1] = 'A'; b[2] = 'P';
    if (v) { b[i++] = ' '; if (P.bpm > 99) b[i++] = (char)('0' + P.bpm / 100); b[i++] = (char)('0' + P.bpm / 10 % 10); b[i++] = (char)('0' + P.bpm % 10); }
    b[i] = 0; say(b);
}

/* ---- the ponds: whole set-ups to start from ---- */
typedef struct { uint8_t bpm, root, scale, stack, how, rate, twin, echo, time, fdbk, rvrb, tb, rb, ab, db, ty, ry, ay, dy; yuzu_t z[3]; } seed_t;
#define NPOND 5
static const char *const PONDN[NPOND] = {"ESTERO", "NIGHT SWIM", "LONG REEDS", "WINTER YUZU", "FLAT WATER"};
static const seed_t SEED[NPOND] = {
    {92, 2, 1, 0, H_CHORD, 3, TW_OFF, 45, 2, 45, 35, 30, 1, 22, 55, 35, 2, 0, 50, {{1, 4, 14, 0, 14, 12, 0, 96}, {1, 16, 6, 1, 0, 17, 1, 96}, {1, 13, 17, 0, 18, 12, 0, 80}}},
    {66, 9, 3, 1, H_SPILL, 3, TW_OFF, 55, 3, 55, 60, 18, 1, 50, 78, 45, 4, 5, 65, {{1, 6, 16, 0, 9, 12, 1, 70}, {0, 0, 0, 0, 0, 12, 0, 0}, {0, 0, 0, 0, 0, 12, 0, 0}}},
    {104, 4, 0, 0, H_LINE, 4, TW_DEEP, 40, 2, 50, 25, 42, 2, 0, 35, 30, 1, 0, 45, {{1, 11, 11, 1, 0, 9, 0, 96}, {0, 0, 0, 0, 0, 12, 0, 0}, {0, 0, 0, 0, 0, 12, 0, 0}}},
    {76, 7, 4, 3, H_CHORD, 2, TW_SIDE, 50, 2, 55, 50, 22, 0, 35, 65, 50, 4, 0, 55, {{1, 3, 5, 0, 7, 12, 0, 90}, {1, 10, 15, 0, 11, 12, 1, 80}, {1, 18, 9, 0, 5, 12, 0, 90}}},
    {92, 0, 2, 0, H_CHORD, 3, TW_OFF, 30, 2, 35, 20, 25, 1, 10, 50, 30, 2, 0, 50, {{0, 0, 0, 0, 0, 12, 0, 0}, {0, 0, 0, 0, 0, 12, 0, 0}, {0, 0, 0, 0, 0, 12, 0, 0}}}};
static void wake_init(wake_t *w, int n) { w->n = w->rec = (uint8_t)n; w->drift = 4; w->pull = 25; w->fade = 0; }
void ui_pond(int n)                                            /* a pond, its connections and ink as they were */
{
    const seed_t *s = &SEED[n % NPOND];
    int i;
    P.ver = 1; P.home = (uint8_t)(n % NPOND);
    P.bpm = s->bpm; P.swing = 0; P.root = s->root; P.scale = s->scale; P.stack = s->stack; P.lead = 1; P.how = s->how; P.rate = s->rate; P.twin = s->twin; P.dive = 0; P.order = OR_BIRDS; P.octs = 1; P.calm = 0;
    P.echo = s->echo; P.time = s->time; P.fdbk = s->fdbk; P.rvrb = s->rvrb;
    P.tone[0] = s->tb; P.ratio[0] = s->rb; P.atk[0] = s->ab; P.dec[0] = s->db; P.tone[1] = s->ty; P.ratio[1] = s->ry; P.atk[1] = s->ay; P.dec[1] = s->dy; P.snd[0] = P.snd[1] = SD_FM;
    for (i = 0; i < 4; i++) P.on[i] = 1;
    for (i = 0; i < NYZ; i++) if (i < 3) P.z[i] = s->z[i]; else { P.z[i].on = 0; P.z[i].by = 12; P.z[i].note = 14; P.z[i].vel = 96; P.z[i].key = P.z[i].goes = 0; }
    if (n % NPOND == NPOND - 1) for (i = 0; i < NWK; i++) wake_init(&P.w[i], 0);
    else {
        wake_init(&P.w[0], 32); wake_init(&P.w[1], 48); wake_init(&P.w[2], 16);
        P.w[0].drift = 5;
        for (i = 0; i < 32; i++) { P.w[0].xy[i][0] = (uint8_t)rd(10.f + 7.f * turn_sin((float)i / 32.f)); P.w[0].xy[i][1] = (uint8_t)rd(10.f + 7.f * turn_sin((float)i / 16.f)); }
        for (i = 0; i < 48; i++) { P.w[1].xy[i][0] = (uint8_t)(3 + i % 16); P.w[1].xy[i][1] = (uint8_t)rd((float)(4 + 6 * (i / 16)) + 2.f * fsin((float)i)); }
        for (i = 0; i < 16; i++) { P.w[2].xy[i][0] = i < 8 ? 5 : 14; P.w[2].xy[i][1] = (uint8_t)(6 + i * 5 % 12); }
    }
}
static uint32_t stir;
void ui_stir(uint32_t t) { stir = t; }
/* ---- what is kept (keep.c): the pond, its wakes and yuzu, the outputs, and the settings ---- */
/* what a fader sets (faders.c). FIXED: only add to the end */
enum { TO_OFF, TO_X, TO_Y, TO_VOICE, TO_ECHO = TO_VOICE + 8, TO_TIME, TO_FDBK, TO_RVRB, TO_DIVE, TO_RATE, TO_BPM, TO_VEL, TO_SWING = TO_VEL + 4, FD_TOP };   /* TO_VOICE: the birds' TONE, RATIO, ATTACK and DECAY, then yours */
static const uint8_t FD_0[16] = {TO_X, TO_Y, TO_VOICE, TO_VOICE + 2, TO_VOICE + 3, TO_VOICE + 4, TO_VOICE + 6, TO_VOICE + 7, TO_ECHO, TO_FDBK, TO_RVRB, TO_DIVE, TO_VEL, TO_VEL + 1, TO_VEL + 2, TO_VEL + 3};
static const char *fd_name(int to); static void fd_set(int to, int v);   /* ui.c's */
#include "host.c"
#include "faders.c"
void ui_cc(int from, int cc, int v) { fd_heard(from, cc, v); }   /* a CC in, for what is outside this unit */
static uint8_t fd_knob;                                        /* what a knob set last, for a fader to learn */
#define KP_LEN 1024u
#define KP_MAGIC 0x31524143u                                   /* "CAR1" */
#define KP_POOL CP_POOL
static void kp_say(const char *s);
#include "keep.c"
static const uint8_t OLO[O_COUNT] = {0, 1, 0, 0, 0}, OHI[O_COUNT] = {0, 16, CR_COUNT - 1, 6, 4};   /* an output's channels */
#define AT(f) (uint8_t)__builtin_offsetof(pond_t, f)
typedef char at_fits[__builtin_offsetof(pond_t, o) < 256u ? 1 : -1];   /* (a byte is all AT has: what KSET keeps comes before the outputs) */
static const struct { uint8_t at, lo, hi; } KSET[] = {         /* part 1, a byte each. FIXED: only add at the end */
    {AT(home), 0, NPOND - 1}, {AT(bpm), 40, 220}, {AT(root), 0, 11}, {AT(scale), 0, NSCALES - 1}, {AT(stack), 0, NSTACK - 1}, {AT(lead), 0, 1}, {AT(how), 0, H_COUNT - 1}, {AT(rate), 0, NRATE - 1},
    {AT(twin), 0, TW_COUNT - 1}, {AT(dive), 0, 100}, {AT(order), 0, OR_COUNT - 1}, {AT(octs), 1, 2}, {AT(on), 0, 1}, {AT(on) + 1, 0, 1}, {AT(on) + 2, 0, 1}, {AT(on) + 3, 0, 1},
    {AT(echo), 0, 100}, {AT(time), 0, NTIME - 1}, {AT(fdbk), 0, 100}, {AT(rvrb), 0, 100}, {AT(tone), 0, 100}, {AT(tone) + 1, 0, 100}, {AT(ratio), 0, NRATIO - 1}, {AT(ratio) + 1, 0, NRATIO - 1},
    {AT(atk), 0, 100}, {AT(atk) + 1, 0, 100}, {AT(dec), 0, 100}, {AT(dec) + 1, 0, 100}, {AT(ink), 0, NINK - 1}, {AT(day), 0, 1}, {AT(mclk), 0, 1}, {AT(cclk), 0, 4}, {AT(cin), 0, IN_COUNT - 1},
    {AT(snd), 0, SD_COUNT - 1}, {AT(snd) + 1, 0, SD_COUNT - 1}, {AT(swing), 0, 25}, {AT(calm), 0, NCALM - 1}};
#define KSET_0 36u                                             /* with none of what came after, the part is as long as it was before there was any */
enum { KP_SET = 1, KP_OUTS, KP_YUZU, KP_WAKE, KP_OWN, KP_PORTS, KP_FADERS };   /* PORTS: which device is at each of the four (pt_.id), then each voice's */
static void own_out(uint8_t *b), own_in(const uint8_t *b, uint32_t n);   /* setup.c */
static void kp_out(void)
{
    const uint8_t *p = (const uint8_t *)&P; uint32_t a, i, k;
    a = kp_part(KP_SET); for (i = 0; i < (P.calm ? sizeof KSET / sizeof *KSET : KSET_0); i++) kp_b(p[KSET[i].at]); kp_end(a);
    a = kp_part(KP_OUTS); for (i = 0; i < 4u; i++) { kp_b(P.o[i].out); kp_b(P.o[i].och); kp_b(P.o[i].len); kp_b(P.o[i].vel); } kp_end(a);
    a = kp_part(KP_YUZU); for (i = 0; i < NYZ; i++) { const yuzu_t *z = &P.z[i]; if (!z->on) continue; kp_b((int)i); kp_b(z->x); kp_b(z->y); kp_b(z->key); kp_b(z->note); kp_b(z->by); kp_b(z->goes); kp_b(z->vel); } kp_end(a);
    { uint8_t b[OWN_N]; own_out(b); a = kp_part(KP_OWN); for (i = 0; i < OWN_N; i++) kp_b(b[i]); kp_end(a); }
    a = kp_part(KP_PORTS); for (i = 0; i < HOST_PORTS; i++) kp_b(pt_.id[i]); for (i = 0; i < 4u; i++) kp_b(P.o[i].dev); kp_end(a);
    { uint8_t b[FD_KEPT]; fd_out(b); a = kp_part(KP_FADERS); for (i = 0; i < FD_KEPT; i++) kp_b(b[i]); kp_end(a); }
    for (i = 0; i < NWK; i++) {                                /* a part a wake: which, its knobs, where it went */
        const wake_t *w = &P.w[i]; if (!w->rec) continue;
        a = kp_part(KP_WAKE); kp_b((int)i); kp_b(w->n); kp_b(w->drift); kp_b(w->pull); kp_b(w->fade); for (k = 0; k < w->rec; k++) { kp_b(w->xy[k][0]); kp_b(w->xy[k][1]); } kp_end(a);
    }
}
static void kp_in(int tag, const uint8_t *d, uint32_t n)
{
    uint32_t i;
    if (tag == KP_SET) for (i = 0; i < n && i < sizeof KSET / sizeof *KSET; i++) ((uint8_t *)&P)[KSET[i].at] = (uint8_t)lim(d[i], KSET[i].lo, KSET[i].hi);
    if (tag == KP_OUTS) for (i = 0; i < 4u && n >= 4u; i++, n -= 4u, d += 4) {
        dest_t *o = &P.o[i]; o->out = (uint8_t)lim(d[0], 0, O_COUNT - 1); o->och = (uint8_t)lim(d[1], OLO[o->out], OHI[o->out]); o->len = (uint8_t)lim(d[2], 1, 64); o->vel = (uint8_t)lim(d[3], 4, 124); }
    if (tag == KP_OWN) own_in(d, n);
    if (tag == KP_PORTS && n >= HOST_PORTS + 4u) { for (i = 0; i < HOST_PORTS; i++) pt_.id[i] = d[i]; for (i = 0; i < 4u; i++) P.o[i].dev = d[HOST_PORTS + i] <= HOST_PORTS ? d[HOST_PORTS + i] : 0; }
    if (tag == KP_FADERS) fd_in(d, (int)n);
    if (tag == KP_YUZU) {
        for (i = 0; i < NYZ; i++) P.z[i].on = 0;
        for (; n >= 8u; n -= 8u, d += 8) { yuzu_t *z = &P.z[d[0] % NYZ]; z->on = 1; z->x = (uint8_t)lim(d[1], 0, DEG - 1); z->y = (uint8_t)lim(d[2], 0, DEG - 1); z->key = d[3] & 1; z->note = (uint8_t)lim(d[4], 0, 28); z->by = (uint8_t)lim(d[5], 1, 23); z->goes = d[6] & 1; z->vel = (uint8_t)lim(d[7], 4, 124); }
    }
    if (tag == KP_WAKE && n >= 7u) {
        wake_t *w = &P.w[d[0] % NWK]; w->n = (uint8_t)(lim(d[1], 8, WMAX) & ~7); w->drift = (uint8_t)lim(d[2], 0, 8); w->pull = (uint8_t)lim(d[3], 0, 100); w->fade = (uint8_t)lim(d[4], 0, 32);
        for (i = 0; i < WMAX && 7u + 2u * i <= n; i++) { w->xy[i][0] = (uint8_t)lim(d[5u + 2u * i], 0, DEG - 1); w->xy[i][1] = (uint8_t)lim(d[6u + 2u * i], 0, DEG - 1); } w->rec = (uint8_t)i;
    }
}
#include "scene.c"
static void kp_say(const char *s)                              /* a scene just kept says so in its own words */
{
    const int n = sc_said - 1; sc_said = 0;
    if (n >= 0 && s[0] == 'A') sc_say("KEPT ", n, " AT STOP"); else if (n >= 0 && s[0] == 'S') sc_say("SCENE ", n, " KEPT"); else say(s);
}
static uint32_t user_bits(void) { return (uint32_t)Own.user[0] | (uint32_t)Own.user[1] << 8; }
void ui_power(int l) { if (!l && ui_batt > 0) say("BATTERY LOW"); ui_batt = (int8_t)l; }   /* the host's: bars 0-3, 4 on USB, -1 not known */
void ui_boot(void)
{
    int i;
    ld_salt = stir;
    P.ink = INK_BLUE; P.day = 0; menu_ = row_ = home_on = about_back = 0; P.mclk = P.cclk = P.cin = 0; own_boot(); fd_boot(); fd_knob = 0; for (i = 0; i < HOST_PORTS; i++) pt_.id[i] = 0; alone_ = 0; rest_ = 0;
    for (i = 0; i < 4; i++) { P.o[i].out = O_FM1; P.o[i].och = 0; P.o[i].len = i < 3 ? 6 : 2; P.o[i].vel = i < 3 ? 84 : 96; P.o[i].dev = 0; }
    ui_pond(0); msg_t = 0; i = kp_open(); scale_user(user_bits());
    page = PG_POND; octu_ = help_ = 0; hk_ = hb_ = 0; ln = ws = zs = os = vs = 0; keys_at = 3; un_n = un_at = un_key = rd_n = 0; sc_open(); un_t = show_t = idle_t = 0; if (i) msg_t = 0;
    X_ = 7; Y_ = 9; dive_ = 0; tt = 0; rgn = 0; evr = evw; boot_t = 0.001f;
    for (i = 0; i < 9; i++) rg[i].on = 0;
    for (i = 0; i < NYZ; i++) zo[i] = zv[i] = 0;
    lo_ = lo_x = home_t = hdy_ = 0; hdf_ = 9.f; lag_ = cam_ = wx_ = 0; sw_[0].last = sw_[1].last = -1.f;
}

/* ---- the panel ---- */
static int page_at(void) { return page == PG_POND ? ln : page + 1; }       /* the eleven pages SELECT turns: POND, its LINE, WAKE .. SCENES */
static void page_to(int i) { ln = i == 1; page = i < 2 ? PG_POND : i - 1; }
static const char *ink_name(void) { const int i = P.day ? INK_AS[P.ink % NINK] : P.ink % NINK; return P.day && i == INK_WHITE ? "BLACK" : INKN[i]; }
static void ink_step(int d)                                    /* the next; by day, of those that differ there */
{
    int i = P.day ? INK_AS[P.ink % NINK] : P.ink % NINK;
    do i = turn(i, d, NINK); while (P.day && INK_AS[i] != i);
    P.ink = (uint8_t)i;
}
#include "help.c"
#include "menu.c"
static int h_show(void) { return octu_ && (help_ || octu_t >= H_WAIT); }
static int rested(void) { const int r = rest_; alone_ = 0; if (!r) return 0; rest_ = 0; ln = r == 2; page = (uint8_t)(r < 3 ? PG_POND : r - 2); return 1; }   /* IDLE had brought the pond up: a knob or a page's button only takes it away */
static void woke(void) { if (boot_t > 0) ld_salt = stir; idle_t = alone_ = 0; boot_t = 0; if (page == PG_ABOUT) page = PG_POND; }
static int shift_c(void) { return lim(keys_at, 0, DEG - 16); }
static void drop_yuzu(void)                                    /* LFO: the one here comes out of the water, else a new one goes in */
{
    int i, x = rd(L.x), y = rd(L.y);
    for (i = 0; i < NYZ; i++) if (P.z[i].on) {
        int zx = L.zx[i] < 0 ? P.z[i].x : rd(L.zx[i]);
        if (zx - x <= 1 && x - zx <= 1 && P.z[i].y - y <= 1 && y - P.z[i].y <= 1) { change(0); P.z[i].on = 0; say("TAKEN OUT"); return; }
    }
    for (i = 0; i < NYZ; i++) if (!P.z[i].on) {
        change(0);
        P.z[i].x = (uint8_t)x; P.z[i].y = (uint8_t)y; P.z[i].note = (uint8_t)lim(7 + y * 2 / 3, 0, 28); P.z[i].key = 0; P.z[i].goes = 0; P.z[i].by = 17; P.z[i].vel = 96;
        L.zx[i] = -1; P.z[i].on = 1; zs = i; zhit[i] = 12; say("YUZU"); return;
    }
    say("SIX AT MOST");
}
static void do_key(int k, int down)
{
    int i;
    if (k < 0 || k > 26) return;
    if (down) { (void)rested(); woke(); }
    if (down && octu_) { help_ = (uint8_t)key_card(k); hk_ |= 1u << k; return; }
    if (!down && hk_ >> k & 1u) { hk_ &= ~(1u << k); return; }
    if (page == PG_SCENE && !menu_) for (i = 0; i < 16; i++) if (WK[i] == k) {      /* the first eight white keys: the scenes */
        if (!down) return;
        if (i < SC_N) { if (save_on) { save_used = 1; sc_keep(i); } else sc_go(i); }
        return;
    }
    if (ON_KEYS) {                                             /* your own scale: a key puts its note in, or takes it out */
        const int b = (k + 5 + 12 - P.root) % 12;
        if (!down) return;
        if (!b) { say("THE ROOT STAYS"); return; }
        Own.user[b >> 3] ^= (uint8_t)(1 << (b & 7)); scale_user(user_bits()); say(user_bits() >> b & 1u ? "IN" : "OUT"); return;
    }
    for (i = 0; i < 16; i++) if (WK[i] == k) { if (down) run_cmd(C_TO | (uint32_t)(shift_c() + i) << 6 | 63u); return; }
    for (i = 0; i < 11 && BK[i] != k; i++) {}
    if (i < 4) {                                               /* tapped, a move stays on; held, it goes with your finger */
        if (down) { mv_was = (uint8_t)((mv_was & ~(1 << i)) | mv[i] << i); mv[i] = 1; mv_t[i] = 0; }
        else if (mv_t[i] > 0.35f || (mv_was >> i & 1)) mv[i] = 0;
        return;
    }
    if (!down) return;
    if (i < 8) { change(0); P.on[i - 4] ^= 1; return; }
    if (L.rec) { say("RECORDING"); return; }
    ws = i - 8;
    if (!P.w[ws].rec) { say("REC FILLS IT"); return; }
    if (!playing) run_cmd(C_PLAY);
    run_cmd(C_WAKE | (uint32_t)ws);
}
static void do_btn(int b, int down)
{
    int i;
    if (b < 0 || b >= B_COUNT) return;
    if (down && rested() && b != B_PLAY && b != B_SAVE) return;
    if (b == B_OCTU && !save_on) {                             /* the keys' step when it is let go, unless it was held for help */
        if (down) { woke(); octu_ = 1; help_ = 0; octu_t = 0; }
        else if (octu_) { if (h_show()) {} else if (menu_) row_set(0); else keys_at = lim(shift_c() + 1, 0, DEG - 16); octu_ = 0; }
        return;
    }
    if (down && octu_) { help_ = (uint8_t)(10 + b); hb_ |= 1u << b; return; }
    if (!down && hb_ >> b & 1u) { hb_ &= ~(1u << b); return; }
    if (b == B_SAVE) {
        save_on = (uint8_t)down;
        if (down) { woke(); save_used = 0; save_t = 0; } else if (!save_used && save_t < 0.6f) { if (L.rec) say("RECORDING"); else kp_tap(playing); }   /* tapped: kept */
        return;
    }
    if (b == B_HOME && !save_on) {                             /* let go, the pond or its LINE; held, the settings, or out of them (move) */
        if (down) { home_on = 1; hold_t = 0; return; }
        if (!home_on) return;
        home_on = 0; down = 1;
        if (menu_) { menu_ = 0; ln = 0; page = PG_POND; show_t = 0; return; }
    }
    if (!down) return;
    if (menu_ && !save_on && b != B_PLAY) { if (b == B_OCTD) { su_back(); return; } menu_ = 0; }   /* (a page's button goes to its page) */
    if (page == PG_ABOUT && about_back && b == B_OCTD && !save_on) { page = PG_POND; menu_ = 1; about_back = 0; return; }
    i = page == PG_POND && boot_t <= 0 && idle_t <= 60.f;      /* the pond is up already */
    if (save_on) {
        save_used = 1;
        if (b == B_OCTD) { if (page == PG_SCENE && !menu_ && sc_und == 1) sc_undo(1); else do_undo(); return; }
        if (b == B_FX) { if (page == PG_SCENE && !menu_ && sc_und == 2) sc_undo(2); else do_redo(); return; }
        if (b == B_REC) { tap_tempo(); return; }
        if (b == B_HOME) { menu_ = 0; about_(0); return; }
        if (b == B_GLO) { change(0xC001u); P.day ^= 1; say(P.day ? "DAY" : "NIGHT"); return; }
        if (b == B_OCTU) { change(0xC000u); ink_step(1); say(ink_name()); return; }
    }
    woke();
    switch (b) {
    case B_HOME: ln = i && !ln; show_t = 0; page = PG_POND; break;
    case B_SEQ: if (page == PG_WAKE) ws = (ws + 1) % NWK; page = PG_WAKE; break;
    case B_ARP: if (page == PG_YUZU) { int i; for (i = 0; i < NYZ; i++) { zs = (zs + 1) % NYZ; if (P.z[zs].on) break; } } page = PG_YUZU; break;
    case B_LFO: drop_yuzu(); break;
    case B_SEL: page = page == PG_HARM ? PG_SCL : PG_HARM; break;
    case B_EDIT: if (page == PG_VOICE) vs = (vs + 1) % 3; page = PG_VOICE; break;      /* the birds', yours, and what kind each is */
    case B_FX: page = PG_WATER; break;
    case B_ENV: if (page == PG_OUT) os = (os + 1) & 3; page = PG_OUT; break;
    case B_GLO: page = page == PG_CLOCK ? PG_SCENE : PG_CLOCK; break;
    case B_REC:
        if (!L.rec) { change(0); if (!playing) run_cmd(C_PLAY); }
        run_cmd(C_REC | (uint32_t)ws); say(L.rec ? "LOOPING" : "SWIM"); break;
    case B_PLAY: if (L.rec) run_cmd(C_REC | (uint32_t)ws); run_cmd(C_PLAY); break;
    case B_OCTD: keys_at = lim(shift_c() - 1, 0, DEG - 16); break;
    case B_OCTU: keys_at = lim(shift_c() + 1, 0, DEG - 16); break;
    default: break;
    }
}
static uint8_t add(uint8_t v, int d, int lo, int hi) { return (uint8_t)lim(v + d * (hi - lo > 24 ? ui_spin : 1), lo, hi); }   /* (a fast turn goes further where there is far to go) */
/* the scales' names: a box's, and in full for the header; and the order the knob has them in */
static const char *const SCN[NSCALES] = {"MIN", "DOR", "MAJ", "MIN5", "HIRA", "PHRY", "LYD", "WHOL", "CHR", "MIX", "MAJ5", "HARM", "LOC", "MEL", "BLUE", "H-W", "W-H", "IN", "YO", "IWAT", "KUMO", "RYUK", "MINY", "USER"};
static const char *const SCALEN[NSCALES] = {"NATURAL MINOR", "DORIAN", "MAJOR", "MINOR PENTA.", "HIRAJOSHI", "PHRYGIAN", "LYDIAN", "WHOLE TONE", "CHROMATIC", "MIXOLYDIAN", "MAJOR PENTA.", "HARMONIC MINOR",
    "LOCRIAN", "MELODIC MINOR", "BLUES", "HALF-WHOLE DIM.", "WHOLE-HALF DIM.", "MIYAKO-BUSHI", "YO", "IWATO", "KUMOI", "RYUKYU", "MIN'YO", "YOUR OWN: KEYS"};
static const uint8_t ORDER[NSCALES] = {2, 0, 1, 9, 5, 6, 12, 11, 13, 10, 3, 14, 7, 15, 16, 8, 17, 18, 4, 19, 20, 21, 22, SC_USER};      /* scl.h's, by groups */
#include "scl.h"                                              /* the SCALE page */
static int scale_at(void) { int i = 0; while (i < NSCALES - 1 && ORDER[i] != P.scale % NSCALES) i++; return i; }
static void say_to(const dest_t *o) { static char b[16]; if (!host_on) return; hw_put(hw_put(b, "TO ", 2), "", 0); b[2] = ' '; hw_put(b + 3, o->dev ? host_to(o->dev) : "ALL DEVICES", 12); say(b); }
static void out_turn(dest_t *o, int s)                         /* one step: MIDI is all of the devices, then each one there by its name */
{
    int i = o->out == O_MIDI ? host_step(o->dev, s) : -1;
    if (i >= 0) { o->dev = (uint8_t)i; say_to(o); return; }
    i = lim(o->out + s, 0, O_COUNT - 1); if (i == o->out) return;
    o->dev = (uint8_t)(i == O_MIDI && s < 0 ? host_end() : 0); o->och = i == O_MIDI ? (uint8_t)(os + 1) : OLO[i]; o->out = (uint8_t)i;
    if (i >= O_CROW && !crow_here) say("NO CROW YET");
    if (i == O_MIDI) say_to(o);
}
/* the faders (faders.c): what each number sets */
static const char *fd_name(int to)
{
    static const char *const N[FD_TOP] = {"OFF", "SWIM ACROSS", "SWIM HIGHER", "BIRDS TONE", "BIRDS RATIO", "BIRDS ATK", "BIRDS DEC", "YOUR TONE", "YOUR RATIO", "YOUR ATTACK", "YOUR DECAY", "ECHO", "ECHO TIME", "FEEDBACK", "REVERB", "DIVE", "RATE", "BPM", "BIRD 1 VEL", "BIRD 2 VEL", "BIRD 3 VEL", "YOUR VEL", "SWING"};
    return N[to >= 0 && to < FD_TOP ? to : 0];
}
static void fd_set(int to, int v)
{
    const int pc = (v * 100 + 63) / 127, q = to - TO_VOICE;
    if (to == TO_X || to == TO_Y) { const uint32_t at = (uint32_t)((v * (DEG - 1) + 63) / 127); run_cmd(to == TO_X ? C_TO | at << 6 | 63u : C_TO | 63u << 6 | at); woke(); return; }
    change(0xE000u);                                           /* (all the faders are one step of undo) */
    if (q >= 0 && q < 8) { const int w = q >> 2; switch (q & 3) { case 0: P.tone[w] = (uint8_t)pc; break; case 1: P.ratio[w] = (uint8_t)(v * NRATIO / 128); break; case 2: P.atk[w] = (uint8_t)pc; break; default: P.dec[w] = (uint8_t)pc; break; } return; }
    if (to >= TO_VEL && to < TO_SWING) { P.o[(to - TO_VEL) & 3].vel = (uint8_t)lim(v, 4, 124); return; }
    switch (to) {
    case TO_ECHO: P.echo = (uint8_t)pc; break;
    case TO_TIME: P.time = (uint8_t)(v * NTIME / 128); break;
    case TO_FDBK: P.fdbk = (uint8_t)pc; break;
    case TO_RVRB: P.rvrb = (uint8_t)pc; break;
    case TO_DIVE: P.dive = (uint8_t)pc; break;
    case TO_RATE: P.rate = (uint8_t)(v * NRATE / 128); break;
    case TO_BPM: P.bpm = (uint8_t)(40 + (v * 180 + 63) / 127); break;
    case TO_SWING: P.swing = (uint8_t)(v * 26 / 128); break;
    default: break;
    }
}
static int fd_of(int k)                                        /* a knob of this page, as one of those; 0 none */
{
    static const uint8_t PO[4] = {0, TO_RATE, 0, TO_DIVE}, WA[4] = {TO_ECHO, TO_TIME, TO_FDBK, TO_RVRB};
    if (page == PG_POND && !ln) return PO[k];
    if (page == PG_VOICE && vs < 2) return TO_VOICE + 4 * vs + k;
    if (page == PG_WATER) return WA[k];
    if (page == PG_OUT && k == 3) return TO_VEL + os;
    return page != PG_CLOCK ? 0 : !k ? TO_BPM : k == 1 ? TO_SWING : 0;
}
static void knob(int k, int d)
{
    static const uint8_t FADES[] = {0, 2, 4, 8, 16, 32};
    wake_t *w = &P.w[ws]; yuzu_t *z = &P.z[zs]; dest_t *o = &P.o[os];
    int i;
    if (page == PG_ABOUT) return;
    if (page == PG_YUZU && !z->on) { say("LFO DROPS ONE"); return; }
    if (page == PG_WAKE && L.rec) return;
    if (page == PG_CLOCK && k > 1) return;
    if (page == PG_SCENE) { if (!k) { sc_when = (uint8_t)lim(sc_when + d, 0, 3); sc_seal(); } if (k == 3) sc_clear(d); return; }
    if (page == PG_SCL) {
        if (k > 1) return;
        change(0x100u + PG_HARM * 64u + 1u);                   /* (HARM's KNOB 2: the same setting) */
        P.scale = ORDER[k ? turn(scale_at(), d, NSCALES) : sl_next(scale_at(), d)]; return;
    }
    change(0x100u + (uint32_t)page * 64u + (uint32_t)(page == PG_WAKE ? ws : page == PG_YUZU ? zs : page == PG_OUT ? os : page == PG_VOICE ? vs : page == PG_POND ? ln : 0) * 4u + (uint32_t)k);
    if (page == PG_POND && ln) {                               /* HOME again: LINE */
        if (k == 0) P.order = (uint8_t)turn(P.order, d, OR_COUNT); else if (k == 1) P.octs = add(P.octs, d, 1, 2); else { if (k == 3) P.calm = add(P.calm, d, 0, NCALM - 1); return; }   /* (CALM is for every PLAY) */
        if (P.how != H_LINE || mv[MV_SPILL]) say("FOR PLAY: LINE");
        return;
    }
    if (page == PG_VOICE && vs == 2) { if (k < 2) P.snd[k] = (uint8_t)turn(P.snd[k], d, SD_COUNT); return; }
    switch (page * 4 + k) {
    case PG_POND * 4: P.how = (uint8_t)turn(P.how, d, H_COUNT); break;
    case PG_POND * 4 + 1: P.rate = add(P.rate, d, 0, NRATE - 1); break;
    case PG_POND * 4 + 2: P.twin = (uint8_t)turn(P.twin, d, TW_COUNT); break;
    case PG_POND * 4 + 3: P.dive = add(P.dive, 4 * d, 0, 100); break;
    case PG_WAKE * 4: if (w->rec) w->n = add(w->n, 8 * d, 8, WMAX); break;
    case PG_WAKE * 4 + 1: w->drift = add(w->drift, d, 0, 8); break;
    case PG_WAKE * 4 + 2: w->pull = add(w->pull, 5 * d, 0, 100); break;
    case PG_WAKE * 4 + 3: for (i = 0; i < 5 && FADES[i] < w->fade; i++) {} w->fade = FADES[lim(i + d, 0, 5)]; break;
    case PG_YUZU * 4: z->key = d > 0; break;
    case PG_YUZU * 4 + 1: if (z->key) z->by = add(z->by, d, 1, 23); else z->note = add(z->note, d, 0, 28); break;
    case PG_YUZU * 4 + 2: if (z->goes && d < 0 && L.zx[zs] >= 0) z->x = (uint8_t)rd(L.zx[zs]); z->goes = d > 0; break;
    case PG_YUZU * 4 + 3: z->vel = add(z->vel, 4 * d, 4, 124); break;
    case PG_HARM * 4: P.root = (uint8_t)turn(P.root, d, 12); break;
    case PG_HARM * 4 + 1: P.scale = ORDER[turn(scale_at(), d, NSCALES)]; say(SCALEN[P.scale % NSCALES]); break;
    case PG_HARM * 4 + 2: P.stack = (uint8_t)turn(P.stack, d, NSTACK); break;
    case PG_HARM * 4 + 3: P.lead = d > 0; break;
    case PG_VOICE * 4: P.tone[vs] = add(P.tone[vs], 4 * d, 0, 100); break;
    case PG_VOICE * 4 + 1: P.ratio[vs] = add(P.ratio[vs], d, 0, NRATIO - 1); break;
    case PG_VOICE * 4 + 2: P.atk[vs] = add(P.atk[vs], 4 * d, 0, 100); break;
    case PG_VOICE * 4 + 3: P.dec[vs] = add(P.dec[vs], 4 * d, 0, 100); break;
    case PG_WATER * 4: P.echo = add(P.echo, 4 * d, 0, 100); break;
    case PG_WATER * 4 + 1: P.time = add(P.time, d, 0, NTIME - 1); break;
    case PG_WATER * 4 + 2: P.fdbk = add(P.fdbk, 4 * d, 0, 100); break;
    case PG_WATER * 4 + 3: P.rvrb = add(P.rvrb, 4 * d, 0, 100); break;
    case PG_OUT * 4: for (i = d < 0 ? -d : d; i-- > 0;) out_turn(o, d > 0 ? 1 : -1); break;
    case PG_OUT * 4 + 1: o->och = add(o->och, d, OLO[o->out % O_COUNT], OHI[o->out % O_COUNT]); break;
    case PG_OUT * 4 + 2: o->len = add(o->len, d, 1, 64); break;
    case PG_OUT * 4 + 3: o->vel = add(o->vel, 4 * d, 4, 124); break;
    case PG_CLOCK * 4: P.bpm = add(P.bpm, d, 40, 220); break;
    case PG_CLOCK * 4 + 1: P.swing = add(P.swing, d, 0, 25); break;
    default: break;
    }
}
static void do_enc(int e, int d)
{
    int i;
    if (!d) return;
    if (rested()) return;
    if (octu_) { if (e >= 0 && e < K_COUNT) help_ = (uint8_t)(1 + e); return; }
    if (menu_) { menu_enc(e, d); return; }
    if (page == PG_ABOUT && about_n == 3 && e == K_2) { host_turn(d > 0 ? 1 : -1); return; }
    if (page == PG_ABOUT && e == K_1) { about_n = about_to(about_n, d); return; }   /* right: the manual's code, then the mark; left: back */
    woke();
    d = lim(d, -21, 21);
    if (e == K_SELECT && !save_on) { page_to(lim(page_at() + d, 0, H_PAGES - 1)); return; }   /* the pages, in order */
    if (e == K_PRESETS || e == K_ALGO) fd_knob = e == K_ALGO ? TO_Y : TO_X;
    if (e == K_PRESETS) { run_cmd(C_NUDGE | (uint32_t)(d + 32) << 6 | 32u); return; }
    if (e == K_ALGO) { run_cmd(C_NUDGE | 32u << 6 | (uint32_t)(d + 32)); return; }
    if (e == K_SELECT) {                                       /* SAVE held: another pond */
        save_used = 1;
        if (L.rec) { say("RECORDING"); return; }
        change(0x9000u); sc_now = 0; ui_pond(turn(P.home, d, NPOND)); for (i = 0; i < NYZ; i++) L.zx[i] = -1;
        say(PONDN[P.home]); return;
    }
    if (e < K_1 || e > K_4) return;
    for (i = 0; i < 4; i++) knob_t[i] = 0;
    knob_t[e - K_1] = 1.4f; show_t = 2.2f;
    if ((i = fd_of(e - K_1)) != 0) fd_knob = (uint8_t)i;
    knob(e - K_1, d);
}
#define HANDS(x) do { ui_hands++; sc_sync(); x; ui_hands--; } while (0)
void ui_key(int k, int down) { HANDS(do_key(k, down)); }
void ui_btn(int b, int down) { HANDS(do_btn(b, down)); }
void ui_enc(int e, int d) { HANDS(do_enc(e, d)); }

/* ---- the screen ---- */
#define RGB565(h) (uint16_t)(((h) >> 19 & 31) << 11 | ((h) >> 10 & 63) << 5 | ((h) >> 3 & 31))
/* Every colour is one of Tessera's (tools/gen_ui_palettes.py: MONO_INK, MOSAIC, LIGHT_INKS), or a shade of one over its
 * ground: the dim 84 % as Tessera's MID, MOSAIC's two thirds as Rinse's (Theo, 2026-12-25). tests/test.c checks it */
static uint32_t shade(uint32_t c, uint32_t g, uint32_t pct)
{
    uint32_t o = 0; int k;
    for (k = 0; k < 24; k += 8) o |= (((c >> k & 255u) * pct + (g >> k & 255u) * (100u - pct) + 50u) / 100u) << k;
    return o;
}
uint32_t ui_rgb(int i)                                         /* 0xRRGGBB of an fb byte */
{
    static const uint32_t C[2][NINK] = {{0x88C0FF, 0xFFD020, 0xF0F0F0, 0x60FF80, 0xFF7064, 0xFF9028, 0xFFB0D8, 0xFF58B0, 0xC096FF, 0xFFD020, 0xFF9028, 0x88C0FF, 0x00E6FF},
                                        {0x1E328C, 0x643C08, 0x000000, 0x105422, 0x8C102E, 0x643C08, 0x8C102E, 0x8C102E, 0x642882, 0x643C08, 0x643C08, 0x1E328C, 0x005054}};
    static const uint32_t MOS[2][NINK - INK_MOSAIC][3] = {{{0xFF58B0, 0x60FF80, 0x88C0FF}, {0xFF58B0, 0xFFD020, 0xC096FF}, {0xC096FF, 0x60FF80, 0x40E0D0}, {0xFF5AE6, 0xB4FF00, 0xFF8C00}},   /* the birds */
                                                          {{0x8C102E, 0x105422, 0x1E328C}, {0x8C102E, 0x222222, 0x642882}, {0x642882, 0x105422, 0x005054}, {0x642882, 0x105422, 0x643C08}}};
    const uint32_t k = P.ink % NINK, day = P.day & 1u, c = C[day][k], g = day ? 0xECE8DCu : 0u;
    i &= 7;
    if (!i) return g;
    if (k >= INK_MOSAIC && i > 1) return i == 7 ? day ? 0x222222u : 0xF0F0F0u : i > 3 ? MOS[day][k - INK_MOSAIC][i - 4] : i == 2 ? shade(c, g, day ? 70 : 67) : shade(MOS[day][k - INK_MOSAIC][2], g, day ? 35 : 40);
    return i == 2 ? shade(c, g, day ? 70 : 84) : i == 3 ? shade(c, g, day ? 35 : 42) : c;
}
uint16_t ui_pal(int i) { uint32_t c = ui_rgb(i); return RGB565(c); }   /* RGB565 */
static char nb[8];
static const char *num(int v)
{
    int i = 7, neg = v < 0;
    nb[7] = 0; if (neg) v = -v;
    do { nb[--i] = (char)('0' + v % 10); v /= 10; } while (v);
    if (neg) nb[--i] = '-';
    return nb + i;
}
static const char *plus(int v) { const char *s = num(v); char *p; if (v <= 0) return s; p = nb + (s - nb) - 1; *p = '+'; return p; }
static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *notename(int m)
{
    char *p = nb; const char *s = NN[m % 12];
    while (*s) *p++ = *s++;
    *p++ = (char)('0' + m / 12 - 1); *p = 0;
    return nb;
}
static const char *len_name(int n)                             /* 16ths: "2BAR", "1.5", "1/2" */
{
    if (n == 8) return "1/2";
    nb[0] = (char)('0' + n / 16);
    if (n % 16) { nb[1] = '.'; nb[2] = '5'; nb[3] = 0; } else { nb[1] = 'B'; nb[2] = 'A'; nb[3] = 'R'; nb[4] = 0; }
    return nb;
}
static void head(const char *t, const char *right)             /* the name, and which of the eleven pages */
{
    int k;
    fill(0, 0, 120, 9, 0);
    if (msg_t > 0) inv(msg, 1, 1, 1);
    else { text(t, 1, 1, 1); { const char *n = num(page_at() + 1); k = 6 + tw(t); text(n, k, 1, 2); k += tw(n) + 1; } text("/11", k, 1, 2); }
    if (!right) {
        right = num(P.bpm);
        if (playing) for (k = 0; k < 4; k++) fill(95 + k, 1 + k, 1, 7 - 2 * k, 1); else { fill(95, 2, 2, 5, 2); fill(98, 2, 2, 5, 2); }
    }
    text(right, 119 - tw(right), 1, 2); fill(0, 9, 120, 1, 1);
}
static void dials(void)
{
    static const char *const HOW[H_COUNT] = {"CHORD", "SPILL", "LINE", "ROAM"}, *const RATE[NRATE] = {"1/2", "1/4", "1/8.", "1/8", "1/16"}, *const TW[TW_COUNT] = {"OFF", "SIDE", "DEEP", "LATE"};
    static const char *const STN[NSTACK] = {"3RDS", "4THS", "5THS", "WIDE", "2NDS"};
    static const char *const RTN[NRATIO] = {"1/2", "1", "2", "3", "3.5"}, *const TMN[NTIME] = {"1/16", "1/8", "1/8.", "1/4"};
    static const char *const SDN[SD_COUNT] = {"FM", "FLUTE", "REED", "PLUCK"};
    static const char *const ON[O_COUNT] = {"FM-1", "MIDI", "CROW", "JF", "W/"}, *const CR[CR_COUNT] = {"1/2", "3/4", "1/2E", "3/4E", "TR1", "TR2", "TR3", "TR4"};
    static const char *const ORD[OR_COUNT] = {"BIRDS", "UP", "DOWN", "U+D", "RAND"}, *const CLM[NCALM] = {"OFF", "1BAR", "2BAR", "4BAR", "8BAR"};
    const wake_t *w = &P.w[ws]; const yuzu_t *z = &P.z[zs]; const dest_t *o = &P.o[os];
    fill(0, 10, 120, 37, 0);
    switch (page) {
    case PG_POND:
        if (ln) { list(0, "ORDR", ORD[P.order % OR_COUNT]); list(1, "OCTS", num(P.octs)); list(3, "CALM", CLM[P.calm % NCALM]); break; }
        list(0, "PLAY", HOW[P.how % H_COUNT]); dial(1, "RATE", RATE[P.rate % NRATE], P.rate * 250); list(2, "TWIN", TW[P.twin % TW_COUNT]); dial(3, "DIVE", num(P.dive), P.dive * 10); break;
    case PG_WAKE:
        if (!w->rec) { text("AN EMPTY WAKE", 3, 16, 1); text("REC, THEN SWIM", 3, 27, 2); break; }
        list(0, "LEN", len_name(L.rec ? 8 : w->n)); dial(1, "DRFT", plus(w->drift - 4), w->drift * 125); dial(2, "PULL", num(w->pull), w->pull * 10);
        dial(3, "FADE", w->fade ? num(w->fade) : "OFF", w->fade * 1000 / 32); break;
    case PG_YUZU:
        if (!z->on) { text("NO YUZU HERE", 3, 16, 1); text("LFO DROPS ONE", 3, 27, 2); break; }
        list(0, "DOES", z->key ? "KEY" : "BELL");
        if (z->key) dial(1, "BY", plus(z->by - 12), (z->by - 1) * 1000 / 22); else dial(1, "NOTE", notename(note_midi(z->note + notes_n())), z->note * 1000 / 28);
        list(2, "GOES", z->goes ? "DRIFT" : "MOOR"); dial(3, "VEL", num(z->vel), z->vel * 8); break;
    case PG_HARM: list(0, "ROOT", NN[(P.root + L.key) % 12]); list(1, "SCL", SCN[P.scale % NSCALES]); list(2, "STCK", STN[P.stack % NSTACK]); list(3, "LEAD", P.lead ? "ON" : "OFF"); break;
    case PG_VOICE:
        if (vs == 2) { list(0, "BIRD", SDN[P.snd[0] % SD_COUNT]); list(1, "YOU", SDN[P.snd[1] % SD_COUNT]); break; }
        dial(0, "TONE", num(P.tone[vs]), P.tone[vs] * 10); list(1, "RTIO", RTN[P.ratio[vs] % NRATIO]); dial(2, "ATK", num(P.atk[vs]), P.atk[vs] * 10); dial(3, "DEC", num(P.dec[vs]), P.dec[vs] * 10); break;
    case PG_WATER: dial(0, "ECHO", num(P.echo), P.echo * 10); list(1, "TIME", TMN[P.time % NTIME]); dial(2, "FDBK", num(P.fdbk), P.fdbk * 10); dial(3, "RVRB", num(P.rvrb), P.rvrb * 10); break;
    case PG_OUT:
        list(0, "OUT", o->out == O_MIDI && o->dev ? host_to4(o->dev) : ON[o->out % O_COUNT]);
        if (o->out == O_CROW) list(1, "OUTS", CR[o->och % CR_COUNT]); else if (o->out != O_FM1) list(1, o->out == O_MIDI ? "CH" : "VOIC", o->och ? num(o->och) : "ANY");
        if (o->out == O_MIDI || o->out == O_JF || (o->out == O_CROW && (o->och == CR_12E || o->och == CR_34E))) dial(2, "LEN", num(o->len), (o->len - 1) * 1000 / 63);
        dial(3, "VEL", num(o->vel), o->vel * 8); break;
    case PG_SCENE: list(0, "WHEN", num(1 << (sc_when & 3))); text("BARS", 34, 25, 2); list(3, "CLR", sc_now ? num(sc_now) : "-"); break;
    case PG_CLOCK: dial(0, "BPM", num(P.bpm), (P.bpm - 40) * 1000 / 180); dial(1, "SWNG", num(50 + P.swing), P.swing * 40); text("CLOCKS:", 64, 16, 2); text("HOLD HOME", 64, 27, 2); break;
    default: break;
    }
    row_draw();
    if (page == PG_HARM || page == PG_OUT || page == PG_SCENE) dash(50);           /* (else the shore's line is there) */
}
static void harm_pic(void)                                     /* each bird over its reed, naming the note it is on */
{
    int i, q, x, y;
    bot_ = 90; top_ = 62; reeds(107);
    for (i = 0; i < 3; i++) if (P.on[i]) {
        x = lim((int)sx((float)reed_of(i)), 8, 96); y = 62 + (2 - i) * 10;
        for (q = y + 7; q < 92; q += 2) px(x, q, 3);
        spr(hop_[i] > 0 ? S_HOP : S_BIRD, x - 2, y - (hop_[i] > 0 ? 2 : 0), 0, vi(i));
        text(notename(L.midi[i]), x + 6, y - 1, vi(i));
    }
}
static void sc_view(void)                                      /* the eight: its key and scale. Filled: the one you are on, a dot once you have changed it; its frame blinks: on its way */
{
    int i;
    for (i = 0; i < SC_N; i++) {
        const int x = 1 + (i & 3) * 30, y = 53 + (i >> 2) * 28, on = sc_now == i + 1, n = (int)sc_len(i), c = on ? 0 : 1; const uint8_t *r = sc_im + sc_at(i);
        if (on) fill(x, y, 28, 26, 1); else if (n && !(sc_ask == i + 1 && ((int)(tt * 6.f) & 1))) frame(x, y, 28, 26, 2);
        text(num(i + 1), x + 3, y + 3, n || on ? c : 3);
        if (!n) continue;
        text(NN[r[1] % 12], x + 14, y + 3, c); text(SCN[r[2] % NSCALES], x + 3, y + 15, on ? 0 : 2);
        if (on && sc_ed) fill(x + 24, y + 1, 3, 3, 0);
    }
}
static void out_pic(void)                                      /* the three on its back, each to where it plays */
{
    static const char *const ON[O_COUNT] = {"FM-1", "MIDI", "CROW", "JF", "W/"};
    static const uint8_t LX[3] = {4, 41, 78};
    int i, k;
    spr(S_STAND, 30, 68, 0, 0); fill(0, 108, 120, 1, 1);
    for (i = 0; i < 3; i++) {
        const char *n = P.o[i].out == O_MIDI && P.o[i].dev ? host_to4(P.o[i].dev) : ON[P.o[i].out % O_COUNT];
        int x = 39 + i * 8, y = 70 - (hop_[i] > 0 ? 3 : 0), on = os == i, x0 = LX[i] + 5;
        if (P.on[i]) spr(hop_[i] > 0 ? S_HOP : S_BIRD, x, y + (i == 0), 0, vi(i));
        if (on) inv(n, LX[i], 53, vi(i)); else text(n, LX[i], 53, P.ink >= INK_MOSAIC ? vi(i) : 2);
        for (k = 0; k <= 12; k += 2) px(x0 + (x + 1 - x0) * k / 12, 62 + (y - 3 - 62) * k / 12, on ? 1 : 2);
    }
    { const char *n = P.o[V_YOU].out == O_MIDI && P.o[V_YOU].dev ? host_to4(P.o[V_YOU].dev) : ON[P.o[V_YOU].out % O_COUNT]; if (os == 3) inv(n, 94, 88, 1); else text(n, 94, 88, 2); }
    for (k = 0; k < 4; k++) px(89 + k, 82 + k, 2);
}
static void panel(void)
{
    static const char *const WN[NWK] = {"WAKE A", "WAKE B", "WAKE C"}, *const ONM[4] = {"BIRD 1", "BIRD 2", "BIRD 3", "YOU"};
    char nm[8], yz[7] = "YUZU 1";
    chord_name(nm);
    switch (page) {
    case PG_POND:
        if (show_t > 0 || ln) { pond_view(49, 109, 1); dials(); } else pond_view(9, 109, 1);
        head(ln ? "LINE" : nm, 0); foot(0, ln); break;
    case PG_WAKE:
        pond_view(49, 109, 0); dials();
        if (L.wake != ws + 1 && !L.rec) path(&P.w[ws]);
        fill(0, 106, 120, 3, 0);
        if (L.rec == ws + 1) fill(0, 107, L.n * 120 / WMAX, 1, 1); else if (L.wake == ws + 1 && L.n) fill(0, 107, (L.at + 1) * 120 / L.n, 1, 1);
        head(L.rec ? "WAKE REC" : WN[ws], 0); foot(0, 2); break;
    case PG_YUZU:
        pond_view(49, 109, 0); dials(); yz[5] = (char)('1' + zs);
        if (P.z[zs].on) frame(rd(sx(L.zx[zs] < 0 ? P.z[zs].x : L.zx[zs])) - 6, rd(sy(P.z[zs].y)) - 7, 13, 13, (int)(tt * 3.f) & 1 ? 1 : 2);
        head(yz, 0); foot(0, 3); break;
    case PG_HARM: dials(); harm_pic(); head(nm, 0); foot(1, 0); break;
    case PG_SCL: sl_view(scale_at(), scale_(), (P.root + L.key) % 12); head("SCALE", 0); foot(1, 1); break;
    case PG_VOICE: pond_view(49, 109, 1); dials(); head(vs == 2 ? "SOUND" : vs ? "YOU" : "THE BIRDS", 0); foot(1, 2); break;
    case PG_WATER: pond_view(49, 109, 1); dials(); head(nm, 0); foot(2, 0); break;
    case PG_OUT: dials(); out_pic(); head(ONM[os], 0); foot(2, 1); break;
    case PG_CLOCK: pond_view(49, 109, 1); dials(); head("CLOCK", 0); foot(2, 2); break;
    case PG_SCENE: dials(); sc_view(); head("SCENES", 0); foot(3, 0); break;
    default:
        if (about_n == 3) usb_view(); else if (about_n == 1) qr_view(); else if (about_n) mark(); else words();
    }
}
static void lights(void)
{
    int i, c = rd(X_), o = shift_c();
    for (i = 0; i < 16; i++) { int v, k = o + i; led_key[WK[i]] = 0; for (v = 0; v < 3; v++) if (P.on[v] && reed_of(v) == k) led_key[WK[i]] = 1; if (k == c) led_key[WK[i]] = 2; }
    for (i = 0; i < 4; i++) { led_key[BK[i]] = mv[i] ? 2 : 1; led_key[BK[4 + i]] = P.on[i] ? 2 : 0; }
    if (ON_KEYS) { for (i = 0; i < 27; i++) { const int b = (i + 5 + 12 - P.root) % 12; led_key[i] = !b ? 2 : user_bits() >> b & 1u; } } else
    for (i = 0; i < NWK; i++) led_key[BK[8 + i]] = L.wake == i + 1 ? 2 : L.rec == i + 1 ? ((int)(tt * 4.f) & 1 ? 2 : 0) : P.w[i].rec ? 1 : 0;
    if (page == PG_SCENE && !menu_) for (i = 0; i < 16; i++) led_key[WK[i]] = i >= SC_N ? 0 : sc_ask == i + 1 ? (int)(tt * 6.f) & 1 ? 2 : 0 : sc_now == i + 1 ? 2 : sc_len(i) ? 1 : 0;
    for (i = 0; i < B_COUNT; i++) led_btn[i] = 1;
    { static const uint8_t PB[10] = {B_HOME, B_SEQ, B_ARP, B_SEL, B_SEL, B_EDIT, B_FX, B_ENV, B_GLO, B_GLO}; if (menu_) led_btn[B_HOME] = 2; else if (page < PG_ABOUT) led_btn[PB[page]] = 2; }
    if (playing) led_btn[B_PLAY] = 2;
    if (L.rec) led_btn[B_REC] = 2;
}
static void move(void)                                         /* a thirtieth of a second */
{
    const float dt = 1.f / 30.f;
    float want = mv[MV_DIVE] ? 1.f : (float)P.dive * 0.01f, dx, dy;
    int i;
    tt += dt; if (tt > 60000.f) tt = 0;
    X_ = L.x; Y_ = L.y; dx = L.tx - X_; dy = L.ty - Y_;
    if (dx > 0.02f) dir_ = 1; else if (dx < -0.02f) dir_ = -1;
    moving = dx * dx + dy * dy > 0.0625f;
    dive_ += (want - dive_) * 0.25f;
    land_step(PONDN[P.home % NPOND], dt, moving && !L.wake, playing);
    /* what floats goes with the water: the rings; the yuzu, moored, swing and come back; so does the swimmer, faster */
    lag_ += -cam_ * 0.35f - lag_ * 0.07f;
    { int home = L.chord[0] % notes_n() == 0, rest = !L.flock && ld_still > 8.f && sw_[0].v < 0.25f && dive_ < 0.1f && cam_ * cam_ < 0.01f;
      if (home && lo_ <= 0) lo_left = reed_of(0) + reed_of(1) + reed_of(2) > 24;
      home_t = home ? home_t + dt : 0;
      flock_step(dt);
      if (gone_t < 0.6f) lo_ -= dt * 4.f; else if (home_t > 1.f) lo_ += dt * 0.7f; else if (!home && !L.flock) lo_ -= dt * 1.1f;   /* (open while birds sit; it shuts as they are startled) */
      lo_ = lo_ < 0 ? 0 : lo_ > 1.f ? 1.f : lo_; lo_x += -cam_ * 0.3f - lo_x * 0.06f;
      if (rest) hdy_ += dt; else { if (hdy_ > 0) hdf_ = 0; hdy_ = 0; }
      if (hdf_ < 9.f) hdf_ += dt; if (hdy_ > 900.f) hdy_ = 900.f; }
    for (i = 0; i < 9; i++) if (rg[i].on) rg[i].x -= cam_ * par(rg[i].y);
    for (i = 0; i < NYZ; i++) {
        float zx = sx(L.zx[i] < 0 ? (float)P.z[i].x : L.zx[i]) + zo[i] - sw_[0].x, zy = sy((float)P.z[i].y) - sw_[0].y, f = 0;
        if (sw_[0].last > tt - 0.06f && dive_ < 0.5f && zy > -9.f && zy < 9.f && zx > -24.f && zx < 24.f) f = sw_[0].pushx * (24.f - (zx < 0 ? -zx : zx)) * 0.006f;
        zv[i] = (zv[i] + f - cam_ * 0.09f - zo[i] * 0.02f) * 0.93f; zo[i] += zv[i];
        if (zo[i] > 16.f) zo[i] = 16.f;
        if (zo[i] < -16.f) zo[i] = -16.f;
    }
    for (i = 0; i < 9; i++) if (rg[i].on) { rg[i].r += dt * 13.f; if (rg[i].r > (rg[i].v < 3 ? 8.f : rg[i].v == V_BELL ? 30.f : 24.f)) rg[i].on = 0; }
    for (i = 0; i < 8; i++) if (hop_[i] > 0) hop_[i] -= dt * 40.f;
    for (i = 0; i < NYZ; i++) if (zhit[i] > 0) zhit[i] -= dt * 16.f;
    for (i = 0; i < 4; i++) { if (knob_t[i] > 0) knob_t[i] -= dt; if (mv_t[i] < 9.f) mv_t[i] += dt; }
    if (show_t > 0) show_t -= dt;
    if (msg_t > 0) msg_t -= dt;
    if (save_on && save_t < 9.f) save_t += dt;
    kp_frame(dt, playing); if (clr_t > 0) clr_t -= dt;
    ui_t += dt; if (un_t > 0) un_t -= dt;
    if (octu_ && octu_t < 9.f) octu_t += dt;
    if (home_on && (hold_t += dt) >= H_WAIT) { home_on = 0; woke(); su_hold(); }
    if (evw - evr > 32u) evr = evw - 32u;
}
static void heard(void)                                        /* what sounded since the last picture: rings, and a bird hops */
{
    while (evr != evw) {
        const ev_t *e = &evq[evr++ & 31u];
        int k = (int)(rgn % 9u);
        if (e->v < 8) hop_[e->v] = 7;
        if (e->v == V_BELL) zhit[e->vel % NYZ] = 12;
        if ((e->v < 3 || e->v >= V_G1) && e->vel <= 75) continue;
        rg[k].x = sx(e->x) + (e->v == V_BELL ? zo[e->vel % NYZ] : lag_); rg[k].y = sy(e->y); rg[k].r = e->v < 3 ? 1.f : e->v == V_BELL ? 2.f : 6.f; rg[k].v = e->v >= V_G1 ? (uint8_t)(e->v - V_G1) : e->v; rg[k].on = 1; rgn++;
    }
}
#ifdef CP_WIDE
#include "install.c"
static void site_view(void)                                    /* the site's own pictures, by the same hand */
{
    int i;
    switch (ui_view) {
    case UV_BARE: pond_view(0, 120, 1); break;
    case UV_WIDE: pond_view(-6, 100, 1); break;
    case UV_BOOT: boot_t += 1.f / 30.f; if (!boot_view(boot_t)) boot_t = 0.001f; break;
    case UV_MARK: mark(); break;
    case UV_LOGO: water(8, 112); ring(60, 60, 8.f + (float)((int)(tt * 9.f) % 30), V_B1, 0, 120); spr(S_STAND, 31, 36, 0, 0); legs(71, tt * 4.f); three(40, 38); break;
    case UV_HUB:
        water(4, 116); ring(60, 58, 46.f, V_BELL, 0, 86); spr(S_STAND, 31, 20, 0, 0); legs(55, tt * 4.f); three(40, 22);
        spr(S_YUZU, 16, 52, 0, 0); fill(14, 58, 11, 1, 2); spr(S_YUZU, 98, 66, 0, 0); fill(96, 72, 11, 1, 2); fill(0, 86, 120, 34, 0);
        for (i = 0; i < 9; i++) glyph("CARPINCHO"[i], 7 + i * 12, 92, 1, 2);
        text("STEER ONE ANIMAL", 13, 110, 2); break;
    default: install_view();
    }
}
#endif
uint8_t row_at(void) { return row_; }                          /* (the tests', and the next four) */
uint32_t ui_t_len(int i) { return sc_len(i); }
uint32_t ui_t_all(void) { return sc_at(SC_N); }
int ui_t_now(void) { return sc_now; }
int ui_t_page(void) { return page; }
int ui_t_ln(void) { return ln; }
#ifdef CP_WIDE
void ui_point(float x, float y)                                /* the browser: point at the pond, in the picture's dots */
{
    float c = (x * 120.f / (float)W - 6.f) / 5.1f, r = ((float)bot_ - y) * (DEG - 1) / (float)(bot_ - top_);
    if (page != PG_HARM && page != PG_SCL && page != PG_OUT && page != PG_SCENE && page != PG_ABOUT && !menu_) { woke(); run_cmd(C_TO | (uint32_t)lim(rd(c), 0, DEG - 1) << 6 | (uint32_t)lim(rd(r), 0, DEG - 1)); }
}
#endif
void ui_draw(void)
{
    int i;
    ui_hands++; sc_sync(); ui_hands--;
    move();
    if (host_on) hw_.crow = crow_here != 0;
    { const char *q = host_news(host_on); if (q) say(q); }                /* the USB port, as a host: what came or went */
    if (about_n == 3 && !host_on) about_n = 0;
    ui_hands++; sc_sync(); i = fd_frame(save_on, menu_ == 4, fd_knob); ui_hands--;
    if (i != FD_NOTHING) { say(fd_say); if (i != FD_MOVED) save_used = 1; }
    if (!bot_) { top_ = 60; bot_ = 92; }
    heard();
#ifdef CP_WIDE
    W = ui_view == UV_WIDE ? 240 : 120;
#endif
    for (i = 0; i < FB_N; i++) fb[i] = 0;
    alone_ = menu_ || save_on || home_on || boot_t > 0 || L.rec ? 0 : alone_ + 1.f / 30.f;
    if (Own.idle && alone_ > 60.f && !rest_ && page_at()) { rest_ = (uint8_t)(page == PG_POND ? 2 : page + 2); page = PG_POND; ln = 0; show_t = 0; }   /* IDLE: the pond */
    idle_t = page == PG_POND && !menu_ && !playing && !L.wake ? idle_t + 1.f / 30.f : 0;
    if (ui_view == UV_PANEL) {
        if (boot_t > 0) { boot_t += 1.f / 30.f; if (!boot_view(boot_t)) boot_t = 0; }
        else if (h_show()) help_view();
        else if (menu_) menu_view();
        else if (idle_t > 60.f) still_view(idle_t - 60.f);
        else panel();
    }
#ifdef CP_WIDE
    else site_view();
#endif
    lights();
}
