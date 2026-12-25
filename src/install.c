/* SPDX-License-Identifier: GPL-3.0-only
 * The install page's pond: a night's swim along the shore of Tessera's LANDSCAPE, or by day a day's. How far the moon has gone is
 * how much is written. Part of ui.c, which includes it for the browser alone (CP_WIDE): nothing of it is in the FM-1.
 * The sky and the things on the shore are Tessera's rules, cell for cell (firmware/src/ui_land.c, land_moon and mo_pic_land):
 * the arc, the phase, the stars and their twinkle, the sun, the lantern's glow, the reflections' ripple. As in Insular a
 * lantern is dark until something passes; then it stays lit, at Tessera's glow. */
#define IN_H 46                                                /* the shore's line */
#define IN_WAY 400                                             /* cells of shore to swim along */
enum { IN_PINE, IN_TORII, IN_LAMP };
static const uint16_t IN_PIC[3][10] = {
    {0x78, 0x1FE, 0x20, 0x3E0, 0x7F7, 0x5F, 0x60, 0x20, 0x20, 0x70},
    {0x401, 0x7FF, 0x3FE, 0x124, 0x7FF, 0x104, 0x104, 0x104, 0x104, 0x38E},
    {0x20, 0xF8, 0x3FE, 0x18C, 0x1FC, 0x70, 0x70, 0x70, 0x1FC, 0x3FE}};
static const struct { uint8_t kind; uint16_t x; } IN_SHORE[] = {{IN_PINE, 20}, {IN_LAMP, 58}, {IN_TORII, 96}, {IN_LAMP, 150}, {IN_PINE, 186},
    {IN_LAMP, 222}, {IN_TORII, 262}, {IN_PINE, 292}, {IN_LAMP, 328}, {IN_PINE, 362}, {IN_TORII, 402}, {IN_LAMP, 416}};
#define IN_N (int)(sizeof IN_SHORE / sizeof *IN_SHORE)
static float in_was, in_at, in_end;                                    /* how far it has swum (it glides to ui_prog); seconds since the end */
static uint8_t in_lit[IN_N];                                   /* a lantern: 0 dark, then the frames since it was passed, + 1 */

