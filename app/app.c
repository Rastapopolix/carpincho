/* SPDX-License-Identifier: GPL-3.0-only
 * Carpincho: the FM-1 firmware's unity build, on Tessera's platform (Theo Dainis; Felucca's, by Leo Kuroshita, under it):
 *   python3 tessera/tools/build.py --app .
 * After Insular's and Soft Wax's app.c. The platform keeps the boot, USB and TRS MIDI, the audio interrupt, the USB host and the
 * update entry; this file defines the app_* hooks and hands the panel and the screen to src/, the same code as the
 * browser's. It writes one flash sector, KP_AT, for what is yours (src/keep.c), and only when SAVE is tapped. */
#include "build_options.h"
#ifndef MELODEE_CACHE_RAM
#define MELODEE_CACHE_RAM 0
#endif
#ifndef MELODEE_CORE1_TEST
#define MELODEE_CORE1_TEST 0
#endif
#define MELODEE_FLASH 1                                 /* the update entry needs the driver */
#define MELODEE_OTA 1                                   /* always replaceable over USB */
#define MELODEE_OTA_DRYRUN 0
#define MELODEE_USB_AUDIO 1
#define UH_NAME8_TEST 1
#define UH_CDC 1                                        /* a crow on the host */
#define UH_MULTI 1                                      /* and MIDI devices beside it, on a hub */
#define MELODEE_USB_HOST 1
#define MELODEE_CDC 0
#define MELODEE_UART 1                                  /* TRS MIDI IN: its clock */
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_227"                           /* "CAR" on a phone's keys */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-dev"
#endif
/* what is kept: one flash sector (src/keep.c). Reel, Tessera MIDI, Achuma, Insular and Ferric keep theirs there too, and each overwrites the
 * others'. The driver may write there and where an update is staged, nowhere else */
#define KP_AT 0xF9000u
#define FL_RANGE_OK(off, n) (FL_IN(off, n, KP_AT, KP_AT + 0x1000u) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI))
#define APP_USB_BCD 0x0801                       /* (its own: Soft Wax 0x0409, Reel 0x0501, Rinse 0x0601, Insular 0x0701) */
#define APP_USB_STR2 {30, 3, 'C', 0, 'a', 0, 'r', 0, 'p', 0, 'i', 0, 'n', 0, 'c', 0, 'h', 0, 'o', 0, ' ', 0, 'F', 0, 'M', 0, '-', 0, '1', 0}
#define APP_USB_STR3 {26, 3, 'C', 0, 'a', 0, 'r', 0, 'p', 0, 'i', 0, 'n', 0, 'c', 0, 'h', 0, 'o', 0, ' ', 0, 'I', 0, 'n', 0}
#define APP_USB_STR4 {28, 3, 'C', 0, 'a', 0, 'r', 0, 'p', 0, 'i', 0, 'n', 0, 'c', 0, 'h', 0, 'o', 0, ' ', 0, 'O', 0, 'u', 0, 't', 0}
#define TESS_BIG_SCREEN 0
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_power.h"
#include "fm1_clock.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_cache.h"
#include "fm1_multicore.h"
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"
#include "melodee_tables.h"
#include "libc.c"
#ifndef LCD_BAUD
#define LCD_BAUD 1u                                     /* 30 MHz, as Soft Wax found clean */
#endif
#include "lcd.c"
#include "gfx.c"
#include "core.h"
#define MIDI_TIME_NOW() fm1_ticks()
#define MIDI_TICKS_PER_MS (1000u * FM1_TICKS_PER_US)
#include "usb.c"
#include "midi_uart.c"
static void bk_byte(uint8_t b);                          /* the backup (backup.c) */
static void app_sysex_byte(uint8_t b) { bk_byte(b); }
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }
static void hexs(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}
static void scr_wake_now(void);                         /* device.c */
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- Carpincho ---- */
#define CP_POOL __attribute__((section(".pool")))
#define CP_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#define CP_PUBLISH() RING_PUBLISH()
#define CP_BUILD MELODEE_VERSION
static int uh_diag_line(uint32_t i, char *b);            /* usb_host.c */
#define HOST_SCAN(i, b) uh_diag_line((uint32_t)(i), b)
#include "cp_names.h"                                   /* its short names, apart from the platform's */
#include "../src/engine.c"
#include "../src/synth.c"
#include "../src/out.c"
#include "../src/run.c"
#define UI_MS() fm1_ms
#include "../src/ui.c"
/* what the app calls, by names of its own */
enum { APP_BTNS = B_COUNT, APP_ENCS = K_COUNT, APP_PLAY = C_PLAY };
#include "cp_names_end.h"
#define DEV_LIGHTS cp_own_lights()
#define DEV_DARK cp_own_dark()
#define DEV_POWER(l) cp_ui_power(l)
#include "device.c"

