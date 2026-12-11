/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1-XA: the "analog" part, after the analog section of a 2015 analog/digital crossover synth.
 *
 *   One monophonic part per MIDI channel: two band-limited oscillators (saw, pulse with PWM, triangle,
 *   sine, noise), hard sync (osc 2 to osc 1), ring modulation, cross-mod (osc 2 bends osc 1's
 *   frequency), a pitch sweep on osc 2 from the filter envelope (the classic sync lead), a drive, a
 *   ladder low-pass (24 or 12 dB) or a state-variable high / band-pass, two ADSRs, one LFO (pitch,
 *   cutoff, pulse width), portamento and legato, last-note priority.
 *
 * Header only (static functions): gm.c includes it, so the build lists stay as they are. Floats only,
 * no libm (fastmath.h), as everything that runs in the audio interrupt. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

#define XA_BLOCK 16                    /* frames per control step (filter coefficients, LFO, glide) */
#define XA_STACK 10                    /* held keys remembered for last-note priority */

enum { XA_SAW, XA_SQR, XA_TRI, XA_SIN, XA_NOISE };

/* FM1-XA: the sound controllers a MIDI controller can turn, per channel, on any patch (digital and analog).
 * 64 leaves the patch as it is; below and above move it either way. Standard numbers where there is one
 * (the GM2 sound controllers 71..79, portamento time 5), the general-purpose 16..19 for the analog part's
 * own controls. */
enum { XA_CC_PORTA, XA_CC_RES, XA_CC_REL, XA_CC_ATK, XA_CC_CUT, XA_CC_DEC, XA_CC_VRATE, XA_CC_VDEPTH,
       XA_CC_FENV, XA_CC_DRIVE, XA_CC_OSC2, XA_CC_XMOD, XA_CC_SWEEP, XA_CC_SUS,
       XA_CC_FATK, XA_CC_FDEC, XA_CC_FSUS, XA_CC_FREL, XA_NCC };   /* XA347: the filter envelope's own A D S R */
enum { XA_CC_NUM_PORTA = 5, XA_CC_NUM_RES = 71, XA_CC_NUM_REL = 72, XA_CC_NUM_ATK = 73, XA_CC_NUM_CUT = 74,
       XA_CC_NUM_DEC = 75, XA_CC_NUM_VRATE = 76, XA_CC_NUM_VDEPTH = 77, XA_CC_NUM_FENV = 79,
       XA_CC_NUM_DRIVE = 16, XA_CC_NUM_OSC2 = 17, XA_CC_NUM_XMOD = 18, XA_CC_NUM_SWEEP = 19,
       XA_CC_NUM_SUS = 80,             /* sustain level: general purpose 5 (no standard number) */
       /* XA347 (the SMK-37's FADER BANK): the filter envelope alone, on top of 73 / 75 / 80 / 72, which move both
        * envelopes; undefined controller numbers 102..105 */
       XA_CC_NUM_FATK = 102, XA_CC_NUM_FDEC = 103, XA_CC_NUM_FSUS = 104, XA_CC_NUM_FREL = 105 };
static inline int xa_cc_index(uint32_t num)    /* the controller number -> XA_CC_*, or -1 */
{
    switch (num) {
    case XA_CC_NUM_PORTA: return XA_CC_PORTA;
    case XA_CC_NUM_RES: return XA_CC_RES;
    case XA_CC_NUM_REL: return XA_CC_REL;
    case XA_CC_NUM_ATK: return XA_CC_ATK;
    case XA_CC_NUM_CUT: return XA_CC_CUT;
    case XA_CC_NUM_DEC: return XA_CC_DEC;
    case XA_CC_NUM_VRATE: return XA_CC_VRATE;
    case XA_CC_NUM_VDEPTH: return XA_CC_VDEPTH;
    case XA_CC_NUM_FENV: return XA_CC_FENV;
    case XA_CC_NUM_DRIVE: return XA_CC_DRIVE;
    case XA_CC_NUM_OSC2: return XA_CC_OSC2;
    case XA_CC_NUM_XMOD: return XA_CC_XMOD;
    case XA_CC_NUM_SWEEP: return XA_CC_SWEEP;
    case XA_CC_NUM_SUS: return XA_CC_SUS;
    case XA_CC_NUM_FATK: return XA_CC_FATK;
    case XA_CC_NUM_FDEC: return XA_CC_FDEC;
    case XA_CC_NUM_FSUS: return XA_CC_FSUS;
    case XA_CC_NUM_FREL: return XA_CC_FREL;
    default: return -1;
    }
}

