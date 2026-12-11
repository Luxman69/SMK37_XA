#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""FM1-XA: the digital section's 64 patches (8 families of 8), in readable Python, out as a C header.

    tools/gen_la_patches.py OUT.h

All the patches and their names are original. The structure follows la_types.h; the
sample and wave names are tools/gen_la_pcm.py's.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_la_pcm as pcm  # noqa: E402

SMP = {n: i for i, (n, *_r) in enumerate(pcm.ONESHOTS)}
WAV = {n: i for i, (n, _f) in enumerate(pcm.WAVES)}
SRC = {"saw": 0, "sqr": 1, "pcm": 2, "wave": 3, "ssaw": 4}
STRUCT = {1: "SS", 2: "SS", 3: "PS", 4: "PS", 5: "SP", 6: "PP", 7: "PP"}


# ---------------------------------------------------------------- builders ---

def E(a=1, d=0, s=100, r=40, l0=0, l1=100, t3=0, l3=None, end=0, d2=0, l2=None):
    """envelope: L0 -a-> L1 -d-> L2 (default the sustain) -d2-> L3 -t3-> SUS; release r -> END"""
    l2 = s if l2 is None else l2
    l3 = s if l3 is None else l3
    return {"t": [a, d, d2, t3, r], "l": [l0, l1, l2, l3, s, end]}


FLAT = E(1, 0, 100, 1, l0=100)


def part(src, idx=0, coarse=0, fine=0, keyf=100, pw=50, pwm=0, cut=100, res=0, fenv=0, fkey=50, fvel=20,
         flfo=0, lvl=100, avel=40, alfo=0, penv=1, vib=1, tvf=None, tva=None):
    if src == "pcm":
        idx = SMP[idx]
    elif src == "wave":
        idx = WAV[idx]
    return dict(src=SRC[src], idx=idx, coarse=coarse, fine=fine, keyf=keyf, pw=pw, pwm=pwm, cut=cut, res=res,
                fenv=fenv, fkey=fkey, fvel=fvel, flfo=flfo, lvl=lvl, avel=avel, alfo=alfo, penv=penv, vib=vib,
                tvf=tvf or FLAT, tva=tva or E())


def saw(**k): return part("saw", **k)
def sqr(**k): return part("sqr", **k)
def smp(name, **k): return part("pcm", name, **k)
def wav(name, **k): return part("wave", name, **k)
def off(kind="saw"): return part(kind if kind in ("saw", "sqr") else kind, "Click" if kind == "pcm" else 0, lvl=0)


def tone(st, p1, p2, pe=(0, 0, 0, 0, 0, 0, 0), lfo1=(80, 60, 20), lfo2=40):
    """pe: (L0, T1, L1, T2, L2, T3, L3), levels in 10 cents"""
    kinds = "".join("P" if p["src"] in (2, 3) else "S" for p in (p1, p2))
    assert kinds == STRUCT[st], f"structure {st} wants {STRUCT[st]}, got {kinds}"
    return dict(st=st, pe=pe, lfo1=lfo1, lfo2=lfo2, p=[p1, p2])


PATCHES = []
FAMILIES = []


def family(name):
    FAMILIES.append(name)


def patch(name, up, lo=None, mode=None, split=60, ushift=0, lshift=0, detune=6, bal=50, chorus=40, reverb=40,
          level=80, spread=30):
    assert len(name) <= 15, name
    if mode is None:
        mode = 1 if lo else 0
    PATCHES.append(dict(name=name, mode=mode, split=split, ushift=ushift, lshift=lshift, detune=detune, bal=bal,
                        chorus=chorus, reverb=reverb, level=level, spread=spread, up=up, lo=lo or up))


# common tones ------------------------------------------------------------

def pad_tone(wave="Saw", atk=62, rel=70, cut=52, fenv=18, res=12, pcm_attack=None, coarse=0, fine=0, lfo2=35,
             pwm=0, alfo=0):
    sus = saw(coarse=coarse, fine=fine, cut=cut, res=res, fenv=fenv, fkey=40, pwm=pwm,
              tvf=E(atk + 4, 70, 40, rel, l0=0), tva=E(atk, 0, 100, rel), alfo=alfo)
    if wave == "Square":
        sus = sqr(coarse=coarse, fine=fine, pw=45, pwm=pwm or 40, cut=cut, res=res, fenv=fenv, fkey=40,
                  tvf=E(atk + 4, 70, 40, rel), tva=E(atk, 0, 100, rel), alfo=alfo)
    if pcm_attack:
        return tone(3, smp(pcm_attack, lvl=55, coarse=coarse, tva=E(1, 50, 0, 40)), sus, lfo2=lfo2)
    return tone(1, sus, saw(coarse=coarse, fine=-fine - 7, cut=cut - 4, res=res, fenv=fenv, fkey=40, lvl=80,
                            tvf=E(atk + 6, 70, 40, rel), tva=E(atk + 2, 0, 100, rel)), lfo2=lfo2)


