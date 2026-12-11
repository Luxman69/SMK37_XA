/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* FM1_INLINE: register helpers that must inline into their caller, so the
 * SFR access sequence (and its timing, in ISRs and IRQ-off sections) is the
 * one written at the call site; -Os would otherwise out-line a helper with
 * several callers. RAM-resident code (.ram_text) may only use these, never
 * a called helper (build.py checks .ram_text for calls). */
#pragma once

#define FM1_INLINE static inline __attribute__((always_inline))

/* Target board. XA347 is the SMK-37 Pro build of XA: BOARD_SMK37 is 1 by default (the FM-1 values stay
 * behind BOARD_SMK37=0, the code is FM1_XA's). Board layer after genkigenki/Felucca smk37 (b67312c). */
#ifndef BOARD_SMK37
#define BOARD_SMK37 1
#endif
/* the model name the build reports (its identity, its update loader's): the SMK-37 Pro (also the
 * Starrykey 37 Play); build.py sets another with MODEL=elite / mke */
#if BOARD_SMK37 && !defined(SMK_MODEL)
#define SMK_MODEL "SMK-37 Pro"
#endif