/* the controllers as the analog part uses them (gm.c fills it in from the channel's) */
typedef struct {
    float cut;                         /* cutoff x */
    float res;                         /* resonance + (-1..1) */
    float fenv;                        /* filter envelope x (0..2) */
    float atk, dec, rel;               /* envelope times x */
    float sus;                         /* sustain level x (0..2, at most full) */
    float drive;                       /* drive x */
    float osc2;                        /* osc 2 level x (0..2) */
    float xmod;                        /* cross-mod + (-1..1) */
    float sweep;                       /* osc 2 sweep + semitones */
    float lfo;                         /* LFO rate x */
    float vib;                         /* vibrato + semitones */
    float porta;                       /* glide: -1 (off) .. 0 (the patch's) .. 1 (long) */
    float fatk, fdec, frel, fsus;      /* XA347: the filter envelope's own times x, sustain x (CC102..105) */
} xa_mod_t;
enum { XA_LPF24, XA_LPF12, XA_HPF, XA_BPF };

typedef struct { float a, d, s, r; } xa_adsr_t;   /* seconds, seconds, 0..1, seconds */

typedef struct {
    uint8_t wave[2];
    float pw[2];                       /* pulse width 0.05..0.95 */
    int8_t coarse[2];                  /* semitones */
    float fine[2];                     /* cents */
    float lvl[2];                      /* 0..1 */
    uint8_t sync;                      /* osc 2 hard-synced to osc 1 */
    float ring, xmod;                  /* 0..1: ring level; osc 2 -> osc 1 frequency */
    float sweep;                       /* semitones of osc 2 pitch from the filter envelope */
    uint8_t ftype;
    float cut, res;                    /* Hz; 0..1 (1: self-oscillation) */
    float fenv_amt, fkey, fvel;        /* octaves; 0..1; octaves at full velocity */
    float drive;                       /* 1..8 */
    xa_adsr_t fe, ae;
    float lfo_hz, lfo_pitch, lfo_cut, lfo_pw;   /* Hz; semitones; octaves; pulse width */
    float porta;                       /* glide time constant, s (0: none) */
    uint8_t legato;                    /* 1: a key held over another glides and does not retrigger */
    float vel;                         /* 0..1 velocity to level */
    float level;
} xa_patch_t;

enum { XA_IDLE, XA_ATK, XA_DEC, XA_SUS, XA_REL };
typedef struct { uint8_t st; float lvl, from; } xa_env_t;

typedef struct {
    const xa_patch_t *p;
    float ph[2], o2_prev;
    float pitch, target;               /* MIDI semitones */
    float lad[4], ic1, ic2;
    float g_lad, fb, g_svf, k_svf;
    float ainc, adec, arel, finc, fdec, frel;   /* this block's envelope steps */
    xa_env_t fe, ae;
    float lfo_ph, velf;
    uint32_t rng;
    uint8_t keys[XA_STACK], nkeys;
    uint8_t blk;                       /* frames left in the current control block */
    float dt1, dt2;
    float lvl2, xmod, drive;           /* this block's, with the controllers */
    xa_adsr_t fes, aes;                /* the patch's envelopes with the sustain controller */
} xa_part_t;

static inline float xa_hz(float semi) { return 440.0f * fm_exp2f((semi - 69.0f) * (1.0f / 12.0f)); }

static inline float xa_blep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