def wave_tone(w1, w2=None, atk=40, rel=62, attack=None, lvl2=80, fine2=7, coarse2=0, alfo=0, lfo2=40,
              lfo1=(80, 60, 20)):
    p1 = wav(w1, tva=E(atk, 0, 100, rel), alfo=alfo)
    if attack:
        return tone(6, smp(attack, lvl=70, tva=E(1, 50, 0, 40)), p1, lfo2=lfo2, lfo1=lfo1)
    return tone(6, p1, wav(w2 or w1, fine=fine2, coarse=coarse2, lvl=lvl2, tva=E(atk + 3, 0, 100, rel),
                           alfo=alfo), lfo2=lfo2, lfo1=lfo1)


def pluck_tone(sample, sus_wave="saw", cut=60, dec=66, rel=48, lvl2=60, fenv=30, res=10):
    s = (saw if sus_wave == "saw" else sqr)(cut=cut, res=res, fenv=fenv, fkey=60, lvl=lvl2,
                                            tvf=E(1, dec - 4, 0, rel), tva=E(1, dec, 0, rel))
    return tone(3, smp(sample, lvl=90, tva=E(1, 0, 100, rel)), s, lfo1=(80, 70, 10))


def brass_tone(cut=50, fenv=40, atk=38, rel=50, res=8, blat=True, coarse=0, fine=4):
    s1 = saw(coarse=coarse, cut=cut, res=res, fenv=fenv, fkey=50, fvel=50,
             tvf=E(atk + 6, 60, 55, rel), tva=E(atk, 0, 100, rel))
    if blat:
        return tone(3, smp("Blat", coarse=coarse, lvl=55, tva=E(1, 50, 0, 40)), s1,
                    pe=(-8, 40, 0, 0, 0, 0, 0), lfo1=(82, 62, 22))
    return tone(1, s1, saw(coarse=coarse, fine=fine, cut=cut, res=res, fenv=fenv, fvel=50, lvl=80,
                           tvf=E(atk + 8, 60, 55, rel), tva=E(atk + 2, 0, 100, rel)),
                pe=(-8, 40, 0, 0, 0, 0, 0), lfo1=(82, 62, 22))


def bell_ring(r2=7, fine2=0, dec=70, rel=60, cut1=100, lvl=100):
    """a digital bell: two synth partials, the second ring-modulated by the first"""
    p1 = sqr(pw=50, cut=cut1, lvl=40, tva=E(1, dec - 6, 0, rel))
    p2 = sqr(coarse=r2, fine=fine2, pw=50, cut=100, lvl=lvl, tva=E(1, dec, 0, rel))
    return tone(2, p1, p2, lfo1=(80, 70, 6))


def bass_tone(sample=None, cut=40, fenv=40, res=20, dec=60, sus=60, wave="saw", rel=35):
    s = (saw if wave == "saw" else sqr)(cut=cut, res=res, fenv=fenv, fkey=30, fvel=40,
                                        tvf=E(1, dec, 0, rel), tva=E(1, dec + 6, sus, rel))
    if sample:
        return tone(3, smp(sample, lvl=80, tva=E(1, 0, 100, rel)), s, lfo1=(80, 80, 0))
    return tone(1, s, sqr(coarse=-12, cut=cut, lvl=55, tva=E(1, dec + 6, sus, rel)), lfo1=(80, 80, 0))


def organ_tone(w="Organ", w2=None, perc=None, vib=30, rel=36, coarse2=12, lvl2=50):
    p1 = wav(w, tva=E(1, 0, 100, rel))
    if perc:
        return tone(6, p1, wav(perc, coarse=coarse2, lvl=lvl2, tva=E(1, 58, 0, rel)), lfo1=(84, 1, vib))
    return tone(6, p1, wav(w2 or "Hollow", coarse=coarse2, lvl=lvl2, tva=E(1, 0, 100, rel)), lfo1=(84, 1, vib))


def wind_tone(sample="Breath", w="Hollow", atk=46, rel=48, vib=(82, 64, 26), noise=40):
    return tone(6, smp(sample, lvl=noise, tva=E(1, 0, 100, rel)), wav(w, tva=E(atk, 0, 100, rel)), lfo1=vib)


# ---------------------------------------------------------------- the bank ---
# FM1-XA: the digital section, programs 1..64 (eight families of eight). Built on the cyclic waves (now
# through the TVF), the supersaw and the saw / square, with only a click, breath and noise as samples.
# Programs 65..128 are the analog parts (firmware/src/dsp/xa_patches.h). All the patches are original.

def ss(det=50, side=70, cut=70, res=10, fenv=0, fkey=40, fvel=30, flfo=0, atk=1, dec=0, sus=100, rel=50,
       fatk=None, fdec=60, fsus=50, coarse=0, fine=0, lvl=100, alfo=0, avel=40):
    """a supersaw partial: det the detune, side the six saws' level"""
    return part("ssaw", coarse=coarse, fine=fine, pw=det, pwm=side, cut=cut, res=res, fenv=fenv, fkey=fkey,
                fvel=fvel, flfo=flfo, lvl=lvl, alfo=alfo, avel=avel,
                tvf=E(fatk if fatk is not None else atk, fdec, fsus, rel), tva=E(atk, dec, sus, rel))