void host_midi(uint32_t pkt) { midi_out_event(uh.on ? pkt : pkt & ~0xF0u); }   /* (from the audio, as midi_out_event wants) */
static int crow_wants(void) { return cp_crow_wants_(); }
static uint32_t crow_take(uint8_t *b, uint32_t max) { return cp_crow_take_(b, max); }
static void crow_in(const uint8_t *b, uint32_t n) { cp_crow_in_(b, n); }

extern uint8_t _resource_start[];     /* the audio working arena (app.ld): the echo's 128 KB of its 139 at least; the reverb's 32 if it has them */
extern uint8_t _resource_end[];
static uint32_t cpa_master = 1024u;
static void app_boot_settings(void) { ux.bg = 0; ux.theme = ux.text = ux.ink = cp_ui_pal(1); }
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void) { lcd_fill(0, 0, 240, 240, 0); }
static void app_boot_state(void)
{
    int16_t *mem = (int16_t *)(((uintptr_t)_resource_start + 15u) & ~(uintptr_t)15u);
    cp_syn_boot(44100.0f, mem, (uint32_t)((uintptr_t)_resource_end - (uintptr_t)mem));
    cp_run_boot(44100.0f); cp_eng_boot(); cp_out_boot(); cp_ui_stir(fm1_ticks()); cp_ui_boot();
}
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
/* the ports 1-4 of src/host.c, as Soft Wax's sw_devs: a device is put back at the port it had, by its VID:PID (kept as a byte, cp_pt_.id); a new one keeps the port it got */
static uint8_t cpa_hash(uint32_t id) { const uint32_t h = (id * 2654435761u) >> 24; return (uint8_t)(h ? h : 1u); }
static void cpa_ports(void)
{
    uint32_t p, q, s;
    for (p = 0; p < UH_DEVS; p++) {
        char b[9];
        uint8_t h;
        s = uh.on ? uh_port_slot(p) : UH_DEVS;
        cp_host_port((int)p, "");
        if (s == UH_DEVS || !uh_mid[p]) continue;
        h = cpa_hash(uh_mid[p]);
        if (h != cp_pt_.id[p]) {
            for (q = 0; q < UH_DEVS && !(q != p && cp_pt_.id[q] == h); q++) {}
            if (q < UH_DEVS && !(uh_mid[q] && uh_port_slot(q) != UH_DEVS && cpa_hash(uh_mid[q]) == cp_pt_.id[q])) { uh_port_swap(p, q); return; }   /* (the rest at the next look) */
            cp_pt_.id[p] = h;
        }
        if (uh_d[s].cdc) continue;                      /* (crow: not MIDI) */
        b[0] = 0;
        if (uh_d[s].name[0]) (void)uh_name8(b, uh_d[s].name);
        cp_host_port((int)p, b[0] ? b : "MIDI");
    }
}
/* what the host found, for the screen (src/host.c): each MIDI device by name, a crow, or why there is nothing */
static void cpa_usb(void)
{
    static const uint8_t WHY[16] = {[UH_R_HUB] = 1, [UH_R_NOMIDI] = 2, [UH_R_LOW] = 3, [UH_R_RESET] = 4, [UH_R_ENABLE] = 4, [UH_R_DESC] = 4, [UH_R_ADDR] = 4, [UH_R_CFG] = 4, [UH_R_SETCFG] = 4, [UH_R_HUBFAIL] = 4, [UH_R_DEEP] = 4};
    uint32_t s, p, why = 0;
    int n = 0;
    if (uh.on) {
        for (s = 0; s < UH_DEVS; s++) if (uh_d[s].addr && !uh_d[s].cdc) cp_host_dev(n++, uh_d[s].name);
        why = WHY[uh_dg.root & 15u];
        if (why == 4u && uh.tries < UH_ROOT_TRIES) why = 0; /* (it is asked again) */
        for (s = 0; s < UH_HUBS; s++) for (p = 0; p < uh_dg.ports[s]; p++) if (WHY[uh_dg.res[s][p] & 15u] > why) why = WHY[uh_dg.res[s][p] & 15u];
    }
    cp_host_is(n, uh_crow != 0, (int)why);
}
static void app_usb_host(void) { cpa_ports(); uh.want = cp_host_wants; cp_host_on = uh.on; uh.msg = 0; cpa_usb(); }
static void app_usb_retried(uint32_t ms) { (void)ms; }
static void app_usb_audio_switched(void) {}
static void app_master(uint32_t k10) { cpa_master = k10; pn.master = (uint16_t)k10; }
static uint32_t app_uboot_buttons(void) { return 3u; }  /* OCT- and OCT+ held 5 s */
static void app_uboot_countdown(uint32_t left) { (void)left; }
static void app_uboot_screen(const char *what, uint32_t wake)
{
    (void)wake;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
}
static void bk_loop(void);
static void app_service(uint32_t ms) { (void)ms; bk_loop(); }
static void app_service_after(uint32_t ms) { (void)ms; }
static void app_quiet(void) { if (cp_playing) cp_run_cmd(APP_PLAY); }
static void app_redraw(void) { gfx_forget(); }