static inline float xa_sat(float x)    /* soft clip, tanh-like, cheap */
{
    x = fm_clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

static void xa_init(xa_part_t *x, const xa_patch_t *p)
{
    uint32_t i;
    uint8_t *b = (uint8_t *)x;
    for (i = 0; i < sizeof *x; i++)
        b[i] = 0;
    x->p = p;
    x->rng = 0x2545F491u;
    x->pitch = x->target = 60.0f;
}

static inline int xa_sounding(const xa_part_t *x) { return x->ae.st != XA_IDLE; }

static void xa_gate(xa_env_t *e, int on)
{
    e->from = e->lvl;
    e->st = on ? XA_ATK : (e->st == XA_IDLE ? XA_IDLE : XA_REL);
}

static void xa_note_on(xa_part_t *x, int note, int vel)
{
    int i, was = x->nkeys > 0;
    for (i = 0; i < x->nkeys; i++)
        if (x->keys[i] == note) {
            for (; i + 1 < x->nkeys; i++)
                x->keys[i] = x->keys[i + 1];
            x->nkeys--;
            break;
        }
    if (x->nkeys == XA_STACK) {        /* full: the oldest goes */
        for (i = 0; i + 1 < XA_STACK; i++)
            x->keys[i] = x->keys[i + 1];
        x->nkeys--;
    }
    x->keys[x->nkeys++] = (uint8_t)note;
    x->target = (float)note;
    if (!was || !xa_sounding(x))      /* a glide or not: xa_control (the patch's time, CC5) */
        x->pitch = x->target;
    if (!was || !x->p->legato || !xa_sounding(x)) {
        x->velf = (float)vel * (1.0f / 127.0f);
        xa_gate(&x->fe, 1);
        xa_gate(&x->ae, 1);
    }
}

static void xa_note_off(xa_part_t *x, int note)
{
    int i;
    for (i = 0; i < x->nkeys; i++)
        if (x->keys[i] == note) {
            for (; i + 1 < x->nkeys; i++)
                x->keys[i] = x->keys[i + 1];
            x->nkeys--;
            if (x->nkeys) {            /* back to the last key still held */
                x->target = (float)x->keys[x->nkeys - 1];
            } else {
                xa_gate(&x->fe, 0);
                xa_gate(&x->ae, 0);
            }
            return;
        }
}

static void xa_release(xa_part_t *x)  /* every key up */
{
    x->nkeys = 0;
    xa_gate(&x->fe, 0);
    xa_gate(&x->ae, 0);
}

static void xa_silence(xa_part_t *x)
{
    const xa_patch_t *p = x->p;
    xa_init(x, p);
}

/* one segment step of an ADSR, the steps precomputed for the block */
static inline float xa_env(xa_env_t *e, const xa_adsr_t *d, float inc, float dec, float rel)
{
    switch (e->st) {
    case XA_ATK:
        e->lvl += inc;
        if (e->lvl >= 1.0f) {
            e->lvl = 1.0f;
            e->from = 1.0f;
            e->st = XA_DEC;
        }
        break;
    case XA_DEC:
        e->lvl += (d->s - e->lvl) * dec;
        if (fm_fabsf(e->lvl - d->s) < 0.0005f) {
            e->lvl = d->s;
            e->st = XA_SUS;
        }
        break;
    case XA_SUS:
        e->lvl = d->s;
        break;
    case XA_REL:
        e->lvl -= e->lvl * rel;
        if (e->lvl < 0.0002f) {
            e->lvl = 0.0f;
            e->st = XA_IDLE;
        }
        break;
    default:
        break;
    }
    return e->lvl;
}

static inline float xa_k(float t, float sr)    /* a one-pole step reaching ~99% in t seconds */
{
    return t < 0.0005f ? 1.0f : 1.0f - fm_expf(-5.0f / (t * sr));
}

static inline float xa_porta(const xa_patch_t *p, const xa_mod_t *m)   /* the glide time with CC5 */
{
    if (m->porta < -0.9f)
        return 0.0f;                    /* all the way down: no glide */
    if (p->porta > 0.0f)
        return p->porta * fm_exp2f(m->porta * 3.0f);
    return m->porta > 0.05f ? 0.02f * fm_exp2f(m->porta * 4.0f) : 0.0f;   /* a glide where the patch had none */
}

static void xa_control(xa_part_t *x, float sr, float bend, float vib, const xa_mod_t *m)
{
    const xa_patch_t *p = x->p;
    float lfo, pitch, oct, fc, porta = xa_porta(p, m);
    if (porta > 0.0f)
        x->pitch += (x->target - x->pitch) * xa_k(porta, sr / (float)XA_BLOCK);
    else
        x->pitch = x->target;
    lfo = fm_sin_turns(x->lfo_ph);
    x->lfo_ph += p->lfo_hz * m->lfo * (float)XA_BLOCK / sr;
    if (x->lfo_ph >= 1.0f)
        x->lfo_ph -= 1.0f;
    pitch = x->pitch + bend + lfo * (p->lfo_pitch + vib + m->vib);
    x->dt1 = xa_hz(pitch + (float)p->coarse[0] + p->fine[0] * 0.01f) / sr;
    x->dt2 = xa_hz(pitch + (float)p->coarse[1] + p->fine[1] * 0.01f + (p->sweep + m->sweep) * x->fe.lvl) / sr;
    x->dt1 = fm_minf(x->dt1, 0.45f);
    x->dt2 = fm_minf(x->dt2, 0.45f);
    oct = p->fenv_amt * m->fenv * x->fe.lvl + lfo * p->lfo_cut + p->fkey * (x->pitch - 60.0f) * (1.0f / 12.0f)
        + p->fvel * (x->velf - 0.6f);
    fc = fm_clampf(p->cut * m->cut * fm_exp2f(fm_clampf(oct, -10.0f, 10.0f)), 20.0f, sr * 0.42f);
    {
        float res = fm_clampf(p->res + m->res, 0.0f, 1.0f);
        x->g_lad = 1.0f - fm_expf(-FM_TWO_PI * fc / sr);
        x->fb = res * 4.1f;
        x->g_svf = fm_tanf(FM_PI * fc / sr);
        x->k_svf = 2.0f - 1.94f * res;
    }
    x->lvl2 = fm_clampf(p->lvl[1] * m->osc2 + (p->lvl[1] < 0.05f ? (m->osc2 - 1.0f) * 0.5f : 0.0f), 0.0f, 1.5f);
    x->xmod = fm_clampf(p->xmod + m->xmod, 0.0f, 1.0f);
    x->drive = fm_clampf(p->drive * m->drive, 0.5f, 16.0f);
    {
        float a = p->ae.a * m->atk, fa = p->fe.a * m->atk * m->fatk;
        x->ainc = a < 0.0005f ? 1.0f : 1.0f / (a * sr);
        x->finc = fa < 0.0005f ? 1.0f : 1.0f / (fa * sr);
    }
    x->aes = p->ae;
    x->fes = p->fe;
    x->aes.s = fm_minf(p->ae.s * m->sus, 1.0f);
    x->fes.s = fm_minf(p->fe.s * m->sus * m->fsus, 1.0f);
    x->adec = xa_k(p->ae.d * m->dec, sr);
    x->fdec = xa_k(p->fe.d * m->dec * m->fdec, sr);
    x->arel = xa_k(p->ae.r * m->rel, sr);
    x->frel = xa_k(p->fe.r * m->rel * m->frel, sr);
}

static inline float xa_osc(xa_part_t *x, int w, float ph, float dt, float pw)
{
    switch (w) {
    case XA_SAW:
        return 2.0f * ph - 1.0f - xa_blep(ph, dt);
    case XA_SQR: {
        float t2 = ph + 1.0f - pw;
        if (t2 >= 1.0f)
            t2 -= 1.0f;
        return (ph < pw ? 1.0f : -1.0f) + xa_blep(ph, dt) - xa_blep(t2, dt);
    }
    case XA_TRI:
        return 4.0f * fm_fabsf(ph - 0.5f) - 1.0f;
    case XA_SIN:
        return fm_sin_turns(ph);
    default:
        x->rng = x->rng * 1664525u + 1013904223u;
        return (float)(int32_t)x->rng * (1.0f / 2147483648.0f);
    }
}

/* n frames of the part, mono, into out (overwritten); bend and vib in semitones. 0 when silent. */
static int xa_render(xa_part_t *x, float *out, uint32_t n, float sr, float bend, float vib, const xa_mod_t *m)
{
    const xa_patch_t *p = x->p;
    uint32_t j;
    float pw0, pw1, g;
    if (!xa_sounding(x))
        return 0;
    g = p->level * (1.0f - p->vel + p->vel * x->velf);
    for (j = 0; j < n; j++) {
        float o1, o2, s, y, ae, d1;
        int wrap = 0;
        if (!x->blk) {
            xa_control(x, sr, bend, vib, m);
            x->blk = XA_BLOCK;
        }
        x->blk--;
        xa_env(&x->fe, &x->fes, x->finc, x->fdec, x->frel);
        ae = xa_env(&x->ae, &x->aes, x->ainc, x->adec, x->arel);
        {
            float l = fm_sin_turns(x->lfo_ph) * p->lfo_pw;
            pw0 = fm_clampf(p->pw[0] + l, 0.05f, 0.95f);
            pw1 = fm_clampf(p->pw[1] + l, 0.05f, 0.95f);
        }
        d1 = fm_clampf(x->dt1 * (1.0f + x->xmod * 3.0f * x->o2_prev), 0.0f, 0.45f);
        x->ph[0] += d1;
        if (x->ph[0] >= 1.0f) {
            x->ph[0] -= 1.0f;
            wrap = 1;
        }
        o1 = xa_osc(x, p->wave[0], x->ph[0], d1, pw0);
        x->ph[1] += x->dt2;
        if (x->ph[1] >= 1.0f)
            x->ph[1] -= 1.0f;
        if (p->sync && wrap && d1 > 0.0f) {
            x->ph[1] = x->ph[0] * (x->dt2 / d1);
            x->ph[1] -= fm_floorf(x->ph[1]);
        }
        o2 = xa_osc(x, p->wave[1], x->ph[1], x->dt2, pw1);
        x->o2_prev = o2;
        s = xa_sat((p->lvl[0] * o1 + x->lvl2 * o2 + p->ring * o1 * o2) * x->drive);
        if (p->ftype <= XA_LPF12) {
            float gg = x->g_lad, in = xa_sat(s - x->fb * x->lad[3]);
            x->lad[0] += gg * (in - x->lad[0]);
            x->lad[1] += gg * (x->lad[0] - x->lad[1]);
            x->lad[2] += gg * (x->lad[1] - x->lad[2]);
            x->lad[3] += gg * (x->lad[2] - x->lad[3]);
            y = (p->ftype == XA_LPF24 ? x->lad[3] : x->lad[1]) * (1.0f + x->fb * 0.35f);
        } else {
            float gg = x->g_svf, k = x->k_svf;
            float a1 = 1.0f / (1.0f + gg * (gg + k)), a2 = gg * a1, a3 = gg * a2;
            float v3 = s - x->ic2, v1 = a1 * x->ic1 + a2 * v3, v2 = x->ic2 + a2 * x->ic1 + a3 * v3;
            x->ic1 = 2.0f * v1 - x->ic1;
            x->ic2 = 2.0f * v2 - x->ic2;
            y = p->ftype == XA_HPF ? s - k * v1 - v2 : v1 * k;
        }
        out[j] = y * ae * ae * g;
    }
    for (j = 0; j < 4; j++)
        x->lad[j] = fm_flush(x->lad[j]);
    x->ic1 = fm_flush(x->ic1);
    x->ic2 = fm_flush(x->ic2);
    return 1;
}
