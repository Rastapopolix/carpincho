/* SPDX-License-Identifier: GPL-3.0-only
 * The pond, drawn: the approved boards' own shapes and timings, 120 x 120 dots in Tessera's Mono look. Part of ui.c.
 * fb's bytes: 0 paper, 1 ink, 2 dim, 3 faint, 4..6 a bird's ink (MOSAIC; else ink), 7 the accent. */
#include "mo_font.h"
#include "sprites.h"
#include "mark.h"
#include "about_qr.h"
#ifdef CP_WIDE                                                 /* (the browser: the project page's wide pond too) */
static int W = 120;
#define FB_N (240 * 120)
#else
#define W 120
#define FB_N (120 * 120)
#endif
#define HGT 120
uint8_t fb[FB_N] CP_POOL;
static float tt;                                               /* seconds, a thirtieth a picture */
static float X_, Y_, dive_;                                    /* where it is; how far under, eased */
static int dir_ = 1, moving;
static struct { float x, y, r; uint8_t v, on; } rg[9]; static uint32_t rgn, evr;
static float hop_[8], zhit[NYZ];
/* one water: what floats goes with it, and what swims is seen against it. cam_: how far the coast went by since the last picture
 * (+: the scenery goes left), nearer water faster; wx_: the sum. A swimmer keeps its last wash on the water, in 1/16 dots */
#define WASH 22
typedef struct { float x, y, v, face, ph, last, pushx; struct { int16_t x, y; int8_t nx, ny; uint8_t age; } w[WASH]; uint8_t n; } swim_t;
static swim_t sw_[2] CP_POOL;
static float cam_, wx_, lag_, zo[NYZ], zv[NYZ];
static int hz_ = 50;                                           /* the shore's row */
static int top_, bot_;

static int fl(float v) { int i = (int)v; return v < (float)i ? i - 1 : i; }
static int rd(float v) { return fl(v + 0.5f); }
static float fsin(float a) { return turn_sin(a * 0.15915494f); }
static float fcos(float a) { return fsin(a + 1.5707963f); }
static float hash(int a, int b)
{
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ h >> 13) * 1274126177u;
    return (float)((h ^ h >> 16) >> 8) * (1.f / 16777216.f);
}
static void px(int x, int y, int c) { if (x >= 0 && y >= 0 && x < W && y < HGT) fb[y * W + x] = (uint8_t)c; }
static void pf(float x, float y, int c) { px((int)x, (int)y, c); }
static void fill(int x, int y, int w, int h, int c) { int i, j; for (j = 0; j < h; j++) for (i = 0; i < w; i++) px(x + i, y + j, c); }
static void frame(int x, int y, int w, int h, int c) { fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c); }
static int tw(const char *s) { int n = 0; while (s[n]) n++; return n ? n * 6 - 1 : 0; }
static void glyph(char ch, int x, int y, int c, int k)
{
    int r, b;
    if (ch < 32 || ch > 122) return;
    for (r = 0; r < 7; r++) for (b = 0; b < 5; b++) if (MO_FONT[ch - 32][r] & (16 >> b)) fill(x + b * k, y + r * k, k, k, c);
}
static void text(const char *s, int x, int y, int c) { for (; *s; s++, x += 6) glyph(*s, x, y, c, 1); }
static void inv(const char *s, int x, int y, int c) { fill(x - 1, y - 1, tw(s) + 2, 9, c); text(s, x, y, 0); }
static int vi(int v) { return 4 + v; }
static char at_(const spr_t *s, int i, int j, int f) { return i < 0 || j < 0 || i >= s->w || j >= s->h ? ' ' : s->px[j * s->w + (f ? s->w - 1 - i : i)]; }
static void spr(int n, int x, int y, int f, int c)             /* a clear dot all round it; c: 0 its own inks */
{
    const spr_t *s = &SPR[n];
    int i, j;
    for (j = -1; j <= s->h; j++) for (i = -1; i <= s->w; i++) {
        char ch = at_(s, i, j, f);
        if (ch == '#') px(x + i, y + j, c ? c : 1);
        else if (ch == 'o') px(x + i, y + j, c ? c : 2);
        else if (ch == '.' || at_(s, i + 1, j, f) != ' ' || at_(s, i - 1, j, f) != ' ' || at_(s, i, j + 1, f) != ' ' || at_(s, i, j - 1, f) != ' ') px(x + i, y + j, 0);
    }
}
static float par(float y) { float u = (y - (float)hz_) / 60.f; return 1.f + 1.2f * (u < 0 ? 0 : u > 1.f ? 1.f : u); }
static void scroll(float c) { cam_ = c; wx_ += c; if (wx_ > 60000.f || wx_ < -60000.f) wx_ = 0; }
static void sprq(int n, float cx, int y, int f, int c, float q)   /* spr, its middle at cx, as narrow as a turn shows it (q 0 .. 1) */
{
    const spr_t *s = &SPR[n];
    int w = rd((float)s->w * q), i, j, x = rd(cx - (float)w * 0.5f);
    if (w < 1) return;
    for (j = -1; j <= s->h; j++) for (i = -1; i <= w; i++) {
        int k = i < 0 ? -1 : i >= w ? s->w : i * s->w / w, a = i <= 0 ? -1 : (i - 1) * s->w / w, b = i >= w - 1 ? s->w : (i + 1) * s->w / w;
        char ch = at_(s, k, j, f);
        if (ch == '#') px(x + i, y + j, c ? c : 1);
        else if (ch == 'o') px(x + i, y + j, c ? c : 2);
        else if (ch == '.' || at_(s, b, j, f) != ' ' || at_(s, a, j, f) != ' ' || at_(s, k, j + 1, f) != ' ' || at_(s, k, j - 1, f) != ' ') px(x + i, y + j, 0);
    }
}
static void dash(int y) { int x; for (x = 0; x < W; x += 2) px(x, y, 2); }