def wv(name, cut=100, res=0, fenv=0, fkey=50, fvel=20, flfo=0, atk=1, dec=0, sus=100, rel=50, fatk=None,
       fdec=60, fsus=50, coarse=0, fine=0, lvl=100, alfo=0, avel=40, keyf=100):
    """a wave partial, through the TVF"""
    return part("wave", name, coarse=coarse, fine=fine, cut=cut, res=res, fenv=fenv, fkey=fkey, fvel=fvel,
                flfo=flfo, lvl=lvl, alfo=alfo, avel=avel, keyf=keyf,
                tvf=E(fatk if fatk is not None else atk, fdec, fsus, rel), tva=E(atk, dec, sus, rel))


def osc(kind, cut=70, res=10, fenv=0, fkey=50, fvel=30, flfo=0, atk=1, dec=0, sus=100, rel=50, fatk=None,
        fdec=60, fsus=50, coarse=0, fine=0, lvl=100, pw=50, pwm=0, alfo=0, avel=40):
    return part(kind, coarse=coarse, fine=fine, pw=pw, pwm=pwm, cut=cut, res=res, fenv=fenv, fkey=fkey,
                fvel=fvel, flfo=flfo, lvl=lvl, alfo=alfo, avel=avel,
                tvf=E(fatk if fatk is not None else atk, fdec, fsus, rel), tva=E(atk, dec, sus, rel))


def hit(name="Click", lvl=60, dec=40):
    """a short sampled attack (it skips the TVF)"""
    return smp(name, lvl=lvl, tva=E(1, dec, 0, 30))


V = (80, 60, 20)          # a gentle delayed vibrato
NOV = (80, 1, 0)

family("Saws")
patch("Trance Stack", tone(1, ss(62, 80, cut=74, res=12, fenv=10, atk=1, rel=52), ss(50, 70, cut=70, coarse=12,
                                                                                     lvl=55, rel=52), lfo1=NOV),
      chorus=50, reverb=55, mode=0)
patch("Supersaw Pad", tone(1, ss(50, 70, cut=58, fenv=14, atk=60, rel=70, fatk=64, fdec=70, fsus=40),
                           ss(60, 60, cut=54, atk=62, rel=70, fine=-6, lvl=80), lfo1=V),
      chorus=60, reverb=60, detune=5, mode=0)
patch("Hoover Rave", tone(1, ss(85, 90, cut=72, res=20, fenv=12, atk=1, rel=46),
                          osc("sqr", pw=30, pwm=60, cut=68, coarse=-12, lvl=70, rel=46),
                          pe=(-120, 52, 0, 0, 0, 40, -60), lfo1=(70, 1, 0), lfo2=55), chorus=40, reverb=45, mode=0)
patch("Saw Choir", tone(6, wv("XA Choir Ee", cut=80, atk=56, rel=66), wv("XA Choir Oh", cut=76, atk=58, rel=66,
                                                                         fine=6, lvl=70), lfo1=V),
      tone(1, ss(40, 60, cut=56, atk=58, rel=66), osc("saw", cut=52, atk=60, rel=66, fine=-7, lvl=60), lfo1=V),
      chorus=65, reverb=65, detune=4)
patch("Wide Unison", tone(1, ss(92, 95, cut=66, res=8, atk=20, rel=60), ss(80, 90, cut=62, fine=9, lvl=80,
                                                                         atk=22, rel=60), lfo1=NOV),
      chorus=70, reverb=55, mode=0)
patch("Sweep Saws", tone(1, ss(55, 75, cut=30, res=45, fenv=45, atk=40, rel=66, fatk=78, fdec=80, fsus=60,
                               flfo=30), ss(45, 70, cut=30, res=40, fenv=45, fatk=80, fdec=80, fsus=60, atk=42,
                                            rel=66, fine=-5, lvl=80), lfo2=12, lfo1=NOV),
      chorus=60, reverb=65, mode=0)
patch("Dark Swarm", tone(1, ss(70, 85, cut=40, res=35, fenv=6, atk=50, rel=70, coarse=-12),
                         ss(65, 80, cut=44, res=30, atk=54, rel=70, lvl=70), lfo1=NOV, lfo2=20),
      chorus=55, reverb=70, mode=0)
patch("Euphoria", tone(1, ss(58, 75, cut=68, fenv=12, atk=34, rel=64), ss(58, 75, cut=66, coarse=7, lvl=55,
                                                                       atk=36, rel=64), lfo1=V),
      tone(1, ss(50, 70, cut=62, atk=36, rel=64, coarse=12), osc("saw", cut=60, atk=38, rel=64, fine=7, lvl=50),
           lfo1=V), chorus=70, reverb=70, detune=6)

family("Strings")
patch("XA Strings", tone(6, wv("XA Strings", cut=78, fenv=8, atk=54, rel=64, fatk=60), wv("XA Strings", cut=74,
                                                                                          atk=56, rel=64, fine=8,
                                                                                          lvl=80), lfo1=V),
      chorus=60, reverb=60, mode=0)
