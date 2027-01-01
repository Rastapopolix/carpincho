/* SPDX-License-Identifier: GPL-3.0-only
 * SCENES (GLO again): eight whole ponds, each a part of a set. SAVE + one of the first eight white keys keeps what is there now; the key alone brings it in, at the next
 * 1, 2, 4 or 8 bars (WHEN), counted since the last one came in; stopped, at once. After Rinse's: the same words and keys. Part of ui.c's unit; the audio's half is run.c's sc_take.
 * A scene is the pond's key, scale, sound, water, yuzu and wakes, how loud and long each voice plays, the moves that are on and the wake that swims. It leaves alone the tempo, where the
 * voices play, the clocks, the colours, and where you are. One brought in is one step of UNDO if you had changed the pond since the last, so nothing is lost.
 * Kept in the sector after keep.c's image, which an older Carpincho reads as ever (saving there, it loses the scenes and only them): SC_LEN bytes,
 *   0 "CSC1"   4 the CRC-32 of them all, this field as 0   8 each scene's length (u16, 0: none)   24 WHEN   25 free (0)   32 the scenes, one after another, no gaps, then 0
 * A scene: how many of SCSET, their values; the moves, a bit each, and the wake << 4; how many yuzu, 7 bytes each; how many wakes, for each its slot (+ 128: its swim is
 * raw), length, DRFT, PULL, FADE, steps, then the swim: a bit 0 where it stays, 1 0 and three bits to a neighbour, 1 1 and nine for anywhere; raw, nine a step. */
#define SC_MAGIC 0x31435343u                                   /* "CSC1" */
#define SC_DATA 32u
#define SC_ONE 600u                                            /* the longest, and some */
uint8_t sc_im[SC_LEN] CP_POOL;
static uint8_t sc_was[SC_LEN] CP_POOL, sc_rec[SC_ONE] CP_POOL;  /* before the last keep or clear, for UNDO; one being made */
static uint8_t sc_to, sc_ask, sc_said; static float clr_t;           /* the one in sc_buf; asked for (+ 1); just kept (+ 1); CLR asked */
/* what of the pond a scene has. FIXED: only add at the end; KEY and SCALE first, for the page */
static const struct { uint8_t at, lo, hi; } SCSET[] = {
    {AT(root), 0, 11}, {AT(scale), 0, NSCALES - 1}, {AT(home), 0, NPOND - 1}, {AT(stack), 0, NSTACK - 1}, {AT(lead), 0, 1}, {AT(how), 0, H_COUNT - 1}, {AT(rate), 0, NRATE - 1}, {AT(twin), 0, TW_COUNT - 1}, {AT(dive), 0, 100},
    {AT(order), 0, OR_COUNT - 1}, {AT(octs), 1, 2}, {AT(on), 0, 1}, {AT(on) + 1, 0, 1}, {AT(on) + 2, 0, 1}, {AT(on) + 3, 0, 1}, {AT(echo), 0, 100}, {AT(time), 0, NTIME - 1}, {AT(fdbk), 0, 100}, {AT(rvrb), 0, 100},
    {AT(tone), 0, 100}, {AT(tone) + 1, 0, 100}, {AT(ratio), 0, NRATIO - 1}, {AT(ratio) + 1, 0, NRATIO - 1}, {AT(atk), 0, 100}, {AT(atk) + 1, 0, 100}, {AT(dec), 0, 100}, {AT(dec) + 1, 0, 100}, {AT(snd), 0, SD_COUNT - 1}, {AT(snd) + 1, 0, SD_COUNT - 1},
    {AT(swing), 0, 25}, {AT(o[0].len), 1, 64}, {AT(o[1].len), 1, 64}, {AT(o[2].len), 1, 64}, {AT(o[3].len), 1, 64}, {AT(o[0].vel), 4, 124}, {AT(o[1].vel), 4, 124}, {AT(o[2].vel), 4, 124}, {AT(o[3].vel), 4, 124}, {AT(calm), 0, NCALM - 1}};