/* the screen: 120 x 120 bytes to two strips of 240 x 120, 2 x 2 each */
static void cpa_blit(void)
{
    uint16_t pal[8];
    uint32_t i, x, y, s;
    for (i = 0; i < 8u; i++) pal[i] = swap16(cp_ui_pal((int)i));
    for (s = 0; s < 2u; s++) {
        cv_begin(240, 120, 0);
        for (y = 0; y < 60u; y++) {
            const uint8_t *src = cp_fb + (s * 60u + y) * 120u;
            uint16_t *d = cv_px + y * 480u;
            for (x = 0; x < 120u; x++) d[2u * x] = d[2u * x + 1u] = d[240u + 2u * x] = d[241u + 2u * x] = pal[src[x] & 7u];
        }
        cv_blit(0, s * 120u);
    }
}
static void cpa_led(uint32_t id, uint32_t v)            /* 0 off, 1 dim, 2 lit */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                const uint8_t m = (uint8_t)(1u << r);
                fm1_led[p] = v == 2u ? fm1_led[p] | m : fm1_led[p] & (uint8_t)~m;
                fm1_led_dim[0][p] = v == 1u ? fm1_led_dim[0][p] | m : fm1_led_dim[0][p] & (uint8_t)~m;
            }
}
static volatile uint32_t cpa_cpu;
static void app_frame(uint32_t m)
{
    static uint32_t shown, keys_were, btns_were;
    uint32_t i, press, down, keys, btns, up;
    /* the matrix ids of the labels B_FX .. B_OCTU and K_SELECT .. K_4 (panel_link.c PN_BTN_DEF, PN_ENC_DEF) */
    static const uint8_t BTN[APP_BTNS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[APP_ENCS] = {0, 1, 6, 2, 3, 4, 5};
    if (dev_frame()) return;                            /* the screen is dark, or waking */
    press = fm1_input_edges(0); down = fm1_input_note_edges(); keys = fm1_in.notes; btns = fm1_in.buttons;
    /* a press is the edge the platform kept; a release, a key that was down and is not (a tap between two frames: both) */
    cp_ui_stir(fm1_ticks());                            /* (a press at the power-on picture: a human moment, another coast) */
    for (i = 0; i < 27u; i++) if (down >> i & 1u) cp_ui_key((int)i, 1);
    up = (keys_were | down) & ~keys; keys_were = keys;
    for (i = 0; i < 27u; i++) if (up >> i & 1u) cp_ui_key((int)i, 0);
    if (press >> BTN[7] & 1u) cp_ui_btn(7, 1);          /* SAVE before what is pressed with it */
    for (i = 0; i < APP_BTNS; i++) if (i != 7u && press >> BTN[i] & 1u) cp_ui_btn((int)i, 1);
    up = (btns_were | press) & ~btns; btns_were = btns;
    for (i = 0; i < APP_BTNS; i++) if (up >> BTN[i] & 1u) cp_ui_btn((int)i, 0);
    for (i = 0; i < APP_ENCS; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) { (void)cp_own_spin(dev_spin(i, d)); cp_ui_enc((int)i, d); } }
    if (m - shown < 33u) return;
    shown = m;
    cp_host_cpu = (uint8_t)(cpa_cpu * 100u >> 8);
    cp_ui_draw();
    dev_lights();
    for (i = 0; i < 27u; i++) cpa_led(14u + i, cp_led_key[i]);
    for (i = 0; i < APP_BTNS; i++) cpa_led(BTN[i], cp_led_btn[i]);
    cpa_blit();
    dev_shown();
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static void cpa_midi_in(void)                           /* clock, Start, Continue, Stop: USB or TRS */
{
    uint32_t left = 64u;
    if (midi_in_overflow) { mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0; }
    while (mi_r != mi_w && left--) {
        uint32_t at = mi_r % MQ, st = midi_in_q[at] >> 8 & 0xFFu, t = midi_in_time[at];
        if (midi_render_timed && (int32_t)(t - midi_render_time) > 0) break;   /* (a later block's) */
        mi_r++;
        if (st >= 0xF0u && st != 0xFEu && !dev_clock(st, midi_in_source[at] == 2u ? 9u : uh.on ? 2u + (midi_in_q[at] >> 4 & 7u) : 1u, fm1_ms)) { RING_PUBLISH(); continue; }   /* (another clock is followed) */
        if (st == 0xF8u) cp_run_pulse_in(midi_in_ms[at]);
        else if (st == 0xFAu || st == 0xFBu) cp_run_start_in(st == 0xFAu);
        else if (st == 0xFCu) cp_run_stop_in();
        else if (st == 0xF2u) cp_run_song_at((midi_in_q[at] >> 16 & 0x7Fu) | (midi_in_q[at] >> 24 & 0x7Fu) << 7);
        if ((st & 0xF0u) == 0xB0u) cp_fd_heard(midi_in_source[at] == 2u ? cp_FD_TRS : uh.on ? (int)(midi_in_q[at] >> 4 & 7u) : 0, (int)(midi_in_q[at] >> 16 & 0x7Fu), (int)(midi_in_q[at] >> 24 & 0x7Fu));
        if (st >= 0x80u && st < 0xFEu && st != 0xF8u) cp_run_heard(st, midi_in_q[at] >> 16 & 0x7Fu, midi_in_q[at] >> 24 & 0x7Fu);
        RING_PUBLISH();
    }
}
static float cpa_l[CTL], cpa_r[CTL];
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    const float vol = (float)cpa_master * (32767.0f / 1024.0f);
    uint32_t i;
    (void)t_out;
    cp_crow_here = uh_crow != 0;
    cpa_midi_in();
    cp_run_block(n);
    cp_syn_run(cpa_l, cpa_r, n, cp_run_step_frames);
    for (i = 0; i < n; i++) {
        out[2u * i] = (int32_t)(cpa_l[i] * vol);
        out[2u * i + 1u] = (int32_t)(cpa_r[i] * vol);
    }
}
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    cpa_cpu = q8 > cpa_cpu ? q8 : cpa_cpu - ((cpa_cpu - q8) >> 6);
    return q8;
}
#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
#include "ota.c"
#include "ota_hw.c"
int kp_read(uint8_t *b, uint32_t n) { return flash_ok && !st_read(KP_AT, b, n); }
enum { SC_AT_ = 1024, SC_LEN_ = 2816 };                 /* src/ui.h's */
_Static_assert(sizeof cp_sc_im == SC_LEN_, "the scenes");
int sc_read(uint8_t *b, uint32_t n) { return flash_ok && !st_read(KP_AT + SC_AT_, b, n); }
static int kp_same(uint32_t at, const uint8_t *b, uint32_t n)
{
    uint8_t r[128]; uint32_t i, j;
    for (i = 0; i < n; i += sizeof r) {
        if (st_read(at + i, r, sizeof r)) return 0;
        for (j = 0; j < sizeof r; j++) if (r[j] != b[i + j]) return 0;
    }
    return 1;
}
static int kp_put(const uint8_t *b, uint32_t n, const uint8_t *b2, uint32_t n2)   /* one after the other: erased (the sound stops, 0.05 - 0.3 s), written, read back; twice at most */
{
    uint32_t tries;
    for (tries = 0; flash_ok && tries < 2u; tries++) {
        fm1_wdt_feed();
        if (st_erase(KP_AT) || st_prog(KP_AT, b, n) || (n2 && st_prog(KP_AT + n, b2, n2))) continue;
        if (kp_same(KP_AT, b, n) && kp_same(KP_AT + n, b2, n2)) return 1;
    }
    return 0;
}
int kp_write(const uint8_t *b, uint32_t n) { return kp_put(b, n, cp_sc_im, SC_LEN_); }
/* the backup of what SAVE keeps */
#define BK_1 'C'
#define BK_2 'P'
#define BK_AT KP_AT
#define BK_LEN (SC_AT_ + SC_LEN_)
#define BK_BODY 1024u                                   /* (the pond's, under its own CRC; a backup from before the scenes ends there) */
#define BK_MORE(im) cp_sc_sound((im) + BK_BODY)
#define BK_MAGIC 0x31524143u
#define BK_CRC 4u
#define BK_BUSY() (cp_playing != 0)
#define BK_ALIEN() (cp_kp_state == cp_KS_OTHER)
#define BK_PUT(im) kp_put(im, BK_LEN, 0, 0)
#define BK_LOAD() do { (void)cp_kp_open(); cp_sc_open(); cp_scale_user(cp_user_bits()); } while (0)
_Static_assert(sizeof cp_kp_im == BK_BODY && BK_LEN == 3840u, "the whole image");
#include "backup.c"
static void app_boot_storage(void)                      /* what an interrupted update left (what is kept: ui_boot) */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
