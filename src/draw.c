/* SPDX-License-Identifier: GPL-3.0-only
 * The pond, drawn: the approved boards' own shapes and timings, 120 x 120 dots in Tessera's Mono look. Part of ui.c.
 * fb's bytes: 0 paper, 1 ink, 2 dim, 3 faint, 4..6 a bird's ink (MOSAIC; else ink), 7 the accent. */
#include "mo_font.h"
#include "sprites.h"
#include "mark.h"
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
static float hop_[5], zhit[NYZ];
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
static void dash(int y) { int x; for (x = 0; x < W; x += 2) px(x, y, 2); }

/* ---- the knobs: Tessera's grammar. An amount is a dial, a choice a box, the one being turned inverted ---- */
static float knob_t[4];
static void label(int cx, const char *l, int hot) { text(l, cx - (tw(l) >> 1), 12, hot ? 7 : 2); }
static void dial(int i, const char *l, const char *v, int at)  /* at: 0..1000 */
{
    int cx = 15 + i * 30, hot = knob_t[i] > 0, vx = cx - (tw(v) >> 1), a, c = hot ? 7 : 1;
    float t = (135.f + 0.27f * (float)at) * 0.01745329f;
    label(cx, l, hot);
    if (hot) inv(v, vx, 39, 7); else text(v, vx, 39, 1);
    for (a = 0; a < 64; a++) px(rd((float)cx + 7.f * fcos((float)a * 0.09817477f)), rd(28.f + 7.f * fsin((float)a * 0.09817477f)), c);
    for (a = 0; a <= 7; a++) px(rd((float)cx + (float)a * fcos(t)), rd(28.f + (float)a * fsin(t)), c);
}
static void list(int i, const char *l, const char *v)
{
    int cx = 15 + i * 30, hot = knob_t[i] > 0, w = tw(v) + 4 < 27 ? 27 : tw(v) + 4, x = cx - (w >> 1);
    if (x < 0) x = 0;
    if (x > 120 - w) x = 120 - w;
    label(cx, l, hot);
    if (hot) fill(x, 21, w, 15, 7); else frame(x, 21, w, 15, 1);
    text(v, x + ((w - tw(v)) >> 1), 25, hot ? 0 : 1);
}
static void foot(const char *a, const char *b, const char *c, int on)
{
    const char *t[3];
    int i, x = 2;
    t[0] = a; t[1] = b; t[2] = c;
    fill(0, 109, 120, 11, 0); fill(0, 109, 120, 1, 1);
    for (i = 0; i < 3; i++) if (t[i]) { if (i == on) inv(t[i], x, 112, 1); else text(t[i], x, 112, 2); x += tw(t[i]) + 5; }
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
        int len = 2 + rd(u * 4.f), gap = 19 + rd(u * 8.f), off = fl(hash(row, 7) * (float)gap + tt * (1.2f + u * 2.f) * (row & 1 ? 1.f : -1.f));
        for (x = -gap; x < z; x += gap) {
            int at = ((x + off + fl(hash(row, x + 99) * 9.f)) % z + z) % z - 5;
            for (i = 0; i < len; i++) px(at + i, y, 3);
        }
        y += 4 + rd(u * 3.f); row++;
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
        if (y > top && y < bot) px(x, y, c < 3 && v < 3 && P.ink == INK_MOSAIC ? vi(v) : c);
    }
}
static void rings(int top, int bot) { int i; for (i = 0; i < 9; i++) if (rg[i].on) ring(rg[i].x, rg[i].y, rg[i].r, rg[i].v, top, bot); }
static int notes_n(void) { return SCALE[P.scale % NSCALE][0]; }
static int reed_of(int v) { int d = L.chord[v]; while (d > DEG - 1) d -= notes_n(); return d; }
static void reeds(int base)                                    /* a reed a note of the scale: the chord's stand up lit */
{
    int d, k, v, n = notes_n();
    for (d = 0; d < DEG; d++) {
        int x = rd(sx((float)d)), h, sw = rd(fsin(tt * 1.1f + (float)d * 0.6f) * 0.7f), lit = -1;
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
/* swimming: nose the way it goes, the three birds on its back, a V behind it; under, only its eyes and ears */
static void beast(float x, float y, int d, int wake, int ghost)
{
    int f = d < 0, c = ghost ? 3 : 0, i, k, rx = rd(x), ry = rd(y), l = rx - (f ? 16 : 17), t = ry - 12 + (fsin(tt * 2.6f) > 0.3f), e = f ? 1 : -1;
    float dv = ghost ? 0 : dive_;
    if (wake) for (k = 0; k < 11; k++) {
        int q = rx + e * (18 + k * 2);
        if ((k + (int)(tt * 8.f)) % 4 == 3) continue;
        pf((float)q, y + 2.f + (float)k * 0.55f, c ? c : k < 5 ? 1 : 2); pf((float)q, y + 1.f - (float)k * 0.35f, c ? c : k < 4 ? 2 : 3);
    }
    if (dv > 0.6f) {
        spr(S_DIVE, l + (f ? 6 : 18), t + 9, f, c);
        for (i = 0; i < 30; i++) if ((i + (int)(tt * 3.f)) % 6 != 5) px(l + 2 + i, ry + 2, c ? c : 1);
        return;
    }
    k = rd(dv * 7.f);
    spr(S_SWIM, l, t + k, f, c);
    if (k) fill(l - 1, t + 15, 36, k + 1, 0);
    for (i = 0; i < 38; i++) if ((i + (int)(tt * 3.f)) % 7 < 5) px(l - 2 + i, t + 15, c ? c : 1);
    for (i = 0; i < 26; i++) if ((i + 40 - (int)(tt * 2.f) % 30) % 6 < 3) px(l + 4 + i, t + 17, c ? c : 2);
    if (!ghost) for (i = 0; i < 3; i++) if (P.on[i]) {
        static const uint8_t U[3] = {2, 7, 12}, D[3] = {5, 4, 5};
        int up = hop_[i] > 0;
        spr(up ? S_HOP : S_BIRD, f ? l + 29 - U[i] : l + U[i], t + k + D[i] - (up ? 3 : 0), f, vi(i));
    }
}
static void mirror(int n, int l, int y0, int f, int rows, int foot)   /* a sprite's own reflection, rippling as the shore's do */
{
    const spr_t *s = &SPR[n];
    int i, j;
    for (j = 0; j < rows && y0 + j < foot; j++) {
        int sh = ((int)ld_rip + j / 2) % 3 - 1;
        for (i = 0; i < s->w; i++) if (at_(s, i, s->h - 2 - j, f) == '#' && !((l + i + y0 + j) & 1)) px(l + i + sh, y0 + j, 3);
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
static void pond_view(int top, int bot, int reed)
{
    int i, tn = twin();
    int H = W > 120 ? 38 : top < 9 ? 46 : 50;                  /* the shore's row: the dials stand where the sky was, the water never moves */
    top_ = H + 10; bot_ = bot - (reed ? 17 : 7);
    if (top < 49) land_view(top < 0 ? 0 : top + 1, H, bot - (reed ? 14 : 1)); else fill(0, H, W, 1, vi(2));
    rings(H, bot); posts();
    if (L.rec || L.wake) path(&P.w[(L.rec ? L.rec : L.wake) - 1]);
    for (i = 0; i < NYZ; i++) if (P.z[i].on) {
        int x = rd(sx(L.zx[i] < 0 ? P.z[i].x : L.zx[i])), y = rd(sy(P.z[i].y));
        spr(S_YUZU, x - 3, y - 4 + (fsin(tt * 1.7f + (float)P.z[i].x) > 0) - (zhit[i] > 6.f ? 2 : 0), 0, 0); fill(x - 4, y + 3, 8, 1, 2);
    }
    if (reed) reeds(bot - 1);
    if (dive_ < 0.2f) mirror(S_SWIM, rd(sx(X_)) - (dir_ < 0 ? 16 : 17), rd(sy(Y_)) + 6, dir_ < 0, 10, bot - (reed ? 14 : 4));
    if (tn == TW_SIDE) beast(sx(DEG - 1 - X_), sy(Y_), -dir_, moving, 1);
    if (tn == TW_DEEP) beast(sx(X_), sy(DEG - 1 - X_), dir_, moving, 1);
    beast(sx(X_), sy(Y_), dir_, moving, 0);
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
    land_view(0, 52, 118); spr(S_STAND, 31, 40, 0, 0); legs(75, tt * 3.f); mirror(S_STAND, 31, 81, 0, 34, 118);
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
