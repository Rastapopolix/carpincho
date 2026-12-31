/* SPDX-License-Identifier: GPL-3.0-only
 * The voices: one setting for the birds and one for you, panned by where it swims; then the water: a
 * ping-pong echo and a four-line reverb. DIVE takes the top off everything and leaves more of the water. */
#include "carpincho.h"
#ifndef CP_POOL
#define CP_POOL
#endif
#ifndef CP_HOT
#define CP_HOT
#endif
#define NVOX 14
#define NVOX_0 10u                                             /* as many as there were before CALM: the rest are for its birds, so a pond without them sounds, and costs, as it did */
/* FM: a sine turned by another. FLUTE: a sine, a little of its own overtone, breath and vibrato. REED: a sine through a sine, which
 * squares it off, a little lopsided. PLUCK: a bright start that is gone at once. In all of them TONE is how bright and RATIO which overtones. */
typedef struct { float p, q, dp, dq, a, da, at, dat, x, dx, l, r, m, vb; uint32_t kind; } vox_t;      /* FLUTE, REED: q is the vibrato, vb how much by now */
static vox_t vx_[NVOX];
static int16_t *eb[2], *rb[4];
static uint32_t ew, vnext_;
static float SRr = 44100.f, sine[1025] CP_POOL, hz[128], el_[2], rl_[4], fl_[4], dv_, air_; static uint32_t hiss_ = 0x2545F491u;

