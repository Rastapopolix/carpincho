/* SPDX-License-Identifier: GPL-3.0-only
 * Carpincho: an instrument you steer, for the M-VAVE FM-1. One animal, one pond: across is the chord, near and far the
 * melody. The idea of steering harmony with one pointer is Laurie Spiegel's (Music Mouse, 1986), by way of mouse for
 * monome norns by cfd90. No code from either.
 * Portable C11: no libm, no malloc, no 64-bit division. The host calls the functions below. */
#ifndef CARPINCHO_H
#define CARPINCHO_H
#include <stdint.h>
#define DEG 22                                                 /* columns and rows */
#define NYZ 6                                                  /* yuzu */
#define NWK 3                                                  /* wakes: A, B, C */
#define WMAX 128                                               /* a wake's 16ths at most: 8 bars */
enum { V_B1, V_B2, V_B3, V_YOU, V_BELL, V_G1 };                      /* the voices: three birds, you, a yuzu; V_G1 on, only for the rings: the birds that came to it (CALM) */
enum { H_CHORD, H_SPILL, H_LINE, H_ROAM, H_COUNT };            /* PLAY */
enum { OR_BIRDS, OR_UP, OR_DOWN, OR_UD, OR_RAND, OR_COUNT };     /* LINE's ORDR */
enum { TW_OFF, TW_SIDE, TW_DEEP, TW_LATE, TW_COUNT };          /* TWIN. FIXED: only add at the end (saved) */
enum { MV_DIVE, MV_TWIN, MV_SPILL, MV_HOLD, MV_COUNT };        /* the first four black keys */
enum { NRATE = 5, NSCALE = 23, NSTACK = 5, NTIME = 4, NRATIO = 5 };
enum { SD_FM, SD_FLUTE, SD_REED, SD_PLUCK, SD_COUNT };        /* the kinds of sound */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, B_COUNT };
enum { K_SELECT, K_ALGO, K_PRESETS, K_1, K_2, K_3, K_4, K_COUNT };
typedef struct { uint8_t out, och, len, vel, dev; } dest_t;    /* where a voice plays (out.h), its LEN in 16ths; dev: MIDI to all, or to the device at port 1-4 */
typedef struct { uint8_t on, x, y, key, note, by, goes, vel; } yuzu_t;   /* key: 0 rings NOTE (a degree), 1 moves the key BY - 12 */
typedef struct { uint8_t n, rec, drift, pull, fade, xy[WMAX][2]; } wake_t;   /* n: its loop; rec: what was swum; drift: + 4 */
typedef struct {                                               /* what a project will save: bytes only */
    uint8_t ver, home, bpm, root, scale, stack, lead, how, rate, twin, dive;
    uint8_t order, octs;                                       /* LINE: OR_, 1 or 2 octaves */
    uint8_t on[4];
    uint8_t echo, time, fdbk, rvrb;
    uint8_t tone[2], ratio[2], atk[2], dec[2], snd[2];         /* the birds', yours; snd: SD_ */
    uint8_t ink, day, mclk, cclk, cin;                         /* the colours, on paper; MIDI clock out; crow's clock output (0 none); input 1 the clock */
    uint8_t swing;                                             /* 0 .. 25: every other 16th so much of the two later */
    uint8_t calm;                                              /* how long it must stay in one place before a bird comes: CALM16, 0 never */
    dest_t o[4];
    yuzu_t z[NYZ];
    wake_t w[NWK];
} pond_t;
typedef struct {                                               /* the engine's, for the screen to read */
    float x, y, tx, ty, zx[NYZ];
    uint8_t key, wake, rec, chord[3], midi[5], round;          /* key: moved by a yuzu; wake, rec: 0 none, else slot + 1; round: the wake's turns, mod DEG */
    uint16_t at, n;                                            /* the wake's place, its length (REC: so far) */
    float wx, wy;                                              /* LATE: the twin, on your own path a bar ago */
    uint8_t flock, off, near, gm[3], gof[3];                        /* CALM: how many have come; startled, and still singing as they go; 16ths till the next (255: none on its way); the note each takes, 0 none, and which of the three it sits with: it plays where that one does */
} live_t;
typedef struct { uint8_t v, vel; float x, y; } ev_t;
typedef void (*note_fn)(int v, int midi, int vel);
extern pond_t P;
extern volatile live_t L;
extern volatile uint8_t mv[MV_COUNT];                          /* the moves, on or off */
extern ev_t evq[32]; extern volatile uint32_t evw;             /* what sounded, for the screen's rings */
extern const uint8_t SCALE[NSCALE][13], RATE16[NRATE];
#define NCALM 5
extern const uint8_t CALM16[NCALM];
#define SC_USER NSCALE                                         /* P.scale past the table: your own */
#define NSCALES (NSCALE + 1)
void scale_user(uint32_t bits);                                /* from the main loop */
const uint8_t *scale_(void);                                   /* the one in use: how many notes, then them */
/* engine.c: from the audio */
void eng_boot(void);
void eng_step(note_fn out);                                    /* a 16th begins */
void eng_run(float dt, int playing, note_fn out);              /* each block: it swims */
void eng_at(uint32_t n);                                       /* as if n steps had gone by since PLAY */
void eng_start(void);                                          /* PLAY: the wake and the key from their start */
void eng_scene(uint32_t moves, int wake);                       /* another pond is in P: from its first step, where you are */
void eng_nudge(int dx, int dy), eng_to(int x, int y);          /* -1: that way stays */
void eng_wake(int slot), eng_rec(int slot);
int note_midi(int degree);
int chord_name(char *b);                                       /* "DM", "G4TH": its length */
/* synth.c */
#define ECHO_LEN 32768u
#define VERB_LEN 4096u
#define SYN_MEM ((2u * ECHO_LEN + 4u * VERB_LEN) * 2u)         /* bytes; without the reverb, 2 * ECHO_LEN * 2 */
void syn_boot(float sr, int16_t *mem, uint32_t bytes);
void syn_note(int v, int midi, int vel, float pan);
void syn_off(void);
void syn_run(float *l, float *r, uint32_t n, float step_frames);
float turn_sin(float turns);
#endif