static int in_sin(int a)                                       /* 256 a turn, x 127: Tessera's mo_sin */
{ return rd(127.f * fsin((float)a * 0.02454369f)); }
static void in_disc(int cx, int cy, int r, int c)
{
    int x, y, w;
    for (y = -r; y <= r; y++) { for (w = 0; (w + 1) * (w + 1) + y * y <= r * r + r; w++) {} for (x = cx - w; x <= cx + w; x++) if (cy + y < IN_H) px(x, cy + y, c); }
}
static void in_sky(int p, uint32_t ms, int day)                /* p 0 .. 65536 */
{
    int left = p < 32768 ? p : 65536 - p, ph = left > 32767 ? 32767 : left, wax = p < 32768, i, x, y;
    int mx = 8 + (p * 103 >> 16), my = (42 * 16 - 35 * 16 * in_sin(p >> 9) / 127) >> 4;
    uint32_t s = 0x2545F491u;
    for (i = 0; i < 21 && !day; i++) {
        s = s * 1103515245u + 12345u;
        x = 2 + (int)((s >> 8) % 116u); y = 3 + (int)((s >> 20) % (uint32_t)(IN_H - 13));
        if ((x - mx) * (x - mx) + (y - my) * (y - my) > 81) px(x, y, i < 18 && s >> 30 && ((s >> 23 ^ ms >> 9) & 7u) ? 1 : 2);
    }
    if (day) {
        in_disc(mx, my, 4, 1); in_disc(mx, my, 3, 0);
        for (i = 0; i < 16; i++) { int r = 6 + (i & 1), a = (i >> 1) * 32; y = my + r * in_sin(a) / 127; if (y < IN_H) px(mx + r * in_sin(a + 64) / 127, y, 1); }
    } else {                                                   /* a crescent, full half way, the other crescent */
        in_disc(mx, my, 5, 1);
        if (ph < 31784) in_disc(mx + (wax ? 1 : -1) * (1 + ((ph * 9 + 16384) >> 15)), my - (ph < 16384), 4, 0);
    }
    fill(0, IN_H, 120, 1, 1);
    if (my - 5 < IN_H) for (y = IN_H + 3, i = 0; i < 6; y += 4, i++) {   /* its light on the water */
        int w = 7 - i, sh = (int)((ms / 80u + (uint32_t)i) % 3u) - 1;
        if (w < 2) break;
        for (x = 0; x < w; x += 2) px(mx - w / 2 + x + sh, y, 2);
    }
}
static void in_thing(int kind, int gx, int age, uint32_t ms, int day)
{
    const uint16_t *p = IN_PIC[kind];
    int gy = IN_H - 10, x, y, r, c, lit = kind == IN_LAMP && age && !day, ink = kind == IN_TORII ? 1 : 2;
    if (gx < -20 || gx > 130) return;
    if (lit) {                                                 /* passed: Insular's glow, 7 fading; then Tessera's while it plays, 5, now and then 6 */
        r = age < 24 ? (4 * 24 + 3 * (24 - age)) / 24 : 5 + !((ms >> 8) + (uint32_t)gx / 8u & 7u);
        for (y = gy + 3 - r; y <= gy + 3 + r; y++) for (x = gx + 5 - r; x <= gx + 5 + r; x++) {
            int d = (x - gx - 5) * (x - gx - 5) + (y - gy - 3) * (y - gy - 3);
            if (!((x + y) & 1) && d <= r * r + 1 && y < IN_H) px(x, y, d <= 5 || age < 12 ? 1 : 2);
        }
    }
    for (r = 0; r < 10; r++) for (c = 0; c < 11; c++) if (p[r] >> (10 - c) & 1 && r < 9) fill(gx + c - 1, gy + r - 1, 3, 3, 0);
    for (r = 0; r < 10; r++) {
        int sh = (int)((ms / 80u + (uint32_t)(9 - r) / 2u) % 3u) - 1; y = IN_H + 10 - r;
        for (c = 0; c < 11; c++) if (p[r] >> (10 - c) & 1) { px(gx + c, gy + r, ink); if (!((gx + c + y) & 1)) px(gx + c + sh, y, 3); }
    }
    if (kind == IN_LAMP && (lit || day)) fill(gx + 4, gy + 3, 3, 1, 1);
}
static void in_word(const char *s) { int n = 0, i; while (s[n]) n++; for (i = 0; i < n; i++) glyph(s[i], 61 - n * 6 + i * 12, 100, 1, 2); }
static void install_view(void)
{
    const int day = P.ink % NINK == INK_DAY; const uint32_t ms = (uint32_t)(tt * 1000.f);
    char b[5]; int i, off, n, there;
    if (ui_prog < in_at - 0.02f || ui_prog <= 0) { in_at = ui_prog; in_end = 0; for (i = 0; i < IN_N; i++) in_lit[i] = 0; }   /* (again from the start) */
    if (!ui_fail) in_at += (ui_prog - in_at) * 0.12f;
    there = ui_prog >= 1.f && in_at > 0.996f; if (there) { in_at = 1.f; in_end += 1.f / 30.f; }
    off = (int)(in_at * (float)IN_WAY); n = (int)(ui_prog * 100.f);
    { float at = in_at * (float)IN_WAY; scroll(at > in_was ? at - in_was : 0); in_was = at; } hz_ = IN_H;   /* (the water goes by with the shore) */
    water(IN_H, 95); fill(0, 0, 120, IN_H, 0);
    in_sky((int)(in_at * 65536.f), ms, day);
    for (i = 0; i < IN_N; i++) {
        int x = (int)IN_SHORE[i].x - off;
        if (ui_fail) in_lit[i] = 0; else if (in_lit[i]) { if (in_lit[i] < 200) in_lit[i]++; } else if (ui_prog > 0 && x + 5 <= 60) in_lit[i] = 1;
        in_thing(IN_SHORE[i].kind, x, in_lit[i], ms, day);
    }
    if (in_end < 0.15f) { dive_ = ui_fail ? 1.f : 0; beast(60.f, 76.f, 1, ui_prog > 0 && !there && !ui_fail, 0); }
    else {                                                     /* there: it stands up, the birds land */
        float u = (in_end - 0.15f) / 0.25f; if (u > 1.f) u = 1.f;
        if (in_end < 1.4f) ring(60, 72, 8.f + (in_end - 0.15f) * 40.f, V_B1, IN_H, 118);
        spr(S_STAND, 31, 33 + (int)((1.f - u) * 22.f), 0, 0); fill(24, 68, 74, 27, 0); legs(68, tt * 4.f);
        for (i = 0; i < 3; i++) if (in_end > 0.5f + (float)i * 0.16f) { int up = in_end < 0.6f + (float)i * 0.16f; spr(up ? S_HOP : S_BIRD, 40 + i * 8, (up ? 31 : 35) + (i == 0), 0, vi(i)); }
    }
    fill(0, 95, 120, 25, 0);
    if (ui_fail) in_word("STOPPED"); else if (ui_prog >= 1.f) in_word("DONE"); else if (ui_prog <= 0) in_word("CARPINCHO");
    else { i = 0; if (n > 9) b[i++] = (char)('0' + n / 10); b[i++] = (char)('0' + n % 10); b[i++] = '%'; b[i] = 0; in_word(b); }
}