void syn_boot(float sr, int16_t *mem, uint32_t bytes)
{
    static const float R[12] = {8.1757989f, 8.6619572f, 9.1770240f, 9.7227182f, 10.3008612f, 10.9133822f,
                                11.5623257f, 12.2498574f, 12.9782718f, 13.7500000f, 14.5676175f, 15.4338532f};
    uint32_t i, k, whole = bytes >= SYN_MEM;
    SRr = sr; eb[0] = mem; eb[1] = mem + ECHO_LEN;
    for (i = 0; i < 4u; i++) rb[i] = whole ? mem + 2u * ECHO_LEN + i * VERB_LEN : 0;
    for (i = 0; i <= 256u; i++) {                              /* a quarter turn, mirrored */
        float x = (float)i * 0.0061359232f, y = x * x;
        float s = x * (1.f - y / 6.f * (1.f - y / 20.f * (1.f - y / 42.f * (1.f - y / 72.f * (1.f - y / 110.f)))));
        sine[i] = sine[512 - i] = s; sine[512 + i] = sine[1024 - i] = -s;
    }
    for (i = 0; i < 128u; i++) { float f = R[i % 12u]; for (k = 0; k < i / 12u; k++) f *= 2.f; hz[i] = f; }
    for (i = 0; i < NVOX; i++) vx_[i].a = 0;
    for (i = 0; i < 4u; i++) rl_[i] = fl_[i] = 0;
    el_[0] = el_[1] = dv_ = 0;
    for (k = 0; k < (whole ? SYN_MEM : 4u * ECHO_LEN) / 2u; k++) mem[k] = 0;
}
static inline float sn(float p)                                /* p in turns, any sign */
{
    int i; float f;
    p -= (float)(int)p; if (p < 0) p += 1.f;
    p *= 1024.f; i = (int)p; if (i > 1023) i = 1023; f = p - (float)i;
    return sine[i] + (sine[i + 1] - sine[i]) * f;
}
float turn_sin(float p) { return sn(p); }
void syn_note(int v, int midi, int vel, float pan)
{
    static const float RT[NRATIO] = {0.5f, 1.f, 2.f, 3.f, 3.5f};
    vox_t *o = &vx_[0];
    int i, k = v == V_YOU; const uint32_t kind = v == V_BELL ? SD_FM : P.snd[k] % SD_COUNT;
    float g = (float)vel / 127.f, high = (float)midi / 60.f, u, dec, bell = v == V_BELL ? 1.f : 0.f;
    const uint32_t nv = L.flock || L.off ? NVOX : NVOX_0;
    for (i = 0; i < (int)nv; i++) {                            /* a free one, else the quietest */
        vox_t *w = &vx_[(vnext_ + (uint32_t)i) % nv];
        if (w->a < o->a) o = w;
    }
    vnext_++;
    o->p = o->q = 0; o->at = 0;
    o->dp = hz[midi & 127] / SRr;
    o->dq = o->dp * (bell > 0 ? 3.5f : RT[P.ratio[k] % NRATIO]);
    u = (float)P.atk[k] * 0.01f; if (bell > 0) u = 0;
    o->dat = 1.f / ((0.003f + 0.8f * u * u) * SRr);
    o->a = (k ? 0.30f : bell > 0 ? 0.22f : 0.19f) * g * (1.3f - 0.3f * high);
    u = 1.f - (float)P.dec[k] * 0.01f; if (bell > 0) u = 0.35f;
    dec = 0.5f + 14.f * u * u;                                 /* e-folds a second */
    o->da = 1.f - dec * high / SRr;
    u = bell > 0 ? 0.35f : (float)P.tone[k] * 0.008f;
    o->x = u * g; o->dx = 1.f - (1.5f + dec) / SRr;
    o->kind = kind; o->m = o->vb = 0;
    if (kind == SD_FLUTE || kind == SD_REED) {                 /* blown: it speaks a little later, and holds longer */
        const float t = (float)P.tone[k] * 0.01f; const uint32_t rt = P.ratio[k] % NRATIO;
        if (o->dat > 1.f / ((kind == SD_REED ? 0.012f : 0.03f) * SRr)) o->dat = 1.f / ((kind == SD_REED ? 0.012f : 0.03f) * SRr);
        o->da = 1.f - dec * 0.45f * high / SRr; o->dq = (4.8f + 0.12f * (float)(vnext_ % 7u)) / SRr;
        if (kind == SD_FLUTE) { o->m = (float)(rt + 1u); o->x = (0.02f + 0.10f * t) * g; o->a *= 0.74f; }
        else { o->x = (0.28f + 0.18f * t + 0.025f * (float)rt) * (0.65f + 0.35f * g); if (o->x > 0.52f) o->x = 0.52f;      /* (much more, and the note itself is gone) */
               if (high > 1.f) o->x /= 0.45f + 0.55f * high; o->a *= 0.62f; u = o->x * 3.14159265f; u *= u; o->m = 0.4818f * (1.f - u * (1.f - u * (0.25f - u * (0.0277778f - u * 0.0017361f)))); }      /* m: what being lopsided adds up to, taken off again */
        o->dx = 1.f - (kind == SD_REED ? 0.1f : 0.4f) / SRr;
    } else if (kind == SD_PLUCK) {
        o->x = (0.13f + 0.40f * (float)P.tone[k] * 0.01f) * (0.4f + 0.6f * g); o->dx = 1.f - (2.5f + 3.f * high) / SRr; o->da = 1.f - (dec * 1.3f + 0.8f) * high / SRr; o->a *= 1.15f;
    }
    if (v < 3) pan += (float)(v - 1) * 0.12f;
    o->l = 1.f - pan; o->r = pan;
}
void syn_off(void) { int i; for (i = 0; i < NVOX; i++) vx_[i].da = 1.f - 30.f / SRr; }
static inline float clip(float x) { x = x > 3.f ? 3.f : x < -3.f ? -3.f : x; return x * (27.f + x * x) / (27.f + 9.f * x * x); }
static inline int16_t s16_(float x) { x *= 24000.f; return (int16_t)(x > 32767.f ? 32767.f : x < -32767.f ? -32767.f : x); }
CP_HOT void syn_run(float *l_, float *r_, uint32_t n, float step)
{
    static const uint8_t ST[NTIME] = {1, 2, 3, 4};
    static const uint16_t RL[4] = {1427, 1901, 2467, 3203};
    uint32_t i, k, delay = (uint32_t)(step * (float)ST[P.time % NTIME]);
    float want = mv[MV_DIVE] ? 1.f : (float)P.dive * 0.01f, u, lp, send, fb, rv, wet, rin;
    while (delay >= ECHO_LEN) delay >>= 1;                     /* (too slow for its line: half the time) */
    if (delay < 64u) delay = 64u;
    dv_ += (want - dv_) * 0.02f; u = 1.f - dv_;                /* under in about a tenth of a second */
    lp = 0.05f + 0.75f * u * u;
    send = (float)P.echo * 0.01f; send += (0.8f - send) * dv_ * 0.5f;
    fb = (float)P.fdbk * 0.009f; rv = rb[0] ? (float)P.rvrb * 0.01f : 0; rv += rb[0] ? (1.f - rv) * dv_ * 0.6f : 0;
    wet = 0.70f + 0.24f * dv_; rin = 0.35f * rv * (1.f - 0.62f * dv_);   /* (longer, not louder) */
    for (i = 0; i < n; i++) {
        float l = 0, r = 0, e0, e1, t[4], h, in;
        hiss_ ^= hiss_ << 13; hiss_ ^= hiss_ >> 17; hiss_ ^= hiss_ << 5; air_ += 0.22f * ((float)(int32_t)hiss_ * (1.f / 2147483648.f) - air_);
        for (k = 0; k < NVOX; k++) {
            vox_t *o = &vx_[k];
            float s;
            if (o->a < 0.0002f) { o->a = 0; continue; }
            if (o->kind == SD_FM) s = sn(o->p + o->x * sn(o->q)) * o->a;
            else if (o->kind == SD_PLUCK) s = sn(o->p + o->x * (sn(o->q) + 0.7f * sn(o->p))) * o->a;
            else {
                const float w = sn(o->q) * o->vb;
                if (o->kind == SD_FLUTE) s = (sn(o->p + o->x * sn(o->p * o->m)) + air_ * (0.10f + 3.2f * o->x)) * o->a * (1.f + 18.f * w);
                else s = (sn(o->x * sn(o->p) + 0.08f) - o->m) * o->a;
                o->p += o->dp * w; o->vb += (0.0045f - o->vb) * 0.00007f;
            }
            if (o->at < 1.f) { s *= o->at; o->at += o->dat; } else o->a *= o->da;
            o->p += o->dp; o->q += o->dq;
            if (o->p >= 1.f) o->p -= 1.f;
            while (o->q >= 1.f) o->q -= 1.f;
            o->x *= o->dx;
            l += s * o->l; r += s * o->r;
        }
        e0 = (float)eb[0][(ew - delay) & (ECHO_LEN - 1u)] * (1.f / 24000.f);
        e1 = (float)eb[1][(ew - delay) & (ECHO_LEN - 1u)] * (1.f / 24000.f);
        el_[0] += 0.35f * (e0 - el_[0]); el_[1] += 0.35f * (e1 - el_[1]);
        eb[0][ew & (ECHO_LEN - 1u)] = s16_((l + r) * send + el_[1] * fb);
        eb[1][ew & (ECHO_LEN - 1u)] = s16_(el_[0]);            /* left, then right, then left */
        l += el_[0] * 0.8f; r += el_[1] * 0.8f;
        if (rb[0]) {
            for (k = 0; k < 4u; k++) {
                t[k] = (float)rb[k][(ew - RL[k]) & (VERB_LEN - 1u)] * (1.f / 24000.f);
                rl_[k] += 0.4f * (t[k] - rl_[k]); t[k] = rl_[k];
            }
            h = (t[0] + t[1] + t[2] + t[3]) * 0.5f; in = (l + r) * rin;
            for (k = 0; k < 4u; k++) rb[k][ew & (VERB_LEN - 1u)] = s16_(in + (t[k] - h) * wet);
            l += (t[0] + t[1]) * 0.8f; r += (t[0] + t[2]) * 0.8f;     /* (a line in common: it stays whole in mono) */
        }
        ew++;
        fl_[0] += lp * (l - fl_[0]); fl_[1] += lp * (fl_[0] - fl_[1]);
        fl_[2] += lp * (r - fl_[2]); fl_[3] += lp * (fl_[2] - fl_[3]);
        l_[i] = clip(fl_[1] * 1.5f); r_[i] = clip(fl_[3] * 1.5f);
    }
}
