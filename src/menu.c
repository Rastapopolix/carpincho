/* SPDX-License-Identifier: GPL-3.0-only
 * The settings: HOME held, Tessera's list, as Achuma's: what is set once and left alone. KNOB 1, SELECT or PRESETS a row, KNOB 2 its value, OCT+ the
 * next value or in, OCT- back, SAVE tapped keeps them, with the pond. Part of ui.c's unit. To add a row: an M_ in ui.c, its line in ROW, row_value, row_set. */
static const struct { const char *name, *a, *b; } ROW[ROWS] = {
    {"COLOR", "ONE INK, OR A COLOR", "A BIRD. SAVE + OCT+"}, {"DAY OR NIGHT", "ON PAPER, OR ON", "BLACK. SAVE + GLO"}, {"USB HOST", "RUNS CROW, MIDI GEAR", 0},
    {"MIDI CLOCK OUT", "SENDS CLOCK, START", "AND STOP"}, {"CROW CLOCK OUT", "A PULSE EACH 16TH", "ON THAT OUTPUT"}, {"CROW IN 1", "A PULSE THERE IS", "THE CLOCK"},
    {"ABOUT", "WHO MADE IT, THE", "BUILD, THE MANUAL"}};
static const char *row_value(int i)
{
    static const char *const CK[5] = {"OFF", "OUT 1", "OUT 2", "OUT 3", "OUT 4"};
    switch (i) {
    case M_COLOR: return ink_name();
    case M_DAY: return P.day ? "DAY" : "NIGHT";
    case M_HOST: return host_on ? "ON" : host_wants ? "..." : "OFF";
    case M_MCLK: return P.mclk ? "ON" : "OFF";
    case M_CCLK: return CK[P.cclk % 5];
    case M_IN1: return P.cin ? "CLOCK" : "OFF";
    default: return ">";
    }
}
static void about_(int back) { page = PG_ABOUT; about_t = 0; about_qr = 0; about_back = (uint8_t)back; }
static void row_set(int d)                                     /* d 0: OCT+, the next one round */
{
    if (row_ == M_ABOUT) { if (d >= 0) { menu_ = 0; about_(1); } return; }
    if (row_ == M_HOST) { host_wants = d ? d > 0 : !host_wants; return; }
    change(0xC000u + row_);
    switch (row_) {
    case M_COLOR: ink_step(d ? d > 0 ? 1 : -1 : 1); break;
    case M_DAY: P.day = d ? d > 0 : !P.day; break;
    case M_MCLK: P.mclk = d ? d > 0 : !P.mclk; break;
    case M_CCLK: P.cclk = (uint8_t)(d ? lim(P.cclk + (d > 0 ? 1 : -1), 0, 4) : (P.cclk + 1) % 5); break;
    default: P.cin = d ? d > 0 : !P.cin; break;
    }
}
static void menu_enc(int e, int d)
{
    if (e == K_1 || e == K_SELECT || e == K_PRESETS) row_ = (uint8_t)lim(row_ + (d > 0 ? 1 : -1), 0, ROWS - 1);
    else if (e == K_2) row_set(d);
}
static void menu_view(void)
{
    int i;
    if (msg_t > 0) inv(msg, 1, 1, 1); else text("SETTINGS", 1, 1, 1);
    fill(0, 9, 120, 1, 1);
    for (i = 0; i < ROWS; i++) {
        const char *v = row_value(i); const int y = 11 + 10 * i, on = i == row_;
        if (on) fill(0, y, 120, 9, 7);
        text(ROW[i].name, 2, y + 1, on ? 0 : 1); text(v, 118 - tw(v), y + 1, on ? 0 : 2);
    }
    dash(83);
    text(ROW[row_].a, 1, 87, 1);
    text(row_ != M_HOST ? ROW[row_].b : crow_here ? "CROW IS CONNECTED" : host_on ? "NO CROW FOUND" : "OFF AT POWER-ON", 1, 97, 1);
    fill(0, 109, 120, 1, 1); text(kp_foot(), 1, 112, 2);
}
