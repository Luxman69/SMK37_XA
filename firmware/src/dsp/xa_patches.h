/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1-XA: the 64 analog patches (programs 65..128), eight families of eight. All original. */
#pragma once
#include "xa_analog.h"

#define XA_NPROG 64
#define XA_BASE (128 - XA_NPROG)          /* the first analog program, 0-based */

#define S(w0, w1) .wave = {XA_##w0, XA_##w1}
#define ENV(a_, d_, s_, r_) {a_, d_, s_, r_}

static const xa_patch_t XA_PATCH[XA_NPROG] = {
    /* ---- XA Bass ---- */
    {S(SAW, SQR), .pw = {.5f, .5f}, .coarse = {0, -12}, .lvl = {.8f, .6f}, .ftype = XA_LPF24, .cut = 180, .res = .35f,
     .fenv_amt = 4.2f, .fkey = .4f, .fvel = 1.f, .drive = 1.6f, .fe = ENV(.001f, .28f, .0f, .15f),
     .ae = ENV(.002f, .4f, .8f, .08f), .vel = .5f, .level = 0.74f},                                /* 65 Saw Bass */
    {S(SAW, SAW), .coarse = {0, 0}, .fine = {0, 9}, .lvl = {.7f, .7f}, .ftype = XA_LPF24, .cut = 140, .res = .72f,
     .fenv_amt = 5.0f, .fkey = .5f, .fvel = 1.5f, .drive = 2.2f, .fe = ENV(.001f, .18f, .0f, .1f),
     .ae = ENV(.001f, .3f, .7f, .06f), .porta = .045f, .legato = 1, .vel = .4f, .level = 0.85f},  /* 66 Acid Line */
    {S(SQR, SIN), .pw = {.5f, .5f}, .coarse = {-12, 0}, .lvl = {.55f, .8f}, .ftype = XA_LPF24, .cut = 400, .res = .1f,
     .fenv_amt = 1.0f, .fkey = .3f, .drive = 1.2f, .fe = ENV(.002f, .3f, .3f, .2f),
     .ae = ENV(.002f, .5f, .9f, .1f), .vel = .3f, .level = 0.74f},                                 /* 67 Sub Square */
    {S(SAW, SQR), .pw = {.5f, .25f}, .coarse = {0, 0}, .fine = {0, -6}, .lvl = {.7f, .5f}, .ftype = XA_LPF24, .cut = 120,
     .res = .25f, .fenv_amt = 5.5f, .fkey = .5f, .fvel = 1.2f, .drive = 2.0f, .fe = ENV(.001f, .12f, .0f, .1f),
     .ae = ENV(.001f, .25f, .0f, .12f), .vel = .6f, .level = 1.71f},                               /* 68 Pluck Bass */
    {S(SQR, SQR), .pw = {.3f, .5f}, .coarse = {0, -12}, .lvl = {.6f, .6f}, .ftype = XA_LPF12, .cut = 300, .res = .2f,
     .fenv_amt = 2.5f, .fkey = .4f, .fvel = .8f, .drive = 1.8f, .fe = ENV(.002f, .35f, .2f, .2f),
     .ae = ENV(.002f, .6f, .85f, .1f), .lfo_hz = .4f, .lfo_pw = .15f, .vel = .4f, .level = 0.58f},   /* 69 PWM Bass */
    {S(SAW, SAW), .coarse = {0, 7}, .lvl = {.7f, .45f}, .ftype = XA_LPF24, .cut = 220, .res = .45f, .fenv_amt = 3.5f,
     .fkey = .5f, .fvel = 1.f, .drive = 3.0f, .fe = ENV(.001f, .25f, .1f, .15f), .ae = ENV(.001f, .35f, .75f, .08f),
     .vel = .4f, .level = 0.76f},                                                                   /* 70 Fifth Growl */
    {S(SAW, SQR), .pw = {.5f, .5f}, .coarse = {0, 0}, .lvl = {.8f, .4f}, .sync = 1, .sweep = 14, .ftype = XA_LPF24,
     .cut = 350, .res = .3f, .fenv_amt = 2.0f, .fkey = .4f, .fvel = 1.f, .drive = 2.0f, .fe = ENV(.001f, .22f, .0f, .1f),
     .ae = ENV(.001f, .4f, .8f, .08f), .vel = .4f, .level = 1.00f},                                 /* 71 Sync Bass */
    {S(TRI, SIN), .coarse = {0, 12}, .lvl = {.8f, .2f}, .ftype = XA_LPF24, .cut = 900, .res = .0f, .fenv_amt = .5f,
     .fkey = .2f, .drive = 1.4f, .fe = ENV(.002f, .3f, .5f, .2f), .ae = ENV(.004f, .8f, .7f, .15f),
     .porta = .06f, .legato = 1, .vel = .3f, .level = 0.88f},                                      /* 72 Round Bass */

    /* ---- XA Lead ---- */
    {S(SAW, SAW), .fine = {-7, 7}, .lvl = {.65f, .65f}, .ftype = XA_LPF24, .cut = 900, .res = .25f, .fenv_amt = 2.5f,
     .fkey = .6f, .fvel = .8f, .drive = 1.8f, .fe = ENV(.005f, .5f, .4f, .3f), .ae = ENV(.004f, .3f, .9f, .2f),
     .lfo_hz = 5.2f, .porta = .03f, .legato = 1, .vel = .3f, .level = 0.64f},                      /* 73 Twin Saw */
    {S(SQR, SQR), .pw = {.5f, .5f}, .coarse = {0, 12}, .fine = {0, 4}, .lvl = {.7f, .35f}, .ftype = XA_LPF24,
     .cut = 1400, .res = .2f, .fenv_amt = 1.5f, .fkey = .5f, .drive = 1.5f, .fe = ENV(.01f, .6f, .5f, .3f),
     .ae = ENV(.01f, .3f, .9f, .25f), .lfo_hz = 5.5f, .lfo_pitch = .12f, .legato = 1, .porta = .02f, .vel = .3f,
     .level = 0.62f},                                                                               /* 74 Square Lead */
    {S(SAW, SQR), .pw = {.5f, .5f}, .coarse = {0, 0}, .lvl = {.6f, .5f}, .ftype = XA_LPF24, .cut = 500, .res = .82f,
     .fenv_amt = 3.0f, .fkey = .7f, .fvel = 1.f, .drive = 2.5f, .fe = ENV(.01f, .8f, .3f, .4f),
     .ae = ENV(.005f, .3f, .85f, .25f), .lfo_hz = 5.f, .porta = .04f, .legato = 1, .vel = .4f, .level = 1.21f}, /* 75 Reso Lead */
    {S(SIN, TRI), .coarse = {0, 12}, .lvl = {.8f, .25f}, .ftype = XA_LPF12, .cut = 3000, .res = .0f, .fenv_amt = .5f,
     .fkey = .3f, .drive = 1.2f, .fe = ENV(.05f, .5f, .7f, .3f), .ae = ENV(.06f, .4f, .9f, .35f), .lfo_hz = 5.6f,
     .lfo_pitch = .15f, .porta = .07f, .legato = 1, .vel = .2f, .level = 0.58f},                   /* 76 Whistle */
    {S(SAW, SAW), .coarse = {0, 7}, .fine = {0, 3}, .lvl = {.6f, .5f}, .ftype = XA_LPF24, .cut = 1100, .res = .3f,
     .fenv_amt = 2.0f, .fkey = .5f, .drive = 2.2f, .fe = ENV(.005f, .6f, .4f, .3f), .ae = ENV(.004f, .3f, .9f, .25f),
     .lfo_hz = 5.f, .porta = .03f, .legato = 1, .vel = .3f, .level = 0.80f},                        /* 77 Fifth Lead */
    {S(SQR, SQR), .pw = {.15f, .5f}, .coarse = {0, -12}, .lvl = {.7f, .3f}, .ftype = XA_LPF24, .cut = 1600, .res = .15f,
     .fenv_amt = 1.2f, .fkey = .5f, .drive = 1.6f, .fe = ENV(.005f, .4f, .5f, .3f), .ae = ENV(.003f, .2f, .9f, .2f),
     .lfo_hz = 6.f, .lfo_pw = .1f, .legato = 1, .porta = .02f, .vel = .3f, .level = 0.43f},         /* 78 Thin Pulse */
    {S(SAW, NOISE), .lvl = {.7f, .12f}, .ftype = XA_BPF, .cut = 1200, .res = .55f, .fenv_amt = 2.0f, .fkey = .6f,
     .fvel = 1.f, .drive = 2.0f, .fe = ENV(.08f, .5f, .4f, .3f), .ae = ENV(.03f, .3f, .85f, .25f), .lfo_hz = 4.8f,
     .lfo_pitch = .1f, .legato = 1, .porta = .03f, .vel = .4f, .level = 1.55f},                     /* 79 Breath Lead */
    {S(SAW, SAW), .fine = {-12, 12}, .coarse = {0, -12}, .lvl = {.6f, .6f}, .ftype = XA_LPF24, .cut = 600, .res = .4f,
     .fenv_amt = 3.0f, .fkey = .5f, .fvel = .8f, .drive = 3.5f, .fe = ENV(.005f, .7f, .35f, .3f),
     .ae = ENV(.004f, .3f, .9f, .3f), .lfo_hz = 5.f, .porta = .05f, .legato = 1, .vel = .3f, .level = 0.65f}, /* 80 Fat Lead */

    /* ---- XA Sync / X-Mod ---- */
    {S(SAW, SAW), .coarse = {0, 7}, .lvl = {.3f, .8f}, .sync = 1, .sweep = 24, .ftype = XA_LPF24, .cut = 2500, .res = .15f,
     .fenv_amt = 1.0f, .fkey = .4f, .drive = 1.8f, .fe = ENV(.002f, .7f, .2f, .4f), .ae = ENV(.003f, .3f, .9f, .25f),
     .lfo_hz = 5.f, .porta = .03f, .legato = 1, .vel = .3f, .level = 0.74f},                        /* 81 Sync Lead */
    {S(SQR, SAW), .pw = {.5f, .5f}, .coarse = {0, 12}, .lvl = {.2f, .8f}, .sync = 1, .sweep = 19, .ftype = XA_LPF24,
     .cut = 2000, .res = .2f, .fenv_amt = .8f, .fkey = .4f, .drive = 1.8f, .fe = ENV(.9f, 1.5f, .6f, .6f),
     .ae = ENV(.005f, .3f, .9f, .25f), .lfo_hz = .25f, .lfo_pitch = 0, .vel = .3f, .level = 0.82f},  /* 82 Sync Sweep */
    {S(SAW, SAW), .coarse = {0, 0}, .lvl = {.3f, .8f}, .sync = 1, .sweep = 36, .ftype = XA_LPF24, .cut = 1500, .res = .3f,
     .fenv_amt = 2.0f, .fkey = .4f, .fvel = 1.f, .drive = 2.2f, .fe = ENV(.001f, .25f, .0f, .15f),
     .ae = ENV(.001f, .35f, .3f, .2f), .vel = .5f, .level = 1.07f},                                 /* 83 Sync Stab */
    {S(SIN, SIN), .coarse = {0, 19}, .fine = {0, 5}, .lvl = {.4f, .1f}, .ring = .9f, .ftype = XA_LPF12, .cut = 5000,
     .res = .0f, .fkey = .2f, .drive = 1.2f, .fe = ENV(.001f, .5f, .3f, .4f), .ae = ENV(.001f, 1.2f, .0f, .8f),
     .vel = .5f, .level = 0.94f},                                                                  /* 84 Ring Bell */
    {S(SQR, TRI), .pw = {.5f, .5f}, .coarse = {0, 5}, .lvl = {.3f, .2f}, .ring = .8f, .ftype = XA_LPF24, .cut = 1800,
     .res = .35f, .fenv_amt = 1.5f, .fkey = .4f, .drive = 1.8f, .fe = ENV(.005f, .6f, .3f, .3f),
     .ae = ENV(.005f, .4f, .8f, .3f), .lfo_hz = 5.f, .legato = 1, .porta = .03f, .vel = .3f, .level = 0.83f}, /* 85 Ring Lead */
    {S(SAW, SIN), .coarse = {0, 7}, .lvl = {.7f, .0f}, .xmod = .6f, .ftype = XA_LPF24, .cut = 1200, .res = .25f,
     .fenv_amt = 2.0f, .fkey = .5f, .drive = 2.0f, .fe = ENV(.002f, .5f, .3f, .3f), .ae = ENV(.003f, .3f, .85f, .25f),
     .vel = .4f, .level = 0.89f},                                                                  /* 86 X-Mod Growl */
    {S(TRI, SQR), .pw = {.5f, .5f}, .coarse = {0, -5}, .lvl = {.8f, .0f}, .xmod = .9f, .ftype = XA_HPF, .cut = 250,
     .res = .3f, .fenv_amt = 1.5f, .fkey = .3f, .drive = 1.5f, .fe = ENV(.001f, .4f, .2f, .3f),
     .ae = ENV(.001f, .5f, .6f, .3f), .vel = .5f, .level = 0.95f},                                 /* 87 X-Mod Metal */
    {S(SAW, SAW), .coarse = {0, 12}, .lvl = {.3f, .7f}, .sync = 1, .xmod = .3f, .sweep = 20, .ftype = XA_LPF24,
     .cut = 1800, .res = .35f, .fenv_amt = 1.0f, .fkey = .4f, .drive = 2.5f, .fe = ENV(.3f, .9f, .4f, .6f),
     .ae = ENV(.01f, .4f, .9f, .4f), .lfo_hz = 4.5f, .lfo_cut = .3f, .legato = 1, .porta = .04f, .vel = .3f,
     .level = 0.60f},                                                                              /* 88 Sync Scream */

    /* ---- XA Mono ---- */
    {S(SAW, SAW), .fine = {-5, 5}, .lvl = {.65f, .65f}, .ftype = XA_LPF24, .cut = 500, .res = .1f, .fenv_amt = 2.5f,
     .fkey = .6f, .fvel = 1.2f, .drive = 1.8f, .fe = ENV(.06f, .4f, .5f, .2f), .ae = ENV(.03f, .3f, .9f, .2f),
     .lfo_hz = 5.f, .vel = .5f, .level = 0.67f},                                                   /* 89 Mono Brass */
    {S(SQR, SAW), .pw = {.5f, .5f}, .coarse = {0, 12}, .lvl = {.6f, .3f}, .ftype = XA_LPF24, .cut = 700, .res = .2f,
     .fenv_amt = 4.0f, .fkey = .6f, .fvel = 1.f, .drive = 1.6f, .fe = ENV(.001f, .2f, .0f, .2f),
     .ae = ENV(.001f, .4f, .0f, .3f), .vel = .6f, .level = 1.04f},                                  /* 90 Mono Pluck */
    {S(TRI, SQR), .pw = {.5f, .5f}, .coarse = {0, 12}, .lvl = {.7f, .2f}, .ftype = XA_LPF24, .cut = 1500, .res = .1f,
     .fenv_amt = 2.0f, .fkey = .5f, .fvel = 1.f, .drive = 1.3f, .fe = ENV(.001f, .15f, .0f, .1f),
     .ae = ENV(.001f, .25f, .0f, .15f), .vel = .6f, .level = 1.55f},                               /* 91 Mono Perc */
    {S(SAW, SQR), .pw = {.5f, .4f}, .fine = {0, 6}, .lvl = {.6f, .5f}, .ftype = XA_LPF24, .cut = 300, .res = .5f,
     .fenv_amt = 3.0f, .fkey = .5f, .drive = 2.0f, .fe = ENV(.8f, 1.5f, .3f, 1.0f), .ae = ENV(.4f, .5f, .9f, .8f),
     .lfo_hz = .3f, .lfo_cut = .5f, .lfo_pw = .1f, .vel = .2f, .level = 0.63f},                     /* 92 Slow Filter */
    {S(NOISE, SIN), .lvl = {.8f, .0f}, .ftype = XA_BPF, .cut = 800, .res = .85f, .fenv_amt = 3.0f, .fkey = 1.f,
     .drive = 1.5f, .fe = ENV(.001f, .3f, .2f, .3f), .ae = ENV(.001f, .5f, .4f, .3f), .vel = .5f, .level = 2.18f}, /* 93 Noise Tone */
    {S(SIN, NOISE), .coarse = {0, 0}, .lvl = {.9f, .3f}, .ftype = XA_LPF24, .cut = 150, .res = .3f, .fenv_amt = 5.0f,
     .fvel = 1.f, .drive = 2.5f, .sweep = 0, .fe = ENV(.001f, .06f, .0f, .05f), .ae = ENV(.001f, .35f, .0f, .2f),
     .vel = .6f, .level = 1.31f},                                                                  /* 94 Analog Kick */
    {S(SQR, SQR), .pw = {.5f, .5f}, .coarse = {0, 24}, .lvl = {.5f, .3f}, .ring = .4f, .ftype = XA_HPF, .cut = 600,
     .res = .4f, .fenv_amt = 3.0f, .drive = 2.0f, .fe = ENV(.001f, 2.0f, .0f, 1.0f), .ae = ENV(.001f, 2.0f, .0f, 1.0f),
     .lfo_hz = 7.f, .lfo_pitch = 2.f, .vel = .3f, .level = 1.57f},                                  /* 95 Zap FX */
    {S(SAW, SAW), .coarse = {0, -12}, .fine = {0, 15}, .lvl = {.6f, .6f}, .xmod = .15f, .ftype = XA_LPF24, .cut = 250,
     .res = .6f, .fenv_amt = 2.0f, .drive = 4.0f, .fe = ENV(1.5f, 2.0f, .5f, 1.5f), .ae = ENV(.8f, 1.0f, .9f, 1.5f),
     .lfo_hz = .15f, .lfo_cut = 1.0f, .vel = .2f, .level = 0.55f},                                 /* 96 Drone */
    /* ---- XA Acid ---- */
    {S(SAW, SAW), .lvl = {.9f, .0f}, .ftype = XA_LPF24, .cut = 120, .res = .82f, .fenv_amt = 5.5f, .fkey = .4f,
     .fvel = 2.0f, .drive = 2.4f, .fe = ENV(.001f, .16f, .0f, .08f), .ae = ENV(.001f, .25f, .8f, .04f),
     .porta = .05f, .legato = 1, .vel = .3f, .level = 0.79f},                                       /* 97 Acid Saw */
    {S(SQR, SQR), .pw = {.5f, .5f}, .lvl = {.9f, .0f}, .ftype = XA_LPF24, .cut = 130, .res = .8f, .fenv_amt = 5.0f,
     .fkey = .4f, .fvel = 2.0f, .drive = 2.2f, .fe = ENV(.001f, .2f, .0f, .08f), .ae = ENV(.001f, .25f, .8f, .04f),
     .porta = .05f, .legato = 1, .vel = .3f, .level = 0.66f},                                      /* 98 Acid Square */
    {S(SAW, SAW), .lvl = {.9f, .0f}, .ftype = XA_LPF24, .cut = 100, .res = .9f, .fenv_amt = 6.0f, .fkey = .4f,
     .fvel = 2.5f, .drive = 4.0f, .fe = ENV(.001f, .14f, .0f, .08f), .ae = ENV(.001f, .25f, .8f, .04f),
     .porta = .06f, .legato = 1, .vel = .3f, .level = 0.70f},                                       /* 99 Acid Scream */
    {S(SAW, SAW), .lvl = {.9f, .0f}, .ftype = XA_LPF24, .cut = 200, .res = .7f, .fenv_amt = 3.5f, .fkey = .4f,
     .fvel = 1.5f, .drive = 1.8f, .fe = ENV(.001f, .3f, .1f, .1f), .ae = ENV(.001f, .3f, .8f, .05f),
     .lfo_hz = .2f, .lfo_cut = 1.2f, .porta = .05f, .legato = 1, .vel = .3f, .level = 0.74f},       /* 100 Acid Wobble */
    {S(SAW, SQR), .pw = {.5f, .5f}, .coarse = {0, -12}, .lvl = {.8f, .4f}, .ftype = XA_LPF24, .cut = 110,
     .res = .75f, .fenv_amt = 5.0f, .fkey = .4f, .fvel = 2.0f, .drive = 2.8f, .fe = ENV(.001f, .18f, .0f, .08f),
     .ae = ENV(.001f, .25f, .8f, .04f), .porta = .05f, .legato = 1, .vel = .3f, .level = 0.80f},     /* 101 Acid Sub */
    {S(SAW, SAW), .lvl = {.9f, .0f}, .ftype = XA_BPF, .cut = 500, .res = .75f, .fenv_amt = 3.5f, .fkey = .5f,
     .fvel = 1.5f, .drive = 2.0f, .fe = ENV(.001f, .2f, .0f, .08f), .ae = ENV(.001f, .25f, .8f, .04f),
     .porta = .05f, .legato = 1, .vel = .3f, .level = 1.25f},                                      /* 102 Acid Nasal */
    {S(SAW, SAW), .lvl = {.9f, .0f}, .ftype = XA_LPF12, .cut = 160, .res = .85f, .fenv_amt = 5.0f, .fkey = .4f,
     .fvel = 2.0f, .drive = 2.0f, .fe = ENV(.001f, .35f, .0f, .1f), .ae = ENV(.001f, .4f, .7f, .05f),
     .porta = .08f, .legato = 1, .vel = .3f, .level = 0.73f},                                       /* 103 Acid Slide */
    {S(SQR, SAW), .pw = {.25f, .5f}, .coarse = {0, 12}, .lvl = {.8f, .3f}, .ring = .2f, .ftype = XA_LPF24, .cut = 140,
     .res = .8f, .fenv_amt = 5.0f, .fkey = .4f, .fvel = 2.0f, .drive = 3.0f, .fe = ENV(.001f, .15f, .0f, .08f),
     .ae = ENV(.001f, .25f, .8f, .04f), .porta = .05f, .legato = 1, .vel = .3f, .level = 0.61f},     /* 104 Acid Metal */

    /* ---- XA Drone ---- */
    {S(SAW, SAW), .coarse = {0, -12}, .fine = {0, 7}, .lvl = {.6f, .6f}, .xmod = .1f, .ftype = XA_LPF24, .cut = 300,
     .res = .55f, .fenv_amt = 1.5f, .drive = 3.0f, .fe = ENV(3.0f, 4.0f, .6f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.0f),
     .lfo_hz = .08f, .lfo_cut = 1.5f, .vel = .1f, .level = 0.59f},                                  /* 105 Low Drone */
    {S(SAW, SQR), .pw = {.5f, .3f}, .coarse = {0, 7}, .lvl = {.6f, .5f}, .ftype = XA_LPF24, .cut = 400, .res = .6f,
     .drive = 3.5f, .fe = ENV(2.0f, 2.0f, 1.0f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.5f), .lfo_hz = .05f,
     .lfo_cut = 2.0f, .lfo_pw = .15f, .vel = .1f, .level = 0.56f},                                  /* 106 Fifth Drone */
    {S(SAW, SAW), .coarse = {0, 0}, .fine = {-10, 10}, .lvl = {.6f, .6f}, .ring = .3f, .ftype = XA_LPF24, .cut = 600,
     .res = .4f, .drive = 4.0f, .fe = ENV(2.0f, 2.0f, 1.0f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.0f),
     .lfo_hz = .11f, .lfo_cut = 1.0f, .vel = .1f, .level = 0.47f},                                 /* 107 Ring Drone */
    {S(SIN, SAW), .coarse = {0, 19}, .lvl = {.5f, .0f}, .xmod = .45f, .ftype = XA_LPF24, .cut = 900, .res = .3f,
     .drive = 2.5f, .fe = ENV(2.0f, 2.0f, 1.0f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.0f), .lfo_hz = .07f,
     .lfo_cut = 1.0f, .vel = .1f, .level = 0.55f},                                                  /* 108 X-Mod Drone */
    {S(NOISE, SAW), .coarse = {0, -12}, .lvl = {.5f, .5f}, .ftype = XA_BPF, .cut = 400, .res = .8f, .drive = 2.0f,
     .fe = ENV(2.0f, 2.0f, 1.0f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.5f), .lfo_hz = .06f, .lfo_cut = 2.0f,
     .vel = .1f, .level = 2.38f},                                                                  /* 109 Wind Drone */
    {S(SAW, SAW), .coarse = {0, -24}, .fine = {0, 4}, .lvl = {.6f, .7f}, .sync = 1, .sweep = 12,
     .ftype = XA_LPF24, .cut = 500, .res = .5f, .fenv_amt = 1.0f, .drive = 3.0f, .fe = ENV(4.0f, 4.0f, .5f, 3.0f),
     .ae = ENV(0.35f, 1.0f, 1.0f, 3.0f), .lfo_hz = .09f, .lfo_cut = .8f, .vel = .1f, .level = 0.45f}, /* 110 Sync Drone */
    {S(SQR, SQR), .pw = {.12f, .5f}, .coarse = {0, -12}, .lvl = {.6f, .6f}, .ftype = XA_HPF, .cut = 150, .res = .5f,
     .drive = 2.5f, .fe = ENV(2.0f, 2.0f, 1.0f, 3.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 3.0f), .lfo_hz = .04f,
     .lfo_pw = .3f, .lfo_cut = 1.0f, .vel = .1f, .level = 0.30f},                                   /* 111 Pulse Drone */
    {S(SAW, SAW), .coarse = {-12, -12}, .fine = {-6, 6}, .lvl = {.7f, .7f}, .ftype = XA_LPF24, .cut = 150,
     .res = .7f, .fenv_amt = 3.0f, .drive = 5.0f, .fe = ENV(6.0f, 6.0f, .3f, 4.0f), .ae = ENV(0.35f, 1.0f, 1.0f, 4.0f),
     .lfo_hz = .03f, .lfo_cut = 1.5f, .vel = .1f, .level = 0.74f},                                  /* 112 Abyss */

    /* ---- XA Rave ---- */
    {S(SAW, SAW), .coarse = {0, 7}, .fine = {0, 4}, .lvl = {.7f, .6f}, .ftype = XA_LPF24, .cut = 400, .res = .5f,
     .fenv_amt = 3.5f, .fvel = 1.f, .drive = 2.5f, .fe = ENV(.001f, .14f, .0f, .1f), .ae = ENV(.001f, .22f, .0f, .1f),
     .vel = .5f, .level = 1.64f},                                                                   /* 113 Techno Stab */
    {S(SQR, SAW), .pw = {.5f, .5f}, .coarse = {0, 12}, .lvl = {.6f, .5f}, .sync = 1, .sweep = 24, .ftype = XA_LPF24,
     .cut = 900, .res = .3f, .fenv_amt = 2.0f, .drive = 2.0f, .fe = ENV(.001f, .12f, .0f, .1f),
     .ae = ENV(.001f, .2f, .0f, .1f), .vel = .5f, .level = 1.34f},                                  /* 114 Sync Zap */
    {S(SAW, SAW), .lvl = {.8f, .0f}, .ftype = XA_LPF24, .cut = 250, .res = .6f, .fenv_amt = 2.0f, .drive = 3.0f,
     .fe = ENV(.001f, .3f, .3f, .2f), .ae = ENV(.001f, .3f, .9f, .1f), .lfo_hz = 4.0f, .lfo_cut = 1.5f,
     .vel = .3f, .level = 0.60f},                                                                   /* 115 Wobble */
    {S(SQR, SQR), .pw = {.5f, .5f}, .coarse = {0, 0}, .fine = {0, 9}, .lvl = {.6f, .6f}, .ftype = XA_LPF24,
     .cut = 700, .res = .35f, .fenv_amt = 2.5f, .drive = 2.2f, .fe = ENV(.001f, .1f, .0f, .08f),
     .ae = ENV(.001f, .14f, .0f, .08f), .vel = .5f, .level = 1.40f},                               /* 116 Blip */
    {S(NOISE, SQR), .pw = {.5f, .5f}, .coarse = {0, 24}, .lvl = {.8f, .15f}, .ftype = XA_HPF, .cut = 6000,
     .res = .3f, .drive = 1.5f, .fe = ENV(.001f, .1f, .0f, .1f), .ae = ENV(.001f, .06f, .0f, .05f), .vel = .5f,
     .level = 1.76f},                                                                              /* 117 Hi-Hat */
    {S(SIN, NOISE), .lvl = {.8f, .35f}, .ftype = XA_LPF24, .cut = 400, .res = .2f, .fenv_amt = 4.0f, .drive = 2.0f,
     .fe = ENV(.001f, .08f, .0f, .05f), .ae = ENV(.001f, .18f, .0f, .1f), .vel = .5f, .level = 1.70f}, /* 118 Analog Snare */
    {S(SAW, SAW), .coarse = {0, 12}, .lvl = {.7f, .4f}, .ftype = XA_LPF24, .cut = 300, .res = .65f, .fenv_amt = 4.0f,
     .fvel = 1.5f, .drive = 3.5f, .fe = ENV(.002f, .25f, .1f, .15f), .ae = ENV(.001f, .3f, .6f, .1f),
     .porta = .03f, .legato = 1, .vel = .4f, .level = 0.92f},                                      /* 119 Rave Lead */
    {S(SQR, SAW), .pw = {.35f, .5f}, .coarse = {0, -12}, .lvl = {.8f, .5f}, .ftype = XA_LPF24, .cut = 180,
     .res = .4f, .fenv_amt = 3.0f, .fvel = 1.f, .drive = 2.5f, .fe = ENV(.001f, .12f, .0f, .08f),
     .ae = ENV(.001f, .2f, .5f, .05f), .vel = .4f, .level = 0.95f},                                 /* 120 Pump Bass */

    /* ---- XA Pluck ---- */
    {S(SAW, SQR), .pw = {.5f, .5f}, .coarse = {0, 12}, .lvl = {.7f, .3f}, .ftype = XA_LPF24, .cut = 500, .res = .3f,
     .fenv_amt = 4.0f, .fkey = .6f, .fvel = 1.f, .drive = 1.6f, .fe = ENV(.001f, .25f, .0f, .3f),
     .ae = ENV(.001f, .5f, .0f, .4f), .vel = .5f, .level = 1.40f},                                  /* 121 Saw Pluck */
    {S(SQR, SQR), .pw = {.3f, .5f}, .lvl = {.8f, .0f}, .ftype = XA_LPF24, .cut = 600, .res = .2f, .fenv_amt = 3.5f,
     .fkey = .6f, .fvel = 1.f, .drive = 1.4f, .fe = ENV(.001f, .2f, .0f, .25f), .ae = ENV(.001f, .45f, .0f, .3f),
     .vel = .5f, .level = 0.81f},                                                                  /* 122 Pulse Pluck */
    {S(TRI, SIN), .coarse = {0, 24}, .lvl = {.8f, .3f}, .ftype = XA_LPF12, .cut = 2000, .fkey = .4f, .drive = 1.3f,
     .fe = ENV(.001f, .3f, .0f, .3f), .ae = ENV(.001f, .7f, .0f, .5f), .vel = .5f, .level = 0.94f}, /* 123 Marimba */
    {S(SIN, SIN), .coarse = {0, 12}, .fine = {0, 3}, .lvl = {.4f, .1f}, .ring = .7f, .ftype = XA_LPF12, .cut = 4000,
     .drive = 1.2f, .fe = ENV(.001f, .3f, .0f, .3f), .ae = ENV(.001f, .8f, .0f, .6f), .vel = .5f,
     .level = 1.13f},                                                                              /* 124 Kalimba */
    {S(SAW, SAW), .coarse = {0, 7}, .lvl = {.6f, .5f}, .ftype = XA_LPF24, .cut = 450, .res = .45f, .fenv_amt = 3.5f,
     .fkey = .6f, .drive = 2.0f, .fe = ENV(.001f, .2f, .0f, .3f), .ae = ENV(.001f, .4f, .0f, .5f), .vel = .5f,
     .level = 1.40f},                                                                               /* 125 Fifth Pluck */
    {S(SQR, SAW), .pw = {.5f, .5f}, .coarse = {0, 19}, .lvl = {.3f, .7f}, .sync = 1, .sweep = 12, .ftype = XA_LPF24,
     .cut = 1500, .res = .2f, .fenv_amt = 1.0f, .drive = 1.6f, .fe = ENV(.001f, .3f, .0f, .3f),
     .ae = ENV(.001f, .5f, .0f, .4f), .vel = .5f, .level = 1.62f},                                  /* 126 Sync Pluck */
    {S(SAW, NOISE), .lvl = {.7f, .2f}, .ftype = XA_BPF, .cut = 900, .res = .6f, .fenv_amt = 2.5f, .fkey = .8f,
     .drive = 1.8f, .fe = ENV(.001f, .15f, .0f, .2f), .ae = ENV(.001f, .35f, .0f, .3f), .vel = .5f,
     .level = 2.10f},                                                                              /* 127 Wood Pluck */
    {S(TRI, TRI), .coarse = {0, 12}, .fine = {0, 5}, .lvl = {.7f, .4f}, .ftype = XA_LPF24, .cut = 1200, .res = .2f,
     .fenv_amt = 2.0f, .fkey = .5f, .drive = 1.4f, .fe = ENV(.001f, .4f, .0f, .5f), .ae = ENV(.001f, .9f, .0f, .8f),
     .lfo_hz = 5.f, .lfo_pitch = .08f, .vel = .4f, .level = 1.09f},                                /* 128 Soft Pluck */
};

