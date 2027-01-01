/* SPDX-License-Identifier: GPL-3.0-only
 * The far shore: Tessera's LANDSCAPE (firmware/src/ui_land.c), its places number for number, so a pond called HERON BAY has the
 * shore a Tessera project of that name has. Part of draw.c. Its rule came with it: what moves here says something.
 *   the shore   the pond's name and this power-on; one of its four for each key a yuzu takes you to, home's always the first
 *   the moon    a drifting wake: how far along the bank it has gone, thin, full half way, thin; else it rests
 *   the stars   you have stopped steering
 *   a lantern   lights with the birds
 * In DAY, Tessera's GROUND LIGHT: a sun, and its clouds in the stars' place: two while you steer, four, lower and wider,
 *   once you stop. They drift as it plays, and the sun goes behind them. Left out, as nothing here would move them: mist, the boat. */
enum { LE_NONE, LE_TORII, LE_BUDDHA, LE_PAGODA, LE_LANTERN, LE_PINE, LE_CHERRY, LE_BRIDGE };
static const uint16_t LAND_PICS[] = {                          /* bit w - 1 the left column; the bridge: its left half */
    0x401, 0x7FF, 0x3FE, 0x124, 0x7FF, 0x104, 0x104, 0x104, 0x104, 0x38E,
    0x1F0, 0x60C, 0x842, 0x8E2, 0x11F1, 0x11F1, 0x11F1, 0x10E1, 0xBFA, 0x3F8, 0x7FC, 0x7FC, 0xFFE, 0x1FFF, 0xFFE,   /* the seated Buddha: Unari's logo, as Tessera has it */
    0x20, 0x20, 0x70, 0x104, 0xF8, 0x50, 0x202, 0x1FC, 0x88, 0x401, 0x3FE, 0x104, 0x104, 0x3FE, 0x20, 0xF8, 0x3FE, 0x18C, 0x1FC, 0x70, 0x70, 0x70, 0x1FC, 0x3FE,
    0x78, 0x1FE, 0x20, 0x3E0, 0x7F7, 0x5F, 0x60, 0x20, 0x20, 0x70, 0x2A0, 0x5D4, 0xBEA, 0x15F4, 0xAEA, 0x4A8, 0xC0, 0x40, 0x40, 0xE0,
    0x5, 0x17, 0x58, 0x60, 0x187, 0x118, 0x220, 0x440, 0x40, 0x80, 0x80, 0x80};
static const uint8_t LAND_PIC[8][3] = {{0, 0, 0}, {0, 11, 10}, {10, 13, 15}, {25, 11, 14}, {39, 11, 10}, {49, 11, 10}, {59, 13, 10}, {69, 21, 12}};
static const int8_t LAND_SIN[64] = {0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12};
static struct { uint32_t seed; uint8_t kind, el[4], bx[4], gx[4], gp[4], sec, from, back, put, key, hill[240]; float way; } ld;   /* way: 0..120, a travel; put: hill is made */
static float ld_mx, ld_my, ld_still, ld_stars, ld_rip, ld_cdr;  /* the moon; seconds unsteered; stars out; the reflections' ripple; the clouds' drift */
static uint16_t ld_ph; static uint8_t ld_wax;