/* ---- the knobs: Tessera's grammar. An amount is a dial, a choice a box, the one being turned inverted ---- */
static float knob_t[4];
#include "row.h"
static int row_n[4]; static char row_box[4], row_v[4][8];       /* the row as it is told: how wide each word is, whether it is a box, the word. row_draw() draws the boxes once all are known */
static void row_put(int i, const char *v, int n, int box) { int k = 0; for (; v[k] && k < 7; k++) row_v[i][k] = v[k]; row_v[i][k] = 0; row_n[i] = n; row_box[i] = (char)box; }
static void label(int cx, const char *l, int hot) { text(l, cx - (tw(l) >> 1), 12, hot ? 7 : 2); }
static void dial(int i, const char *l, const char *v, int at)  /* at: 0..1000 */
{
    int cx = 15 + i * 30, hot = knob_t[i] > 0, vx = cx - (tw(v) >> 1), a, c = hot ? 7 : 1;
    float t = (135.f + 0.27f * (float)at) * 0.01745329f;
    row_put(i, "", 15, 0);
    label(cx, l, hot);
    if (hot) inv(v, vx, 39, 7); else text(v, vx, 39, 1);
    for (a = 0; a < 64; a++) px(rd((float)cx + 7.f * fcos((float)a * 0.09817477f)), rd(28.f + 7.f * fsin((float)a * 0.09817477f)), c);
    for (a = 0; a <= 7; a++) px(rd((float)cx + (float)a * fcos(t)), rd(28.f + (float)a * fsin(t)), c);
}
static void list(int i, const char *l, const char *v)
{
    label(15 + i * 30, l, knob_t[i] > 0); row_put(i, v, tw(v), 1);
}
static void row_draw(void)
{
    int i, x[4], w[4]; row_fit(row_n, row_box, x, w);
    for (i = 0; i < 4; i++) {
        const int hot = knob_t[i] > 0;
        if (row_n[i] && row_box[i]) { if (hot) fill(x[i], 21, w[i], 15, 7); else frame(x[i], 21, w[i], 15, 1); text(row_v[i], x[i] + ((w[i] - row_n[i]) >> 1), 25, hot ? 0 : 1); }
        row_n[i] = 0;
    }
}
/* the foot: the page and those beside it, an arrow where SELECT finds more */
static void arrow(int x, int right) { int i; for (i = 0; i < 3; i++) fill(x + (right ? i : 2 - i), 113 + i, 1, 5 - 2 * i, 1); }
static void foot(int set, int on)
{
    static const char *const T[4][4] = {{"POND", "LINE", "WAKE", "YUZU"}, {"HARM", "SCALE", "VOICE", 0}, {"WATER", "OUT", "CLOCK", 0}, {"SCENES", 0, 0, 0}};
    int i, x = set ? 7 : 2;
    fill(0, 109, 120, 11, 0); fill(0, 109, 120, 1, 1);
    if (set) arrow(1, 0);
    if (set < 3) arrow(116, 1);
    for (i = 0; i < 4 && T[set][i]; i++) { if (i == on) inv(T[set][i], x, 112, 1); else text(T[set][i], x, 112, 2); x += tw(T[set][i]) + 5; }
}