patch("Chamber Str", tone(3, wv("XA Strings", cut=82, atk=50, rel=60),
                          osc("saw", cut=62, fenv=10, atk=52, rel=60, fine=-6, lvl=55), lfo1=V),
      chorus=45, reverb=55, mode=0)
patch("Slow Strings", tone(6, wv("XA Strings", cut=72, fenv=14, atk=68, rel=72, fatk=74),
                           wv("XA Strings", cut=70, atk=70, rel=72, fine=-9, coarse=-12, lvl=60), lfo1=V),
      chorus=65, reverb=70, mode=0)
patch("Pizz Strings", tone(6, wv("XA Strings", cut=74, fenv=20, atk=1, dec=56, sus=0, rel=50, fdec=50, fsus=0),
                           wv("XA Strings", cut=70, atk=1, dec=54, sus=0, rel=48, fine=5, lvl=70), lfo1=NOV),
      chorus=30, reverb=55, mode=0)
patch("Synth Strings", tone(1, ss(36, 60, cut=60, fenv=16, atk=52, rel=64, fatk=58), osc("saw", cut=58,
                                                                                       atk=54, rel=64, fine=-8,
                                                                                       lvl=70), lfo1=V),
      tone(6, wv("XA Strings", cut=70, atk=54, rel=64), wv("XA Mellow", cut=80, atk=54, rel=64, lvl=40), lfo1=V),
      chorus=70, reverb=60, detune=5)
patch("Tremolo Str", tone(6, wv("XA Strings", cut=78, atk=46, rel=58, alfo=70), wv("XA Strings", cut=74, atk=48,
                                                                                   rel=58, fine=7, lvl=75, alfo=70),
                          lfo1=NOV, lfo2=78), chorus=40, reverb=55, mode=0)
patch("Octave Str", tone(6, wv("XA Strings", cut=78, atk=52, rel=64), wv("XA Strings", cut=70, atk=54, rel=64,
                                                                         coarse=-12, lvl=75), lfo1=V),
      chorus=55, reverb=60, mode=0)
patch("Cello Solo", tone(6, wv("XA Strings", cut=66, fenv=12, atk=46, rel=52, fatk=52),
                         wv("XA Formant Saw", cut=60, atk=48, rel=52, lvl=40), lfo1=(82, 58, 32)),
      chorus=20, reverb=50, mode=0, ushift=-12)

family("Brass")
patch("Brass Section", tone(6, wv("XA Brass", cut=60, fenv=28, fvel=60, atk=36, rel=50, fatk=40, fdec=62,
                                  fsus=55), wv("XA Brass", cut=58, fenv=26, fatk=42, fdec=62, fsus=55, atk=38,
                                               rel=50, fine=7, lvl=80), pe=(-8, 40, 0, 0, 0, 0, 0), lfo1=V),
      chorus=40, reverb=50, mode=0)
patch("Soft Horns", tone(6, wv("XA Brass", cut=48, fenv=16, atk=44, rel=54, fatk=48),
                         wv("XA Mellow", cut=70, atk=46, rel=54, lvl=60), lfo1=V), chorus=35, reverb=60, mode=0)
patch("Brass Stab", tone(3, wv("XA Brass", cut=66, fenv=30, fvel=60, atk=1, dec=54, sus=20, rel=40, fdec=50,
                               fsus=20), osc("saw", cut=60, fenv=30, atk=1, dec=52, sus=20, rel=40, fdec=50, fsus=20,
                                             fine=6, lvl=70), lfo1=NOV), chorus=30, reverb=45, mode=0)
patch("Brass Swell", tone(6, wv("XA Brass", cut=40, fenv=40, atk=62, rel=56, fatk=72, fdec=70, fsus=70),
                          wv("XA Brass", cut=40, fenv=40, fatk=74, fdec=70, fsus=70, atk=64, rel=56, fine=-7,
                             lvl=80), lfo1=V), chorus=40, reverb=55, mode=0)
patch("Synth Brass", tone(1, osc("saw", cut=46, res=12, fenv=40, fvel=50, atk=30, rel=48, fatk=34, fdec=62, fsus=45),
                          osc("saw", cut=46, res=12, fenv=40, fvel=50, fatk=36, fdec=62, fsus=45, atk=32, rel=48,
                              fine=8, lvl=85), pe=(-6, 36, 0, 0, 0, 0, 0), lfo1=V), chorus=55, reverb=45, mode=0)
patch("Fanfare", tone(6, wv("XA Brass", cut=66, fenv=24, atk=32, rel=50, fatk=36),
                      wv("XA Brass", cut=62, fenv=24, fatk=38, atk=34, rel=50, coarse=7, lvl=70),
                      pe=(-10, 38, 0, 0, 0, 0, 0), lfo1=V), chorus=40, reverb=60, mode=0)
patch("Low Brass", tone(6, wv("XA Brass", cut=50, fenv=24, atk=38, rel=50, fatk=42, coarse=-12),
                        wv("XA Formant Saw", cut=50, fenv=20, atk=40, rel=50, coarse=-12, lvl=50), lfo1=V),
      chorus=30, reverb=45, mode=0)
