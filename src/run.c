/* SPDX-License-Identifier: GPL-3.0-only
 * PLAY and the clock: 24 pulses a quarter note, six a step, a step a 16th. The pulses are Carpincho's own, or MIDI clock's
 * while it comes; with IN 1 on CLK, each rise of crow's input 1 is a step. The main loop asks through run_cmd: only the
 * audio touches the engine and the voices. After Insular's run.c. */
#include "out.h"
#ifndef CP_POOL
#define CP_POOL
#endif
#ifndef CP_PUBLISH
#define CP_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
volatile uint8_t playing;
float run_step_frames = 6615.f;
static volatile uint16_t cq_[16]; static volatile uint32_t cw_, cr_;
static float acc, rate = 44100.f;
static uint32_t pc, ext_n;                                     /* the next pulse of the step; a clock from outside: blocks left */
static uint32_t ext_ms; static float ext_iv; static uint8_t ext_have;
static volatile uint8_t edges;
static uint8_t edges_seen;
static volatile uint8_t reset_, key_; static volatile int cents_;
static int by_crow(void) { return crow_here && (P.cin == IN_CLOCK || Own.in2 == IN_CLOCK); }   /* crow's input is the clock */

void run_cmd(uint32_t c) { if (cw_ - cr_ < 16u) { cq_[cw_ & 15u] = (uint16_t)c; CP_PUBLISH(); cw_++; } }
void run_boot(float sr) { rate = sr; }
float run_rate(void) { return rate; }
/* SWING: every other 16th late, 0 to 25 percent of the two (shown 50 to 75). The clocks out stay even; with crow's input as the clock its pulses play as they come */
pond_t sc_buf CP_POOL;
volatile uint8_t sc_st, sc_mv, sc_wk, sc_when, ui_hands;
static uint32_t sc_n, owed_;                                   /* the 16ths since PLAY or the last scene; pulses of a clock from outside, put off */
/* the scene that is ready: its pond changes places with P, byte by byte. What a scene leaves alone goes over as it is now */
static void sc_take(void)
{
    uint8_t *a = (uint8_t *)&P, *b = (uint8_t *)&sc_buf; uint32_t i;
    CP_PUBLISH(); out_let_all();
    sc_buf.ver = P.ver; sc_buf.bpm = P.bpm; sc_buf.ink = P.ink; sc_buf.day = P.day; sc_buf.mclk = P.mclk; sc_buf.cclk = P.cclk; sc_buf.cin = P.cin;
    for (i = 0; i < 4u; i++) { sc_buf.o[i].out = P.o[i].out; sc_buf.o[i].och = P.o[i].och; sc_buf.o[i].dev = P.o[i].dev; }
    for (i = 0; i < sizeof P; i++) { const uint8_t t = a[i]; a[i] = b[i]; b[i] = t; }
    eng_scene(sc_mv, sc_wk); sc_n = 0;
    CP_PUBLISH(); sc_st = SC_TAKEN;
}
static int sc_due(void) { return sc_st == SC_READY && !L.rec && sc_n && !(sc_n & ((16u << (sc_when & 3u)) - 1u)); }
static uint32_t sg_n; static float sg_in; static uint8_t sg_on;   /* the 16ths since the start; one that waits, and how many frames more */
static float sg_late(void) { return by_crow() ? 0 : (float)P.swing * .02f; }   /* of a 16th */
static void step(void)
{
    float h;
    if (sg_on) { sg_on = 0; eng_step(out_note); }
    if (sc_due()) sc_take();
    sc_n++; h = sg_n++ & 1u ? sg_late() : 0;
    out_clock_step();
    if (h > 0) { sg_on = 1; sg_in = h * run_step_frames; } else eng_step(out_note);
}
static void sg_from(uint32_t n) { sg_n = sc_n = n; sg_on = 0; pc = 0; acc = 0; }
uint32_t run_len_ms(uint32_t len)                              /* a note's length: an odd number of 16ths ends on one of the other kind */
{
    const float h = playing && len & 1u ? sg_n & 1u ? sg_late() : -sg_late() : 0;
    return h == 0 ? len * out_step_ms() : (uint32_t)(((float)len + h) * run_step_frames / (run_rate() / 1000.f));
}
static void pulse(void)
{
    if (!pc) step();
    pc = (pc + 1u) % 6u;
}
static int sc_wait(void) { return ui_hands && !pc && sc_due(); }
static void start(int rewind) { if (rewind) { eng_start(); sg_from(0); } playing = 1; }
static void stop(void) { playing = 0; owed_ = 0; out_off_all(); }
void run_pulse_in(uint32_t ms)
{
    uint32_t d = ms - ext_ms;
    if (ext_have && d && d < 300u) {
        float f = (float)d * rate / 1000.f * 6.f;
        ext_iv = ext_iv > 0 ? ext_iv + (f - ext_iv) * 0.1f : f;
        run_step_frames = ext_iv;
    } else ext_iv = 0;
    ext_have = 1; ext_ms = ms;
    ext_n = (uint32_t)(rate * 0.5f);
    if (playing && !by_crow()) { if (owed_ || sc_wait()) owed_++; else pulse(); }
}
int run_ext(void) { return ext_n != 0; }                       /* a clock from outside sets the tempo now */
void run_start_in(int rewind) { ext_n = (uint32_t)(rate * 0.5f); start(rewind); }
void run_stop_in(void) { stop(); }
void run_song_at(uint32_t n) { eng_at(n); sg_from(n); }    /* Song Position: that many 16ths from the top */
void run_crow_edge(void) { edges++; }
void run_crow_reset(void) { reset_ = 1; }
void run_crow_key(int cents) { cents_ = cents; CP_PUBLISH(); key_ = 1; }
void run_heard(uint32_t st, uint32_t a, uint32_t b)            /* anything that comes in by MIDI but a clock */
{
    mon_min = st | a << 8 | b << 16;
    if (Own.kin && (st & 0xF0u) == 0x90u && b && (!Own.kch || (st & 15u) == Own.kch - 1u)) P.root = (uint8_t)(a % 12u);
}
void run_block(uint32_t n)
{
    float per;
    while (cr_ != cw_) {
        uint32_t c = cq_[cr_ & 15u];
        CP_PUBLISH(); cr_++;
        if (c == C_PLAY) { if (playing) { stop(); if (!ext_n) out_midi_rt(0xFCu); } else { start(1); if (!ext_n) out_midi_rt(0xFAu); } }
        else if (c >> 12 == C_NUDGE >> 12) eng_nudge((int)(c >> 6 & 63u) - 32, (int)(c & 63u) - 32);
        else if (c >> 12 == C_TO >> 12) eng_to((c >> 6 & 63u) == 63u ? -1 : (int)(c >> 6 & 63u), (c & 63u) == 63u ? -1 : (int)(c & 63u));
        else if (c >> 12 == C_WAKE >> 12) eng_wake((int)(c & 3u) % NWK);
        else if (c >> 12 == C_REC >> 12) eng_rec((int)(c & 3u) % NWK);
    }
    if (!playing && sc_st == SC_READY && !ui_hands && !L.rec) sc_take();      /* (stopped: at once) */
    while (owed_ && playing && !sc_wait()) { owed_--; pulse(); }
    if (reset_) { reset_ = 0; eng_start(); sg_from(0); }
    if (key_) {                                                /* volts, in cents from C; between two notes it stays */
        const int c = cents_ + 1200000 + 50, near = c % 100 - 50; key_ = 0;
        if (near > -40 && near < 40) P.root = (uint8_t)(c / 100 % 12);
    }
    if (ext_n) ext_n = ext_n > n ? ext_n - n : 0;
    else { ext_have = 0; run_step_frames = rate * 15.f / (float)(P.bpm ? P.bpm : 100); }
    eng_run((float)n / rate, playing, out_note);
    per = run_step_frames / 6.f;
    if (by_crow()) {                                  /* crow's clock: a step an edge, two a block at most */
        uint8_t e = edges; uint32_t k = 0;
        while (edges_seen != e && !(ui_hands && sc_due())) { edges_seen++; if (playing && k++ < 2u) step(); }
    } else {
        edges_seen = edges;
        if (playing && !ext_n) {
            acc -= (float)n;
            while (acc <= 0 && !sc_wait()) { out_midi_rt(0xF8u); pulse(); acc += per; }
        }
    }
    if (playing && sg_on && (sg_in -= (float)n) <= 0) { sg_on = 0; eng_step(out_note); }
    out_tick((uint32_t)((float)n * 256000.f / rate));
}
int run_phase(void)
{
    float f;
    if (!playing || by_crow()) return 0;
    f = (float)((pc + 5u) % 6u);
    if (!ext_n) f += 1.f - acc * 6.f / run_step_frames;
    f /= 6.f;
    { const float h = sg_late(); if (h > 0) f = sg_n & 1u ? f / (1.f + h) : sg_on ? (1.f + f) / (1.f + h) : (f - h) / (1.f - h); }   /* (since what sounded last) */
    f *= 256.f;
    return f < 0 ? 0 : f > 255.f ? 255 : (int)f;
}