/* ---- the far shore ---- */
#include "land.c"

/* ---- the water ---- */
static float sx(float d) { return (6.f + d * 5.1f) * (float)W / 120.f; }
static float sy(float d) { return (float)bot_ - (float)(bot_ - top_) * d / (DEG - 1); }
static void water(int top, int bot)                            /* its own dashes, slow; longer and further apart near you */
{
    int y = top + 3, row = 0, z = W + 10, x, i;
    while (y < bot) {
        float u = (float)(y - top) / (float)(bot - top);
        int len = 2 + rd(u * 4.f), gap = 19 + rd(u * 8.f), off = fl(hash(row, 7) * (float)gap + tt * (1.2f + u * 2.f) * (row & 1 ? 1.f : -1.f) - wx_ * par((float)y));
        for (x = -gap; x < z; x += gap) {
            int at = ((x + off + fl(hash(row, x + 99) * 9.f)) % z + z) % z - 5;
            for (i = 0; i < len; i++) px(at + i, y, 3);
        }
        y += 4 + rd(u * 3.f); row++;
    }
}
static void ripples(int top, int bot)                          /* the pond's: a few, faint, so the coast's going by shows on the water */
{
    int y = top + 5, row = 0, i, k;
    for (; y < bot; y += 9 + row, row++) for (k = 0; k < (W > 120 ? 6 : 3); k++) {
        int z = W + 16, at = fl(hash(row, k + 3) * (float)z + tt * (row & 1 ? 1.1f : -0.9f) - wx_ * par((float)y)) % z, n = 3 + row / 2;
        if (at < 0) at += z;
        for (i = 0; i < n; i++) px(at - 8 + i, y, 3);
    }
}
static void ring(float cx, float cy, float k, int v, int top, int bot)
{
    int i, n = (int)(k * 6.f), c = v == V_BELL ? 1 : k < 9.f ? 1 : k < 17.f ? 2 : 3;
    if (n < 14) n = 14;
    for (i = 0; i < n; i++) {
        float a; int x, y;
        if (k > 8.f && i % (k > 16.f ? 4 : 3) == 0) continue;
        a = (float)i / (float)n * 6.283f; x = rd(cx + k * fcos(a)); y = rd(cy + k * 0.42f * fsin(a));
        if (y > top && y < bot) px(x, y, c < 3 && v < 3 && P.ink >= INK_MOSAIC ? vi(v) : c);
    }
}
static void rings(int top, int bot) { int i; for (i = 0; i < 9; i++) if (rg[i].on) ring(rg[i].x, rg[i].y, rg[i].r, rg[i].v, top, bot); }
static int notes_n(void) { return scale_()[0]; }
static float lean(float x)                                     /* a reed: back as the coast goes by, aside as it swims close */
{
    float l = -cam_ * 0.6f, d = x - sw_[0].x;
    if (sw_[0].last == tt && sw_[0].y > (float)(bot_ - 12) && d < 20.f && d > -20.f) l += sw_[0].pushx * (1.f - (d < 0 ? -d : d) * 0.05f);
    return l < -2.f ? -2.f : l > 2.f ? 2.f : l;
}
static int reed_of(int v) { int d = L.chord[v]; while (d > DEG - 1) d -= notes_n(); return d; }
static void reeds(int base)                                    /* a reed a note of the scale: the chord's stand up lit */
{
    int d, k, v, n = notes_n();
    for (d = 0; d < DEG; d++) {
        int x = rd(sx((float)d)), h, sw = rd(fsin(tt * 1.1f + (float)d * 0.6f) * 0.7f + lean(sx((float)d))), lit = -1;
        for (v = 0; v < 3; v++) if (reed_of(v) == d && P.on[v]) { lit = v; break; }
        h = lit >= 0 ? 11 + (hop_[lit] > 0 ? 2 : 0) : d % n == 0 ? 6 : 4;
        for (k = 0; k < h; k++) px(x + (k * 5 > h * 3 ? sw : 0), base - k, lit >= 0 ? vi(lit) : d % n == 0 ? 2 : 3);
        if (lit >= 0) { fill(x - 1 + sw, base - h - 1, 3, 4, vi(lit)); px(x + sw, base - h - 2, vi(lit)); }
    }
}
static void posts(void)
{
    int d, m = rd(Y_);
    for (d = 0; d < DEG; d++) { int y = rd(sy((float)d)); if (d == m) fill(0, y, 3, 1, 1); else if (d % 7 == 0) fill(0, y, 2, 1, 2); }
}
/* its wash: marks left on the water where its tail went, opening either side, fading, going with the water; so it bends as it turns */
static void wash(swim_t *s, float x, float y, int d, int ghost)
{
    float u, vx, vy, m, a; int i, k = s->n % WASH;
    if (tt - s->last > 0.05f || tt < s->last || x - s->x > 14.f || s->x - x > 14.f) { for (i = 0; i < WASH; i++) s->w[i].age = 255; s->x = x; s->y = y; s->v = 0; s->face = (float)d; }
    vx = x - s->x + cam_ * par(y); vy = y - s->y;                /* (against the water, not the picture) */
    m = (vx < 0 ? -vx : vx) + (vy < 0 ? -vy : vy) * 1.6f; s->v += (m - s->v) * 0.3f; s->pushx += (vx * 1.4f - s->pushx) * 0.2f;
    s->x = x; s->y = y; s->last = tt; s->ph += 0.087f + s->v * 0.16f;
    s->face += (float)d * 0.4f; if (s->face * (float)d > 1.f) s->face = (float)d;
    for (i = 0; i < WASH; i++) if (s->w[i].age < 40) {
        s->w[i].age++; s->w[i].x = (int16_t)rd((float)s->w[i].x - cam_ * par((float)s->w[i].y * 0.0625f) * 16.f);
    }
    if (m > 0.35f) {
        u = 1.f / (m + 0.001f); a = (float)d * -13.f * (s->face * (float)d);
        s->w[k].x = (int16_t)rd((x + a) * 16.f); s->w[k].y = (int16_t)rd((y + 2.f) * 16.f); s->w[k].nx = (int8_t)rd(-vy * u * 20.f); s->w[k].ny = (int8_t)rd(vx * u * 7.f); s->w[k].age = 0; s->n++;
        if (s->n >= WASH * 5) s->n = (uint8_t)(s->n - WASH);
    }
    for (i = 0; i < WASH; i++) if (s->w[i].age < 34) {
        int g = s->w[i].age, r; float X = (float)s->w[i].x * 0.0625f, Y = (float)s->w[i].y * 0.0625f, o = X > x ? X - x : x - X, nx = (float)s->w[i].nx * 0.05f, ny = (float)s->w[i].ny * 0.05f;
        o = o * 0.36f - 4.f; if (o < (float)g * 0.3f) o = (float)g * 0.3f; o = o > 14.f ? 15.f : o + 1.f;   /* (a V: as wide as it is far behind) */
        k = ghost ? 3 : g < 9 ? 1 : g < 21 ? 2 : 3;
        for (d = -1; d <= 1; d += 2) { int qx = rd(X + nx * o * (float)d), qy = rd(Y + ny * o * (float)d); if (qy > hz_) for (r = g < 21 ? 1 + (int)(s->v * 0.5f) : 0; r >= 0; r--) px(qx + r, qy, k); }
    }
}
/* swimming: nose the way it goes, the three birds on its back, its wash behind; under, only its eyes and ears */
static void beast(float x, float y, int d, int wake, int ghost)
{
    swim_t *s = &sw_[ghost];
    int f, c = ghost ? 3 : 0, i, k, rx = rd(x), ry = rd(y), half, t, w0;
    float dv = ghost ? 0 : dive_, q;
    (void)wake; wash(s, x, y, d, ghost);
    f = s->face < 0; q = f ? -s->face : s->face; q = q < 0.45f ? 0.45f : q; half = rd(17.f * q); t = ry - 12 + (fsin(s->ph) > 0.3f);
    if (!ghost && s->v < 0.25f) {                              /* resting: a slow swell from its sides */
        float r = tt * 0.45f; r -= (float)(int)r;
        for (i = 0; i < 48; i++) if (i % 4 != 3) { float a = (float)i * 0.1309f; int yy = ry + 3 + rd((3.f + r * 5.f) * fsin(a)); if (yy > ry + 2) px(rx + rd((19.f + r * 11.f) * fcos(a)), yy, r < 0.5f ? 2 : 3); }
    }
    w0 = fl(wx_ * par(y) - tt * 3.f);                          /* the waterline: the water's own dashes, so they stream past as it goes */
    k = rd(s->v * 2.f); if (k > 7) k = 7;
    if (dv > 0.6f) {
        sprq(S_DIVE, x + (f ? -5.f : 6.f) * q, t + 9, f, c, q);
        for (i = -half + 2 - (f ? 0 : k); i < half - 2 + (f ? k : 0); i++) if (((rx + i + w0) % 6 + 6) % 6 != 5) px(rx + i, ry + 2, c ? c : 1);
        return;
    }
    { int z = rd(dv * 7.f);
      sprq(S_SWIM, x + (f ? 1.f : 0), t + z, f, c, q);
      if (z) fill(rx - half - 1, t + 15, half * 2 + 2, z + 1, 0);
      for (i = -half - 2 - (f ? 0 : k); i <= half + 2 + (f ? k : 0); i++) if (((rx + i + w0) % 7 + 7) % 7 < 5) px(rx + i, t + 15, c ? c : 1);
      for (i = -half + 4 - (f ? 0 : k); i <= half - 4 + (f ? k : 0); i++) if (((rx + i + 3 + w0) % 6 + 6) % 6 < 3) px(rx + i, t + 17, c ? c : 2);
      if (!ghost) for (i = 0; i < 3; i++) if (P.on[i]) {
        static const uint8_t U[3] = {2, 7, 12}, D[3] = {5, 4, 5};
        int up = hop_[i] > 0;
        sprq(up ? S_HOP : S_BIRD, x + (f ? 1.f : -1.f) * (float)(14 - U[i]) * q, t + z + D[i] - (up ? 3 : 0), f, vi(i), q < 0.8f ? 0.7f : 1.f);
      } }
}
/* CALM's birds. They come over from the shore in the last beat before they land, sit where the three don't, and startled they are off, each its own way */
static float gone_t = 9.f, gone_x[3], gone_y[3]; static int gone_n, sat_;   /* seconds since they went, from where, how many; how many sat in the last picture */
static void flock_step(float dt)
{
    if (L.flock < sat_) { gone_n = sat_; gone_t = 0; ld_still = 0; ld_stars = 4.f; }   /* (and the stars with them) */
    sat_ = L.flock; if (gone_t < 9.f) gone_t += dt;
}
static void flock(float bx, float by, float dv)
{
    static const int8_t SEAT[3][2] = {{10, -1}, {-17, 6}, {-7, 1}}, OFF_[3][2] = {{38, -40}, {-46, -34}, {52, -26}};   /* on the head, by the tail, on the middle one of the three */
    const int f = sw_[0].face < 0, flap = (int)(tt * 10.f); int i, n = L.flock; const float q = f ? -sw_[0].face : sw_[0].face; const int t = rd(by) - 12 + (fsin(sw_[0].ph) > 0.3f) + rd(dv * 7.f);
    for (i = 0; i < 3; i++) {
        float x = bx + (f ? -1.f : 1.f) * (float)SEAT[i][0] * q - 2.f, y = (float)(t + SEAT[i][1]);
        if (i < n) { const int up = hop_[V_G1 + i] > 0; if (dv < 0.6f) spr(up ? S_HOP : S_BIRD, rd(x), rd(y) - (up ? 3 : 0), f, vi(L.gof[i] % 3)); gone_x[i] = x; gone_y[i] = y; }
        else if (i == n && L.near <= 4 && playing && dv < 0.6f) { float u = ((float)L.near - (float)run_phase() * (1.f / 256.f)) * 0.25f; if (u < 0) u = 0; if (rd(y - u * 34.f) > 9) spr(flap & 1 ? S_HOP : S_BIRD, rd(x + u * 46.f), rd(y - u * 34.f), 1, vi(i)); }
    }
    if (gone_t < 1.1f) for (i = 0; i < gone_n && i < 3; i++) { const float x = gone_x[i] + (float)OFF_[i][0] * gone_t * 1.6f, y = gone_y[i] + (float)OFF_[i][1] * gone_t * 1.5f; if (y > 10.f) spr((flap + i) & 1 ? S_HOP : S_BIRD, rd(x), rd(y), OFF_[i][0] < 0, vi(i)); }
}
static float beast_q(void) { float q = sw_[0].face < 0 ? -sw_[0].face : sw_[0].face; return q < 0.45f ? 0.45f : q; }
static void mirror(int n, float cx, int y0, int f, int rows, int foot, float q)   /* a sprite's own reflection, rippling as the shore's do */
{
    const spr_t *s = &SPR[n];
    int i, j, w = rd((float)s->w * q), l = rd(cx - (float)w * 0.5f);
    for (j = 0; j < rows && y0 + j < foot; j++) {
        int sh = ((int)ld_rip + j / 2) % 3 - 1;
        for (i = 0; i < w; i++) if (at_(s, i * s->w / w, s->h - 2 - j, f) == '#' && !((l + i + y0 + j) & 1)) px(l + i + sh, y0 + j, 3);
    }
}
static void path(const wake_t *w)
{
    int i, k;
    for (i = 1; i < w->rec; i++) {
        float x0 = sx(w->xy[i - 1][0]), y0 = sy(w->xy[i - 1][1]), dx = sx(w->xy[i][0]) - x0, dy = sy(w->xy[i][1]) - y0, m = dx < 0 ? -dx : dx, h = dy < 0 ? -dy : dy;
        int n;
        if (h > m) m = h;
        n = m < 1.f ? 1 : (int)m;
        for (k = 0; k < n; k += 2) pf(x0 + dx * (float)k / (float)n, y0 + dy * (float)k / (float)n, 2);
    }
}
static int twin(void) { return mv[MV_TWIN] ? (P.twin ? TW_OFF : TW_SIDE) : P.twin; }
/* the lotus: when the chord is home and stays, a leaf, a bud, then the flower, clear of the chord's reeds; it closes as you leave */
static const char *const LOTUS[3][7] = {{"", "", "", "", "", "    #    ", "   ###   "}, {"", "", "    #    ", "   ###   ", "  ## ##  ", "  #   #  ", "   ###   "},
    {"    #    ", "  # # #  ", "  ## ##  ", "# # # # #", "## # # ##", " ## # ## ", "  #####  "}};