patch("Brass Pad", tone(1, ss(30, 50, cut=50, fenv=20, atk=56, rel=64, fatk=64), osc("saw", cut=48, fenv=20,
                                                                                   fatk=66, atk=58, rel=64, fine=7,
                                                                                   lvl=70), lfo1=V),
      tone(6, wv("XA Brass", cut=56, atk=58, rel=64), wv("XA Mellow", cut=70, atk=58, rel=64, lvl=50), lfo1=V),
      chorus=60, reverb=65, detune=5)

family("Keys")
patch("XA Piano", tone(6, hit("Click", 50, 30), wv("XA Piano", cut=64, fenv=36, fvel=70, fkey=60, atk=1, dec=78,
                                                   sus=0, rel=48, fdec=70, fsus=0, avel=70), lfo1=NOV),
      tone(6, wv("XA Piano", cut=60, fenv=30, fvel=70, fkey=60, atk=1, dec=76, sus=0, rel=48, fdec=66, fsus=0,
                 fine=4, avel=70), wv("XA Mellow", cut=70, atk=1, dec=74, sus=0, rel=46, lvl=30, avel=60),
           lfo1=NOV), chorus=25, reverb=40, detune=3)
patch("Bright Piano", tone(6, hit("Click", 70, 30), wv("XA Piano", cut=78, fenv=26, fvel=70, fkey=60, atk=1,
                                                       dec=76, sus=0, rel=46, fdec=70, fsus=0, avel=70), lfo1=NOV),
      chorus=30, reverb=40, mode=0)
patch("Tine EP", tone(6, wv("XA E.Piano", cut=70, fenv=30, fvel=70, atk=1, dec=74, sus=0, rel=50, fdec=56,
                            fsus=0, avel=70), wv("XA E.Piano", cut=90, atk=1, dec=50, sus=0, rel=40, coarse=12,
                                                 lvl=35, avel=80), lfo1=NOV, lfo2=60),
      chorus=55, reverb=40, mode=0)
patch("Wire EP", tone(6, wv("XA E.Piano", cut=72, fenv=24, fvel=70, atk=1, dec=74, sus=0, rel=50, fdec=60,
                            fsus=0, avel=70), wv("XA Wire", cut=80, atk=1, dec=56, sus=0, rel=44, lvl=40, avel=80),
                    lfo1=NOV), chorus=55, reverb=45, mode=0)
patch("Digi Keys", tone(6, wv("XA Wire", cut=70, fenv=30, atk=1, dec=66, sus=20, rel=48, fdec=60, fsus=10),
                        wv("XA Formant Saw", cut=60, fenv=24, atk=1, dec=64, sus=30, rel=48, fdec=58, fsus=10,
                           lvl=60), lfo1=NOV), chorus=60, reverb=50, mode=0)
patch("Drawbar Organ", tone(6, wv("Organ", cut=100, atk=1, rel=34), wv("Hollow", cut=100, atk=1, rel=34, coarse=12,
                                                                       lvl=50), lfo1=(84, 1, 26)),
      chorus=60, reverb=40, mode=0)
patch("Perc Organ", tone(6, wv("Organ", cut=100, atk=1, rel=34), wv("Glassy", cut=100, atk=1, dec=56, sus=0,
                                                                    rel=34, coarse=19, lvl=60), lfo1=(84, 1, 26)),
      chorus=55, reverb=40, mode=0)
patch("Mellow Keys", tone(6, wv("XA Mellow", cut=70, fenv=20, atk=1, dec=72, sus=10, rel=50, fdec=64, fsus=0,
                                avel=60), wv("XA E.Piano", cut=64, atk=1, dec=70, sus=0, rel=50, lvl=50, avel=60),
                          lfo1=NOV), chorus=45, reverb=50, mode=0)

family("Voices")
patch("Choir Ee", tone(6, wv("XA Choir Ee", cut=86, atk=54, rel=64), wv("XA Choir Ee", cut=80, atk=56, rel=64,
                                                                        fine=8, lvl=80), lfo1=(80, 62, 24)),
      chorus=65, reverb=65, mode=0)
patch("Choir Oh", tone(6, wv("XA Choir Oh", cut=84, atk=54, rel=64), wv("XA Choir Oh", cut=80, atk=56, rel=64,
                                                                        fine=-8, lvl=80), lfo1=(80, 62, 24)),
      chorus=65, reverb=65, mode=0)
patch("Vox Pad", tone(6, wv("Vox", cut=80, atk=58, rel=68), wv("Ooh", cut=80, atk=60, rel=68, fine=7, lvl=70),
                      lfo1=V), chorus=70, reverb=70, mode=0)
patch("Breath Choir", tone(6, smp("Breath", lvl=50, tva=E(1, 0, 100, 50)), wv("XA Choir Oh", cut=78, atk=50,
                                                                              rel=60), lfo1=V),
      tone(6, wv("XA Choir Ee", cut=80, atk=56, rel=62), wv("XA Choir Ee", cut=76, atk=58, rel=62, fine=9,
                                                             lvl=70), lfo1=V), chorus=60, reverb=70, detune=4)