#define NSCSET (sizeof SCSET / sizeof *SCSET)
#define NSCSET_0 38u                                           /* with none of what came after, a scene is as long as it was before there was any */
typedef char sc_fits[__builtin_offsetof(pond_t, z) <= 256u ? 1 : -1];
static uint32_t sc_len(int i) { return (uint32_t)sc_im[8 + 2 * i] | (uint32_t)sc_im[9 + 2 * i] << 8; }
static uint32_t sc_at(int i) { uint32_t a = SC_DATA; while (i--) a += sc_len(i); return a; }
static uint32_t sc_crc(const uint8_t *p) { uint32_t c = 0xFFFFFFFFu, i, k; for (i = 0; i < SC_LEN; i++) { c ^= i >= 4u && i < 8u ? 0u : p[i]; for (k = 0; k < 8u; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); } return ~c; }
static void sc_seal(void) { kp_w32(sc_im, SC_MAGIC); sc_im[24] = sc_when; kp_w32(sc_im + 4, sc_crc(sc_im)); }

/* ---- a wake's swim, in bits ---- */
static uint8_t *bw_; static uint32_t bn_, bmax_;
static void put_(uint32_t v, int n) { while (n--) { if ((bn_ >> 3) < bmax_) { if (!(bn_ & 7u)) bw_[bn_ >> 3] = 0; bw_[bn_ >> 3] |= (uint8_t)((v >> n & 1u) << (bn_ & 7u)); } bn_++; } }
static uint32_t get_(int n) { uint32_t v = 0; while (n--) { v = v << 1 | ((bn_ >> 3) < bmax_ ? (uint32_t)bw_[bn_ >> 3] >> (bn_ & 7u) & 1u : 0u); bn_++; } return v; }
static const int8_t NEAR[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
static void swim_put(const wake_t *w, int raw)
{
    int i, k, x = -9, y = -9;
    for (i = 0; i < w->rec; i++) {
        const int X = w->xy[i][0], Y = w->xy[i][1], all = X * DEG + Y;
        if (raw) { put_((uint32_t)all, 9); continue; }
        for (k = 0; k < 8 && !(X - x == NEAR[k][0] && Y - y == NEAR[k][1]); k++) {}
        if (X == x && Y == y) put_(0, 1); else if (k < 8) put_(16u | (uint32_t)k, 5); else put_(3u << 9 | (uint32_t)all, 11);
        x = X; y = Y;
    }
}
static void swim_get(wake_t *w, int raw)
{
    int i, x = 0, y = 0;
    for (i = 0; i < w->rec; i++) {
        if (raw || get_(1)) {
            if (raw || get_(1)) { const uint32_t all = get_(9); x = (int)(all / DEG); y = (int)(all % DEG); }
            else { const uint32_t k = get_(3); x += NEAR[k][0]; y += NEAR[k][1]; }
        }
        x = lim(x, 0, DEG - 1); y = lim(y, 0, DEG - 1);
        w->xy[i][0] = (uint8_t)x; w->xy[i][1] = (uint8_t)y;
    }
}
/* ---- a scene from the pond, and back ---- */
static uint32_t sc_pack(const pond_t *p, uint32_t moves, uint32_t wake)   /* into sc_rec: its length */
{
    const uint8_t *b = (const uint8_t *)p; uint8_t *d = sc_rec; uint32_t n = 0, i, k, c;
    { const uint32_t set = p->calm ? NSCSET : NSCSET_0; d[n++] = (uint8_t)set; for (i = 0; i < set; i++) d[n++] = b[SCSET[i].at]; }
    d[n++] = (uint8_t)((moves & 15u) | wake << 4);
    for (i = c = 0; i < NYZ; i++) c += p->z[i].on != 0;
    d[n++] = (uint8_t)c;
    for (i = 0; i < NYZ; i++) if (p->z[i].on) { const yuzu_t *z = &p->z[i]; d[n++] = (uint8_t)i; d[n++] = z->x; d[n++] = z->y; d[n++] = (uint8_t)((z->key & 1) | (z->goes & 1) << 1); d[n++] = z->note; d[n++] = z->by; d[n++] = z->vel; }
    for (i = c = 0; i < NWK; i++) c += p->w[i].rec != 0;
    d[n++] = (uint8_t)c;
    for (i = 0; i < NWK; i++) if (p->w[i].rec) {
        const wake_t *w = &p->w[i]; const uint32_t raw9 = (w->rec * 9u + 7u) >> 3;
        const uint32_t at = n; d[n++] = (uint8_t)i; d[n++] = w->n; d[n++] = w->drift; d[n++] = w->pull; d[n++] = w->fade; d[n++] = w->rec;
        bw_ = d + n; bn_ = 0; bmax_ = SC_ONE - n; swim_put(w, 0); k = (bn_ + 7u) >> 3;
        if (k > raw9) { d[at] |= 128u; bn_ = 0; swim_put(w, 1); k = raw9; }
        n += k;
    }
    return n;
}
static int sc_unpack(int s, pond_t *p, uint8_t *moves, uint8_t *wake)   /* over what is in p; every value held to its range. 0: none there */
{
    const uint8_t *d = sc_im + sc_at(s), *e = d + sc_len(s); uint32_t i, k, n;
    if (d >= e) return 0;
    n = *d++; if (n > (uint32_t)(e - d)) return 0;
    p->calm = 0;                                               /* (a scene from before it has none, whatever plays now) */
    for (i = 0; i < n && i < NSCSET; i++) ((uint8_t *)p)[SCSET[i].at] = (uint8_t)lim(d[i], SCSET[i].lo, SCSET[i].hi);
    d += n; if (e - d < 2) return 0;
    *moves = d[0] & 15u; *wake = (uint8_t)((d[0] >> 4 & 7u) <= NWK ? d[0] >> 4 & 7u : 0); n = d[1]; d += 2;
    for (i = 0; i < NYZ; i++) { p->z[i].on = 0; p->z[i].by = 12; p->z[i].note = 14; p->z[i].vel = 96; p->z[i].key = p->z[i].goes = 0; }
    for (; n && e - d >= 7; n--, d += 7) { yuzu_t *z = &p->z[d[0] % NYZ]; z->on = 1; z->x = (uint8_t)lim(d[1], 0, DEG - 1); z->y = (uint8_t)lim(d[2], 0, DEG - 1); z->key = d[3] & 1; z->goes = d[3] >> 1 & 1; z->note = (uint8_t)lim(d[4], 0, 28); z->by = (uint8_t)lim(d[5], 1, 23); z->vel = (uint8_t)lim(d[6], 4, 124); }
    for (i = 0; i < NWK; i++) wake_init(&p->w[i], 0);
    if (n || d >= e) return 1;
    for (n = *d++; n && e - d >= 6; n--, d += k) {
        wake_t *w = &p->w[(d[0] & 127u) % NWK]; const int raw = d[0] >> 7;
        w->n = (uint8_t)(lim(d[1], 8, WMAX) & ~7); w->drift = (uint8_t)lim(d[2], 0, 8); w->pull = (uint8_t)lim(d[3], 0, 100); w->fade = (uint8_t)lim(d[4], 0, 32); w->rec = (uint8_t)lim(d[5], 0, WMAX);
        d += 6; bw_ = (uint8_t *)d; bn_ = 0; bmax_ = (uint32_t)(e - d); swim_get(w, raw); k = (bn_ + 7u) >> 3; if (k > (uint32_t)(e - d)) k = (uint32_t)(e - d);
    }
    return 1;
}
static int sc_put(int s, uint32_t len)                         /* sc_rec's first len into place s, the others moved along; 0: no room */
{
    const uint32_t at = sc_at(s), was = sc_len(s), end = sc_at(SC_N); uint32_t i;
    if (end - was + len > SC_LEN) return 0;
    for (i = 0; i < SC_LEN; i++) sc_was[i] = sc_im[i];
    for (i = at + was; i < end; i++) sc_im[i - was + len] = sc_was[i];
    for (i = 0; i < len; i++) sc_im[at + i] = sc_rec[i];
    for (i = end - was + len; i < SC_LEN; i++) sc_im[i] = 0;
    sc_im[8 + 2 * s] = (uint8_t)len; sc_im[9 + 2 * s] = (uint8_t)(len >> 8); sc_und = 1; sc_seal();
    return 1;
}
static void sc_open(void)                                      /* power-on, or a backup put back */
{
    uint32_t i;
    sc_und = sc_now = sc_ed = sc_ask = sc_said = 0; clr_t = 0; sc_st = SC_IDLE; sc_when = 0;
    if (kp_state == KS_FREE && sc_read(sc_im, SC_LEN) && kp_r32(sc_im) == SC_MAGIC && kp_r32(sc_im + 4) == sc_crc(sc_im) && sc_at(SC_N) <= SC_LEN) { sc_when = sc_im[24] & 3u; return; }
    for (i = 0; i < SC_LEN; i++) sc_im[i] = 0;
    sc_seal();
}
int sc_sound(const uint8_t *b)                                 /* a backup's: whole, or none there */
{
    uint32_t i; for (i = 0; i < SC_LEN && (b[i] == 0xFFu || !b[i]); i++) {}
    return i == SC_LEN || (kp_r32(b) == SC_MAGIC && kp_r32(b + 4) == sc_crc(b));
}

/* ---- the panel's ---- */
static char sc_b[16];
static void sc_say(const char *a, int s, const char *b) { int i = 0; while (*a) sc_b[i++] = *a++; if (s >= 0) sc_b[i++] = (char)('1' + s); while (*b && i < 15) sc_b[i++] = *b++; sc_b[i] = 0; say(sc_b); }
static void sc_sync(void)                                      /* with ui_hands up: a scene the audio has brought in. sc_buf is the pond that went */
{
    if (sc_st != SC_TAKEN) return;
    sc_st = SC_IDLE;
    if (sc_ed || !sc_now) { undo[un_at] = sc_buf; un_sc[un_at] = sc_now; un_ed[un_at] = 1; un_at = (un_at + 1u) % NUNDO; if (un_n < NUNDO) un_n++; rd_n = 0; sc_und = 0; }
    un_key = 0; sc_now = (uint8_t)(sc_to + 1); sc_ed = 0; sc_ask = 0; mv_was = 0; sc_say("SCENE ", sc_to, "");
}
static void sc_go(int s)                                       /* its key: on the bar; stopped, now */
{
    if (!sc_len(s)) { sc_say("", s, " IS EMPTY"); return; }
    if (L.rec) { say("RECORDING"); return; }
    sc_st = SC_IDLE; sc_buf = P;
    { uint8_t m = 0, w = 0; if (!sc_unpack(s, &sc_buf, &m, &w)) return; sc_mv = m; sc_wk = w; }
    sc_to = (uint8_t)s; sc_ask = (uint8_t)(s + 1);
    __asm__ volatile("" ::: "memory"); sc_st = SC_READY;
    if (playing) sc_say("NEXT: ", s, "");
}
static void sc_write(void) { if (kp_state == KS_NONE) return; if (kp_r32(kp_im) == KP_MAGIC && kp_r32(kp_im + 4) == kp_crc()) { kp_due = 1; kp_quiet = playing ? 0 : 2.f; } else kp_tap(playing); }   /* the scenes, and the pond as it was last kept */
static void sc_keep(int s)                                     /* SAVE + its key: what is there now; and the pond with it, as a tap of SAVE */
{
    uint32_t i, m = 0;
    if (L.rec) { say("RECORDING"); return; }
    if (kp_state == KS_OTHER && kp_ask <= 0 && !kp_due) { kp_tap(playing); return; }       /* (it asks) */
    for (i = 0; i < MV_COUNT; i++) m |= (uint32_t)(mv[i] != 0) << i;
    if (!sc_put(s, sc_pack(&P, m, L.wake))) { say("NO ROOM LEFT"); return; }
    sc_now = (uint8_t)(s + 1); sc_ed = 0; if (sc_ask == s + 1) { sc_st = SC_IDLE; sc_ask = 0; }
    if (kp_state == KS_OTHER) kp_ask = 1.f;
    sc_said = (uint8_t)(s + 1); kp_tap(playing);
}
static void sc_undo(int way)                                   /* on the page, SAVE + OCT- after a keep or a clear: the scenes before it; + FX: back again */
{
    uint32_t i; for (i = 0; i < SC_LEN; i++) { const uint8_t v = sc_im[i]; sc_im[i] = sc_was[i]; sc_was[i] = v; }
    sc_und = (uint8_t)(3 - way); sc_seal(); if (sc_now && !sc_len(sc_now - 1)) sc_now = 0;
    sc_write(); say(way == 1 ? "UNDONE" : "REDONE");
}
static void sc_clear(int d)                                    /* CLR: right asks, right again within 2 s empties the scene you are on */
{
    const int s = sc_now - 1;
    if (d < 0 || s < 0 || !sc_len(s)) { clr_t = 0; if (d > 0) say("NONE TO CLEAR"); return; }
    if (clr_t > 1.75f) { clr_t = 2.f; return; }                /* (one turn is one answer) */
    if (clr_t <= 0) { clr_t = 2.f; sc_say("CLEAR ", s, "?"); return; }
    clr_t = 0; (void)sc_put(s, 0); sc_now = 0; sc_write(); sc_say("", s, " CLEARED");
}
