/* SPDX-License-Identifier: GPL-3.0-only
 * What is yours, kept: a tap of SAVE. One image of KP_LEN bytes in one flash sector, which the host reads and writes (kp_read, kp_write).
 *   0 KP_MAGIC   4 the CRC-32 of all KP_LEN bytes, this field as 0   8 a count of saves   12 parts: a tag, 0, a length (u16), that many bytes; tag 0 ends it
 * FIXED: a part only grows at its end, and an unknown tag is stepped over, so an older build reads what it knows and a newer one
 * keeps its start for what isn't there. Other firmwares keep theirs in the same sector: what isn't ours is never read as ours, and
 * written over only at a second tap. Written 1.5 s after the last stop, since an erase stops the sound for up to 0.3 s. One copy: a power cut
 * during a write can lose it, never damage what is read. Part of ui.c's unit, which has KP_LEN, KP_MAGIC, kp_say, kp_out and kp_in.
 * The same file in Carpincho and Ferric. */
int kp_read(uint8_t *b, uint32_t n);                           /* the host's. 0: no flash */
int kp_write(const uint8_t *b, uint32_t n);                    /* erased, written and read back; 0: it isn't right */
enum { KS_NONE, KS_FREE, KS_OTHER };                           /* no flash; empty, ours, or ours but damaged; another firmware's */
static uint8_t kp_im[KP_LEN] KP_POOL, kp_state, kp_due; static uint32_t kp_n; static float kp_ask, kp_quiet;
static uint32_t kp_r32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void kp_w32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t kp_crc(void)
{
    uint32_t c = 0xFFFFFFFFu, i, k;
    for (i = 0; i < KP_LEN; i++) { c ^= i >= 4u && i < 8u ? 0u : kp_im[i]; for (k = 0; k < 8u; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); }
    return ~c;
}
static void kp_b(int v) { if (kp_n < KP_LEN) kp_im[kp_n++] = (uint8_t)v; }
static uint32_t kp_part(int tag) { kp_b(tag); kp_b(0); kp_b(0); kp_b(0); return kp_n; }
static void kp_end(uint32_t at) { kp_im[at - 2u] = (uint8_t)(kp_n - at); kp_im[at - 1u] = (uint8_t)((kp_n - at) >> 8); }
static void kp_out(void);                                      /* ui.c: the parts, by kp_part, kp_b and kp_end */
static void kp_in(int tag, const uint8_t *d, uint32_t n);      /* ui.c: one part, every value held to its range */
static int kp_open(void)                                       /* power-on, over a fresh start; 1: something was kept */
{
    uint32_t i, n, same = 1;
    kp_due = 0; kp_ask = kp_quiet = 0; kp_state = KS_NONE;
    if (!kp_read(kp_im, KP_LEN)) return 0;
    for (i = 1; i < KP_LEN; i++) same &= kp_im[i] == kp_im[0];
    kp_state = KS_FREE;
    if (same && (!kp_im[0] || kp_im[0] == 0xFFu)) return 0;
    if (kp_r32(kp_im) != KP_MAGIC) { kp_state = KS_OTHER; return 0; }
    if (kp_r32(kp_im + 4) != kp_crc()) { kp_say("SAVE BROKEN"); return 0; }
    for (i = 12; i + 4u <= KP_LEN && kp_im[i]; i += 4u + n) {
        n = (uint32_t)kp_im[i + 2u] | (uint32_t)kp_im[i + 3u] << 8;
        if (n > KP_LEN - 4u - i) break;
        kp_in(kp_im[i], kp_im + i + 4u, n);
    }
    return 1;
}
static void kp_tap(int busy)                                   /* what is there now is what is kept, even if it waits for a stop */
{
    uint32_t i, count;
    if (kp_state == KS_NONE) { kp_say("NO FLASH"); return; }
    if (kp_state == KS_OTHER && kp_ask <= 0) { kp_ask = 15.f; kp_say("OVERWRITE?"); return; }
    count = kp_r32(kp_im) == KP_MAGIC ? kp_r32(kp_im + 8) : 0u;
    for (i = 0; i < KP_LEN; i++) kp_im[i] = 0;
    kp_w32(kp_im, KP_MAGIC); kp_w32(kp_im + 8, count + 1u); kp_n = 12; kp_out(); kp_w32(kp_im + 4, kp_crc());
    kp_ask = 0; kp_due = 1; kp_quiet = busy ? 0 : 2.f; if (busy) kp_say("AFTER STOP");
}
static void kp_frame(float dt, int busy)
{
    if (kp_ask > 0) kp_ask -= dt;
    if (busy) kp_quiet = 0; else if (kp_quiet < 9.f) kp_quiet += dt;
    if (!kp_due || kp_quiet < 1.5f) return;
    kp_due = 0;
    if (kp_write(kp_im, KP_LEN)) { kp_state = KS_FREE; kp_say("SAVED"); } else kp_say("NOT SAVED");
}
static const char *kp_foot(void) { return kp_due ? "WRITTEN AT STOP" : kp_ask > 0 ? "TAP SAVE AGAIN" : "TAP SAVE TO KEEP"; }