patch("Formant Pad", tone(6, wv("XA Formant Saw", cut=62, res=20, fenv=10, flfo=20, atk=60, rel=70),
                          wv("XA Choir Oh", cut=80, atk=62, rel=70, lvl=60), lfo1=V, lfo2=18),
      chorus=70, reverb=70, mode=0)
patch("Spirit Voice", tone(7, wv("XA Choir Ee", cut=86, atk=60, rel=72), wv("Glassy", cut=100, atk=62, rel=72,
                                                                           coarse=12, lvl=40), lfo1=V),
      tone(6, wv("XA Choir Oh", cut=80, atk=62, rel=72), wv("XA Choir Oh", cut=76, atk=64, rel=72, fine=8,
                                                             lvl=70), lfo1=V), chorus=70, reverb=80, bal=60)
patch("Ooh Pad", tone(6, wv("Ooh", cut=80, atk=60, rel=70), wv("XA Mellow", cut=70, atk=62, rel=70, fine=-6,
                                                               lvl=60), lfo1=V), chorus=70, reverb=70, mode=0)
patch("Choir Bells", tone(6, wv("XA Tubular", cut=90, atk=1, dec=76, sus=0, rel=62), wv("XA Choir Ee", cut=80,
                                                                                       atk=54, rel=66, lvl=80),
                          lfo1=V), chorus=60, reverb=75, mode=0)

family("Bells")
patch("Tubular Bells", tone(6, wv("XA Tubular", cut=92, fkey=30, atk=1, dec=80, sus=0, rel=70, avel=60),
                            wv("XA Tubular", cut=90, atk=1, dec=76, sus=0, rel=66, fine=6, lvl=60), lfo1=NOV),
      chorus=30, reverb=70, mode=0)
patch("Glass Bells", tone(6, wv("Glassy", cut=96, atk=1, dec=74, sus=0, rel=62), wv("Glassy", cut=96, atk=1, dec=70,
                                                                                    sus=0, rel=60, coarse=12,
                                                                                    fine=4, lvl=55), lfo1=NOV),
      chorus=50, reverb=70, mode=0)
patch("Ring Bells", bell_ring(r2=19, fine2=4, dec=74, rel=62), chorus=40, reverb=70, mode=0)
patch("Music Box", tone(6, wv("Glassy", cut=100, atk=1, dec=66, sus=0, rel=56, coarse=12), wv("XA Mellow", cut=100,
                                                                                            atk=1, dec=60, sus=0,
                                                                                            rel=52, coarse=24,
                                                                                            lvl=40), lfo1=NOV),
      chorus=30, reverb=65, mode=0)
patch("Wire Bells", tone(7, wv("XA Wire", cut=90, atk=1, dec=72, sus=0, rel=60), wv("XA Tubular", cut=90, atk=1,
                                                                                   dec=70, sus=0, rel=60, coarse=5,
                                                                                   lvl=80), lfo1=NOV),
      chorus=40, reverb=70, mode=0)
patch("Gamelan", bell_ring(r2=14, fine2=-12, dec=72, rel=60), tone(6, wv("XA Tubular", cut=80, atk=1, dec=72,
                                                                         sus=0, rel=60, coarse=-12),
                                                                    wv("Glassy", cut=90, atk=1, dec=66, sus=0,
                                                                       rel=56, coarse=7, lvl=50), lfo1=NOV),
      chorus=40, reverb=65, detune=3)
patch("Vibes", tone(6, wv("XA Mellow", cut=90, atk=1, dec=72, sus=0, rel=58, alfo=40), wv("XA Tubular", cut=80,
                                                                                         atk=1, dec=64, sus=0,
                                                                                         rel=52, lvl=40, alfo=40),
                    lfo1=NOV, lfo2=62), chorus=40, reverb=60, mode=0)
patch("Crystal", tone(6, wv("XA Tubular", cut=96, atk=1, dec=78, sus=0, rel=68), wv("Glassy", cut=100, atk=1,
                                                                                   dec=74, sus=0, rel=66,
                                                                                   coarse=24, lvl=45), lfo1=NOV),
      tone(6, wv("XA Wire", cut=80, atk=56, rel=70, lvl=60), wv("XA Mellow", cut=80, atk=60, rel=70, lvl=60),
           lfo1=V), chorus=55, reverb=80, bal=60)

family("Drones")
patch("Formant Drone", tone(6, wv("XA Formant Saw", cut=50, res=40, fenv=10, flfo=40, atk=70, rel=80),
                            wv("XA Formant Saw", cut=46, res=36, flfo=40, atk=72, rel=80, coarse=-12, fine=6,
                               lvl=80), lfo1=NOV, lfo2=8), chorus=60, reverb=80, mode=0)
patch("Mellow Drone", tone(6, wv("XA Mellow", cut=70, atk=70, rel=80), wv("XA Mellow", cut=66, atk=72, rel=80,
                                                                          coarse=-12, fine=-5, lvl=80),
                           lfo1=NOV), tone(6, wv("Hollow", cut=60, atk=74, rel=80, coarse=7, lvl=60),
                                           wv("XA Mellow", cut=60, atk=76, rel=80, coarse=-24, lvl=70), lfo1=NOV),
      chorus=60, reverb=80, detune=4)