static float lo_, lo_x; static int lo_left;                    /* 0 .. 1 open; its place, moored as the yuzu are */
static void lotus(int foot)
{
    int i, r, c, s = lo_ < 0.35f ? 0 : lo_ < 0.7f ? 1 : 2, x = (lo_left ? 22 : W - 28) + rd(lo_x), y = foot - 13, w = 3 + rd(lo_ * 12.f);
    if (lo_ <= 0) return;
    if (w > 8) w = 8;
    for (c = -w; c <= w; c++) { px(x + c, y + 1, c < 6 && c > -7 ? 2 : 0); if (c != 4 && c != 5) px(x + c, y + 2, 2); if (c > 2 - w && c < w - 1) px(x + c, y + 3, 3); }
    if (lo_ > 0.12f) for (r = 0; r < 7; r++) for (i = 0; LOTUS[s][r][i]; i++) if (LOTUS[s][r][i] == '#') px(x + i - 4, y - 6 + r, s ? vi(1) : 2);
}
/* left alone a while, a yuzu settles on its head; it tumbles off when it swims or dives */
static float hdy_, hdf_, hdx_, hy0_;                              /* seconds it has been there; seconds since it fell, from where */
static void head_yuzu(float bx, float by)
{
    float x = bx + sw_[0].face * 6.f, y = by - 15.f + (fsin(sw_[0].ph) > 0.3f ? 1.f : 0), d;
    if (hdy_ > 0) { d = hdy_ < 0.45f ? (0.45f - hdy_) * 60.f : hdy_ < 0.6f ? 2.f : 0; spr(S_YUZU, rd(x) - 3, rd(y - d), 0, 0); hdx_ = x; hy0_ = y; }
    else if (hdf_ < 0.9f) {
        float u = hdf_ < 0.35f ? hdf_ : 0.35f, o = sw_[0].face * -16.f * u / 0.35f; int yy = rd(hy0_ - 26.f * u + 170.f * u * u);
        spr(S_YUZU, rd(hdx_ + o) - 3, yy + (hdf_ > 0.35f ? (int)((hdf_ - 0.35f) * 12.f) : 0), hdf_ > 0.2f, hdf_ > 0.6f ? 3 : 0);
        if (hdf_ > 0.35f) ring(hdx_ + o, (float)yy + 5.f, (hdf_ - 0.35f) * 22.f, V_BELL, hz_, HGT);
    }
}
static void pond_view(int top, int bot, int reed)
{
    int i, k, tn = twin();
    int H = W > 120 ? 38 : top < 9 ? 46 : 50;                  /* the shore's row: the dials stand where the sky was, the water never moves */
    float bx = sx(X_) + lag_;                                  /* (the coast going by carries it off its place a moment; it swims back) */
    if (bx < 14.f) bx = 14.f;
    if (bx > (float)W - 14.f) bx = (float)W - 14.f;
    hz_ = H; top_ = H + 10; bot_ = bot - (reed ? 17 : 7);
    if (top < 49) land_view(top < 0 ? 0 : top + 1, H, bot - (reed ? 14 : 1)); else fill(0, H, W, 1, vi(2));
    ripples(H, bot - (reed ? 16 : 3)); rings(H, bot); posts();
    if (L.rec || L.wake) path(&P.w[(L.rec ? L.rec : L.wake) - 1]);
    for (i = 0; i < NYZ; i++) if (P.z[i].on) {
        int x = rd(sx(L.zx[i] < 0 ? P.z[i].x : L.zx[i])), y = rd(sy(P.z[i].y));
        float j = fsin(tt * 1.7f + (float)P.z[i].x * 1.9f), r = zv[i] < 0 ? -zv[i] : zv[i];   /* (it bobs, is pushed as it swims by, and rolls back) */
        x += rd(zo[i]); spr(S_YUZU, x - 3, y - 4 + (j > 0) - (zhit[i] > 6.f ? 2 : 0), zv[i] < -0.3f, 0);
        for (k = -4 - (j > 0) - (r > 0.4f); k < 4 + (j > 0) + (r > 0.4f); k++) if (r < 0.4f || ((x + k + fl(tt * 6.f)) & 3)) px(x + k, y + 3, 2);
    }
    if (reed) { lotus(bot); reeds(bot - 1); }
    if (dive_ < 0.2f) mirror(S_SWIM, bx, rd(sy(Y_)) + 6, sw_[0].face < 0, 10, bot - (reed ? 14 : 4), beast_q());
    if (tn == TW_SIDE) beast(sx(DEG - 1 - X_), sy(Y_), -dir_, moving, 1);
    if (tn == TW_LATE) { static int d_ = 1; static float was; const float x = L.wx; if (x > was + 0.02f) d_ = 1; else if (x < was - 0.02f) d_ = -1; was = x; beast(sx(x), sy(L.wy), d_, moving, 1); }
    if (tn == TW_DEEP) beast(sx(X_), sy(DEG - 1 - X_), dir_, moving, 1);
    beast(bx, sy(Y_), cam_ > 0.6f ? 1 : cam_ < -0.6f ? -1 : dir_, moving, 0);
    flock(bx, sy(Y_), dive_);
    if (reed) head_yuzu(bx, sy(Y_));
}
static void legs(int y, float q)                               /* the waterline it stands in */
{
    int x;
    fill(24, y, 74, 8, 0);
    for (x = 20; x < 102; x++) {
        if ((x + (int)q) % 9 < 6) px(x, y, 1);
        if (x > 28 && x < 94 && (x + 700 - (int)(q * 0.7f) % 700) % 7 < 4) px(x, y + 2, 2);
        if (x > 36 && x < 86 && (x + (int)(q * 0.5f)) % 8 < 3) px(x, y + 4, 3);
    }
}
#ifdef CP_WIDE
static void three(int x, int y) { int i; for (i = 0; i < 3; i++) spr(S_BIRD, x + i * 8, y + (i == 0), 0, vi(i)); }
#endif
static int mark_at(int x, int y) { return MARK[(y * 120 + x) >> 2] >> (6 - 2 * (x & 3)) & 3; }
/* ABOUT's second picture: the code that opens the manual, dark on light, night or day: six pixels a module, four modules clear round it, the way on under it */
static void qr_view(void)
{
    const int day = P.day, light = day ? 0 : 1, dark = day ? 1 : 0; int x, y;
    fill(0, 0, 120, 120, light);
    for (y = 0; y < ABOUT_QR_N; y++) for (x = 0; x < ABOUT_QR_N; x++)
        if (ABOUT_QR[y] >> (ABOUT_QR_N - 1 - x) & 1u) fill(16 + 3 * x, 12 + 3 * y, 3, 3, dark);
    text("KNOB 1 > THE MARK", 60 - tw("KNOB 1 > THE MARK") / 2, 112, dark);
}
/* its first: the build, the load, and who made it */
static const char *num(int v);
static void words(void)
{
    static const char *const BY[] = {"BY THEO DAINIS", "ON TESSERA'S", "PLATFORM, FROM", "MELODEE, FELUCCA"}; int i;
    text("CARPINCHO", 60 - tw("CARPINCHO") / 2, 14, 1); text(CP_BUILD, 60 - tw(CP_BUILD) / 2, 28, 2);
    if (host_cpu) { const char *n = num(host_cpu); const int x = 60 - (tw(n) + 36) / 2; text("LOAD", x, 39, 2); text(n, x + 30, 39, 2); text("%", x + 31 + tw(n), 39, 2); }
    for (i = 0; i < 120; i += 2) px(i, 53, 2);
    for (i = 0; i < 4; i++) text(BY[i], 60 - tw(BY[i]) / 2, 60 + 10 * i, i ? 2 : 1);
    text("GPL-3.0", 60 - tw("GPL-3.0") / 2, 100, 2); { const char *t = host_on ? "KNOB 1 > USB HOST" : "KNOB 1 > MANUAL"; text(t, 60 - tw(t) / 2, 112, 2); }
}
static void mark(void) { int x, y; for (y = 0; y < 120; y++) for (x = 0; x < 120; x++) px(x, y, mark_at(x, y)); }
/* power on, 3.6 s at most: it swims in, stands up out of the water, three birds land, and the name */
static int boot_view(float t)
{
    static const char NAME[] = "CARPINCHO";
    int i;
    if (t < 1.7f) {
        float x = -14.f + t / 1.7f * 96.f;
        water(8, 112);
        for (i = 0; i < 4; i++) if (t / 1.7f * 96.f > (float)(i * 22)) ring((float)(i * 22), 66.f, (t / 1.7f * 96.f - (float)(i * 22)) * 0.32f + 2.f, V_B1, 4, 116);
        beast(x, 64.f, 1, 1, 0);
        return 1;
    }
    { float u = (t - 1.7f) / 0.35f; if (u > 1.f) u = 1.f;
      water(8, 112); ring(60, 52, 6.f + (t - 1.7f) * 30.f, V_BELL, 2, 118); ring(60, 52, 2.f + (t - 1.7f) * 18.f, V_B1, 2, 118);
      spr(S_STAND, 31, 24 + (int)((1.f - u) * 22.f), 0, 0); }
    fill(20, 59, 82, 26, 0); legs(59, t * 6.f);
    for (i = 0; i < 3; i++) if (t > 2.f + (float)i * 0.22f) { int up = t < 2.12f + (float)i * 0.22f; spr(up ? S_HOP : S_BIRD, 40 + i * 8, (up ? 22 : 26) + (i == 0), 0, vi(i)); }
    for (i = 0; i < 9; i++) if (t > 1.8f + (float)i * 0.05f) glyph(NAME[i], 7 + i * 12, 78 + (t < 1.87f + (float)i * 0.05f ? 3 : 0), 1, 2);
    return t < 3.6f;
}
static void still_view(float t)
{
    static const uint8_t SPOT[6][2] = {{41, 43}, {49, 41}, {57, 42}, {72, 39}, {79, 39}, {35, 48}};
    int i, j; float q;
    while (t >= 14.f) t -= 14.f;
    q = t;
    land_view(0, 52, 118); spr(S_STAND, 31, 40, 0, 0); legs(75, tt * 3.f); mirror(S_STAND, 31.f + (float)SPR[S_STAND].w * 0.5f, 81, 0, 34, 118, 1.f);
    for (i = 0; i < 6; i++) {
        float d = q - 1.f - (float)i * 1.1f, f;
        if (d > 0 && q < 9.4f) { f = 1.f - d * 1.4f; if (f < 0) f = 0; spr(f > 0 && (int)(tt * 8.f) & 1 ? S_HOP : S_BIRD, (int)((float)SPOT[i][0] + f * 40.f), (int)((float)SPOT[i][1] - f * 30.f), 0, vi(i % 3)); }
        else if (q >= 9.4f && (f = (q - 9.4f) * 1.3f) < 1.6f) spr(((int)(tt * 8.f) + i) & 1 ? S_HOP : S_BIRD, (int)((float)SPOT[i][0] + f * (i & 1 ? 46.f : -40.f)), (int)((float)SPOT[i][1] - f * 38.f), 0, vi(i % 3));
    }
    if (q > 10.4f) {
        float f = (q - 10.4f) / 1.2f; int y0;
        if (f > 1.f) f = 1.f;
        y0 = (int)(29.f - (1.f - f) * 34.f) - 3;
        for (j = 0; j < 42; j += 2) for (i = 0; i < 58; i += 2) if (mark_at(12 + i, 3 + j)) px(44 + (i >> 1), y0 + (j >> 1), 1);
    }
}
