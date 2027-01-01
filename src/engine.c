/* SPDX-License-Identifier: GPL-3.0-only
 * The pond: where it swims, the chord and the melody there, wakes and yuzu. Only the audio calls in here. */
#include "carpincho.h"
#include "out.h"
#ifndef CP_POOL
#define CP_POOL
#endif
#ifndef CP_PUBLISH
#define CP_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
pond_t P CP_POOL;
volatile live_t L;
volatile uint8_t mv[MV_COUNT];
ev_t evq[32]; volatile uint32_t evw;
const uint8_t RATE16[NRATE] = {8, 4, 3, 2, 1}, CALM16[NCALM] = {0, 16, 32, 64, 128};
/* [0]: how many. Tessera's twelve-note scales (its scales.h); a pond keeps the number, so a new one goes at the end. ui.c has their names and order */
const uint8_t SCALE[NSCALE][13] = {
    {7, 0, 2, 3, 5, 7, 8, 10}, {7, 0, 2, 3, 5, 7, 9, 10}, {7, 0, 2, 4, 5, 7, 9, 11}, {5, 0, 3, 5, 7, 10},
    {5, 0, 2, 3, 7, 8}, {7, 0, 1, 3, 5, 7, 8, 10}, {7, 0, 2, 4, 6, 7, 9, 11}, {6, 0, 2, 4, 6, 8, 10},
    {12, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {7, 0, 2, 4, 5, 7, 9, 10}, {5, 0, 2, 4, 7, 9}, {7, 0, 2, 3, 5, 7, 8, 11}, {7, 0, 1, 3, 5, 6, 8, 10}, {7, 0, 2, 3, 5, 7, 9, 11},
    {6, 0, 3, 5, 6, 7, 10}, {8, 0, 1, 3, 4, 6, 7, 9, 10}, {8, 0, 2, 3, 5, 6, 8, 9, 11}, {5, 0, 1, 5, 7, 8}, {5, 0, 2, 5, 7, 9}, {5, 0, 1, 5, 6, 10}, {5, 0, 2, 3, 7, 9}, {5, 0, 4, 5, 7, 11}, {5, 0, 3, 5, 7, 10}};
/* USER, your own: from a bit a semitone. Two rows, so the sound never reads one half made */
static uint8_t user_[2][13]; static volatile uint8_t user_at;
void scale_user(uint32_t bits)
{
    uint8_t *u = user_[user_at ^ 1]; uint32_t i; int n = 0;
    for (i = 0; i < 12u; i++) if ((bits | 1u) >> i & 1u) u[++n] = (uint8_t)i;
    u[0] = (uint8_t)n; __asm__ volatile("" ::: "memory"); user_at ^= 1;
}
const uint8_t *scale_(void) { return P.scale < NSCALE ? SCALE[P.scale] : user_[user_at]; }
static const uint8_t STACK[NSTACK][3] = {{0, 2, 4}, {0, 3, 6}, {0, 4, 8}, {0, 4, 9}, {0, 1, 4}};
static uint32_t s16, seed;
static int px_, py_, hx_, spill_, was_hold, turn_at_;
static float ox_, oy_;                                         /* how far your hand has moved a wake */
static int spn_;                                               /* SPILL: how many turns this one has */
static uint32_t wat, wround; static uint8_t inside[NYZ], led[3];

static uint32_t rnd_(uint32_t n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (seed >> 8) % n; }
static float lim_(float v) { return v < 0 ? 0 : v > DEG - 1 ? DEG - 1 : v; }
static int rd_(float v) { return (int)(v + 0.5f); }
int note_midi(int d)
{
    const uint8_t *s = scale_();
    int m = 36 + (P.root + L.key) % 12 + 12 * (d / s[0]) + s[1 + d % s[0]];
    while (m > 96) m -= 12;
    return m;
}
static int twin_(void) { return mv[MV_TWIN] ? (P.twin ? TW_OFF : TW_SIDE) : P.twin; }
static int how_(void) { return mv[MV_SPILL] ? H_SPILL : P.how; }
/* LATE: the twin goes where you went, LATE_ 16ths behind: a canon. What is kept a 16th is the column the chord came from, so its chord is yours of a bar
 * ago to the note, and where you were bound for, so it swims there as you did. Always kept, so it has a path as soon as it is asked for */
#define LATE_ 16u
static struct { uint8_t c, x, y; } lp_[LATE_]; static uint32_t lp_at; static uint8_t late_c, late_x, late_y;
static void late_here(void) { uint32_t i; for (i = 0; i < LATE_; i++) { lp_[i].c = late_c = (uint8_t)rd_(L.x); lp_[i].x = (uint8_t)rd_(L.tx); lp_[i].y = (uint8_t)rd_(L.ty); } late_x = lp_[0].x; late_y = lp_[0].y; L.wx = L.x; L.wy = L.y; }   /* no path yet: with you */
static void late_step(void)
{
    const uint32_t i = lp_at++ % LATE_;
    late_c = lp_[i].c; late_x = lp_[i].x; late_y = lp_[i].y;
    lp_[i].c = (uint8_t)rd_(L.x); lp_[i].x = (uint8_t)rd_(L.tx); lp_[i].y = (uint8_t)rd_(L.ty);
}
/* the chord's column: yours, or the twin's when it swims at your SIDE, or LATE; HOLD keeps the one it was pressed on */
static int col_(void)
{
    int c = rd_(L.x);
    if (twin_() == TW_SIDE) c = DEG - 1 - c;
    if (twin_() == TW_LATE) c = late_c;
    if (mv[MV_HOLD]) { if (!was_hold) { was_hold = 1; hx_ = c; } return hx_; }
    was_hold = 0;
    return c;
}
/* the melody, an octave over the chord's own rows; the twin in the DEEP takes it from your column, against your hand */
static int mel_(void) { return (twin_() == TW_DEEP ? DEG - 1 - rd_(L.x) : rd_(L.y)) + scale_()[0]; }
static int abs_(int v) { return v < 0 ? -v : v; }
/* LEAD: each bird goes to the nearest note of the new chord, whichever way round moves the three of them least */
static void lead_(void)
{
    static const uint8_t PERM[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    int raw[3], got[3], best = 1 << 20, i, k, n;
    for (i = 0; i < 3; i++) raw[i] = note_midi(L.chord[i]);
    if (!P.lead) { for (i = 0; i < 3; i++) L.midi[i] = led[i] = (uint8_t)raw[i]; return; }
    for (k = 0; k < 6; k++) {
        int sum = 0;
        for (i = 0; i < 3; i++) {
            n = raw[PERM[k][i]];
            while (n - led[i] > 6) n -= 12;
            while (led[i] - n > 6) n += 12;
            while (n < 48) n += 12;
            while (n > 79) n -= 12;
            got[i] = n; sum += abs_(n - led[i]);
        }
        if (got[0] == got[1] || got[1] == got[2] || got[0] == got[2]) sum += 99;
        if (sum < best) { best = sum; for (i = 0; i < 3; i++) L.midi[i] = (uint8_t)got[i]; }
    }
    for (i = 0; i < 3; i++) led[i] = L.midi[i];
}
/* CALM: what each bird that comes would sing: the note of one of the three that is off, else an octave of one, never a note that sounds already */
static void perch(void)
{
    static const int8_t UP[4] = {0, 12, -12, 24};
    int n = 0, k, i, j, m;
    for (k = 0; k < 4; k++) for (i = 0; i < 3 && n < 3; i++) {
        m = L.midi[i] + UP[k];
        if ((!k && P.on[i]) || m < 36 || m > 96) continue;
        for (j = 0; j < 4 && !(P.on[j] && L.midi[j] == m); j++) {}
        if (j < 4) continue;
        for (j = 0; j < n && L.gm[j] != m; j++) {}
        if (j < n) continue;
        L.gm[n] = (uint8_t)m; L.gof[n++] = (uint8_t)i;
    }
    while (n < 3) L.gm[n++] = 0;
}
static void look(void)                                         /* the chord and the melody where it is now */
{
    int i, c = col_();
    for (i = 0; i < 3; i++) L.chord[i] = (uint8_t)(c + STACK[P.stack % NSTACK][i]);
    lead_();
    L.midi[V_YOU] = (uint8_t)note_midi(mel_());
    perch();
}
static void ring_(int v, int vel, float x, float y)
{
    ev_t *e = &evq[evw & 31u];
    e->v = (uint8_t)v; e->vel = (uint8_t)vel; e->x = x; e->y = y;
    CP_PUBLISH(); evw++;
}
static void hit_up(int v, int lvl, int up, note_fn out)        /* lvl: 0..100 of its VEL; up: semitones over its note */
{
    if (!P.on[v]) return;
    if (v < 3) { int d = L.chord[v]; while (d > DEG - 1) d -= scale_()[0]; ring_(v, lvl, (float)d, L.y); }
    else ring_(v, lvl, L.x, L.y);
    out(v, L.midi[v] + up, P.o[v].vel * lvl / 100 < 1 ? 1 : P.o[v].vel * lvl / 100);
}
/* one of those: where the bird it sits with plays, by that one's VEL. chord: at the same moment as that bird, whose output on crow has one voice, so there it is silent */
static void sing(int g, int lvl, int up, int chord, note_fn out)
{
    const int i = L.gof[g] % 3;
    if (!L.gm[g] || (chord && P.on[i] && P.o[i].out == O_CROW)) return;
    { int d = L.chord[i]; while (d > DEG - 1) d -= scale_()[0]; ring_(V_G1 + g, lvl, (float)d, L.y); }
    out(i, L.gm[g] + up, P.o[i].vel * lvl / 100 < 1 ? 1 : P.o[i].vel * lvl / 100);
}
static void hit(int v, int lvl, note_fn out) { hit_up(v, lvl, 0, out); }
/* LINE: the chord's three and yours one at a time, for as long as it stays. k: the turn. By pitch, both octaves together;
 * a voice sent off leaves its gap */
static void line_hit(uint32_t k, note_fn out)
{
    const int w = 4 + L.flock;                                 /* (the birds that came sing after yours) */
    uint8_t at[14]; int i, j, n = P.octs > 1 ? 2 * w : w, o = P.order % OR_COUNT;
#define PITCH_(a) (((a) % w < 4 ? L.midi[(a) % w] : L.gm[(a) % w - 4]) + (a) / w * 12)
    for (i = 0; i < n; i++) {
        for (j = i; o != OR_BIRDS && j > 0 && PITCH_(at[j - 1]) > PITCH_(i); j--) at[j] = at[j - 1];
        at[j] = (uint8_t)i;
    }
    switch (o) {
    case OR_DOWN: i = n - 1 - (int)(k % (uint32_t)n); break;
    case OR_UD: i = (int)(k % (uint32_t)(2 * n - 2)); if (i >= n) i = 2 * n - 2 - i; break;
    case OR_RAND: i = (int)rnd_((uint32_t)n - 1u); if (i >= turn_at_) i++; if (i >= n) i = 0; break;   /* never the same place twice running */
    default: i = (int)(k % (uint32_t)n);
    }
    turn_at_ = i; j = at[i];
    if (j % w > 3) sing(j % w - 4, 70, j / w * 12, 0, out); else hit_up(j % w, j % w < 3 ? 80 : 100, j / w * 12, out);
#undef PITCH_
}
/* CALM. Stay in one place, by where you steer it, and a bird comes after CALM, another after as long again, three at most. Go gently and they stay on.
 * FAR_ columns or more within a beat, and they are off: two quick notes each, one after another, by the clock and not the step */
#define FAR_ 4                                                 /* (to tune by ear) */
#define BURST_S 0.055f
static uint8_t hx4[4], hy_, bq_m[6], bq_v[6], bq_n, bq_at; static uint32_t calm_; static float bq_t;
static void calm_none(void) { int i; L.flock = 0; L.near = 255; calm_ = 0; bq_n = bq_at = 0; L.off = 0; for (i = 0; i < 4; i++) hx4[i] = (uint8_t)rd_(L.tx); hy_ = (uint8_t)rd_(L.ty); }
static void calm_step(void)
{
    const int x = rd_(L.tx), y = rd_(L.ty), want = CALM16[P.calm % NCALM]; int i, far = 0, still = x == hx4[0] && y == hy_;
    for (i = 0; i < 4; i++) far |= abs_(x - hx4[i]) >= FAR_;
    for (i = 3; i > 0; i--) hx4[i] = hx4[i - 1];
    hx4[0] = (uint8_t)x; hy_ = (uint8_t)y; L.near = 255;
    if (!want) { L.flock = 0; calm_ = 0; return; }           /* (a burst begun goes on to its end) */
    if (far && L.flock) {
        bq_n = bq_at = 0; bq_t = 0;
        for (i = 0; i < L.flock; i++) if (L.gm[i]) { bq_v[bq_n] = bq_v[bq_n + 1] = L.gof[i]; bq_m[bq_n] = L.gm[i]; bq_m[bq_n + 1] = (uint8_t)(L.gm[i] + 12); bq_n += 2; }
        L.flock = 0; L.off = bq_n > 0;
    }
    if (!still || far) { calm_ = 0; return; }
    if (L.flock >= 3) return;
    if (++calm_ >= (uint32_t)want) { L.flock++; calm_ = 0; }
    if (L.flock < 3) L.near = (uint8_t)((uint32_t)want - calm_);
}
static void calm_burst(float dt, note_fn out)
{
    if (bq_at >= bq_n || (bq_t -= dt) > 0) return;
    { const int i = bq_v[bq_at] % 3, v = P.o[i].vel * 90 / 100; ring_(V_G1 + bq_at / 2, 100, L.x, L.y); out(i, bq_m[bq_at], v < 1 ? 1 : v); }
    if (++bq_at >= bq_n) L.off = 0;
    bq_t += BURST_S;
}
void eng_boot(void)
{
    int i;
    L.x = L.tx = 7; L.y = L.ty = 9; L.key = L.wake = L.rec = 0; L.at = L.n = 0;
    s16 = wat = wround = 0; seed = 0xCA2B1u; px_ = 7; py_ = 9; spill_ = was_hold = turn_at_ = 0; ox_ = oy_ = 0; evw = 0;
    led[0] = 57; led[1] = 60; led[2] = 64;
    for (i = 0; i < MV_COUNT; i++) mv[i] = 0;
    for (i = 0; i < NYZ; i++) { inside[i] = 0; L.zx[i] = -1; }
    calm_none(); late_here(); look();
}
void eng_start(void) { s16 = wat = wround = 0; spill_ = 0; L.key = 0; calm_none(); late_here(); }
void eng_scene(uint32_t moves, int wake)
{
    int i;
    s16 = wat = wround = 0; spill_ = 0; L.key = 0; was_hold = 0; ox_ = oy_ = 0; calm_none();
    L.wake = (uint8_t)(wake >= 1 && wake <= NWK && P.w[wake - 1].rec ? wake : 0);
    for (i = 0; i < MV_COUNT; i++) mv[i] = moves >> i & 1u;
    for (i = 0; i < NYZ; i++) { inside[i] = 0; L.zx[i] = -1; }
}
void eng_at(uint32_t n)                                        /* a wake goes on from where it would be; how often it has been round stays */
{
    s16 = n; spill_ = 0;
    if (L.wake) { const uint32_t len = P.w[L.wake - 1].n ? P.w[L.wake - 1].n : 8u; wat = n % len; }
}
void eng_nudge(int dx, int dy)
{
    if (L.wake && !L.rec) { ox_ += (float)dx; oy_ += (float)dy; ox_ = ox_ > 21.f ? 21.f : ox_ < -21.f ? -21.f : ox_; oy_ = oy_ > 21.f ? 21.f : oy_ < -21.f ? -21.f : oy_; }
    L.tx = lim_((float)(rd_(L.tx) + dx)); L.ty = lim_((float)(rd_(L.ty) + dy));
}
void eng_to(int x, int y) { eng_nudge(x < 0 ? 0 : x - rd_(L.tx), y < 0 ? 0 : y - rd_(L.ty)); }
void eng_wake(int k)                                           /* start it, or stop the one that swims */
{
    if (L.rec) return;
    if (L.wake == k + 1 || !P.w[k].rec) { L.wake = 0; return; }
    L.wake = (uint8_t)(k + 1); wat = wround = 0; ox_ = oy_ = 0;
}
void eng_rec(int k)                                            /* record; again: close the loop on the half bar, and play it */
{
    wake_t *w = &P.w[k];
    if (!L.rec) { w->rec = w->n = 0; L.wake = 0; L.rec = (uint8_t)(k + 1); L.n = 0; return; }
    w = &P.w[L.rec - 1];
    if (w->rec) while (w->rec & 7u) { w->xy[w->rec][0] = w->xy[w->rec - 1][0]; w->xy[w->rec][1] = w->xy[w->rec - 1][1]; w->rec++; }
    w->n = w->rec;
    L.wake = w->rec ? L.rec : 0; L.rec = 0; wat = wround = 0; ox_ = oy_ = 0;
}
static void swim_wake(void)
{
    const wake_t *w = &P.w[L.wake - 1];
    uint32_t n = w->n ? w->n : 8u, i, h;
    int a;
    if (!w->rec) { L.wake = 0; return; }
    if (wat >= n) { wat = 0; wround++; }
    if (w->fade && wround >= w->fade) { L.wake = 0; return; }  /* the water is flat again */
    i = wat % w->rec;
    L.at = (uint16_t)wat; L.n = (uint16_t)n; L.round = (uint8_t)(wround % DEG); wat++;
    ox_ -= ox_ * (float)w->pull * 0.005f; oy_ -= oy_ * (float)w->pull * 0.005f;
    h = (i * 2654435761u) >> 24;                               /* FADE: more strokes lost each time round */
    if (w->fade && h * w->fade < wround * 256u) return;
    a = ((int)w->xy[i][0] + ((int)w->drift - 4) * (int)(wround % DEG)) % DEG;
    if (a < 0) a += DEG;
    L.tx = lim_((float)a + ox_); L.ty = lim_((float)w->xy[i][1] + oy_);
}
static void yuzus(note_fn out)                                 /* rung, once, on the way in */
{
    int i;
    for (i = 0; i < NYZ; i++) {
        const yuzu_t *z = &P.z[i];
        float dx, dy, q;
        if (!z->on) { inside[i] = 0; L.zx[i] = -1; continue; }
        if (L.zx[i] < 0 || !z->goes) L.zx[i] = z->x;
        dx = L.zx[i] - L.x; dy = (float)z->y - L.y; q = dx * dx + dy * dy;
        if (q > 5.f) inside[i] = 0;
        if (q > 2.9f || inside[i]) continue;
        inside[i] = 1;
        ring_(V_BELL, i, L.zx[i], z->y);
        if (z->key) { L.key = (uint8_t)((L.key + z->by) % 12u); look(); }   /* (BY is + 12 already) */
        else { L.midi[V_BELL] = (uint8_t)note_midi(z->note + scale_()[0]); out(V_BELL, L.midi[V_BELL], z->vel); }
    }
}
void eng_step(note_fn out)
{
    uint32_t s = s16++, r = RATE16[P.rate % NRATE];
    int q = s % r == 0, moved, i;
    if (L.rec) {
        wake_t *w = &P.w[L.rec - 1];
        w->xy[w->rec][0] = (uint8_t)rd_(L.tx); w->xy[w->rec][1] = (uint8_t)rd_(L.ty);
        L.n = ++w->rec;
        if (w->rec >= WMAX) eng_rec(0);
    } else if (L.wake) swim_wake();
    for (i = 0; i < NYZ; i++) if (P.z[i].on && P.z[i].goes && L.zx[i] >= 0) { L.zx[i] += 0.0625f; if (L.zx[i] > DEG - 1) L.zx[i] = 0; }
    calm_step(); i = late_c; late_step(); look();
    moved = twin_() == TW_LATE ? late_c != i : rd_(L.x) != px_; px_ = rd_(L.x); py_ = rd_(L.y);
    switch (how_()) {
    case H_CHORD:
        if (q && (s % (r * 2u) == 0 || moved)) { for (i = 0; i < 3; i++) hit(i, 80, out); for (i = 0; i < L.flock; i++) sing(i, 70, 0, 1, out); }
        if (q) hit(V_YOU, 100, out);
        break;
    case H_SPILL:
        if (s % (r * 4u) == 0) spill_ = spn_ = L.flock ? 4 : 3;
        if (spill_ > 0) { i = spn_ - spill_--; if (i < 3) hit(i, 80, out); else for (i = 0; i < L.flock; i++) sing(i, 70, 0, 0, out); }
        if (q) hit(V_YOU, 100, out);
        break;
    case H_LINE:
        if (q) line_hit(s / r, out);
        break;
    default:
        if (q) {
            i = (int)rnd_(5u + L.flock);
            if (i == 3) L.midi[V_YOU] = (uint8_t)note_midi(mel_() + (int)rnd_(3));
            if (i < 4) hit(i, i < 3 ? 70 : 100, out); else if (i > 4) sing(i - 5, 70, 0, 0, out);
        }
    }
    yuzus(out);
}
void eng_run(float dt, int playing, note_fn out)
{
    float k = dt * 6.2f, dx = L.tx - L.x, dy = L.ty - L.y;
    if (k > 1.f) k = 1.f;
    L.x += dx * k; L.y += dy * k;
    if (!playing) late_here(); else { L.wx += ((float)late_x - L.wx) * k; L.wy += ((float)late_y - L.wy) * k; }
    if (playing) { calm_burst(dt, out); return; }
    if (L.flock || bq_n || calm_) calm_none();                 /* (stopped: they are gone, without a sound) */
    if (dx * dx < 0.16f && dy * dy < 0.16f) {                  /* stopped: heard where it arrives */
        int x = rd_(L.x), y = rd_(L.y), m = x != px_, i;
        if (!m && y == py_) return;
        px_ = x; py_ = y; look();
        if (m) for (i = 0; i < 3; i++) hit(i, 80, out);
        hit(V_YOU, 100, out);
        yuzus(out);
    }
}
static int has(const int *iv, int n) { return iv[0] == n || iv[1] == n; }
int chord_name(char *b)
{
    static const char NN[] = "C C#D D#E F F#G G#A A#B ";
    int r = note_midi(L.chord[0]), iv[2], n = 0;
    const char *t;
    iv[0] = (note_midi(L.chord[1]) - r + 48) % 12; iv[1] = (note_midi(L.chord[2]) - r + 48) % 12;
    b[n++] = NN[r % 12 * 2]; if (NN[r % 12 * 2 + 1] != ' ') b[n++] = NN[r % 12 * 2 + 1];
    t = has(iv, 3) && has(iv, 6) ? "DIM" : has(iv, 3) ? "M" : has(iv, 4) && has(iv, 8) ? "+" : has(iv, 4) ? "" :
        has(iv, 5) && has(iv, 10) ? "4TH" : has(iv, 7) && has(iv, 2) ? "5/9" : has(iv, 7) ? "5" : has(iv, 2) ? "2" : "";
    while (*t) b[n++] = *t++;
    b[n] = 0;
    return n;
}