patch("Saw Drone", tone(1, ss(70, 80, cut=34, res=50, flfo=50, atk=70, rel=80), ss(60, 75, cut=36, res=45,
                                                                                 flfo=50, atk=72, rel=80,
                                                                                 coarse=-12, lvl=80),
                        lfo1=NOV, lfo2=6), chorus=60, reverb=80, mode=0)
patch("Dark Matter", tone(7, wv("XA Formant Saw", cut=60, res=20, atk=70, rel=82, coarse=-12),
                          wv("XA Wire", cut=60, atk=72, rel=82, coarse=-5, lvl=70), lfo1=NOV),
      tone(6, wv("XA Mellow", cut=50, atk=74, rel=82, coarse=-24), wv("XA Formant Saw", cut=40, res=30, flfo=40,
                                                                    atk=76, rel=82, lvl=60), lfo1=NOV, lfo2=5),
      chorus=50, reverb=85, detune=3)
patch("Deep Swell", tone(1, ss(50, 70, cut=20, res=30, fenv=50, atk=60, rel=80, fatk=84, fdec=86, fsus=70),
                         osc("sqr", cut=24, res=30, fenv=50, fatk=84, fdec=86, fsus=70, atk=62, rel=80,
                             coarse=-12, lvl=80), lfo1=NOV), chorus=60, reverb=80, mode=0)
patch("Organ Drone", tone(6, wv("Organ", cut=60, res=20, flfo=30, atk=60, rel=76), wv("Organ", cut=56, flfo=30,
                                                                                     atk=62, rel=76, coarse=-12,
                                                                                     fine=5, lvl=80),
                          lfo1=NOV, lfo2=10), chorus=60, reverb=80, mode=0)
patch("Choir Drone", tone(6, wv("XA Choir Oh", cut=70, atk=70, rel=80, coarse=-12), wv("XA Choir Ee", cut=66,
                                                                                      atk=72, rel=80, fine=7,
                                                                                      lvl=70), lfo1=NOV),
      tone(6, wv("XA Formant Saw", cut=40, res=30, flfo=30, atk=74, rel=80, coarse=-24), wv("Ooh", cut=70, atk=76,
                                                                                          rel=80, lvl=60),
           lfo1=NOV, lfo2=8), chorus=60, reverb=85, detune=4)
patch("Wire Drone", tone(6, wv("XA Wire", cut=50, res=40, flfo=50, atk=70, rel=80), wv("XA Wire", cut=46, res=36,
                                                                                     flfo=50, atk=72, rel=80,
                                                                                     coarse=-12, fine=-7, lvl=80),
                         lfo1=NOV, lfo2=12), chorus=55, reverb=80, mode=0)

family("Techno")
patch("Wire Stab", tone(6, wv("XA Wire", cut=60, res=40, fenv=40, atk=1, dec=56, sus=0, rel=40, fdec=48, fsus=0),
                        wv("XA Wire", cut=56, res=30, fenv=40, atk=1, dec=54, sus=0, rel=40, fdec=46, fsus=0,
                           coarse=7, lvl=70), lfo1=NOV), chorus=30, reverb=55, mode=0)
patch("Chord Stab", tone(1, osc("saw", cut=56, res=30, fenv=40, atk=1, dec=54, sus=0, rel=40, fdec=48, fsus=0),
                         osc("saw", cut=56, res=30, fenv=40, atk=1, dec=54, sus=0, rel=40, fdec=48, fsus=0,
                             coarse=7, lvl=80), lfo1=NOV),
      tone(1, osc("saw", cut=56, res=30, fenv=40, atk=1, dec=54, sus=0, rel=40, fdec=48, fsus=0, coarse=3),
           osc("saw", cut=56, res=30, fenv=40, atk=1, dec=54, sus=0, rel=40, fdec=48, fsus=0, coarse=10, lvl=80),
           lfo1=NOV), chorus=40, reverb=60, detune=0)
patch("Digi Sweep", tone(6, wv("Digital", cut=40, res=50, flfo=60, atk=1, rel=54), wv("Digital", cut=40, res=40,
                                                                                    flfo=60, atk=1, rel=54,
                                                                                    fine=10, lvl=70),
                         lfo1=NOV, lfo2=30), chorus=55, reverb=55, mode=0)
patch("Glitch Pluck", tone(6, wv("Digital", cut=70, res=30, fenv=30, atk=1, dec=50, sus=0, rel=40, fdec=44,
                                 fsus=0), wv("XA Wire", cut=80, atk=1, dec=46, sus=0, rel=38, coarse=12, lvl=50),
                           lfo1=NOV), chorus=30, reverb=50, mode=0)