#undef S
#undef ENV

static const char *const XA_NAME[XA_NPROG] = {
    "Saw Bass", "Acid Line", "Sub Square", "Pluck Bass", "PWM Bass", "Fifth Growl", "Sync Bass", "Round Bass",
    "Twin Saw", "Square Lead", "Reso Lead", "Whistle", "Fifth Lead", "Thin Pulse", "Breath Lead", "Fat Lead",
    "Sync Lead", "Sync Sweep", "Sync Stab", "Ring Bell", "Ring Lead", "X-Mod Growl", "X-Mod Metal", "Sync Scream",
    "Mono Brass", "Mono Pluck", "Mono Perc", "Slow Filter", "Noise Tone", "Analog Kick", "Zap FX", "Drone",
    "Acid Saw", "Acid Square", "Acid Scream", "Acid Wobble", "Acid Sub", "Acid Nasal", "Acid Slide", "Acid Metal",
    "Low Drone", "Fifth Drone", "Ring Drone", "X-Mod Drone", "Wind Drone", "Sync Drone", "Pulse Drone", "Abyss",
    "Techno Stab", "Sync Zap", "Wobble", "Blip", "Hi-Hat", "Analog Snare", "Rave Lead", "Pump Bass",
    "Saw Pluck", "Pulse Pluck", "Marimba", "Kalimba", "Fifth Pluck", "Sync Pluck", "Wood Pluck", "Soft Pluck",
};
static const char *const XA_FAMILY[XA_NPROG / 8] = {"XA Bass", "XA Lead", "XA Sync", "XA Mono",
                                                     "XA Acid", "XA Drone", "XA Rave", "XA Pluck"};
