/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARPINCHO_OUT_H
#define CARPINCHO_OUT_H
#include "carpincho.h"
#include "own.h"
/* where a voice plays (dest_t.out) and its channel or voice (dest_t.och) */
enum { O_FM1, O_MIDI, O_CROW, O_JF, O_WS, O_COUNT };
/* CROW's och: 1V/oct on one output and a pulse (or an envelope, E) on the next; or a pulse alone */
enum { CR_12, CR_34, CR_12E, CR_34E, CR_T1, CR_T2, CR_T3, CR_T4, CR_COUNT };
extern uint8_t crow_here;                                      /* the host's: a crow is connected */
void out_boot(void);
void out_note(int v, int midi, int vel);                       /* eng_step's note_fn */
void out_tick(uint32_t ms8);                                   /* each audio block: ms8 = its length, 1/256 ms */
void out_off_all(void);
void out_let_all(void);                                        /* another scene: what is held elsewhere lets go, what rings here rings on */
void out_clock_step(void);                                     /* a step begins: crow's CLK output */
void out_midi_rt(uint32_t b);                                  /* F8, FA, FC (MCLK on) */
uint32_t out_step_ms(void);
uint32_t run_len_ms(uint32_t len);                             /* so many 16ths from this one, with the swing */
int crow_wants_(void);                                         /* the text for crow: whole lines */
uint32_t crow_take_(uint8_t *b, uint32_t max);
void crow_in_(const uint8_t *b, uint32_t n);
void host_midi(uint32_t pkt);                                  /* the host's: a USB-MIDI event packet out */
/* run.c: PLAY and the clock */
extern volatile uint8_t playing;
enum { C_PLAY = 0x100, C_NUDGE = 0x1000, C_TO = 0x2000, C_WAKE = 0x3000, C_REC = 0x4000 };
/* C_NUDGE | (dx + 32) << 6 | (dy + 32); C_TO | x << 6 | y, 63 for "as it is"; C_WAKE, C_REC | slot */
void run_cmd(uint32_t c);                                      /* from the main loop */
void run_boot(float sr);
float run_rate(void);                                          /* the rate run_boot was given */
void run_block(uint32_t frames);                               /* from the audio: the steps and notes due */
void run_pulse_in(uint32_t ms);                                /* a MIDI clock pulse in */
int run_ext(void);                                             /* a clock from outside sets the tempo now */
void run_start_in(int rewind), run_stop_in(void), run_song_at(uint32_t n);
void run_crow_edge(void), run_crow_reset(void), run_crow_key(int cents);   /* crow's inputs: a step; from the top; the key */
void run_heard(uint32_t st, uint32_t a, uint32_t b);           /* a MIDI message in, but a clock's */
int run_phase(void);                                           /* 0..255 through this step */
extern float run_step_frames;
/* SCENES. The main loop (scene.c) puts a pond in sc_buf and says SC_READY; the audio, on the bar, changes it with P and says SC_TAKEN, so sc_buf then holds the one that went.
 * ui_hands is over 0 while the main loop reads or changes what must not meet that halfway: the audio, which breaks into it, then puts the step off to its next block, 3 ms at
 * most, and the beat after it is in time. (Not for an audio that runs beside the main loop, on another core.) After Insular's CHAIN */
enum { SC_N = 8, SC_IDLE = 0, SC_READY, SC_TAKEN };
extern pond_t sc_buf;
extern volatile uint8_t sc_st, sc_mv, sc_wk, sc_when, ui_hands;   /* the moves, a bit each, and the wake (0 none) it comes with; 1, 2, 4 or 8 bars, as 0 .. 3 */
#endif