patch("Acid Poly", tone(1, osc("saw", cut=34, res=70, fenv=50, fvel=60, atk=1, dec=60, sus=40, rel=40, fdec=52,
                               fsus=0), osc("sqr", cut=34, res=70, fenv=50, fvel=60, atk=1, dec=60, sus=40, rel=40,
                                            fdec=52, fsus=0, lvl=60), lfo1=NOV), chorus=20, reverb=40, mode=0)
patch("Detroit Pad", tone(1, ss(40, 60, cut=50, res=30, fenv=20, flfo=20, atk=40, rel=62),
                          osc("saw", cut=50, res=30, flfo=20, atk=42, rel=62, coarse=7, lvl=60), lfo1=NOV, lfo2=25),
      tone(1, ss(40, 60, cut=50, res=30, flfo=20, atk=42, rel=62, coarse=3), osc("saw", cut=50, res=30, flfo=20,
                                                                                atk=44, rel=62, coarse=10, lvl=60),
           lfo1=NOV, lfo2=25), chorus=60, reverb=65, detune=0)
patch("Rave Organ", tone(6, wv("Organ", cut=80, res=20, fenv=20, atk=1, dec=60, sus=40, rel=40, fdec=50, fsus=0),
                         wv("Organ", cut=76, atk=1, dec=60, sus=40, rel=40, coarse=12, lvl=70), lfo1=NOV),
      chorus=40, reverb=50, mode=0)
patch("Noise Hats", tone(6, smp("Noise", lvl=70, tva=E(1, 46, 0, 36)), wv("XA Wire", cut=100, atk=1, dec=40,
                                                                          sus=0, rel=30, coarse=36, lvl=40),
                         lfo1=NOV), chorus=20, reverb=45, mode=0, ushift=12)

# the levels evened out by tools/la_level.py (which measures with this file left out: every patch at 80)
_LV = Path(__file__).resolve().parent / "la_levels.txt"
if _LV.exists() and not __import__("os").environ.get("LA_NO_LEVELS"):
    for _line in _LV.read_text().splitlines():
        if _line and not _line.startswith("#"):
            _i, _l = _line.split()[:2]
            PATCHES[int(_i)]["level"] = int(_l)
else:
    for _p in PATCHES:
        _p["level"] = 80

assert len(FAMILIES) == 8, len(FAMILIES)
assert len(PATCHES) == 64, len(PATCHES)


# ------------------------------------------------------------------ output ---

def c_env(e):
    return "{{%s}, {%s}}" % (", ".join(str(x) for x in e["t"]), ", ".join(str(x) for x in e["l"]))


def c_part(p):
    for k in ("cut", "res", "lvl", "avel", "alfo", "pw", "pwm", "fkey", "fvel", "flfo", "keyf"):
        assert 0 <= p[k] <= 100, (k, p[k])
    for e in (p["tvf"], p["tva"]):
        assert all(0 <= x <= 100 for x in e["t"] + e["l"]), e
    return ("{%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %s, %s}" %
            (p["src"], p["idx"], p["coarse"], p["fine"], p["keyf"], p["pw"], p["pwm"], p["cut"], p["res"],
             p["fenv"], p["fkey"], p["fvel"], p["flfo"], p["lvl"], p["avel"], p["alfo"], p["penv"], p["vib"],
             c_env(p["tvf"]), c_env(p["tva"])))


def c_tone(t):
    pe = t["pe"]
    return ("{%d, {%d, %d, %d}, {%d, %d, %d, %d}, %d, %d, %d, %d,\n      {%s,\n       %s}}" %
            (t["st"], pe[1], pe[3], pe[5], pe[0], pe[2], pe[4], pe[6], *t["lfo1"], t["lfo2"],
             c_part(t["p"][0]), c_part(t["p"][1])))


# FM1-XA: the 64 digital patches, programs 1..64 (65..128: the analog parts, xa_patches.h)
LA_EMIT = 64


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    out = Path(sys.argv[1])
    n = LA_EMIT
    w = ["/* Generated by tools/gen_la_patches.py: do not edit. FM1-LA's patches (the first %d), all original. */" % n,
         "#pragma once", "", f"#define LA_NPATCH {n}", ""]
    w.append(f"static const char *const LA_FAMILY[{n // 8}] = {{" + ", ".join(f'"{f}"' for f in FAMILIES[:n // 8]) + "};")
    w.append(f"static const char *const LA_NAME[{n}] = {{")
    for i in range(0, n, 8):
        w.append("    " + ", ".join(f'"{p["name"]}"' for p in PATCHES[i:i + 8]) + ",")
    w.append("};")
    w.append(f"static const la_patch_t LA_PATCH[{n}] = {{")
    for i, p in enumerate(PATCHES[:n]):
        w.append(f"  /* {i} {p['name']} */")
        w.append("  {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d,\n     %s,\n     %s}," %
                 (p["mode"], p["split"], p["ushift"], p["lshift"], p["detune"], p["bal"], p["chorus"], p["reverb"],
                  p["level"], p["spread"], c_tone(p["up"]), c_tone(p["lo"])))
    w.append("};")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(w) + "\n")
    print(f"gen_la_patches: {n} of {len(PATCHES)} patches -> {out}")


if __name__ == "__main__":
    main()
