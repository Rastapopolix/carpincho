/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARPINCHO_UI_H
#define CARPINCHO_UI_H
#include <stdint.h>
#ifndef CP_BUILD
#define CP_BUILD "V0.1"
#endif
enum { UV_PANEL, UV_BARE, UV_WIDE, UV_INSTALL, UV_BOOT, UV_MARK, UV_LOGO, UV_HUB };   /* the site's pictures of the same pond */
extern uint8_t fb[], led_key[27], led_btn[], host_on, host_wants, host_cpu, ui_view, ui_fail;
extern float ui_prog;
/* the sector, for the host: keep.c's image, then the scenes (scene.c). kp_write writes both, sc_im as it stands; sc_read reads the scenes */
#define SC_AT 1024u
#define SC_LEN 2816u
extern uint8_t sc_im[];
int sc_read(uint8_t *b, uint32_t n);
int sc_sound(const uint8_t *b);                                /* a backup's scenes: whole, or none there */
void ui_boot(void);
void ui_stir(uint32_t t);                                      /* a clock too fast to repeat, before the panel is read: each power-on its own coast */
void ui_pond(int n);
void ui_key(int k, int down);                                  /* 0..26, F3 up */
void ui_btn(int b, int down);
void ui_enc(int e, int d);
void ui_point(float x, float y);                              /* (CP_WIDE) */
void ui_power(int bars);                                       /* 0-3, 4 on USB, -1 not known */
void ui_draw(void);                                            /* a picture, 30 a second */
uint16_t ui_pal(int i);
uint32_t ui_rgb(int i);                                         /* the same, 0xRRGGBB */
#endif
