/* SPDX-License-Identifier: GPL-3.0-only
 * The settings: Carpincho's own rows, for setup.c's list. SAVE tapped keeps them, with the pond. Part of ui.c's unit. */
static const uint8_t SU_A[] = {SU_COLOR, SU_DAY, SU_ACCEL, SU_LIGHTS, SU_DARK, SU_IDLE, SU_BATT, SU_WIRES, SU_MON, SU_ABOUT},
    SU_B[] = {SU_HOST, SU_MCLK, SU_KIN, SU_KCH, SU_CCLK, SU_GLIDE, SU_ZERO, SU_IN1, SU_IN2};
#define SU_NB 9
#define SU_COLORS "ONE INK, OR A COLOR A BIRD. ALSO SAVE + OCT+."
#define SU_PICTURE "POND"
#define SU_SEL 7
#define SU_INV(s) inv(s, 1, 1, 1)
#define su_foot kp_foot
#define SU_QUIET (!kp_due && !(kp_ask > 0))
#define su_host() ((const char *)0)
static void about_(int back) { page = PG_ABOUT; about_t = 0; about_qr = 0; about_back = (uint8_t)back; }
static const char *su_value(int r)
{
    static const char *const CK[5] = {"OFF", "OUT 1", "OUT 2", "OUT 3", "OUT 4"}, *const INN[IN_COUNT] = {"OFF", "CLOCK", "KEY", "RESET"};
    switch (r) {
    case SU_COLOR: return ink_name();
    case SU_DAY: return P.day ? "DAY" : "NIGHT";
    case SU_MCLK: return P.mclk ? "ON" : "OFF";
    case SU_CCLK: return CK[P.cclk % 5];
    case SU_IN1: return INN[P.cin % IN_COUNT];
    default: return 0;
    }
}
static uint8_t su_to(int v, int d, int lo, int hi);
static int su_change(int r, int d)                             /* (each a step of undo) */
{
    if (r == SU_ABOUT) { if (d >= 0) { menu_ = 0; about_(1); } return 1; }
    if (r != SU_COLOR && r != SU_DAY && r != SU_MCLK && r != SU_CCLK && r != SU_IN1) return 0;
    change(0xC000u + (uint32_t)r);
    switch (r) {
    case SU_COLOR: ink_step(d ? d : 1); break;
    case SU_DAY: P.day = su_to(P.day, d, 0, 1); break;
    case SU_MCLK: P.mclk = su_to(P.mclk, d, 0, 1); break;
    case SU_CCLK: P.cclk = su_to(P.cclk, d, 0, 4); break;
    default: P.cin = su_to(P.cin, d, 0, IN_COUNT - 1); break;
    }
    return 1;
}
static int su_outs(int o, char *b)                             /* a bird's number, Y you, C the clock */
{
    int i, n = P.cclk == o + 1;
    if (n) { b[0] = 'C'; b[1] = 'K'; b[2] = 0; }
    for (i = 0; i < 4; i++) if (P.o[i].out == O_CROW && (P.o[i].och >= CR_T1 ? P.o[i].och - CR_T1 == o : (P.o[i].och & 1) == o >> 1)) { n++; b[0] = i < 3 ? 'B' : 'Y'; b[1] = i < 3 ? (char)('1' + i) : 0; b[2] = 0; }
    return n > 1;
}
#include "setup.c"