static int32_t land_sin(int32_t a) { uint32_t u = (uint32_t)a & 255u, i = u >> 2, f = u & 3u; return (LAND_SIN[i] * (int32_t)(4u - f) + LAND_SIN[(i + 1u) & 63u] * (int32_t)f) / 4; }
static uint32_t land_hash(uint32_t sec) { uint32_t h = (ld.seed ^ (sec + 1u) * 0x9E3779B1u) * 0x2C1B3C6Du; return h ^ h >> 15; }
static int32_t land_chan(uint32_t h, uint32_t g, uint32_t n, int32_t *w)
{
    *w = g ? 4 + (int32_t)(h >> (g * 5u + 3u) & 3u) : 8;
    return 10 + (int32_t)((h >> (g * 7u) & 127u) * 100u >> 7) / (int32_t)n + (int32_t)g * 100 / (int32_t)n;
}
static int32_t land_sky0(int32_t x, uint32_t sec)              /* the shift takes the first 2 to 5 with it, as Tessera's does: the shores must match */
{
    uint32_t h = land_hash(sec), g, n = 2u + (h >> 9 & 1u);
    int32_t pk, hh = (2 + (int32_t)(h >> 16 & 3u) + (land_sin(x * (2 + (int32_t)(h & 3u)) + (int32_t)(h >> 5 & 255u)) +
                      land_sin(x * (5 + (int32_t)(h >> 2 & 7u)) + (int32_t)(h >> 5 & 255u) * 3) / 2) * (5 + (int32_t)(h >> 13 & 3u) * 2)) >> 7;
    pk = (land_sin(x * 2 + (int32_t)(h >> 20 & 255u)) * (4 + (int32_t)(h >> 28 & 7u)) >> 7) - 2;
    if (!(h >> 18 & 3u) && pk > 0) hh += pk;
    if (ld.kind) {
        hh = hh + 7 < 3 ? 3 : hh + 7;
        if (ld.kind == 1u) {
            int32_t w, d, c;
            for (g = 0; g < n; g++) { d = x - land_chan(h, g, n, &w); d = d < 0 ? -d : d; c = (d - w) * 2; if (c < hh) hh = c; }
            d = x - land_chan(h, 0, n, &w); d = d < 0 ? -d : d;
            c = d < 10 ? 0 : d == 10 ? 4 : d < 14 ? 5 : 18 - d; if (hh < c) hh = c;
        }
    }
    return hh > 15 ? 15 : hh;
}
static void land_gate_find(uint32_t sec)                       /* the flattest land as wide as it, clear of the bridge */
{
    int32_t x, c, h, lo, hi, sc, best = 0x7FFFFFFF, w = LAND_PIC[ld.el[sec]][1], b = ld.bx[sec],
            want = 8 + (int32_t)(((ld.seed ^ sec * 0x632BE5ABu) * 2246822519u) >> 9 & 127u) * 3 / 4;
    for (x = 4; x <= 116 - w; x++) {
        for (lo = 99, hi = -99, c = 0; c < w; c++) { h = land_sky0(x + c, sec); lo = h < lo ? h : lo; hi = h > hi ? h : hi; }
        sc = (hi - lo) * 64 + (lo < 3 ? 512 : 0) + (x > want ? x - want : want - x) + (ld.kind == 1u && x + w + 16 > b - 10 && x < b + 27 ? 4096 : 0);
        if (sc < best) { best = sc; ld.gx[sec] = (uint8_t)x; ld.gp[sec] = (uint8_t)(hi < 3 ? 3 : hi); }
    }
}
static uint32_t ld_salt;                                        /* this power-on's coast; 0: Tessera's own for the name */
static void land_place(const char *name)
{
    static const uint16_t ORD[6] = {0x345, 0x354, 0x435, 0x453, 0x534, 0x543};
    uint32_t s = 2166136261u, sec, e, k, o, cherry; int32_t w;
    while (*name) s = (s ^ (uint8_t)*name++) * 16777619u;
    s ^= ld_salt * 0x9E3779B1u;
    if (ld.put && s == ld.seed) return;
    ld.seed = s; ld.put = 0; k = (s * 0x7FEB352Du) >> 28; ld.kind = k < 2u ? 2u : k < 6u ? 1u : 0u;
    o = (s * 0x85EBCA6Bu >> 16) % 6u; cherry = (s * 0xC2B2AE35u >> 16) % 6u == 0u;
    for (sec = 0; sec < 4u; sec++) {
        e = !sec ? (ld.kind == 2u ? LE_BUDDHA : LE_TORII) : ORD[o] >> (12u - sec * 4u) & 15u;
        if (e == LE_PINE && cherry) e = LE_CHERRY;
        if (sec && !((s ^ sec * 0x9E3779B9u) * 0x27D4EB2Fu >> 30)) e = LE_NONE;
        ld.el[sec] = (uint8_t)e; ld.bx[sec] = (uint8_t)land_chan(land_hash(sec), 0, 2u + (land_hash(sec) >> 9 & 1u), &w);
        if (e != LE_NONE) land_gate_find(sec);
    }
    s = ld.seed * 2654435761u;
    ld_mx = (float)(20 + (int32_t)((s >> 8 & 127u) * 80u >> 7)); ld_my = (float)((s >> 28) * 11u / 15u); ld_ph = 0; ld_wax = 1;
    ld.sec = ld.from = ld.back = 0; ld.key = 0; ld.way = 120.f;
}
static int32_t land_sky(int32_t x, uint32_t sec)               /* with its terrace, only ever above the land */
{
    int32_t h = land_sky0(x, sec), d, g = ld.gx[sec], w = LAND_PIC[ld.el[sec]][1];
    if (ld.el[sec] == LE_NONE) return h;
    d = x < g ? g - x : x > g + w - 1 ? x - g - w + 1 : 0;
    return d > 3 || h > (int32_t)ld.gp[sec] - d ? h : (int32_t)ld.gp[sec] - d;
}
/* along the coast: out to a new shore the land goes left, home again right; it gathers way and slows. A: the left one, B the right */
static uint32_t land_a(void) { return ld.back ? ld.sec : ld.from; }
static uint32_t land_b(void) { return ld.back ? ld.from : ld.sec; }
static float land_way(void) { float t = ld.way / 120.f; t = t * t * (3.f - 2.f * t); return 120.f * (ld.back ? 1.f - t : t); }
/* the project page's wide pond: two shores of the four, in a ring; to another by the way round land_way would go */
static int land_far(void) { return ld.back ? -(int)((ld.from - ld.sec) & 3) : (int)((ld.sec - ld.from) & 3); }
static float land_pos(void) { float t = ld.way / 120.f; return 480.f + 120.f * ((float)ld.from + (float)land_far() * t * t * (3.f - 2.f * t)); }
static void land_hills(void)                                   /* the shore's height at each column; travelling, the old one going left */
{
    int32_t x, way = (int32_t)(land_way() + 0.5f), k = way < 120 - way ? way : 120 - way;
    uint32_t a = land_a(), b = land_b();
    if (W > 120) {
        for (x = 0; x < W; x++) {
            int32_t w = (int32_t)(land_pos() + 0.5f) + x, t = w % 120, h; uint32_t q = (uint32_t)(w / 120) & 3u;
            if (t >= 20 && t < 100) h = land_sky(t, q);
            else { int up = t < 20; int32_t T = up ? t + 20 : t - 100, o = land_sky(up ? t + 120 : t, up ? (q + 3u) & 3u : q), n = land_sky(up ? t : t - 120, up ? q : (q + 1u) & 3u); h = (o * (40 - T) + n * T) / 40; }
            ld.hill[x] = (uint8_t)(h < 0 ? 0 : h);
        }
        ld.put = 1; return;
    }
    k = k > 20 ? 20 : k;
    for (x = 0; x < W; x++) {
        int32_t w = x + way, t = w - 100, h;
        if (w < 100) h = land_sky(w, a);
        else if (w >= 140) h = land_sky(w - 120, b);
        else { int32_t o = land_sky(w, a), n = land_sky(w - 120, b); h = ((t < 20 ? o : n) * (20 - k) + (o * (40 - t) + n * t) / 40 * k) / 20; }
        ld.hill[x] = (uint8_t)(h < 0 ? 0 : h);
    }
    ld.put = 1;
}
static void land_step(const char *name, float dt, int steering, int play)   /* a picture on */
{
    uint32_t sec; const wake_t *w = L.wake ? &P.w[L.wake - 1] : 0;
    land_place(name);
    if (L.key != ld.key && ld.way >= 120.f) {                                     /* a yuzu moved the key: along the coast to that key's shore */
        ld.key = L.key; sec = L.key ? 1u + (L.key * 7u % 12u) % 3u : 0u;
        if (sec != ld.sec) { ld.from = ld.sec; ld.sec = (uint8_t)sec; ld.back = !sec; ld.way = 0; ld.put = 0; }
    }
    { float at = W > 120 ? land_pos() : land_way(); int n = W > 120 ? land_far() : 1; if (ld.way < 120.f) { ld.way += dt * 54.f / (float)(n < 0 ? -n : n ? n : 1); if (ld.way > 120.f) ld.way = 120.f; ld.put = 0; } scroll((W > 120 ? land_pos() : land_way()) - at); }
    ld_cdr += 1350.f - cam_ * 0.2f; while (ld_cdr >= 1350.f) ld_cdr -= 1350.f;   /* (the clouds, far off, barely) */
#ifdef CP_WIDE
    { static int w; if (w != W) { w = W; ld.put = 0; } }       /* (the page's wide pond: made anew as it widens) */
#endif
    if (!ld.put) land_hills();
    ld_still = steering ? 0 : ld_still < 60.f ? ld_still + dt : ld_still;
    { float want = ld_still > 1.2f || L.flock ? 22.f : 4.f; ld_stars += (want - ld_stars) * (want > ld_stars ? 0.02f : 0.08f); }
    ld_rip += dt * (play ? 12.5f : 2.5f); if (ld_rip > 3000.f) ld_rip -= 3000.f;
    if (play) { ld_cdr += dt * 1.43f; if (ld_cdr >= 1350.f) ld_cdr -= 1350.f; }   /* (Tessera's: a dot each 0.7 s) */
    if (w && L.n && w->drift != 4) {
        int d = w->drift < 4 ? 4 - w->drift : w->drift - 4;
        float p = ((float)(d * L.round % DEG) + (float)d * (float)L.at / (float)L.n) / (float)DEG, tx, ty;
        while (p >= 1.f) p -= 1.f;
        ld_ph = (uint16_t)(65534.f * (p < 0.5f ? p : 1.f - p)); ld_wax = p < 0.5f;
        tx = 8.f + p * 103.f; ty = 30.f - 28.f * fsin(p * 3.1415927f);
        if (tx < ld_mx - 16.f) { ld_mx = tx; ld_my = ty; }     /* (round again: it rises anew) */
        ld_mx += (tx - ld_mx) * dt * 2.f; ld_my += (ty - ld_my) * dt * 2.f;
    }
}
static int land_top(int x, int H) { return H - ((unsigned)x < (unsigned)W ? ld.hill[x] : 0); }
static void land_disc(int cx, int cy, int r, int c, int H)     /* behind the hills */
{
    int x, y, w;
    for (y = -r; y <= r; y++) { for (w = 0; (w + 1) * (w + 1) + y * y <= r * r + r; w++) {} for (x = cx - w; x <= cx + w; x++) if (cy + y < land_top(x, H)) px(x, cy + y, c); }
}
static void land_thing(uint32_t el, int gx, int H, int foot, int day)
{
    const uint16_t *p = LAND_PICS + LAND_PIC[el][0];
    int w = LAND_PIC[el][1], h = LAND_PIC[el][2], pw = w > 16 ? 11 : w, x, y, r, c, lamp = el == LE_LANTERN,
        gy = el == LE_BRIDGE ? H - 1 : land_top(gx + w / 2, H), ink = lamp && !day ? 2 : el == LE_TORII || el == LE_BRIDGE ? vi(0) : 1;
    if (gx <= -w || gx >= W) return;
    if (gy > H - 1) gy = H - 1;
    gy += 1 - h;
    if (lamp && !day) {                                        /* the glow, a step wider as a bird sings; a dark dot round the stone */
        int R = 4 + (hop_[0] > 0 || hop_[1] > 0 || hop_[2] > 0 || hop_[5] > 0 || hop_[6] > 0 || hop_[7] > 0);
        for (y = gy + 3 - R; y <= gy + 3 + R; y++) for (x = gx + 5 - R; x <= gx + 5 + R; x++) { int d = (x - gx - 5) * (x - gx - 5) + (y - gy - 3) * (y - gy - 3); if (!((x + y) & 1) && d <= R * R + 1 && y < land_top(x, H)) px(x, y, d <= 5 ? 1 : 2); }
        for (r = 0; r < h - 1; r++) for (c = 0; c < w; c++) if (p[r] >> (w - 1 - c) & 1) fill(gx + c - 1, gy + r - 1, 3, 3, 0);
    }
    for (r = 0; r < h; r++) {
        int sh = ((int)ld_rip + (h - 1 - r) / 2) % 3 - 1; y = H + h - r;
        for (c = 0; c < w; c++) if (p[r] >> (pw - 1 - (c < pw ? c : w - 1 - c)) & 1) { px(gx + c, gy + r, ink); if (!((gx + c + y) & 1) && y < foot) px(gx + c + sh, y, 3); }
    }
    if (lamp) fill(gx + 4, gy + 3, 3, 1, 1);
}
static void land_view(int top, int H, int foot)                /* the sky from row top, the shore on row H, its light on the water */
{
    int day = P.day, i, x, y, mx = rd(ld_mx * (float)W / 120.f), my = top + 6 + rd(ld_my * (float)(H - top - 6) / 34.f), stars = rd(ld_stars),
        cover = 6 + (stars - 4) * 7 / 18;                      /* (6 steering, near Tessera's own with ENERGY off; 13 still) */
    uint32_t s = ld.seed;
    for (i = 0; i < 25 && !day; i++) {
        s = s * 1103515245u + 12345u;
        x = 2 + (int)((s >> 8) % (uint32_t)(W - 4)); y = top + 2 + (int)((s >> 20) % (uint32_t)(H - top - 12));
        if (i < stars + 3 && (x - mx) * (x - mx) + (y - my) * (y - my) > 81) px(x, y, i < stars && s >> 30 && ((s >> 23 ^ (uint32_t)(tt * 2.f)) & 7u) ? 1 : 2);
    }
    if (day) {
        land_disc(mx, my, 4, 1, H); land_disc(mx, my, 3, 0, H);
        for (i = 0; i < 16; i++) { int r = 6 + (i & 1), a = (i >> 1) * 32; x = mx + r * land_sin(a + 64) / 127; y = my + r * land_sin(a) / 127; if (y >= top && y < land_top(x, H)) px(x, y, 1); }
        for (i = 0; i < (W * (1 + cover / 4) + 119) / 120; i++) {   /* the clouds, over the sun: bands of dashes, bare rows between */
            int w = 18 + cover + (int)(((uint32_t)i * 7u + (ld.seed >> 27)) % 9u), cy = top + 6 + i * 11 % 23 + cover / 2, cx = (i * 37 + (int)ld_cdr) % (W + 30) - 15, r;
            for (r = 0; r < 3; r++) {
                int rw = w * (2 + r) / 4, rx = cx - rw / 2, a;
                for (a = 0; a < 2; a++) for (x = rx; x < rx + rw; x++) if ((unsigned)x < (unsigned)W && (y = cy + r * 2 - 1 + a) < land_top(x, H)) px(x, y, a && !((x - rx - r) & 1) ? 2 : 0);
            }
        }
    } else {
        land_disc(mx, my, 5, 1, H);
        if (!ld_ph) land_disc(mx + 3, my - 2, 4, 0, H);
        else if (ld_ph < 31784u) land_disc(mx + (ld_wax ? 1 : -1) * (1 + (((int)ld_ph * 9 + 16384) >> 15)), my - (ld_ph < 16384u), 4, 0, H);
    }
    for (x = 0; x < W; x++) {                                  /* low hills, dithered, their edge solid */
        int y0 = land_top(x, H), l = x ? land_top(x - 1, H) : y0, r = x < W - 1 ? land_top(x + 1, H) : y0, e = l > r ? l : r;
        for (y = y0; y < e && y < H; y++) px(x, y, 2);
        if (y0 < H) px(x, y0, 2);
        for (y = y0 + 1 + ((x ^ y0) & 1); y < H; y += 2) px(x, y, 2);
    }
    for (i = 0; i < (W > 120 ? 3 : 2); i++) {
        int at = W > 120 ? (int)(land_pos() + 0.5f) : 0;
        uint32_t q = W > 120 ? (uint32_t)(at / 120 + i) & 3u : i ? land_b() : land_a(); int o = W > 120 ? i * 120 - at % 120 : (i ? 120 : 0) - (int)(land_way() + 0.5f);
        if (o <= -120) continue;
        if (ld.kind == 1u) land_thing(LE_BRIDGE, (int)ld.bx[q] - 10 + o, H, foot, day);
        if (ld.el[q]) land_thing(ld.el[q], (int)ld.gx[q] + o, H, foot, day);
    }
    fill(0, H, W, 1, vi(2));
    if (my - 5 < land_top(mx, H)) for (i = 0, y = H + 3; i < 6 && y < foot; i++, y += 4) { int w = 7 - i, sh = ((int)ld_rip + i) % 3 - 1; for (x = 0; x < w; x += 2) px(mx - w / 2 + x + sh, y, 2); }
}
