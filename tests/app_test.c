/* the whole FM-1 firmware on the PC (tests/app_host.py): booted, played from the matrix, its audio, screen, USB MIDI and
 * crow's serial read back */
#include <stdio.h>
#include <sys/mman.h>
enum { CTL_ = sizeof cpa_l / sizeof *cpa_l, MQ_ = sizeof midi_out_q / sizeof *midi_out_q };
static unsigned char chip[1 << 20]; static unsigned writes; unsigned sim_room = 100000;
static unsigned outside;
int sim_erase(unsigned o) { writes++; if (o != 0xF9000u) { outside++; return 0; } memset(chip + o, 255, 4096); return 0; }
int sim_prog(unsigned o, const unsigned char *s, unsigned n) { unsigned i; writes++; if (o < 0xF9000u || o + n > 0xFA000u) { outside++; return 0; } for (i = 0; i < n; i++) chip[o + i] &= s[i]; return 0; }
int sim_read(unsigned o, unsigned char *d, unsigned n) { unsigned i; for (i = 0; i < n; i++) d[i] = chip[(o + i) & 0xFFFFF]; return 0; }
static unsigned short scr[240 * 240]; static unsigned blits;
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px)
{ unsigned i, j; blits++; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static int bad;
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float peak;
static void audio(unsigned ms_)                          /* the interrupt's blocks for so long */
{
    int32_t o[2 * CTL_]; unsigned n = ms_ * 441u / (10u * CTL_), i, k;
    for (k = 0; k < n; k++) { app_audio_block(o, CTL_, 0); for (i = 0; i < 2 * CTL_; i++) { float a = (float)(o[i] < 0 ? -o[i] : o[i]); if (a > peak) peak = a; } }
    fm1_ms += ms_;
}
static void hold(unsigned id) { fm1_in.pressed |= 1u << id; fm1_in.buttons |= 1u << id; app_frame(fm1_ms += 40); }
static void let(unsigned id) { fm1_in.buttons &= ~(1u << id); app_frame(fm1_ms += 40); }
static void btn(unsigned id) { hold(id); let(id); }
static void key(unsigned k, int d) { if (d) fm1_in.notes_pressed |= 1u << k, fm1_in.notes |= 1u << k; else fm1_in.notes &= ~(1u << k); app_frame(fm1_ms += 40); }
static void enc(unsigned id, int d) { fm1_in.enc_steps[id] = (int16_t)d; app_frame(fm1_ms += 40); }
static char got[2000]; static void crow_read(void) { unsigned n = 0, k; while (n < 1900 && (k = crow_take((uint8_t *)got + n, 64))) n += k; got[n] = 0; }
static unsigned out_n(unsigned st) { unsigned i, c = 0; for (i = mo_r; i != mo_w; i++) c += (midi_out_q[i % MQ_] >> 8 & 0xFF) == st; return c; }
static void run_(unsigned n) { unsigned k; for (k = 0; k < n; k += 40) { audio(40); app_frame(fm1_ms); } }
static void pic_(const char *n) { char b[60]; FILE *f; sprintf(b, "build/%s.raw", n); f = fopen(b, "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); }
#define BK_OK(w, t) ok(w, t)
#define BK_SECTOR (chip + 0xF9000)
#define BK_TURN() app_service(fm1_ms)
#define BK_PLAY() do { cp_run_cmd(cp_C_PLAY); audio(100); } while (0)
#define BK_STOP() BK_PLAY()
#define BK_SAME() (cp_P.bpm == 151)
#define BK_CHANGE() (cp_P.bpm = 60)
#define BK_AGAIN() app_boot_state()
#include "backup_check.h"
#define HC_T cp_pond_t
#define HC_GET(p) memcpy(p, &cp_P, sizeof(cp_pond_t))
#define HC_EDIT(r) do { cp_change(0); cp_P.bpm = (uint8_t)(40 + (r) % 180); cp_P.root = (uint8_t)((r) / 7 % 12); } while (0)
#define HC_CLEAR() (cp_un_n = cp_rd_n = cp_un_at = 0)
#define HC_UNDO() do { hold(9); btn(0); let(9); } while (0)
#define HC_REDO() do { hold(9); btn(2); let(9); } while (0)
#define HC_DEPTH 8
#define HC_TAP() do { fm1_in.buttons |= 1u << 9; fm1_in.pressed |= 1u << 9; btn(13); fm1_in.buttons &= ~(1u << 9); app_frame(fm1_ms); } while (0)
#define HC_BPM cp_P.bpm
#define HC_EXT(x) (cp_ext_n = (x) ? 100000u : 0u)
#include "hist_check.h"
int main(void)
{
    unsigned i, lit = 0, other = 0;
    /* the chip's registers: plain memory at their addresses, the SPI always done */
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000);
    memset(chip, 255, sizeof chip); app_boot_settings(); app_boot_storage(); app_boot_state();
    ok("the identity is Carpincho's", !strcmp(MELODEE_ID, "FM-1_227"));
    for (i = 0; i < 60; i++) app_frame(fm1_ms += 34);
    for (i = 0; i < 240 * 240; i++) { unsigned c = swap16(scr[i]); if (c == cp_ui_pal(1)) lit++; else if (c && c != cp_ui_pal(2) && c != cp_ui_pal(3)) other++; }
    ok("the power-on is drawn, in the ink and its dims only", blits >= 2 && lit > 1500 && !other);
    btn(8); audio(300); ok("silent until something moves", peak == 0);
    enc(6, 3); audio(1500); ok("PRESETS: it swims, and is heard though stopped", cp_L.tx == 10 && peak > 500); peak = 0; audio(9000);
    btn(12); audio(3000); ok("PLAY: the pond sounds", cp_playing && peak > 1000 && peak < 32768);
    key(26, 1); key(26, 0); audio(50); ok("the last white key: a column", cp_L.tx == 18);
    key(1, 1); audio(500); ok("the first black key held: under", cp_mv[0]); for (i = 0; i < 12; i++) app_frame(fm1_ms += 34); key(1, 0); ok("  let go: up again", !cp_mv[0]);
    fm1_in.notes_pressed |= 2u; app_frame(fm1_ms += 40); ok("  a tap shorter than a frame is still a tap", cp_mv[0]); fm1_in.notes_pressed |= 2u; app_frame(fm1_ms += 40); ok("  and the next one ends it", !cp_mv[0]);
    btn(3); enc(2, 2); ok("SEL, KNOB 1: ROOT", cp_P.root == 4); hold(9); btn(0); let(9); ok("SAVE held, OCT-: undone", cp_P.root == 2);
    btn(8); enc(0, 2); ok("SELECT: past LINE to WAKE, SEQ lit", cp_led_btn[9] == 2 && cp_led_btn[6] == 1); i = cp_P.home; hold(9); enc(0, 1); let(9); ok("SAVE held, SELECT: another pond, still WAKE", cp_P.home == (i + 1) % 5 && cp_led_btn[9] == 2); hold(9); enc(0, -1); let(9);
    { static char w[9][20]; int p, id, n = 0, wrong = 0, back = cp_page_at();   /* help: every card fits its nine lines */
      for (p = 0; p < 12; p++) for (cp_page_to(p % 11), cp_menu_ = p == 11, id = 0; id < 37; id++) { if (p == 11 && id == 8) continue; if ((id > 7 && id < 10) || (id > 23 && id < 30)) continue; cp_card_t c = cp_card(id); n++; if (cp_h_wrap(c.says, w) < 1 || !*c.name || strlen(c.name) > 15) { wrong++; printf("     too long: %s on page %d\n", c.name, p + 1); } }
      cp_menu_ = 0; cp_page_to(back); printf("     %d help cards\n", n); ok("every help card fits", !wrong);
      { int bad = 0; for (id = 0; id < cp_SU_COUNT; id++) { cp_card_t c; cp_menu_ = id < cp_SU_HOST ? 1 : 2; cp_row_ = (uint8_t)id; c = cp_card(0); if (cp_h_wrap(c.says, w) < 1 || !*c.name || strlen(c.name) > 15 || strcmp(c.name, cp_card(1 + cp_K_2).name)) { bad++; printf("     too long: %s\n", c.name); } } cp_menu_ = 0; ok("every setting has its card", !bad); }
      hold(1); for (n = 0; n < 14; n++) app_frame(fm1_ms += 34); ok("OCT+ held: help, OCT+'s step not taken", cp_h_show() && !cp_help_ && cp_keys_at == 3); enc(2, 1); ok("  KNOB 1: its card", cp_help_ == 4); let(1); ok("  let go: back", !cp_h_show() && cp_keys_at == 3); btn(1); ok("  tapped: a step", cp_keys_at == 4); btn(0); }
    hold(9); btn(8); let(9); ok("SAVE held, HOME: ABOUT", cp_led_btn[6] == 1);
    i = cp_P.how; enc(2, 1); ok("  KNOB 1 right: the manual's code", cp_about_n == 1 && cp_page == cp_PG_ABOUT); enc(2, 1); ok("  then the mark", cp_about_n == 2); enc(2, -1); enc(2, -1); ok("  left: back to the build", !cp_about_n && cp_P.how == i);
    btn(12); audio(50); ok("PLAY again: stopped", !cp_playing);
    usb.up = 1; usb.config = 1; mo_r = mo_w; btn(4); enc(2, 1); btn(12); audio(100); ok("bird 1 to MIDI: a note on channel 1", out_n(0x90) >= 1); btn(12); audio(20); ok("  let go at STOP", out_n(0x80) >= 1);
    hold(8); for (i = 0; i < 14; i++) app_frame(fm1_ms += 34); let(8); ok("HOME held: the settings", cp_menu_ == 1); for (i = 0; i < 7; i++) enc(2, 1); enc(3, 1); enc(3, 1); app_usb_host(); btn(8); ok("  USB HOST asks the platform for the port", uh.want == 1);
    uh_crow = 1; btn(4); enc(2, 2); audio(500); crow_read(); btn(12); audio(60); crow_read(); printf("     %s", got); ok("bird 1 to Just Friends through crow", strstr(got, "ii.jf.play_voice(") != 0); btn(12); audio(20);
    { static const char EG[] = "^^change(1,1)\n\r"; crow_in((const uint8_t *)EG, 15); ok("crow's input: nothing, unless asked", cp_edges == 0); cp_P.cin = 1; audio(60); crow_in((const uint8_t *)EG, 15); ok("  then read", cp_edges == 1); cp_P.cin = 0; audio(60); crow_read(); }
    /* the FM-1's own settings (device.c) */
    { unsigned k, c0, lit_, t0; cp_page_to(cp_PG_CLOCK + 1); cp_P.bpm = 60; fm1_ms += 500; for (k = 0; k < 12; k++) { fm1_in.enc_steps[2] = 1; app_frame(fm1_ms += 20); } t0 = cp_P.bpm; ok("KNOB ACCEL: a fast turn goes further", t0 > 90); cp_ui_btn(6, 1); for (k = 0; k < 14; k++) app_frame(fm1_ms += 34); cp_ui_btn(6, 0); enc(2, 1); enc(2, 1); enc(3, -1); btn(0); cp_page_to(cp_PG_CLOCK + 1); fm1_ms += 500; for (k = 0; k < 12; k++) { fm1_in.enc_steps[2] = -1; app_frame(fm1_ms += 20); } ok("  off: a click a step", cp_P.bpm == t0 - 12); cp_own_boot();
      app_frame(fm1_ms += 40); ok("LIGHTS", fm1_led_dim_mask[0] == 15);
      usb.config = 0; dev_batt = 600; run_(1200); lit_ = cp_ui_batt == 3; dev_batt = 500; run_(1200); ok("BATTERY: three bars, then low", lit_ && cp_ui_batt == 0); usb.config = 1; run_(1200); ok("  on USB", cp_ui_batt == 4);
      { static const uint8_t D[11] = {1, 2, 1, 0, 0, 0, 0, 48, 0, 0xB5, 10}; cp_own_in(D, 11); } run_(40); c0 = blits; for (k = 0; k < 290; k++) app_frame(fm1_ms += 1000); ok("SCREEN OFF, 5 MIN: not yet", dev_st == DEV_ON && blits > c0); for (k = 0; k < 20; k++) app_frame(fm1_ms += 1000); c0 = blits; run_(1000); ok("  then dark, and nothing drawn", dev_st == DEV_OFF && blits == c0);
      k = cp_page; fm1_in.pressed |= 1u << 3; fm1_in.buttons |= 1u << 3; run_(600); ok("  a touch wakes it, and does nothing else", dev_st == DEV_ON && cp_page == k); fm1_in.buttons = 0; run_(200); c0 = blits; run_(200); ok("  then it is as before", blits > c0); btn(3); ok("  and the next one acts", cp_page != k); cp_own_boot(); }
    /* the USB port as a host: a MIDI device on a hub, through the platform's own tables */
    { char w[2400]; int k, crow = uh_crow; const unsigned pg = cp_page; uh_crow = 0; cp_host_wants = 1; app_usb_host(); uh.on = 1; app_usb_host(); run_(80); ok("USB HOST, nothing there", !strcmp(cp_host_words(), "NOTHING PLUGGED IN"));
      uh_dg.root = UH_R_HUB; uh_dg.root_cls = 9; uh_dg.ports[0] = 4; uh_dg.nbr[0] = 4; uh_dg.res[0][0] = UH_R_MIDI; uh_dg.res[0][1] = UH_R_EMPTY; uh_dg.res[0][2] = UH_R_NOMIDI; uh_dg.cls[0][2] = 8; uh_dg.st[0][0] = 0x103; uh_d[0].addr = 2; uh_d[0].id = 0x23670104u; strcpy(uh_d[0].name, "EP-40 RIDDIM");
      app_usb_host(); run_(80); ok("  a device: its name", !strcmp(cp_host_words(), "EP-40 RIDDIM READY") && !strcmp(cp_msg, "EP-40 READY")); { FILE *f = fopen("build/usb-0.raw", "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); }
      cp_page = cp_PG_ABOUT; cp_about_n = 0; run_(80); { FILE *f = fopen("build/usb-1.raw", "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); } enc(2, 1); ok("  ABOUT: KNOB 1 to the scan", cp_about_n == 3); run_(80); { FILE *f = fopen("build/usb-2.raw", "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); }
      for (w[0] = 0, k = 0; cp_host_line(k, w + strlen(w)); k++) strcat(w, "|"); ok("  the scan, port by port", strstr(w, "1 EP-40 RIDDIM||ROOT FS HUB 09|") && strstr(w, "|P1 0103 MIDI ") && strstr(w, "ID 2367:0104"));
      enc(3, 1); enc(3, 1); enc(3, 1); run_(80); ok("  KNOB 2 scrolls", cp_hw_.top == 1); enc(2, 1); ok("  then the code, then the mark, and back", cp_about_n == 1); enc(2, 1); ok("  the mark", cp_about_n == 2); enc(2, -1); enc(2, -1); ok("  the scan again", cp_about_n == 3);
      cp_menu_ = 3; run_(80); { FILE *f = fopen("build/usb-3.raw", "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); } cp_menu_ = 2; cp_row_ = cp_SU_HOST; run_(80); { FILE *f = fopen("build/usb-4.raw", "wb"); fwrite(cp_fb, 1, 14400, f); fclose(f); } cp_menu_ = 0; uh_crow = 1; app_usb_host(); ok("  a crow beside it", !strcmp(cp_host_words(), "CROW, EP-40 RIDDIM"));
      uh_d[0].addr = 0; uh_crow = 0; uh_dg.res[0][0] = 0; app_usb_host(); run_(80); ok("  gone, and what is left has no MIDI", !strcmp(cp_host_words(), "NOT A MIDI DEVICE"));
      memset(&uh_dg, 0, sizeof uh_dg); cp_host_wants = 0; uh.on = 0; app_usb_host(); run_(80); ok("  off: ABOUT without it", cp_about_n == 0); cp_page = pg; uh_crow = crow; run_(80); }
    /* a hub with a crow, a USB to MIDI cable, a Rytm and a Digitone (Theo's), and then a 16n */
    { static const char *const N[4] = {"CROW", "DOREMIDI", "ANALOG RYTM", "DIGITONE"}; static const uint32_t ID[4] = {0x04835740u, 0x19990001u, 0x19350006u, 0x1935000Eu}; unsigned k, n; const unsigned pg = cp_page; const uint8_t was = cp_P.bpm;
      cp_host_wants = 1; uh.on = 1; for (k = 0; k < 4; k++) { uh_d[k].addr = (uint8_t)(k + 1); uh_d[k].id = uh_mid[k] = ID[k]; uh_d[k].lp = (uint8_t)k; uh_d[k].cdc = !k; strcpy(uh_d[k].name, N[k]); } uh_crow = 1; app_usb_host(); run_(80);
      ok("four on a hub: three to play to, and crow", !cp_pt_.name[0][0] && !strcmp(cp_pt_.name[1], "DOREMIDI") && !strcmp(cp_pt_.name[2], "RYTM") && !strcmp(cp_pt_.name[3], "DIGITONE") && !strcmp(cp_host_words(), "CROW, 3 DEVICES"));
      { char seen[80] = ""; btn(4); for (k = 0; k < 12; k++) { enc(2, -1); } for (k = 0; k < 12; k++) { const int o = cp_P.o[0].out, v = cp_P.o[0].dev; strcat(seen, o == cp_O_FM1 ? "FM1 " : o == cp_O_CROW ? "CROW " : o == cp_O_JF ? "JF " : o == cp_O_WS ? "WS" : ""); if (o == cp_O_MIDI) { strcat(seen, cp_host_to4(v)); strcat(seen, " "); } if (o == cp_O_WS) break; enc(2, 1); }
        printf("     %s\n", seen); ok("  OUT: each by its name", !strcmp(seen, "FM1 ALL DORE RYTM DIGI CROW JF WS")); for (k = 0; k < 3; k++) enc(2, -1); ok("  and back through them", cp_P.o[0].dev == 4); run_(40); pic_("dev-out"); }
      uh.run = 1; uh.out_mps = 64; mo_r = mo_w; btn(12); audio(3000); btn(12); audio(20); for (n = 0, k = mo_r; k != mo_w; k++) if ((midi_out_q[k % MQ_] >> 8 & 0xF0) == 0x90 || (midi_out_q[k % MQ_] >> 8 & 0xF0) == 0x80) n |= 1u << (midi_out_q[k % MQ_] >> 4 & 15u) % 16u; ok("  its notes, on and off, to the Digitone alone", n == 1u << 8);
      uh_d[3].addr = 0; app_usb_host(); run_(40); ok("  it is unplugged: DEV4", !strcmp(cp_host_to4(4), "DEV4") && cp_P.o[0].dev == 4);
      uh_d[3].addr = 4; uh_d[3].lp = 0; uh_mid[0] = ID[3]; uh_d[0].lp = 3; uh_mid[3] = ID[0]; for (k = 0; k < 6; k++) app_usb_host(); ok("  back in another place: its own port again", !strcmp(cp_pt_.name[3], "DIGITONE") && !cp_pt_.name[0][0]);
      /* the faders */
      #define CC_(from, c, v) midi_enqueue(0x0Bu | (unsigned)(from) << 4 | 0xB000u | (unsigned)(c) << 16 | (unsigned)(v) << 24, (from) == 9 ? 2u : 1u), audio(60), app_frame(fm1_ms += 40)
      CC_(2, 40, 100); ok("a 16n's CC 40 on the hub: the echo", cp_P.echo == 79 && !strcmp(cp_msg, "ECHO 100")); CC_(9, 44, 0); ok("  by TRS too", cp_P.o[0].vel == 4); CC_(3, 99, 1); CC_(3, 38, 90); ok("  an NRPN's CC 38 is no fader", cp_P.tone[1] != 71);
      CC_(2, 32, 127); audio(40); ok("  CC 32 swims", cp_L.tx == 21);
      btn(2); enc(3, 1); hold(9); CC_(2, 70, 10); CC_(2, 70, 11); ok("SAVE held, a knob turned, a fader moved: learnt", !strcmp(cp_msg, "LEARNT CC70")); let(9); ok("  and SAVE let go keeps nothing", !cp_kp_due); CC_(2, 70, 0); ok("  it moves that", !cp_P.time);
      cp_menu_ = 1; cp_row_ = cp_SU_FADERS; enc(3, 1); ok("the settings' FADERS", cp_menu_ == 4); CC_(2, 43, 64); ok("  a moved fader's link comes up", cp_fd_at == 11); run_(40); pic_("faders"); enc(4, -1); ok("  KNOB 3: what it sets", cp_fd_to[11] == cp_TO_RVRB);
      hold(9); CC_(2, 32, 3); let(9); ok("  SAVE held: its CC onto this one, the other gets its old one", cp_fd_cc[11] == 32 && cp_fd_cc[0] == 43); enc(5, 1); ok("  KNOB 4: from one device", cp_fd_from == 2); { const uint8_t q = cp_P.echo; CC_(3, 40, 1); ok("  the others are not heard", cp_P.echo == q); }
      { uint8_t b[cp_FD_KEPT], c[cp_FD_KEPT]; cp_fd_out(b); cp_fd_boot(); cp_fd_in(b, cp_FD_KEPT); cp_fd_out(c); ok("  kept, and back", !memcmp(b, c, sizeof b)); cp_fd_boot(); } btn(0); ok("  OCT-: the list", cp_menu_ == 1); run_(40); pic_("list"); cp_menu_ = 0;
      for (k = 0; k < 4; k++) uh_d[k].addr = 0; uh_crow = 0; cp_host_wants = 0; uh.on = 0; app_usb_host(); run_(80); cp_page = pg; cp_P.bpm = was; run_(2000); }
    #define STEP_ ((int)cp_s16)
    {   /* one clock at a time, and in step after a Stop inside a 16th (the audit of 2026-12-31) */
        #define RT_(st, from) midi_enqueue(0xFu | (unsigned)(st) << 8, from)
        #define PULSES_(n, both) do { int z_; for (z_ = 0; z_ < (n); z_++) { RT_(0xF8, 2u); audio(10); if (both) RT_(0xF8, 1u); audio(10); if (STEP_ != was_) { was_ = STEP_; got_++; } } } while (0)
        int was_, got_ = 0, cut; audio(1000); RT_(0xFA, 2u); was_ = STEP_; PULSES_(48, 0); got_ = 0; PULSES_(96, 0); ok("a clock by TRS: 16 steps in 96 pulses", got_ == 16);
        got_ = 0; PULSES_(96, 1); ok("  one by USB as well: still 16", got_ == 16); RT_(0xFA, 1u); RT_(0xFC, 1u); audio(5); got_ = 0; PULSES_(96, 0); ok("  its Start and Stop change nothing meanwhile", got_ == 16);
        for (cut = 1; cut < 6; cut++) { int k, at = -1; RT_(0xFA, 2u); audio(5); PULSES_(48 + cut, 0); RT_(0xFC, 2u); audio(10); was_ = STEP_; RT_(0xFB, 2u); for (k = 0; k < 12 && at < 0; k++) { got_ = 0; PULSES_(1, 0); if (got_) at = k; } if (at != 6 - cut) { printf("     cut at %d: the next step on pulse %d\n", cut, at); break; } } ok("  Continue after a Stop inside a 16th: in step", cut == 6);
        midi_enqueue(0x3u | 0xF2u << 8 | 37u << 16, 2u); audio(5); ok("  Song Position: 37 sixteenths in", cp_s16 == 37); RT_(0xFB, 2u); audio(5); was_ = STEP_; got_ = 0; PULSES_(96, 0); ok("  and Continue goes on from there", got_ == 16 && cp_s16 == 37 + 16);
        RT_(0xFC, 2u); audio(2000);
    }
    app_quiet(); ok("nothing written to flash without SAVE", writes == 0);
    hist_check();
    audio(200); btn(8); cp_P.bpm = 151; btn(9); for (i = 0; i < 80; i++) app_frame(fm1_ms += 34); ok("SAVE tapped: written, in its own sector alone", writes > 1 && !outside && !memcmp(chip + 0xF9000, "CAR1", 4) && chip[0xF9FFF] == 255);
    cp_P.bpm = 60; app_boot_state(); ok("  power-on: it is back", cp_P.bpm == 151);
    {   /* scenes, through the panel, the sound's own blocks and the chip */
        static cp_pond_t a, b; int n_, w0 = (int)writes; btn(7); btn(7); if (cp_page != cp_PG_SCENE) btn(7); cp_ui_pond(1); a = cp_P; hold(9); key(0, 1); key(0, 0); let(9); for (i = 0; i < 80; i++) app_frame(fm1_ms += 34); cp_ui_pond(2); b = cp_P; hold(9); key(2, 1); key(2, 0); let(9); for (i = 0; i < 80; i++) app_frame(fm1_ms += 34);
        ok("SCENES: two kept, written, in their own sector", (int)writes > w0 && !outside && !memcmp(chip + 0xF9400, "CSC1", 4) && chip[0xF9F00] == 255); app_boot_state(); btn(7); btn(7); if (cp_page != cp_PG_SCENE) btn(7); cp_P.bpm = 151;
        key(0, 1); key(0, 0); audio(20); app_frame(fm1_ms += 34); ok("  power-on: the first is there", cp_P.home == 1 && cp_P.stack == a.stack && cp_P.root == a.root && cp_P.bpm == 151 && !memcmp(cp_P.w[1].xy, a.w[1].xy, 96)); btn(12); audio(300); key(2, 1); key(2, 0); audio(300); app_frame(fm1_ms += 34); ok("  while it plays: it waits", cp_P.home == 1);
        for (n_ = 0; n_ < 60 && cp_P.home == 1; n_++) { audio(40); app_frame(fm1_ms); } ok("  then it is there, on the bar", cp_P.home == 2 && cp_P.how == b.how && cp_playing); btn(12); audio(1000); cp_P.bpm = 151; btn(9); for (i = 0; i < 80; i++) app_frame(fm1_ms += 34); }
    { int out_ = outside; unsigned n_; static unsigned char all[4096]; bk_checks(); ok("  all of it in its own sector", outside == out_); app_boot_state(); ok("  the scenes with it", cp_sc_len(0) && cp_sc_len(1) && !cp_sc_len(2));
      memcpy(all, chip + 0xF9000, 4096); bk_file[72 * 25 + 30] ^= 1u; n_ = (unsigned)bk_answer(1); ok("  one damaged among the scenes: refused", n_ == 1u); bk_file[72 * 25 + 30] ^= 1u;
      memmove(bk_file + 72 * 19, bk_file + bk_file_n - 6, 6); bk_file_n = 72 * 19 + 6; memset(bk_file + 72 * 18 + 7 + 18, 0, 46); n_ = (unsigned)bk_answer(1); ok("  a file from before the scenes: the pond, and no scenes", !n_ && cp_P.bpm == 151 && !cp_sc_len(0) && !memcmp(all, chip + 0xF9000, 1024)); }
    ok("the driver refuses the sectors beside it", st_erase(0xF8000u) && st_erase(0xFA000u) && !outside);
    printf(bad ? "FAILED\n" : "all passed\n"); return bad;
}
