/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1-GM UI: the panel and the screen. Part of the unity build (after gfx.c and settings.c); the
 * host simulator includes it too.
 *
 *   keys           play the selected track's sound (and record into it); on a drum track the keys
 *                  are the GM kit as on any keyboard, two octaves down: the kicks (35, 36) on B and C
 *   OCT- / OCT+    the keys' octave (both held 5 s: update mode)
 *   PLAY           play / stop (from the top)
 *   REC            arm real-time recording into the selected track (overdub, quantized); from stop,
 *                  PLAY then starts with a bar of count-in
 *   SEQ            step recording (stopped): each key / chord is a step at the cursor; ARP a rest,
 *                  LFO back a step (clearing it); SEQ again to leave
 *   ENV / LFO      mute / solo the selected track
 *   ARP            undo (again: redo) the last recording or edit; held 1 s: erase the selected track
 *   HOME EDIT FX SEL GLO   the pages: SONG, TRACK, MIX, SONGS, SETUP (EDIT, GLO again: their next
 *                  knob page; HOME again: BAR); on SONGS, SEL again loads the song highlighted, ARP
 *                  held twice deletes it, SEL held twice starts a new song (undo: ARP)
 *   BAR            one bar of the selected track, close up: KNOB 1 the bar, 2 the step, 3 the length
 *                  of the step's notes in steps (with keys held: of those notes only), 4 quantize (the
 *                  step's size). SEL held: MOVE mode (SEL again ends it), KNOB 3 moves the step's
 *                  notes (with keys held: those notes) up and down, KNOB 4 their start in the bar.
 *                  HOME held loops the bar (playback and recording stay in it). ENV
 *                  deletes the step's notes (with keys held: those notes only; held: deletes the bar,
 *                  every track), LFO copies the bar
 *                  (held: pastes it over this one), ARP held clears the bar; ARP undoes any of them.
 *                  SEQ step-records from the step.
 *   SAVE           saves the song to its slot (on SONGS: to the slot highlighted)
 *   SELECT         the track (on SONGS: the slot)   ALGORITHM the track's program   PRESETS pitch bend
 *   KNOB 1-4       the page's four values */

#if defined(BOARD_SMK37) && BOARD_SMK37
#define SMK_KNOBS 1                    /* XA347 on the SMK-37 Pro: its own controls (smk_input below) */
#else
#define SMK_KNOBS 0
#endif

#if SMK_KNOBS
#define UNDO_KEY "[<]"                 /* XA347 on the SMK-37: ARP's old jobs (undo, rest, erase) are on < */
#else
#define UNDO_KEY "[ARP]"
#endif

enum { V_SONG, V_TRACK, V_MIX, V_SONGS, V_SETUP, V_BAR, NVIEWS };
static const char *const VIEW_NAME[NVIEWS] = {"Song", "Track", "Mix", "Songs", "Setup", "Bar"};

/* the knobs: what each page's four do */
enum {
    K_NONE,
    K_TEMPO, K_BARS, K_QUANT, K_METRO,
    K_FAMILY, K_PROG, K_VOL, K_PAN, K_CHAN, K_REV, K_TRANSPOSE, K_KEYVEL,
    K_MIX0, K_MIX1, K_MIX2, K_MIX3,
    K_MIDIIN, K_MIDIOUT, K_CLOCK, K_COUNTIN, K_POLY, K_METROVOL, K_LEDS, K_THEME,
    K_SLOT, K_BAR, K_STEP, K_LEN, K_PITCH, K_START,
    K_SRES, K_SCUT, K_SLFO, K_SDRV,      /* XA347 (SMK-37 K5..K8, KNOB BANK): the selected track's sound */
    K_AMODE, K_AOCT, K_ARATE, K_AGATE,   /* XA347: the arpeggiator (SMK-37: > held) */
};
#define NKPAGES 2
static const uint8_t VIEW_KNOB[NVIEWS][NKPAGES][4] = {
    {{K_TEMPO, K_BARS, K_QUANT, K_METRO}, {K_TEMPO, K_BARS, K_QUANT, K_METRO}},
    {{K_FAMILY, K_PROG, K_VOL, K_PAN}, {K_CHAN, K_REV, K_TRANSPOSE, K_KEYVEL}},
    {{K_MIX0, K_MIX1, K_MIX2, K_MIX3}, {K_MIX0, K_MIX1, K_MIX2, K_MIX3}},
    {{K_SLOT, K_NONE, K_NONE, K_NONE}, {K_SLOT, K_NONE, K_NONE, K_NONE}},
    {{K_MIDIIN, K_MIDIOUT, K_CLOCK, K_COUNTIN}, {K_POLY, K_METROVOL, K_LEDS, K_THEME}},
    {{K_BAR, K_STEP, K_LEN, K_QUANT}, {K_BAR, K_STEP, K_LEN, K_QUANT}},
};
static const uint8_t MOVE_KNOB[4] = {K_BAR, K_STEP, K_PITCH, K_START};   /* BAR in MOVE mode */
/* XA347: the SMK-37's K5..K8 by default play the selected track's sound, its controllers (64 = the patch as it
 * is; xa_analog.h): resonance, cutoff, the LFO's rate, drive. KNOB BANK swaps them with the page's KNOB 1..4 */
static const uint8_t SND_KNOB[4] = {K_SRES, K_SCUT, K_SLFO, K_SDRV};
static const uint8_t SND_CC[4] = {71, 74, 76, 16};
static const uint8_t ARP_KNOB[4] = {K_AMODE, K_AOCT, K_ARATE, K_AGATE};
enum { ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_NMODES };
static const char *const ARP_MODE_NAME[ARP_NMODES] = {"UP", "DOWN", "UP-DN", "RANDOM"};
#define ARP_NRATES 6
static const uint8_t ARP_TICKS[ARP_NRATES] = {48, 24, 16, 12, 8, 6};   /* at SEQ_PPQN 48 */
static const char *const ARP_RATE_NAME[ARP_NRATES] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};

/* the screen's colours (Setup, COLOURS): one accent per meaning. LA (black and orange) is the default; the two
 * colour-blind ones take their accents from Okabe and Ito's palette (red-green: no red against
 * green, play is blue and record vermilion) and, for blue-yellow, from the red-cyan axis that
 * tritan vision keeps */
typedef struct {
    const char *name;
    uint16_t bg, panel, line, dim, text;
    uint16_t acc;                      /* values, the selected thing */
    uint16_t selc, sel_t;              /* the selected track; its fill */
    uint16_t play, rec, drum;
} theme_t;
static const theme_t THEME[NTHEMES] = {
    /* FM1-XA's themes, every one readable on the small screen: body text 12:1 or more against the background,
     * the dim text (hints, labels) and the accent at least 7:1 (WCAG AAA) against the background and the
     * panels. bg, panel, line, dim, text, acc, selc, sel_t, play, rec, drum */
    /* XA, the default: black, warm greys, the analog orange (the digital side is blue) */
    {"XA", RGB(6, 6, 6), RGB(30, 26, 23), RGB(80, 68, 58), RGB(184, 170, 156), RGB(246, 240, 230),
     RGB(255, 138, 40), RGB(255, 186, 110), RGB(78, 40, 12), RGB(110, 222, 146), RGB(255, 84, 72), RGB(250, 212, 82)},
    /* high contrast, dark: white and yellow on black, nothing grey that matters */
    {"HI-CON", RGB(0, 0, 0), RGB(24, 24, 24), RGB(160, 160, 160), RGB(220, 220, 220), RGB(255, 255, 255),
     RGB(255, 230, 0), RGB(0, 240, 255), RGB(0, 60, 80), RGB(0, 255, 90), RGB(255, 80, 80), RGB(255, 120, 255)},
    /* four coloured backgrounds (Luxman's): black text on orange, yellow, light blue and light green */
    {"ARANCIO", RGB(255, 186, 110), RGB(255, 206, 150), RGB(150, 80, 20), RGB(70, 36, 8), RGB(0, 0, 0),
     RGB(110, 20, 0), RGB(0, 60, 140), RGB(255, 232, 200), RGB(0, 80, 20), RGB(140, 0, 0), RGB(80, 20, 110)},
    {"GIALLO", RGB(255, 226, 90), RGB(255, 238, 150), RGB(140, 110, 0), RGB(70, 56, 0), RGB(0, 0, 0),
     RGB(130, 30, 0), RGB(0, 60, 160), RGB(255, 248, 210), RGB(0, 90, 30), RGB(160, 0, 0), RGB(90, 20, 120)},
    {"AZZURRO", RGB(150, 214, 255), RGB(186, 228, 255), RGB(30, 90, 150), RGB(10, 50, 90), RGB(0, 0, 0),
     RGB(120, 20, 0), RGB(110, 0, 90), RGB(225, 242, 255), RGB(0, 90, 30), RGB(160, 0, 0), RGB(80, 20, 130)},
    {"VERDE", RGB(160, 236, 160), RGB(196, 246, 196), RGB(30, 110, 40), RGB(14, 66, 20), RGB(0, 0, 0),
     RGB(120, 0, 120), RGB(0, 50, 150), RGB(230, 252, 230), RGB(0, 70, 20), RGB(160, 0, 0), RGB(90, 20, 120)},
    /* red-green colour blindness (protan / deutan): Okabe and Ito's blue and orange, no red against green */
    {"RED-GRN", RGB(10, 12, 18), RGB(30, 34, 44), RGB(90, 98, 116), RGB(176, 184, 200), RGB(240, 242, 248),
     RGB(240, 228, 66), RGB(86, 180, 233), RGB(20, 60, 92), RGB(86, 180, 233), RGB(230, 159, 0), RGB(204, 121, 167)},
    /* blue-yellow colour blindness (tritan): the red-cyan axis it keeps */
    {"BLU-YEL", RGB(10, 12, 18), RGB(30, 34, 44), RGB(90, 98, 116), RGB(176, 184, 200), RGB(240, 242, 248),
     RGB(255, 130, 130), RGB(0, 200, 220), RGB(0, 58, 68), RGB(240, 240, 240), RGB(255, 80, 96), RGB(255, 176, 208)},
    /* PRIDE (Luxman's, for his LGBT friends): the rainbow flag's six colours on black, one a job: red record,
     * orange accent, yellow the selection, green play, blue the selected track's fill, violet lines and drums */
    {"PRIDE", RGB(0, 0, 0), RGB(22, 18, 34), RGB(140, 80, 220), RGB(196, 186, 232), RGB(255, 255, 255),
     RGB(255, 150, 30), RGB(255, 236, 60), RGB(16, 52, 140), RGB(60, 220, 90), RGB(255, 60, 60), RGB(200, 120, 255)},
    /* ANTIFA (Luxman's): the red and black of the antifascist flag, white for the text */
    {"ANTIFA", RGB(0, 0, 0), RGB(48, 0, 0), RGB(150, 20, 20), RGB(255, 190, 190), RGB(255, 255, 255),
     RGB(255, 46, 46), RGB(255, 255, 255), RGB(110, 0, 0), RGB(255, 255, 255), RGB(255, 46, 46), RGB(255, 140, 140)},
};
static const theme_t *thm = &THEME[0];
#define K_BG (thm->bg)
#define K_PANEL (thm->panel)
#define K_LINE (thm->line)
#define K_DIM (thm->dim)
#define K_TEXT (thm->text)
#define K_ACC (thm->acc)
#define K_SELC (thm->selc)
#define K_SEL_T (thm->sel_t)
#define K_PLAYC (thm->play)
#define K_RECC (thm->rec)
#define K_DRUMC (thm->drum)

#define LONG_MS 1000u
#define KEY_BASE 53                    /* F3, the lowest key, at octave 0 */
#define DRUM_BASE (KEY_BASE - 24)      /* the lowest key on a drum track: F1, so B is Kick 2 (35), C Kick 1 */

static struct {
    uint8_t view, kpage[NVIEWS];
    uint8_t kbank;                     /* XA347: 0 K5..K8 the sound (SND_KNOB), 1 the page's KNOB 1..4 */
    uint8_t fbank;                     /* XA347: the faders: 0 the amp envelope, 1 the filter envelope */
    uint8_t snd[SEQ_NTRK][4];          /* XA347: each track's SND_KNOB values (64: the patch) */
    uint8_t arp_on, arp_latch;         /* XA347: the arpeggiator on, its latch */
    uint8_t arp_page, arp_pin;         /* XA347: K5..K8 on the arpeggiator (> held; tapped: pinned) */
    uint8_t arp_mode, arp_oct, arp_rate, arp_gate;   /* ARP_*, 1..3 octaves, ARP_TICKS index, gate % */
    uint32_t btn, keys, btn_used;
    uint32_t btn_t[NB];                /* when each button went down */
    uint32_t enc_t[NE];
    int8_t oct;
    uint8_t slot_cur;                  /* the SONGS page's cursor */
    uint8_t bar, loop, move;           /* the BAR page's bar (0..), its loop on, MOVE mode on */
    uint8_t mv_go;                     /* the next move goes on with the last one's notes (same keys) */
    uint32_t mv_keys;
    uint8_t key_note[NKEYS], key_trk[NKEYS];   /* what each key held plays (the track may change meanwhile) */
    uint8_t key_pick[NKEYS];                   /* the pitch it picks in the Bar view: its note, moved with it */
    uint8_t midi_trk[128];             /* MIDI in (TRACK mode): the track each held note went to, +1 */
    uint8_t last_drum;                 /* the drum played last (its name on the TRACK page) */
    uint32_t saved_changes;            /* seq_changes when the song was last loaded / saved */
    uint8_t set_dirty;
    uint32_t act_t;
    int32_t bend, bend_peak;                    /* LA50: PRESETS as a pitch bend (see bend_poll) */
    uint32_t bend_t, bend_sent_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;
    uint32_t touch_until;
    uint8_t confirm;                   /* a press waiting for its second: C_LOAD, C_SAVE */
    uint32_t confirm_until;
    uint8_t pend;                      /* a load / save waiting for the sequencer to stop: P_* */
    uint8_t pend_slot;
    uint32_t pend_t;
    uint32_t frame;
    uint32_t sig[3];
} ui;
enum { C_NONE, C_LOAD, C_SAVE, C_DEL, C_INIT };
enum { P_NONE, P_LOAD, P_SAVE, P_DEL };

static void say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1400u;
}
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_s(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0)
        *b++ = '-';
    do {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
    } while (u);
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void itoa2(uint32_t v, char *b)          /* two digits */
{
    b[0] = (char)('0' + v / 10u % 10u);
    b[1] = (char)('0' + v % 10u);
    b[2] = 0;
}
static char *cat(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}

static const seq_trk_t *sel_trk(void) { return &seq_song.trk[seq_sel]; }
static int is_drum(const seq_trk_t *t) { return t->chan == GM_DRUM_CH; }
static int song_dirty(void) { return seq_changes != ui.saved_changes; }

static void post(uint32_t op, uint32_t a, uint32_t b, uint32_t c, int32_t w)
{
    if (seq_post(op, a, b, c, w) != 0)
        say("BUSY", "TRY AGAIN");
}

/* the BAR page: its bar, and the step (the sequencer's step cursor, a quantize step long) */
static uint32_t step_ticks(void)
{
    uint32_t q = (uint32_t)seq_quant_ticks(seq_song.quant);
    return q < 6u ? 12u : q;                    /* as seq.c's step_len: quantize off, 1/16s */
}
static int bar_cur(void) { return ui.bar < seq_song.bars ? ui.bar : seq_song.bars - 1; }
static void bar_go(int bar, uint32_t step)      /* the bar and the step in it (0..): to the sequencer */
{
    ui.bar = (uint8_t)bar;
    post(SC_LOOP, ui.view == V_BAR && ui.loop, 0, 0, bar);
    post(SC_CURSOR, 0, 0, 0, (int32_t)((uint32_t)bar * SEQ_BAR + step * step_ticks()));
}

/* the notes LENGTH changes: the selected track's in the step at the cursor; with keys held, those
 * keys' notes only */
static int key_held_note(int note)
{
    uint32_t i;
    for (i = 0; i < NKEYS; i++)
        if ((ui.keys >> i & 1u) && ui.key_pick[i] == note && ui.key_trk[i] == seq_sel)
            return 1;
    return 0;
}
static int len_picked(const seq_ev_t *e)
{
    uint32_t t0 = seq_step_tick, st = step_ticks();
    return e->tick >= t0 && e->tick < t0 + st && (!ui.keys || key_held_note(e->note));
}
static int len_lo;                              /* len_get's lowest note picked */
static int len_get(void)                       /* the longest picked note, in steps; 0: none */
{
    uint32_t i, s = 0, st = step_ticks(), b0 = (uint32_t)bar_cur() * SEQ_BAR, n = 0;
    len_lo = 127;
    if (seq_step_tick < b0 || seq_step_tick >= b0 + SEQ_BAR)
        return 0;
    for (i = 0; i < (uint32_t)seq_sel; i++)
        s += seq_song.trk[i].nev;
    for (i = s; i < s + sel_trk()->nev && seq_song.ev[i].tick < seq_step_tick + st; i++) {   /* by tick */
        const seq_ev_t *e = &seq_song.ev[i];
        uint32_t k = (e->len + st / 8u + st / 2u) / st;   /* as seq.c's len_steps */
        if (!len_picked(e))
            continue;
        if ((k ? k : 1u) > n)
            n = k ? k : 1u;
        if (e->note < len_lo)
            len_lo = e->note;
    }
    return (int)n;
}
static int len_keys(void)                       /* keys held for the selected track */
{
    uint32_t i;
    for (i = 0; i < NKEYS; i++)
        if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel)
            return 1;
    return 0;
}
static void len_add(int d)
{
    uint32_t i;
    if (!ui.keys) {
        post(SC_STEP_LEN, seq_sel, 128, 0, d);
        return;
    }
    for (i = 0; i < NKEYS; i++)
        if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel)
            post(SC_STEP_LEN, seq_sel, ui.key_pick[i], 0, d);
}

static int moving(void) { return ui.move && ui.view == V_BAR; }
static const uint8_t *view_knobs(void)
{
    if (moving())
        return MOVE_KNOB;
    if (ui.arp_page)
        return ARP_KNOB;
    return ui.kbank == 0 && SMK_KNOBS ? SND_KNOB : VIEW_KNOB[ui.view][ui.kpage[ui.view]];
}
/* MOVE mode: KNOB 3 and 4 move the step's notes (with keys held, theirs): d semitones up (kind 0), d
 * steps later in the bar (1) */
static void move(int kind, int32_t d)
{
    uint32_t i, mask = 0, b;
    int base;
    if (!len_get()) {
        say("NO NOTES", "AT THIS STEP");
        return;
    }
    base = len_keys() ? len_lo : 0;             /* keys held: theirs, by bit from the lowest note picked */
    for (i = 0; i < NKEYS; i++)
        if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel && (b = (uint32_t)(ui.key_pick[i] - base)) < 32u)
            mask |= 1u << b;
    d = d < -12 ? -12 : d > 12 ? 12 : d;
    if (ui.mv_go && ui.keys == ui.mv_keys)      /* the same notes as the last move, wherever they passed */
        kind |= 2;
    while (!seq_step_can_move(seq_sel, base, mask, kind, d))   /* onto a note that stays: jump past it */
        if ((d += d < 0 ? -1 : 1) > 127 || d < -127) {
            say("CAN NOT MOVE", "THERE");
            return;
        }
    post(SC_STEP_MOVE, seq_sel | (uint32_t)kind << 4, (uint32_t)base, (uint32_t)(uint8_t)(int8_t)d, (int32_t)mask);
    ui.mv_go = 1;
    ui.mv_keys = ui.keys;
    kind &= 1;
    if (!kind)
        for (i = 0; i < NKEYS; i++)
            if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel)
                ui.key_pick[i] = (uint8_t)(ui.key_pick[i] + d);
}

/* -------------------------------------------------------------- knobs --- */
static int knob_get(int k)
{
    const seq_trk_t *t = sel_trk();
    switch (k) {
    case K_TEMPO: return seq_song.tempo;
    case K_BARS: return seq_song.bars;
    case K_QUANT: return seq_song.quant;
    case K_METRO: return set.metro;
    case K_FAMILY: return t->prog >> 3;
    case K_PROG: return t->prog;
    case K_VOL: return t->vol;
    case K_PAN: return t->pan - 64;
    case K_CHAN: return t->chan + 1;
    case K_REV: return t->rev;
    case K_TRANSPOSE: return t->transpose;
    case K_KEYVEL: return t->vel;
    case K_MIX0: case K_MIX1: case K_MIX2: case K_MIX3:
        return seq_song.trk[(seq_sel & ~3u) + (uint32_t)(k - K_MIX0)].vol;
    case K_MIDIIN: return set.midi_in;
    case K_MIDIOUT: return set.midi_out;
    case K_CLOCK: return set.clock_out;
    case K_COUNTIN: return set.countin;
    case K_POLY: return set.poly;
    case K_METROVOL: return set.metro_vol;
    case K_LEDS: return set.leds;
    case K_THEME: return set.theme;
    case K_SLOT: return ui.slot_cur + 1;
    case K_BAR: return bar_cur() + 1;
    case K_STEP: {
        uint32_t b0 = (uint32_t)bar_cur() * SEQ_BAR;
        return seq_step_tick >= b0 && seq_step_tick < b0 + SEQ_BAR ? (int)((seq_step_tick - b0) / step_ticks()) + 1 : 1;
    }
    case K_LEN: return len_get();
    case K_PITCH: return len_get() ? len_lo + 1 : 0;   /* the lowest note picked, + 1; 0: none */
    case K_START: return len_get() ? knob_get(K_STEP) : 0;
    case K_SRES: case K_SCUT: case K_SLFO: case K_SDRV: return ui.snd[seq_sel][k - K_SRES];
    case K_AMODE: return ui.arp_mode;
    case K_AOCT: return ui.arp_oct;
    case K_ARATE: return ui.arp_rate;
    case K_AGATE: return ui.arp_gate;
    default: return 0;
    }
}

static void knob_range(int k, int *lo, int *hi)
{
    static const struct {
        uint8_t k;
        int16_t lo, hi;
    } R[] = {
        {K_TEMPO, 30, 300}, {K_BARS, 1, SEQ_MAXBARS}, {K_QUANT, 0, SEQ_NQUANT - 1}, {K_METRO, 0, 2},
        {K_FAMILY, 0, 15}, {K_PROG, 0, 127}, {K_VOL, 0, 127}, {K_PAN, -64, 63}, {K_CHAN, 1, 16},
        {K_REV, 0, 127}, {K_TRANSPOSE, -24, 24}, {K_KEYVEL, 1, 127}, {K_MIX0, 0, 127}, {K_MIX1, 0, 127},
        {K_MIX2, 0, 127}, {K_MIX3, 0, 127}, {K_MIDIIN, 0, 1}, {K_MIDIOUT, 0, 1}, {K_CLOCK, 0, 1},
        {K_COUNTIN, 0, 1}, {K_POLY, 8, GM_NVOICE}, {K_METROVOL, 0, 10}, {K_LEDS, 0, 1}, {K_THEME, 0, NTHEMES - 1},
        {K_SLOT, 1, SEQ_NSONGS}, {K_SRES, 0, 127}, {K_SCUT, 0, 127}, {K_SLFO, 0, 127}, {K_SDRV, 0, 127},
        {K_AMODE, 0, ARP_NMODES - 1}, {K_AOCT, 1, 3}, {K_ARATE, 0, ARP_NRATES - 1}, {K_AGATE, 10, 100},
    };
    uint32_t i;
    *lo = *hi = 0;
    if (k == K_PITCH) {
        *hi = 128;
        return;
    }
    if (k == K_BAR || k == K_STEP || k == K_LEN || k == K_START) {
        *lo = k != K_START;
        *hi = k == K_BAR ? seq_song.bars : (int)((k == K_LEN ? seq_song_ticks() : SEQ_BAR) / step_ticks());
        return;
    }
    for (i = 0; i < sizeof R / sizeof R[0]; i++)
        if (R[i].k == k) {
            *lo = R[i].lo;
            *hi = R[i].hi;
        }
}

static const char *knob_name(int k)
{
    static char mix[8];
    switch (k) {
    case K_TEMPO: return "TEMPO";
    case K_BARS: return "BARS";
    case K_QUANT: return "QUANT";
    case K_METRO: return "CLICK";
    case K_FAMILY: return "FAMILY";
    case K_PROG: return "PROGRAM";
    case K_VOL: return "VOLUME";
    case K_PAN: return "PAN";
    case K_CHAN: return "CHANNEL";
    case K_REV: return "REVERB";
    case K_TRANSPOSE: return "TRANSP";
    case K_KEYVEL: return "VELOCITY";
    case K_MIX0: case K_MIX1: case K_MIX2: case K_MIX3:
        mix[0] = 'T';
        mix[1] = 'R';
        mix[2] = ' ';
        itoa_s((int32_t)(seq_sel & ~3u) + (k - K_MIX0) + 1, mix + 3);
        return mix;
    case K_MIDIIN: return "MIDI IN";
    case K_MIDIOUT: return "MIDI OUT";
    case K_CLOCK: return "CLOCK";
    case K_COUNTIN: return "COUNT-IN";
    case K_POLY: return "VOICES";
    case K_METROVOL: return "CLK VOL";
    case K_LEDS: return "LIGHTS";
    case K_THEME: return "COLOURS";
    case K_SLOT: return "SLOT";
    case K_BAR: return "BAR";
    case K_STEP: return "STEP";
    case K_PITCH: return "PITCH";
    case K_START: return "START";
    case K_LEN: return "LENGTH";
    case K_SRES: return "RESO";
    case K_SCUT: return "CUTOFF";
    case K_SLFO: return "LFO";
    case K_SDRV: return "DRIVE";
    case K_AMODE: return "ARP";
    case K_AOCT: return "OCTAVES";
    case K_ARATE: return "RATE";
    case K_AGATE: return "GATE";
    default: return "";
    }
}

static void knob_text(int k, int v, char *b)    /* knob k's value v as it shows */
{
    static const char *const OFFON[2] = {"OFF", "ON"};
    switch (k) {
    case K_QUANT: cat(b, seq_quant_name(v)); return;
    case K_METRO: cat(b, v == 0 ? "OFF" : v == 1 ? "REC" : "ON"); return;
    case K_FAMILY:
    case K_PROG:
        if (is_drum(sel_trk())) {
            cat(b, k == K_FAMILY ? "Drums" : "Kit");
            return;
        }
        if (k == K_PROG) {
            itoa_s(v + 1, b);
            return;
        }
        cat(b, gm_family_name(v * 8));
        return;
    case K_PAN:
        if (v == 0)
            cat(b, "C");
        else {
            b[0] = v < 0 ? 'L' : 'R';
            itoa_s(v < 0 ? -v : v, b + 1);
        }
        return;
    case K_TRANSPOSE:
        if (v > 0) {
            b[0] = '+';
            itoa_s(v, b + 1);
        } else {
            itoa_s(v, b);
        }
        return;
    case K_MIDIIN: cat(b, v ? "MULTI" : "TRACK"); return;
    case K_MIDIOUT: case K_CLOCK: case K_LEDS: cat(b, OFFON[v & 1]); return;
    case K_PITCH:
        if (v) {                                /* the note v - 1, by name */
            static const char NN[] = "C C#D D#E F F#G G#A A#B ";
            v--;
            b[0] = NN[v % 12 * 2];
            b[1] = NN[v % 12 * 2 + 1];
            itoa_s(v / 12 - 1, b + (b[1] != ' ' ? 2 : 1));
        } else {
            cat(b, "-");
        }
        return;
    case K_LEN: case K_START:
        if (v)
            itoa_s(v, b);
        else
            cat(b, "-");
        return;
    case K_COUNTIN: cat(b, v ? "1 BAR" : "OFF"); return;
    case K_THEME: cat(b, THEME[v % NTHEMES].name); return;
    case K_AMODE: cat(b, ARP_MODE_NAME[v % ARP_NMODES]); return;
    case K_ARATE: cat(b, ARP_RATE_NAME[v % ARP_NRATES]); return;
    case K_AGATE: itoa_s(v, b); cat(b + str_len(b), "%"); return;
    case K_SRES: case K_SCUT: case K_SLFO: case K_SDRV:   /* around the patch: 64 is the patch as it is */
        if (v == 64) {
            cat(b, "PATCH");
        } else {
            b[0] = v > 64 ? '+' : '-';
            itoa_s(v > 64 ? v - 64 : 64 - v, b + 1);
        }
        return;
    default: itoa_s(v, b); return;
    }
}

static void knob_set(int k, int v)
{
    int lo, hi;
    knob_range(k, &lo, &hi);
    if (v < lo)
        v = lo;
    if (v > hi)
        v = hi;
    if (v == knob_get(k))
        return;
    switch (k) {
    case K_TEMPO: post(SC_SONG, SP_TEMPO, 0, 0, v); break;
    case K_BARS: post(SC_SONG, SP_BARS, 0, 0, v); break;
    case K_QUANT: post(SC_SONG, SP_QUANT, 0, 0, v); break;
    case K_FAMILY:
        if (!is_drum(sel_trk()))
            post(SC_TRK, seq_sel, TP_PROG, 0, v * 8);
        break;
    case K_PROG:
        if (!is_drum(sel_trk()))
            post(SC_TRK, seq_sel, TP_PROG, 0, v);
        break;
    case K_VOL: post(SC_TRK, seq_sel, TP_VOL, 0, v); break;
    case K_PAN: post(SC_TRK, seq_sel, TP_PAN, 0, v + 64); break;
    case K_CHAN: post(SC_TRK, seq_sel, TP_CHAN, 0, v - 1); break;
    case K_REV: post(SC_TRK, seq_sel, TP_REV, 0, v); break;
    case K_TRANSPOSE: post(SC_TRK, seq_sel, TP_TRANSPOSE, 0, v); break;
    case K_KEYVEL: post(SC_TRK, seq_sel, TP_VEL, 0, v); break;
    case K_MIX0: case K_MIX1: case K_MIX2: case K_MIX3:
        post(SC_TRK, (seq_sel & ~3u) + (uint32_t)(k - K_MIX0), TP_VOL, 0, v);
        break;
    case K_SLOT: ui.slot_cur = (uint8_t)(v - 1); break;
    case K_AMODE: ui.arp_mode = (uint8_t)v; break;
    case K_AOCT: ui.arp_oct = (uint8_t)v; break;
    case K_ARATE: ui.arp_rate = (uint8_t)v; break;
    case K_AGATE: ui.arp_gate = (uint8_t)v; break;
    case K_SRES: case K_SCUT: case K_SLFO: case K_SDRV:
        ui.snd[seq_sel][k - K_SRES] = (uint8_t)v;
        post(SC_MIDI, 0xB0u | (sel_trk()->chan & 15u), SND_CC[k - K_SRES], (uint32_t)v, 0);
        break;
    case K_BAR: bar_go(v - 1, 0); ui.mv_go = 0; break;
    case K_STEP:
        post(SC_CURSOR, 0, 0, 0, (int32_t)((uint32_t)bar_cur() * SEQ_BAR + (uint32_t)(v - 1) * step_ticks()));
        ui.mv_go = 0;
        break;
    case K_LEN: {
        int n = knob_get(K_LEN);
        if (!n)
            say("NO NOTES", "AT THIS STEP");
        else
            len_add(v - n);
        break;
    }
    default: {   /* the settings */
        uint8_t *p = k == K_METRO ? &set.metro : k == K_MIDIIN ? &set.midi_in : k == K_MIDIOUT ? &set.midi_out :
                     k == K_CLOCK ? &set.clock_out : k == K_COUNTIN ? &set.countin : k == K_POLY ? &set.poly :
                     k == K_METROVOL ? &set.metro_vol : k == K_LEDS ? &set.leds : k == K_THEME ? &set.theme : 0;
        if (!p)
            return;
        *p = (uint8_t)v;
        if (k == K_THEME) {             /* every part redraws in the new colours */
            thm = &THEME[set.theme];
            ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
        }
        if (k == K_MIDIOUT && !v)
            post(SC_PANIC, 0, 0, 0, 0);
        settings_apply();
        ui.set_dirty = 1;
        break;
    }
    }
}

/* knob acceleration by speed: a slow turn is one step a detent, a quick one up to 6 */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (range <= 24 || !a || accel_off)
        return s;
    if (a > 1)
        dt /= a;
    m = dt < 15u ? 6u : dt < 30u ? 4u : dt < 60u ? 2u : 1u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE)
        return;
    if (k == K_PITCH || k == K_START) {
        move(k == K_START, e);
        return;
    }
    knob_range(k, &lo, &hi);
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- notes --- */
static int key_to_note(int key)
{
    const seq_trk_t *t = sel_trk();
    int n = (is_drum(t) ? DRUM_BASE : KEY_BASE) + key + 12 * ui.oct;
    return n < 0 ? 0 : n > 127 ? 127 : n;
}

static void drum_played(int n)                  /* the drum's name on the TRACK page: the one it plays (transposed) */
{
    n += sel_trk()->transpose;
    ui.last_drum = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
}

/* LA50: the PRESETS encoder bends the selected track's pitch. Each click right raises it an eighth
 * of the bend range (two semitones unless a song's MIDI said otherwise), each click left lowers it;
 * let go of it and the bend holds half a second, then glides back to the note in 0.6 s, as a lever
 * springs back (slowly). The tempo stays
 * on the SONG view's first knob. */
#define BEND_STEP 1024
#define BEND_HOLD_MS 500u
#define BEND_BACK_MS 600u
static void bend_send(int32_t v, uint32_t now)
{
    uint32_t w = (uint32_t)(v + 8192);
    if (w > 16383u)
        w = 16383u;
    post(SC_MIDI, 0xE0u | (sel_trk()->chan & 15u), w & 127u, w >> 7, 0);
    ui.bend_sent_t = now;
}

static void bend_poll(int32_t e, uint32_t now)
{
    if (e) {
        int32_t v = (ui.bend ? ui.bend : 0) + e * BEND_STEP;
        ui.bend = v > 8191 ? 8191 : v < -8192 ? -8192 : v;
        ui.bend_peak = ui.bend;
        ui.bend_t = now;
        bend_send(ui.bend, now);
        ui.act_t = now;
        return;
    }
    if (ui.bend && now - ui.bend_t > BEND_HOLD_MS && now - ui.bend_sent_t >= 10u) {
        uint32_t dt = now - ui.bend_t - BEND_HOLD_MS;
        int32_t v = dt >= BEND_BACK_MS ? 0 : ui.bend_peak - ui.bend_peak * (int32_t)dt / (int32_t)BEND_BACK_MS;
        if (v != ui.bend) {
            ui.bend = v;
            bend_send(v, now);
        }
    }
}

/* ------------------------------------------------------- arpeggiator --- */
/* XA347: the notes held (or latched) play one after the other on the selected track, up, down, up and down or at
 * random over 1..3 octaves, a step every ARP_TICKS[rate] ticks of the song's tempo (while the song plays: on its
 * ticks; stopped: on the clock), each held gate % of its step. Its notes go through SC_NOTE_ON / OFF as the keys'
 * do, so recording takes them in. The latch keeps the last chord going after the hands leave the keys; a new
 * chord replaces it. */
#define ARP_MAX 16
static struct {
    uint8_t held[ARP_MAX], nheld;               /* the keys down now */
    uint8_t set[ARP_MAX], nset, vel;            /* what it plays (the latch keeps it) */
    int16_t pos;                                /* its place in the pattern */
    int8_t dir;
    uint8_t note, trk, sounding;
    uint32_t off_at, next_at, last_step, rnd;
} arp;

static void arp_note_off(void)
{
    if (arp.sounding)
        post(SC_NOTE_OFF, arp.trk, arp.note, 0, 0);
    arp.sounding = 0;
}

static void arp_stop(void)
{
    arp_note_off();
    arp.nheld = arp.nset = 0;
}

static void arp_ins(uint8_t *a, uint8_t *n, uint8_t v)  /* sorted, no doubles */
{
    uint32_t i, j;
    for (i = 0; i < *n; i++)
        if (a[i] >= v)
            break;
    if ((i < *n && a[i] == v) || *n >= ARP_MAX)
        return;
    for (j = *n; j > i; j--)
        a[j] = a[j - 1];
    a[i] = v;
    (*n)++;
}
static void arp_rem(uint8_t *a, uint8_t *n, uint8_t v)
{
    uint32_t i, j;
    for (i = 0; i < *n; i++)
        if (a[i] == v) {
            for (j = i; j + 1u < *n; j++)
                a[j] = a[j + 1u];
            (*n)--;
            return;
        }
}

static void arp_add(int n, uint32_t vel)
{
    if (ui.arp_latch && !arp.nheld)             /* a new chord replaces the latched one */
        arp.nset = 0;
    if (!arp.nset) {                            /* from silence: start at once */
        arp.pos = -1;
        arp.dir = 1;
        arp.next_at = plat_ms();
        arp.last_step = 0xFFFFFFFFu;
    }
    arp_ins(arp.held, &arp.nheld, (uint8_t)n);
    arp_ins(arp.set, &arp.nset, (uint8_t)n);
    arp.vel = (uint8_t)vel;
}

static void arp_del(int n)
{
    arp_rem(arp.held, &arp.nheld, (uint8_t)n);
    if (!ui.arp_latch)
        arp_rem(arp.set, &arp.nset, (uint8_t)n);
}

static uint32_t arp_step_ms(void)               /* one step at the song's tempo */
{
    uint32_t bpm = seq_song.tempo ? seq_song.tempo : 120u;
    return 60000u * ARP_TICKS[ui.arp_rate % ARP_NRATES] / (SEQ_PPQN * bpm);
}

static int arp_next(void)                       /* the next note of the pattern, -1 none */
{
    int len = arp.nset * (ui.arp_oct ? ui.arp_oct : 1), i, n;
    if (!arp.nset)
        return -1;
    switch (ui.arp_mode) {
    case ARP_DOWN:
        arp.pos = (int16_t)(arp.pos <= 0 || arp.pos > len ? len - 1 : arp.pos - 1);
        break;
    case ARP_UPDOWN:
        if (len == 1) {
            arp.pos = 0;
            break;
        }
        if (arp.pos < 0 || arp.pos >= len)
            arp.pos = 0, arp.dir = 1;
        else {
            if (arp.pos + arp.dir >= len || arp.pos + arp.dir < 0)
                arp.dir = (int8_t)-arp.dir;
            arp.pos = (int16_t)(arp.pos + arp.dir);
        }
        break;
    case ARP_RANDOM:
        arp.rnd = arp.rnd * 1664525u + 1013904223u;
        arp.pos = (int16_t)((arp.rnd >> 16) % (uint32_t)len);
        break;
    default:                                    /* ARP_UP */
        arp.pos = (int16_t)(arp.pos < 0 || arp.pos + 1 >= len ? 0 : arp.pos + 1);
        break;
    }
    i = arp.pos % arp.nset;
    n = arp.set[i] + 12 * (arp.pos / arp.nset);
    return n > 127 ? 127 : n;
}

static void arp_poll(uint32_t now)
{
    uint32_t step_ms, due = 0;
    if (arp.sounding && (int32_t)(now - arp.off_at) >= 0)
        arp_note_off();
    if (!ui.arp_on || !arp.nset)
        return;
    step_ms = arp_step_ms();
    if (seq_playing && !seq_counting) {         /* on the song's ticks */
        uint32_t st = seq_tick / ARP_TICKS[ui.arp_rate % ARP_NRATES];
        if (st != arp.last_step) {
            due = 1;
            arp.last_step = st;
        }
    } else if ((int32_t)(now - arp.next_at) >= 0) {   /* on the clock */
        due = 1;
        arp.next_at = now - arp.next_at > step_ms ? now + step_ms : arp.next_at + step_ms;
        arp.last_step = 0;
    }
    if (due) {
        int n = arp_next();
        arp_note_off();
        if (n < 0)
            return;
        arp.note = (uint8_t)n;
        arp.trk = seq_sel;
        arp.sounding = 1;
        arp.off_at = now + (step_ms * (ui.arp_gate ? ui.arp_gate : 50u) / 100u > 4u ?
                            step_ms * (ui.arp_gate ? ui.arp_gate : 50u) / 100u : 4u);
        if (is_drum(sel_trk()))
            drum_played(n);
        post(SC_NOTE_ON, seq_sel, (uint32_t)n, arp.vel ? arp.vel : sel_trk()->vel, 0);
    }
}

static void keys_release(void);
static void arp_set(int on, int latch)          /* the arpeggiator on / off, its latch */
{
    keys_release();                             /* the keys held go to the new owner at the next look */
    if (!on || !latch)
        arp_stop();
    ui.arp_on = (uint8_t)(on != 0);
    ui.arp_latch = (uint8_t)(on && latch);
}

static void key_down(int key)
{
    int n = key_to_note(key);
    uint32_t vel = sel_trk()->vel;
#if SMK_KNOBS
    if (plat_key_vel(key) > 0)                  /* XA347: the SMK-37's keys play as hard as they are struck */
        vel = (uint32_t)plat_key_vel(key);
#endif
    ui.key_note[key] = ui.key_pick[key] = (uint8_t)n;
    ui.key_trk[key] = seq_sel;
    if (ui.arp_on) {                            /* XA347: the arpeggiator plays it */
        arp_add(n, vel);
        return;
    }
    if (is_drum(sel_trk()))
        drum_played(n);
    post(SC_NOTE_ON, seq_sel, (uint32_t)n, vel, 0);
}

static void key_up(int key)
{
    if (ui.arp_on) {
        arp_del(ui.key_note[key]);
        return;
    }
    post(SC_NOTE_OFF, ui.key_trk[key], ui.key_note[key], 0, 0);
}

#if SMK_KNOBS
/* XA347: the SMK-37's 10 outer keys (C3..E3, G#5..C6) extend the range: keybed index k, F3 at 5 */
static uint8_t ext_note[SMK_NOUTER], ext_trk[SMK_NOUTER], ext_on[SMK_NOUTER];
static void ext_key(int k, uint32_t vel)
{
    if (k < 0 || k >= SMK_NOUTER)
        return;
    if (!vel) {
        if (ext_on[k] == 2)
            arp_del(ext_note[k]);
        else if (ext_on[k])
            post(SC_NOTE_OFF, ext_trk[k], ext_note[k], 0, 0);
        ext_on[k] = 0;
        return;
    }
    {
        int n = key_to_note(k - 5);             /* (the keys below F3: negative indexes, the same rule) */
        ext_note[k] = (uint8_t)n;
        ext_trk[k] = seq_sel;
        ext_on[k] = 1;
        if (ui.arp_on) {                        /* XA347: the arpeggiator plays it */
            ext_on[k] = 2;
            arp_add(n, vel);
            return;
        }
        if (is_drum(sel_trk()))
            drum_played(n);
        post(SC_NOTE_ON, seq_sel, (uint32_t)n, vel, 0);
    }
}
#endif

static void keys_release(void)                  /* before the track or the octave changes under held keys */
{
    uint32_t i;
    for (i = 0; i < NKEYS; i++)
        if (ui.keys >> i & 1u)
            key_up((int)i);
    ui.keys = 0;
#if SMK_KNOBS
    for (i = 0; i < SMK_NOUTER; i++)
        ext_key((int)i, 0);
#endif
}

/* MIDI in (USB and the TRS jack). TRACK: every channel plays the selected track; MULTI: the engine
 * as a 16-channel GM module, notes on the selected track's channel record, and a program change is the
 * program of the tracks on its channel (seq.c). Start / stop: PLAY. */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu, ty = st & 0xF0u;
        if (st == 0xFAu) {
            post(SC_PLAY, 0, 0, 0, 0);
            continue;
        }
        if (st == 0xFCu) {
            post(SC_STOP, 0, 0, 0, 0);
            continue;
        }
        if (st < 0x80u || st >= 0xF0u)
            continue;
        ui.act_t = plat_ms();
        if (set.midi_in) {
            post(SC_MIDI, st, d1, d2, 0);
            continue;
        }
        if (ty == 0x90u && d2) {
            ui.midi_trk[d1] = (uint8_t)(seq_sel + 1u);
            if (is_drum(sel_trk()))
                drum_played((int)d1);
            post(SC_NOTE_ON, seq_sel, d1, sel_trk()->vel, 0);   /* as the keys: the track's velocity */
        } else if (ty == 0x80u || ty == 0x90u) {
            if (ui.midi_trk[d1])
                post(SC_NOTE_OFF, ui.midi_trk[d1] - 1u, d1, 0, 0);
            ui.midi_trk[d1] = 0;
        } else if (ty != 0xC0u) {                   /* controllers, bend, pressure: the track's channel */
            post(SC_MIDI, ty | sel_trk()->chan, d1, d2, 0);
        }
    }
}

/* ----------------------------------------------------------- buttons --- */
static void set_view(int v)
{
    if (ui.view == v && (v == V_TRACK || v == V_SETUP))
        ui.kpage[v] ^= 1u;                      /* the page's other knobs */
    if (v == V_SONGS && ui.view != V_SONGS)
        ui.slot_cur = set.song;
    if (v == V_SONG && ui.view == V_SONG)       /* HOME again: the bar */
        v = V_BAR;
    else if (v == V_SONG && ui.view == V_BAR)
        v = V_SONG;
    if (v == V_BAR && ui.view != V_BAR) {       /* at the bar playing, or the step cursor's */
        uint32_t t = seq_playing ? seq_tick : seq_step_tick;
        ui.view = V_BAR;
        bar_go((int)(t / SEQ_BAR < seq_song.bars ? t / SEQ_BAR : 0u), t % SEQ_BAR / step_ticks());
    } else if (v != V_BAR && ui.view == V_BAR) {
        post(SC_LOOP, 0, 0, 0, 0);              /* the loop is the bar page's, and MOVE mode */
        ui.move = 0;
    }
    ui.view = (uint8_t)v;
    ui.confirm = C_NONE;
}

static void select_track(int t)
{
    if (t < 0)
        t = 0;
    if (t > SEQ_NTRK - 1)
        t = SEQ_NTRK - 1;
    if (t == seq_sel)
        return;
    keys_release();
    post(SC_SELECT, (uint32_t)t, 0, 0, 0);
    seq_sel = (uint8_t)t;                       /* for the screen at once; the render sets it too */
}

static void request(int what, int slot)         /* a load or save: once the sequencer has stopped */
{
    if (seq_step)
        post(SC_STEP, 0, 0, 0, 0);
    if (seq_rec)
        post(SC_REC, 0, 0, 0, 0);
    post(SC_STOP, 0, 0, 0, 0);
    keys_release();
    ui.pend = (uint8_t)what;
    ui.pend_slot = (uint8_t)slot;
    ui.pend_t = plat_ms();
}

static void pending(void)
{
    char t[8];
    int rc;
    if (!ui.pend || seq_playing || !seq_idle()) {
        if (ui.pend && plat_ms() - ui.pend_t > 3000u) {
            ui.pend = P_NONE;
            say("BUSY", "NOT DONE");
        }
        return;
    }
    seq_lock = 1;
    t[0] = 0;
    itoa2(ui.pend_slot + 1u, t);
    if (ui.pend == P_SAVE) {
        rc = song_save_slot(ui.pend_slot);
        seq_lock = 0;
        if (rc == 0) {
            set.song = ui.pend_slot;
            ui.set_dirty = 1;
            ui.saved_changes = seq_changes;
            say("SAVED", t);
        } else {
            say(rc == -10 ? "NO ROOM" : "SAVE FAILED", t);
        }
    } else if (ui.pend == P_DEL) {
        rc = song_delete_slot(ui.pend_slot);
        seq_lock = 0;
        if (ui.pend_slot == set.song)          /* the song stays here, now not saved anywhere */
            ui.saved_changes = seq_changes - 1u;
        say(rc == 0 ? "DELETED" : "DELETE FAILED", t);
    } else {
        rc = song_load_slot(ui.pend_slot);
        seq_lock = 0;
        seq_changes++;
        ui.saved_changes = seq_changes;
        set.song = ui.pend_slot;
        ui.set_dirty = 1;
        post(SC_GMRESET, 0, 0, 0, 0);
        post(SC_SELECT, 0, 0, 0, 0);
        seq_sel = 0;
        say(rc == 0 ? "LOADED" : rc > 0 ? "NEW SONG" : "UNREADABLE: NEW", t);
    }
    ui.pend = P_NONE;
}

/* songs over USB (link.c, the web song editor) */
int ui_song_dirty(void) { return song_dirty(); }

void ui_stop(void)                              /* before a song comes in */
{
    request(P_NONE, 0);
}

void ui_song_replaced(int slot)                 /* the song in memory came over USB; slot >= 0: saved there */
{
    char t[12];
    if (slot >= 0) {
        set.song = (uint8_t)slot;
        ui.set_dirty = 1;
        ui.saved_changes = seq_changes;
        itoa2((uint32_t)slot + 1u, cat(t, "SAVED "));
    }
    post(SC_GMRESET, 0, 0, 0, 0);
    post(SC_SELECT, 0, 0, 0, 0);
    seq_sel = 0;
    say("SONG FROM USB", slot >= 0 ? t : "NOT SAVED");
}

void ui_song_deleted(int slot)
{
    if (slot == set.song)                       /* the song stays here, now not saved anywhere */
        ui.saved_changes = seq_changes - 1u;
}

static void button(int b, int held_long)
{
    switch (b) {
    case B_HOME:
        if (held_long) {                        /* the bar view's loop */
            char t[8] = "BAR ";
            ui.loop ^= 1u;
            post(SC_LOOP, ui.loop, 0, 0, bar_cur());
            itoa_s(bar_cur() + 1, t + 4);
            say(ui.loop ? "LOOP ON" : "LOOP OFF", t);
        } else {
            set_view(V_SONG);
        }
        break;
    case B_EDIT: set_view(V_TRACK); break;
    case B_FX: set_view(V_MIX); break;
    case B_GLO: set_view(V_SETUP); break;
    case B_SEL:
        if (ui.view == V_BAR && (held_long || ui.move)) {   /* held: MOVE mode; then a press ends it */
            ui.move ^= 1u;
            ui.mv_go = 0;
            say(ui.move ? "MOVE ON" : "MOVE OFF", ui.move ? "[SEL] DONE" : "");
        } else if (ui.view == V_SONGS && held_long) {     /* a new song: held twice */
            if (ui.confirm != C_INIT) {
                ui.confirm = C_INIT;
                ui.confirm_until = plat_ms() + 4000u;
                say("NEW SONG?", "HOLD [SEL] AGAIN");
            } else {
                ui.confirm = C_NONE;
                keys_release();
                post(SC_INIT, 0, 0, 0, 0);
                post(SC_GMRESET, 0, 0, 0, 0);
                post(SC_SELECT, 0, 0, 0, 0);
                seq_sel = 0;
                say("NEW SONG", UNDO_KEY " UNDO");
            }
        } else if (ui.view != V_SONGS) {
            set_view(V_SONGS);
        } else if (song_dirty() && ui.confirm != C_LOAD) {
            ui.confirm = C_LOAD;
            ui.confirm_until = plat_ms() + 4000u;
            say("NOT SAVED", "[SEL] LOAD ANYWAY");
        } else {
            ui.confirm = C_NONE;
            request(P_LOAD, ui.slot_cur);
        }
        break;
    case B_SAVE: {
        int slot = ui.view == V_SONGS ? ui.slot_cur : set.song;
        if (slot != set.song && slot_info[slot].used && ui.confirm != C_SAVE) {
            ui.confirm = C_SAVE;
            ui.confirm_until = plat_ms() + 4000u;
            say("SLOT IN USE", "[SAVE] OVERWRITE");
        } else {
            ui.confirm = C_NONE;
            request(P_SAVE, slot);
        }
        break;
    }
    case B_PLAY:
        if (seq_playing)
            post(SC_STOP, 0, 0, 0, 0);
        else
            post(SC_PLAY, 0, 0, 0, 0);
        break;
    case B_REC:
        if (seq_step)
            break;
        post(SC_REC, !seq_rec, 0, 0, 0);
        break;
    case B_SEQ:
        if (seq_playing && !seq_step) {
            say("STEP RECORDING", "STOP FIRST");
            break;
        }
        if (!seq_step && seq_rec)
            post(SC_REC, 0, 0, 0, 0);
        post(SC_STEP, !seq_step, 0, 0, 0);
        break;
    case B_ENV:
        if (ui.view == V_BAR && held_long && !seq_step) {
            char t[8] = "BAR ";
            itoa_s(bar_cur() + 1, t + 4);
            post(SC_BAR_DELETE, 0, 0, 0, bar_cur());
            say("BAR DELETED", t);
        } else if (ui.view == V_BAR && !seq_step && len_keys()) {   /* keys held: only their notes */
            uint32_t i, n = 0;
            for (i = 0; i < NKEYS; i++)
                if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel)
                    post(SC_STEP_DELETE, seq_sel, ui.key_pick[i], n++ ? 2u : 1u, 0);
            say(n > 1 ? "NOTES DELETED" : "NOTE DELETED", "");
        } else if (ui.view == V_BAR || seq_step) {
            post(SC_STEP_DELETE, seq_sel, 0, 0, 0);
            say("STEP DELETED", "");
        } else {
            post(SC_TRK, seq_sel, TP_MUTE, 0, !sel_trk()->mute);
        }
        break;
    case B_LFO:
        if (seq_step)
            post(SC_STEP_BACK, 0, 0, 0, 0);
        else if (ui.view == V_BAR && held_long) {
            post(SC_BAR_PASTE, seq_sel, 0, 0, bar_cur());
            say("PASTED", "");
        } else if (ui.view == V_BAR) {
            post(SC_BAR_COPY, seq_sel, 0, 0, bar_cur());
            say("BAR COPIED", "");
        } else
            post(SC_TRK, seq_sel, TP_SOLO, 0, !sel_trk()->solo);
        break;
    case B_ARP:
        if (seq_step) {
            post(SC_STEP_REST, 0, 0, 0, 0);
        } else if (held_long && ui.view == V_SONGS) {
            char t[4];
            itoa2(ui.slot_cur + 1u, t);
            if (!slot_info[ui.slot_cur].used) {
                say("EMPTY SLOT", t);
            } else if (ui.confirm != C_DEL) {
                ui.confirm = C_DEL;
                ui.confirm_until = plat_ms() + 4000u;
                say("DELETE SONG?", "HOLD " UNDO_KEY " AGAIN");
            } else {
                ui.confirm = C_NONE;
                request(P_DEL, ui.slot_cur);
            }
        } else if (held_long && ui.view == V_BAR) {
            post(SC_BAR_CLEAR, seq_sel, 0, 0, bar_cur());
            say("BAR CLEARED", "");
        } else if (held_long) {
            char t[10] = "TRACK ";              /* "TRACK 16" and its 0 */
            itoa_s(seq_sel + 1, t + 6);
            post(SC_ERASE, seq_sel, 0, 0, 0);
            say("ERASED", t);
        } else if (seq_undo_ok) {
            post(SC_UNDO, 0, 0, 0, 0);
            say("UNDO", "");
        } else {
            say("NOTHING TO UNDO", "");
        }
        break;
    case B_OCTDN:
    case B_OCTUP: {
        int o = ui.oct + (b == B_OCTUP ? 1 : -1);
        char t[4];
        if (o < -3 || o > 3)
            break;
        keys_release();
        ui.oct = (int8_t)o;
        if (o > 0) {
            t[0] = '+';
            itoa_s(o, t + 1);
        } else {
            itoa_s(o, t);
        }
        say("OCTAVE", t);
        break;
    }
    default:
        break;
    }
}

static int has_long(int b)                      /* a button with a held action here */
{
    return b == B_ARP || (ui.view == V_BAR && (b == B_HOME || b == B_SEL || (!seq_step && (b == B_ENV || b == B_LFO)))) ||
           (ui.view == V_SONGS && b == B_SEL);
}

#if SMK_KNOBS
/* XA347: the SMK-37 Pro's own controls (smk37-port.yaml).
 *   pads 1..16       select track 1..16 (reading order: the top row 1..8)
 *   ARP              the arpeggiator on / off; held: its latch (on with it)
 *   >                held: K5..K8 set the arpeggiator (mode, octaves, rate, gate); tapped: that page stays
 *   <                the FM-1's ARP: undo / redo, held: erase (panel.c)
 *   faders 1..4      the selected track's envelope, A D S R (CC73, 75, 80, 72); FADER BANK: the filter envelope
 *                    (CC102..105, the analog parts). A fader takes over once it moves (also after a track or bank
 *                    change), so nothing jumps
 *   K5..K8           the sound (SND_KNOB); KNOB BANK: the page's KNOB 1..4 instead
 *   wheels           pitch bend (+-2 semitones) and the mod wheel (CC1) on the selected track
 *   outer keys       the keyboard's range on both sides (ext_key) */
static const uint8_t FADER_CC[2][4] = {{73, 75, 80, 72}, {102, 103, 104, 105}};
static const char *const FADER_NAME[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
static void smk_input(uint32_t now)
{
    static uint32_t sb_last, wheel_t, arp_t, right_t, right_touch;
    static uint8_t right_turned;
    static uint8_t flast[4] = {0xFF, 0xFF, 0xFF, 0xFF}, ftrk = 0xFF, fb = 0xFF;
    static int32_t bend_last;
    static int32_t mod_last = -1;
    uint32_t sb = plat_smk_buttons(), pr = sb & ~sb_last, sb_was = sb_last, ch = sel_trk()->chan & 15u;
    int32_t e;
    int i;
    sb_last = sb;
    if (pr & 1u << SMK_B_KNOB_BANK) {
        ui.kbank ^= 1u;
        ui.sig[2] = 0;
        say("KNOB BANK", ui.kbank ? "PAGE KNOBS" : "SOUND");
    }
    if (pr & 1u << SMK_B_FADER_BANK) {
        ui.fbank ^= 1u;
        say("FADER BANK", ui.fbank ? "FILTER ENVELOPE" : "AMP ENVELOPE");
    }
    if (pr & 1u << SMK_B_ARP)
        arp_t = now;
    if ((sb_was & 1u << SMK_B_ARP) && !(sb & 1u << SMK_B_ARP)) {
        if (now - arp_t >= 600u) {
            arp_set(1, !ui.arp_latch);
            say("ARPEGGIATOR", ui.arp_latch ? "LATCH ON" : "LATCH OFF");
        } else {
            arp_set(!ui.arp_on, 0);
            say("ARPEGGIATOR", ui.arp_on ? "ON" : "OFF");
        }
        ui.act_t = now;
    }
    if (pr & 1u << SMK_B_RIGHT) {               /* > : the arpeggiator's knobs while held */
        right_t = now;
        right_turned = 0;
        right_touch = ui.touch_until;
    }
    if (sb & 1u << SMK_B_RIGHT) {
        if (!ui.arp_page)
            ui.sig[2] = 0;
        ui.arp_page = 1;
        if (ui.touch_until != right_touch)     /* a knob turned while > is held: no tap */
            right_turned = 1;
    } else if (sb_was & 1u << SMK_B_RIGHT) {    /* released: a tap pins the page (or unpins it) */
        if (!right_turned && now - right_t < 600u)
            ui.arp_pin ^= 1u;
        ui.arp_page = ui.arp_pin;
        ui.sig[2] = 0;
    }
    if (sb)
        ui.act_t = now;
    while ((e = plat_pad()) >= 0)
        if (e & 255) {
            char b[8] = "TRACK ";
            select_track(e >> 8);
            itoa_s((e >> 8) + 1, b + 6);
            say(b, "");
            ui.act_t = now;
        }
    while ((e = plat_outer_key()) >= 0) {
        ext_key(e >> 8, (uint32_t)e & 255u);
        ui.act_t = now;
    }
    if (ftrk != seq_sel || fb != ui.fbank) {           /* another track or bank: each fader waits to move */
        ftrk = seq_sel;
        fb = ui.fbank;
        for (i = 0; i < 4; i++)
            flast[i] = 0xFF;
    }
    for (i = 0; i < 4; i++) {
        int v = plat_fader(i);
        char b[8];
        if (v < 0)
            continue;
        if (flast[i] == 0xFF) {
            flast[i] = (uint8_t)v;
            continue;
        }
        if (v == flast[i])
            continue;
        flast[i] = (uint8_t)v;
        post(SC_MIDI, 0xB0u | ch, FADER_CC[ui.fbank & 1u][i], (uint32_t)v, 0);
        b[0] = 0;
        itoa_s(v, b);
        say(ui.fbank ? "FILTER ENV" : "AMP ENV", "");
        cat(cat(ui.msg[1], FADER_NAME[i]), " ");
        cat(ui.msg[1] + str_len(ui.msg[1]), b);
        ui.act_t = now;
    }
    if (now - wheel_t >= 4u) {                           /* the wheels, every 4 ms at most */
        int32_t b = plat_bend(), m = plat_modw();
        wheel_t = now;
        if (b != bend_last && !ui.bend) {               /* (PRESETS bends too: the wheel waits for it) */
            uint32_t w = (uint32_t)(b + 8192);
            bend_last = b;
            post(SC_MIDI, 0xE0u | ch, w & 127u, w >> 7, 0);
        }
        if (m != mod_last) {
            mod_last = m;
            post(SC_MIDI, 0xB0u | ch, 1, (uint32_t)m, 0);
        }
    }
}

/* the pads show the tracks: orange an analog patch, blue a digital one, yellow the drums; bright while the track
 * sounds, dim when it is quiet, white the selected one (smk37-port.yaml) */
static void smk_pads(void)
{
    uint32_t t;
    for (t = 0; t < SEQ_NTRK; t++) {
        const seq_trk_t *tr = &seq_song.trk[t];
        uint32_t c = is_drum(tr) ? 0xFFB000u : tr->prog >= 64u ? 0xFF4A00u : 0x0050FFu, lv, r, g, b;
        float l = gm_ch_level[tr->chan & 15u];
        if (t == seq_sel)
            c = 0xFFFFFFu;
        lv = 10u + (uint32_t)(l > 1.0f ? 245.0f : l * 245.0f);   /* 10 idle .. 255 */
        if (tr->mute)
            lv = 3u;
        if (!set.leds)
            lv = t == seq_sel ? 10u : 0u;
        r = ((c >> 16) & 255u) * lv >> 8;
        g = ((c >> 8) & 255u) * lv >> 8;
        b = (c & 255u) * lv >> 8;
        plat_pad_rgb((int)t, r << 16 | g << 8 | b);
    }
}
#endif

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i, now = plat_ms();
    int32_t e;
#if SMK_KNOBS
    smk_input(now);
#endif
    arp_poll(now);
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (ch & m) {
            if (btn & m) {
                ui.btn_used &= ~m;
                ui.btn_t[i] = now;
                if (i == B_PLAY || i == B_REC)      /* transport on the press */
                    button((int)i, 0);
            } else if (!(ui.btn_used & m) && i != B_PLAY && i != B_REC) {
                button((int)i, 0);
            }
        } else if ((btn & m) && !(ui.btn_used & m) && has_long((int)i) && now - ui.btn_t[i] >= LONG_MS) {
            ui.btn_used |= m;                   /* held: its long action, and no short one on release */
            button((int)i, 1);
        }
    }
    if ((btn & ((1u << B_OCTDN) | (1u << B_OCTUP))) == ((1u << B_OCTDN) | (1u << B_OCTUP)))
        ui.btn_used |= (1u << B_OCTDN) | (1u << B_OCTUP);   /* both: the update-mode hold, not octaves */
    ch = keys ^ ui.keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u) {
            if (keys >> i & 1u)
                key_down((int)i);
            else
                key_up((int)i);
        }
    ui.keys = keys;
    if (btn || keys || ch)
        ui.act_t = now;
    midi_in();
    if ((e = plat_enc(EN_SELECT)) != 0) {
        if (ui.view == V_SONGS)
            knob_set(K_SLOT, ui.slot_cur + 1 + (e > 0 ? 1 : -1));
        else
            select_track(seq_sel + (e > 0 ? 1 : -1));
        ui.act_t = now;
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        turn(EN_ALGO, K_PROG, e);
        ui.touched = 4;
        ui.touch_until = now + 1500u;
    }
    bend_poll(plat_enc(EN_PRESET), now);
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            turn(EN_K1 + (int)i, view_knobs()[i], e);
            ui.touched = (int8_t)i;
            ui.touch_until = now + 1200u;
            ui.act_t = now;
        }
    if (ui.confirm && now > ui.confirm_until)
        ui.confirm = C_NONE;
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the page (144), the knobs (68) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 144
#define KNB_Y 172
#define KNB_H 68

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* text clipped to w pixels (a trailing '.' when cut) */
static void text_fit(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c)
{
    char b[32];
    int n = 0;
    while (s[n] && n < 31) {
        b[n] = s[n];
        n++;
    }
    b[n] = 0;
    while (n > 1 && text_w(f, b) > w) {
        b[--n] = 0;
        b[n - 1] = '.';
    }
    cv_text(x, y, f, b, c);
}

/* help: a [KEY] in it is the key's name inverted, in a box of the text's colour (XS: rows 1-13, B:
 * 0-14, the capitals 2 px in). Returns the end x; with draw 0 it only measures. */
static int32_t help_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, int draw)
{
    char b[48];
    while (*s) {
        int key = *s == '[', n = 0;
        int32_t w;
        s += key;
        while (*s && *s != (key ? ']' : '[') && n < 47)
            b[n++] = *s++;
        b[n] = 0;
        s += key && *s == ']';
        w = text_w(f, b) + 4 * key;
        if (draw && key)
            cv_round(x, y + 16 - f->h, w, 2 * f->h - 17, 2, c);
        if (draw)
            cv_text(x + 2 * key, y, f, b, key ? K_BG : c);
        x += w;
    }
    return x;
}

static void pos_text(uint32_t tick, char *b)    /* "bar.beat" */
{
    b = b + (itoa_s((int32_t)(tick / SEQ_BAR + 1u), b), 0);
    while (*b)
        b++;
    *b++ = '.';
    itoa_s((int32_t)(tick % SEQ_BAR / SEQ_PPQN + 1u), b);
}

static void track_name(int t, char *b)
{
    const seq_trk_t *k = &seq_song.trk[t];
    cat(b, is_drum(k) ? "LA Drum Kit" : gm_prog_name(k->prog));
}

/* the battery at the header's right end (ending at x1): 0..3 bars, a bolt when USB powers the
 * FM-1, red when empty; the x it starts at (x1 when not read yet) */
static int32_t draw_battery(int32_t x1)
{
    static const char *const BOLT[6] = {"......###.....", ".....###......", "....#########.", ".#########....",
                                        "......###.....", ".....###......"};
    int lv = plat_battery(), i, j, x = x1 - 20;
    uint16_t c = lv == 0 ? K_RECC : lv == 1 ? K_ACC : K_TEXT;
    if (lv < 0)
        return x1;
    cv_rect(x, 7, 18, 1, K_DIM);              /* the outline: 18 x 10, and the cap */
    cv_rect(x, 16, 18, 1, K_DIM);
    cv_rect(x, 7, 1, 10, K_DIM);
    cv_rect(x + 17, 7, 1, 10, K_DIM);
    cv_rect(x + 18, 10, 2, 4, K_DIM);
    if (lv == 4) {
        for (i = 0; i < 6; i++)
            for (j = 0; j < 14; j++)
                if (BOLT[i][j] == '#')
                    cv_rect(x + 2 + j, 9 + i, 1, 1, K_ACC);
    } else
        for (i = 0; i < lv; i++)
            cv_rect(x + 2 + i * 5, 9, 4, 6, c);
    if (lv == 0)
        cv_rect(x + 2, 9, 2, 6, c);
    return x;
}

static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, ui.view), seq_playing | seq_rec << 1 | seq_step << 2 | seq_counting << 3 |
                                                       (uint32_t)song_dirty() << 4 | (uint32_t)msg << 5),
                      (uint32_t)seq_song.tempo | (uint32_t)set.song << 12 | (uint32_t)(plat_battery() + 1) << 20 |
                      (uint32_t)set.theme << 24);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (seq_playing)
        h = hash(h, seq_tick / SEQ_PPQN);
    if (seq_step)
        h = hash(h, seq_step_tick);
    h = hash(h, ui.frame / 16u & (seq_counting || ui.pend));
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (msg) {
        int32_t x = help_text(8, 6, &FONT_B, ui.msg[0], K_TEXT, 1);
        help_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC, 1);
    } else {
        int32_t x;
        t[0] = 'S';
        itoa2(set.song + 1u, t + 1);
        x = cv_text(8, 6, &FONT_B, t, song_dirty() ? K_ACC : K_TEXT);
        if (song_dirty())
            x = cv_text(x, 6, &FONT_B, "*", K_ACC);
        cv_text(x + 8, 6, &FONT_B, VIEW_NAME[ui.view], K_DIM);
        x = draw_battery(232) - 8;
        itoa_s(seq_song.tempo, t);
        x -= text_w(&FONT_S, t);
        cv_text(x, 6, &FONT_S, t, K_TEXT);
        if (seq_step) {
            pos_text(seq_step_tick, t);
            x -= 8 + text_w(&FONT_S, t);
            cv_text(x, 6, &FONT_S, t, K_ACC);
            x -= 8 + text_w(&FONT_XS, "STEP");
            cv_round(x - 4, 6, text_w(&FONT_XS, "STEP") + 8, 16, 5, K_ACC);
            cv_text(x, 7, &FONT_XS, "STEP", K_BG);
        } else {
            pos_text(seq_playing && !seq_counting ? seq_tick : 0, t);
            x -= 8 + text_w(&FONT_S, t);
            cv_text(x, 6, &FONT_S, t, seq_playing ? K_TEXT : K_DIM);
            x -= 16;
            if (seq_rec)                        /* a red dot, blinking through the count-in */
                cv_round(x, 9, 10, 10, 5, seq_counting && (ui.frame / 16u & 1u) ? K_BG : K_RECC);
            else if (seq_playing)
                cv_round(x, 9, 10, 10, 5, K_PLAYC);
            else {
                int32_t j;
                for (j = 0; j < 5; j++)
                    cv_rect(x + 2 + j, 9 + j, 1, 11 - 2 * j, K_DIM);
            }
        }
    }
    cv_blit(0, 0);
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16, g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16,
        bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

static int lvl16(int chan)
{
    int v = (int)(gm_ch_level[chan & 15] * 16.0f);
    return v > 16 ? 16 : v;
}

static uint32_t main_sig(void)
{
    uint32_t h = hash(hash(2166136261u, ui.view | ui.kpage[ui.view] << 4 | (uint32_t)set.theme << 8),
                      seq_sel | (uint32_t)ui.slot_cur << 8);
    int t;
    h = hash(h, seq_changes);
    for (t = 0; t < SEQ_NTRK; t++)
        h = hash(h, (uint32_t)lvl16(seq_song.trk[t].chan));
    if (seq_playing)
        h = hash(h, seq_tick / 6u);
    h = hash(h, seq_step_tick | (uint32_t)seq_step << 16 | (uint32_t)ui.last_drum << 20);
    if (ui.view == V_SETUP)
        h = hash(hash(h, plat_cpu_pct()), gm_voices_used | gm_drums_used << 8 | plat_xruns() << 16);
    if (ui.view == V_BAR)
        h = hash(hash(h, (uint32_t)bar_cur() | (uint32_t)seq_loop << 8 | (uint32_t)seq_clip_n << 9 | (uint32_t)moving() << 23 |
                             seq_song.quant << 24),
                 ui.keys);
    if (ui.view == V_SONGS)
        h = hash(h, plat_song_free());
    if (ui.view == V_TRACK && !is_drum(sel_trk())) {      /* LA50: the envelope view moves */
        int seg, tone, part;
        float frac, lvl;
        if (gm_env_now(sel_trk()->chan, &seg, &frac, &lvl, &tone, &part))
            h = hash(h, 1u + (uint32_t)seg * 4096u + (uint32_t)(frac * 63.0f) * 64u + (uint32_t)(lvl * 63.0f));
    }
    return h;
}

#define SEQ_HELP UNDO_KEY " rest  [LFO] back  [SEQ] done"
/* SONG: the 16 tracks, two columns of eight; the loop's progress at the bottom */
static void draw_song(void)
{
    int t;
    for (t = 0; t < SEQ_NTRK; t++) {
        const seq_trk_t *k = &seq_song.trk[t];
        int32_t x = (t / 8) * 120 + 2, y = (t % 8) * 17 + 1, w = 116;
        int sel = t == seq_sel, lv = lvl16(k->chan), quiet = k->mute || (k->solo == 0 && 0);
        char b[24];
        uint16_t bg = sel ? K_SEL_T : K_PANEL, fg = k->mute ? K_DIM : K_TEXT;
        cv_round(x, y, w, 15, 3, bg);
        if (lv)
            cv_round(x, y, 3 + lv * 2, 15, 3, mix(bg, is_drum(k) ? K_DRUMC : K_PLAYC, 6 + lv / 2));
        itoa2((uint32_t)t + 1u, b);
        cv_text(x + 4, y + 1, &FONT_XS, b, sel ? K_TEXT : K_DIM);
        b[0] = 0;
        track_name(t, b);
        text_fit(x + 22, y + 1, 78, &FONT_XS, b, fg);
        if (k->solo)
            cv_text(x + w - 11, y + 1, &FONT_XS, "S", K_ACC);
        else if (k->mute)
            cv_text(x + w - 11, y + 1, &FONT_XS, "M", K_RECC);
        else if (k->nev)
            cv_round(x + w - 9, y + 5, 5, 5, 2, is_drum(k) ? K_DRUMC : K_SELC);
        (void)quiet;
    }
    {
        uint32_t len = seq_song_ticks(), p = seq_playing && !seq_counting ? seq_tick : 0;
        int32_t w = (int32_t)(236u * p / len);
        cv_rect(2, 139, 236, 3, K_LINE);
        if (seq_playing)
            cv_rect(2, 139, w < 2 ? 2 : w, 3, seq_rec ? K_RECC : K_PLAYC);
    }
}

/* LA50: colour a part of the way from a to b (RGB565), t 0..256 */
static uint16_t mix565(uint16_t a, uint16_t b, uint32_t t)
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8;
    uint32_t g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8;
    uint32_t bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

/* XA347: the start screen, ms into its animation (SPLASH_MS and after: the finished screen). Granular, by Luxman:
 *   0 ..  1500   a cloud of grains swirls in from everywhere and settles into the name, XA347: the X's grains
 *                orange (the analog side), the A's blue (the digital side), the 347 white
 *   1300 .. 1900 the letters come up solid under the grains, which keep shimmering
 *   1900 .. 2700 the grains burst out of the letters and scatter, fading, while a waveform is drawn under the
 *                name, a rounded triangle on the analog side turning into a stepped saw on the digital side
 *   2500 .. 3600 the author's line rises, then the synth's line, then the credit
 * The finished screen then stays up a moment (main_fm1.c): some 4.8 s in all. Integers and floats only (no
 * doubles), a fixed pseudo-random sequence, so every start looks the same. */
#define SPLASH_MS 3600u
#define XA_BLUE RGB(64, 150, 255)
#define SPL_NAME "XA347"
#define SPL_N 360                                   /* grains */
#define SPL_TOP 4                                   /* the name's row in the 240 x 140 strip */
static uint32_t ramp(uint32_t ms, uint32_t t0, uint32_t t1)   /* 0..256 between t0 and t1, eased */
{
    uint32_t x;
    if (ms <= t0)
        return 0;
    if (ms >= t1)
        return 256;
    x = (ms - t0) * 256u / (t1 - t0);
    return 256u - (256u - x) * (256u - x) / 256u;     /* ease out */
}

static int32_t splash_wave(int32_t x, int32_t x0, int32_t w)  /* the waveform's height at x, -5..5 */
{
    int32_t t = (x - x0) * 2048 / w, ph = (x - x0) % 24;      /* t: 0..2048 across, a cycle every 24 px */
    int32_t tri = ph < 12 ? ph * 10 / 12 - 5 : 5 - (ph - 12) * 10 / 12;   /* the analog side: a rounded triangle */
    int32_t saw = (ph / 4) * 10 / 5 - 5;                  /* the digital side: a stepped saw */
    if (t < 768)
        return tri;
    if (t > 1280)
        return saw;
    return (tri * (1280 - t) + saw * (t - 768)) / 512;    /* the crossover */
}

static const int8_t SPL_SIN[64] = {0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12, 0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12};
static struct {
    int16_t tx[SPL_N], ty[SPL_N];                   /* where each grain lands: a pixel of the name */
    int16_t sx[SPL_N], sy[SPL_N];                   /* where it comes from (off the strip too) */
    uint8_t ph[SPL_N], kind[SPL_N], delay[SPL_N];   /* its swirl's phase, its colour (0 X, 1 A, 2 digit), x10 ms */
    uint8_t ready;
    int32_t x0, wx, wa;
} spl;
static uint32_t spl_rand(uint32_t *r) { *r = *r * 1664525u + 1013904223u; return *r >> 8; }

static void splash_setup(void)                       /* the grains' targets: the name's own pixels */
{
    uint32_t i, n = 0, m = 0, r = 0x58A347u;
    int32_t x, y, w = text_w(&FONT_XL, SPL_NAME), h = 64;
    const uint16_t mark = 0xFFFFu;
    spl.x0 = (240 - w) / 2;
    spl.wx = text_w(&FONT_XL, "X");
    spl.wa = text_w(&FONT_XL, "A");
    cv_begin(240, 140, 0);
    cv_text(spl.x0, SPL_TOP, &FONT_XL, SPL_NAME, mark);
    for (y = 0; y < h + SPL_TOP; y++)                /* count the name's pixels, then take every m-th */
        for (x = 0; x < 240; x++)
            m += cv_px[y * 240 + x] == mark;
    for (y = 0, i = 0; y < h + SPL_TOP && n < SPL_N; y++)
        for (x = 0; x < 240 && n < SPL_N; x++) {
            if (cv_px[y * 240 + x] != mark)
                continue;
            if ((i++ * SPL_N) % (m ? m : 1u) < SPL_N) {   /* spread evenly over the m pixels */
                spl.tx[n] = (int16_t)x;
                spl.ty[n] = (int16_t)y;
                spl.kind[n] = (uint8_t)(x < spl.x0 + spl.wx ? 0 : x < spl.x0 + spl.wx + spl.wa ? 1 : 2);
                n++;
            }
        }
    for (; n < SPL_N; n++) {                         /* (a font with fewer pixels: the rest double up) */
        spl.tx[n] = spl.tx[n % (m ? n : 1u)];
        spl.ty[n] = spl.ty[n % (m ? n : 1u)];
        spl.kind[n] = 2;
    }
    for (i = 0; i < SPL_N; i++) {                    /* from all around, in a ring well outside the strip */
        uint32_t a = spl_rand(&r) & 63u, d = 150u + spl_rand(&r) % 120u;
        spl.sx[i] = (int16_t)(120 + SPL_SIN[(a + 16u) & 63u] * (int32_t)d / 127);
        spl.sy[i] = (int16_t)(40 + SPL_SIN[a] * (int32_t)d / 127);
        spl.ph[i] = (uint8_t)(spl_rand(&r) & 63u);
        spl.delay[i] = (uint8_t)(spl_rand(&r) % 50u);   /* up to 0.5 s late: the cloud streams in */
    }
    spl.ready = 1;
}

static uint16_t spl_colour(uint32_t kind, uint32_t lv)  /* a grain's colour at brightness lv 0..256 */
{
    uint16_t c = kind == 0 ? K_ACC : kind == 1 ? XA_BLUE : K_TEXT;
    return mix565(K_BG, c, lv > 256u ? 256u : lv);
}

static void splash_draw(uint32_t ms, const char *rev)
{
    uint32_t solid = ramp(ms, 1300, 1900), burst = ms > 1900u ? ms - 1900u : 0u, u = ramp(ms, 2000, 2700),
             b = ramp(ms, 2500, 2950), c = ramp(ms, 2800, 3250), d = ramp(ms, 3100, SPLASH_MS), i;
    int32_t wl;
    if (!spl.ready)
        splash_setup();
    cv_begin(240, 140, K_BG);
    if (solid) {                                      /* the letters, solid, coming up under the grains */
        char one[2] = {0, 0};
        int32_t x = spl.x0;
        static const char NAME[] = SPL_NAME;
        uint32_t j;
        for (j = 0; NAME[j]; j++) {
            uint32_t k = j == 0u ? 0u : j == 1u ? 1u : 2u;
            one[0] = NAME[j];
            x = cv_text(x, SPL_TOP, &FONT_XL, one, spl_colour(k, solid));
        }
    }
    for (i = 0; i < SPL_N; i++) {
        int32_t t = (int32_t)ms - (int32_t)spl.delay[i] * 10, x, y;
        uint32_t lv;
        if (t < 0)
            continue;
        if (!burst) {                                 /* swirling in */
            int32_t p = t >= 1000 ? 256 : (int32_t)ramp((uint32_t)t, 0, 1000), q = 256 - p;
            uint32_t a = (spl.ph[i] + (uint32_t)t / 16u) & 63u;
            int32_t sw = q * 40 / 256;                /* the swirl's radius shrinks as the grain lands */
            x = spl.sx[i] + (spl.tx[i] - spl.sx[i]) * p / 256 + SPL_SIN[(a + 16u) & 63u] * sw / 127;
            y = spl.sy[i] + (spl.ty[i] - spl.sy[i]) * p / 256 + SPL_SIN[a] * sw / 127;
            if (p >= 256) {                           /* landed: a shimmer of a pixel */
                x += (int32_t)((spl.ph[i] + ms / 40u) % 3u) - 1;
                y += (int32_t)((spl.ph[i] * 7u + ms / 50u) % 3u) - 1;
            }
            lv = 120u + (uint32_t)((spl.ph[i] * 37u + ms / 8u) & 127u);   /* sparkling */
        } else {                                      /* the burst: out from the letters, slowing, fading */
            int32_t dx = spl.tx[i] - 120, dy = spl.ty[i] - (SPL_TOP + 30), k = (int32_t)ramp(burst, 0, 800);
            int32_t sp = 2 + (int32_t)(spl.ph[i] & 7u);
            x = spl.tx[i] + dx * sp * k / (256 * 6) + SPL_SIN[(spl.ph[i] + 16u) & 63u] * k / (127 * 4);
            y = spl.ty[i] + dy * sp * k / (256 * 3) + SPL_SIN[spl.ph[i]] * k / (127 * 4);
            lv = burst >= 800u ? 0u : (800u - burst) * 256u / 800u;
        }
        if (lv)
            cv_rect(x, y, 2, 2, spl_colour(spl.kind[i], lv));
    }
    wl = (int32_t)(200u * u / 256u);                  /* the waveform, drawn left to right */
    for (i = 0; (int32_t)i + 1 < wl; i++) {
        int32_t x = 20 + (int32_t)i, y0 = 81 - splash_wave(x, 20, 200), y1 = 81 - splash_wave(x + 1, 20, 200);
        cv_line(x, y0, x + 1, y1, mix565(K_ACC, XA_BLUE, i * 256u / 200u));
    }
    if (b) {
        int32_t bw = text_w(&FONT_T, "by Luxman");
        cv_text((240 - bw) / 2, 90 + (int32_t)((256u - b) * 10u / 256u), &FONT_T, "by Luxman", mix565(K_BG, K_TEXT, b));
    }
    if (c) {
        int32_t sw = text_w(&FONT_S, "Analog / Digital Crossover Synth");
        cv_text((240 - sw) / 2, 112, &FONT_S, "Analog / Digital Crossover Synth", mix565(K_BG, K_DIM, c));
    }
    if (d) {
        char b2[48];
        int32_t sw;
        b2[0] = 0;
        cat(b2, "Powered by Claude");
        if (rev && rev[0])
            cat(cat(b2 + str_len(b2), "   REV "), rev);
        sw = text_w(&FONT_XS, b2);
        cv_text((240 - sw) / 2, 128, &FONT_XS, b2, mix565(K_BG, K_DIM, d));
    }
    cv_blit(0, 50);
}

/* LA50: the envelope of the sound now playing on the selected track, as it moves: the TVA's shape (its
 * louder partial: attack and decay, the sustain, the release) with the stretch already played drawn in
 * the accent and a dot where the sound is. Over the piano roll's top right corner, and only while a note
 * sounds, so the page is left alone otherwise. Returns a value that changes when the picture would. */
#define ENV_W 80
#define ENV_H 34
static uint32_t draw_env(int32_t x, int32_t y, const seq_trk_t *k)
{
    int seg, tone, part, i, n;
    float frac, lvl;
    uint8_t t[5], l[6];
    int32_t px[7], py[7], total, room, cx, cy, sus_w = 12;
    if (is_drum(k) || !gm_env_now(k->chan, &seg, &frac, &lvl, &tone, &part))
        return 0;
    gm_env_shape(k->prog, tone, part, t, l);
    total = t[0] + t[1] + t[2] + t[3] + t[4];
    room = ENV_W - 8 - sus_w;
    if (total < 1)
        total = 1;
    px[0] = 0;
    for (i = 0; i < 4; i++)
        px[i + 1] = px[i] + t[i] * room / total;
    px[5] = px[4] + sus_w;
    px[6] = px[5] + t[4] * room / total;
    for (i = 0; i < 7; i++) {
        int lv = i < 5 ? l[i] : i == 5 ? l[4] : l[5];
        px[i] += x + 4;
        py[i] = y + ENV_H - 4 - lv * (ENV_H - 8) / 100;
    }
    cv_round(x, y, ENV_W, ENV_H, 3, K_BG);
    cv_rect(x, y, ENV_W, 1, K_LINE);
    cv_rect(x, y + ENV_H - 1, ENV_W, 1, K_LINE);
    cv_rect(x, y, 1, ENV_H, K_LINE);
    cv_rect(x + ENV_W - 1, y, 1, ENV_H, K_LINE);
    /* where the sound is along the shape: segment s (0..3, 4 sustain, 5 release), frac into it */
    n = seg <= 3 ? seg : seg == 4 ? 4 : 5;
    cx = seg == 4 ? (px[4] + px[5]) / 2 : px[n] + (int32_t)((float)(px[n + 1] - px[n]) * frac);
    cy = y + ENV_H - 4 - (int32_t)(lvl * (float)(ENV_H - 8));
    for (i = 0; i < 6; i++) {
        uint16_t col = i < n || (i == n && seg != 4) ? K_ACC : K_DIM;
        if (i == n && seg != 4) {                     /* the segment being played: lit up to the dot */
            cv_line(px[i], py[i], cx, cy, K_ACC);
            cv_line(cx, cy, px[i + 1], py[i + 1], K_DIM);
        } else
            cv_line(px[i], py[i], px[i + 1], py[i + 1], i == 4 && seg == 4 ? K_ACC : col);
    }
    cv_rect(cx, cy + 2, 1, y + ENV_H - 3 - cy - 2 > 0 ? y + ENV_H - 3 - cy - 2 : 0, K_LINE);
    cv_rect(cx - 1, cy - 1, 3, 3, K_TEXT);
    return 1u + (uint32_t)cx * 64u + (uint32_t)cy;
}

/* FM1-LA: a tone's structure, drawn as on the panels of the LA synths: partial 1 and partial 2 as
 * boxes (S synth, filled in the accent; P PCM, filled in the text colour), joined by "+" when they are
 * mixed, or by a ring modulator ("x" in a ring) when partial 2's place is the ring. 52 x 15 at (x, y). */
static void draw_structure(int32_t x, int32_t y, int st)
{
    static const char KIND[8][3] = {"", "SS", "SS", "PS", "PS", "SP", "PP", "PP"};
    int ring = st == 2 || st == 4 || st == 5 || st == 7, i;
    char t[2] = {0, 0};
    if (st < 1 || st > 7)
        return;
    for (i = 0; i < 2; i++) {
        int32_t bx = x + i * 38;
        uint16_t c = KIND[st][i] == 'S' ? K_ACC : K_TEXT;
        cv_rect(bx, y, 14, 15, c);
        t[0] = KIND[st][i];
        cv_text(bx + (14 - text_w(&FONT_XS, t)) / 2, y, &FONT_XS, t, K_BG);
    }
    cv_rect(x + 14, y + 7, 24, 1, K_DIM);               /* the wire between them */
    if (ring) {                                         /* the ring modulator: a ring with an x */
        cv_rect(x + 20, y + 2, 12, 11, K_BG);
        cv_rect(x + 20, y + 2, 12, 1, K_ACC);
        cv_rect(x + 20, y + 12, 12, 1, K_ACC);
        cv_rect(x + 20, y + 2, 1, 11, K_ACC);
        cv_rect(x + 31, y + 2, 1, 11, K_ACC);
        cv_line(x + 23, y + 5, x + 28, y + 10, K_ACC);
        cv_line(x + 28, y + 5, x + 23, y + 10, K_ACC);
    } else {
        cv_rect(x + 23, y + 7, 6, 1, K_TEXT);           /* a mix: + */
        cv_rect(x + 26, y + 4, 1, 7, K_TEXT);
    }
}

/* the patch's structures at the top right: one tone, or the upper (U) over the lower (L) */
static int32_t draw_structures(int prog)
{
    int up, lo, mode = gm_prog_struct(prog, &up, &lo);
    (void)mode;
    if (!lo) {
        draw_structure(240 - 8 - 52, 9, up);
    } else {
        cv_text(240 - 8 - 52 - 12, 1, &FONT_XS, "U", K_DIM);
        draw_structure(240 - 8 - 52, 1, up);
        cv_text(240 - 8 - 52 - 12, 18, &FONT_XS, "L", K_DIM);
        draw_structure(240 - 8 - 52, 18, lo);
    }
    return 240 - 8 - 52 - (lo ? 16 : 6);                /* where the name has to stop */
}

/* TRACK: the selected track, big, and its notes over the loop */
static void draw_track(void)
{
    const seq_trk_t *k = sel_trk();
    char b[32], *q;
    int32_t x;
    uint32_t s = 0, i, len = seq_song_ticks();
    int lo = 127, hi = 0;
    itoa2((uint32_t)seq_sel + 1u, b);
    x = cv_text(8, 0, &FONT_L, b, K_SELC);
    b[0] = 0;
    q = cat(b, "CH ");
    itoa_s(k->chan + 1, q);
    cv_text(x + 10, 3, &FONT_S, b, K_DIM);
    if (is_drum(k)) {
        cv_text(x + 10, 18, &FONT_B, "LA Drum Kit", K_DRUMC);
        if (ui.last_drum)
            cv_text(8, 38, &FONT_S, gm_drum_name(ui.last_drum), K_TEXT);
    } else {
        b[0] = 0;
        itoa_s(k->prog + 1, b);
        q = cat(b + str_len(b), " ");
        cat(q, gm_prog_name(k->prog));
        text_fit(x + 10, 18, draw_structures(k->prog) - x - 10, &FONT_B, b, K_TEXT);
        cv_text(8, 38, &FONT_S, gm_family_name(k->prog), K_DIM);
    }
    b[0] = 0;
    q = b;
    itoa_s(k->nev, q);
    cat(q + str_len(q), k->nev == 1 ? " note" : " notes");
    cv_text(240 - 8 - text_w(&FONT_S, b), 38, &FONT_S, b, seq_full ? K_RECC : K_DIM);
    /* the piano roll: 224 x 80 at (8, 58) */
    cv_round(4, 58, 232, 84, 4, K_PANEL);
    for (i = 0; i < (uint32_t)seq_sel; i++)
        s += seq_song.trk[i].nev;
    for (i = s; i < s + k->nev; i++) {
        if (seq_song.ev[i].note < lo)
            lo = seq_song.ev[i].note;
        if (seq_song.ev[i].note > hi)
            hi = seq_song.ev[i].note;
    }
    if (hi - lo < 12) {
        int m = (hi + lo) / 2;
        lo = k->nev ? m - 6 : 54;
        hi = lo + 12;
    }
    {
        uint32_t b4;
        for (b4 = 0; b4 < seq_song.bars && seq_song.bars <= 32u; b4++)   /* bar lines */
            cv_rect(8 + (int32_t)(224u * b4 * SEQ_BAR / len), 60, 1, 80, K_LINE);
    }
    for (i = s; i < s + k->nev; i++) {
        const seq_ev_t *e = &seq_song.ev[i];
        int32_t ex, ew, ey;
        if (e->tick >= len)
            continue;
        ex = 8 + (int32_t)(224u * e->tick / len);
        ew = (int32_t)(224u * e->len / len);
        ey = 60 + 78 - (int32_t)((e->note - lo) * 76 / (hi - lo)) - 2;
        cv_rect(ex, ey, ew < 2 ? 2 : ew, 3, is_drum(k) ? K_DRUMC : K_ACC);
    }
    if (seq_playing || seq_step) {
        uint32_t p = seq_step ? seq_step_tick : seq_tick;
        cv_rect(8 + (int32_t)(224u * p / len), 60, 1, 80, seq_step ? K_ACC : seq_rec ? K_RECC : K_PLAYC);
    }
    if (seq_step)
        help_text(10, 124, &FONT_XS, SEQ_HELP, K_DIM, 1);
    else
        draw_env(232 - ENV_W, 62, k);
}

/* a note's chevron, 4 px wide and 8 high around its 4 px bar at y: > (dir 1) its tip at x, < from x */
static void chevron(int32_t x, int32_t y, int dir, uint16_t c)
{
    int32_t j;
    for (j = 0; j < 4; j++)
        cv_rect(dir > 0 ? x - 3 + j : x + 3 - j, y - 2 + j, 1, 8 - 2 * j, c);
}

/* BAR: one bar of the selected track, close up: the steps, the step selected, the notes */
#define BAR_HELP1 "[HOME] held: loop  [SEL] held: move  " UNDO_KEY " undo"
#define BAR_HELP2 "[ENV] del (held: bar)  [LFO] copy (held: paste)"
#define MOVE_HELP1 "MOVE: KNOB 3 pitch, KNOB 4 start  [SEL] done"
#define MOVE_HELP2 "Hold keys to move only those notes"
#define SONGS_HELP "[SEL] load (held: new)  [SAVE] save  " UNDO_KEY " held: del"
static void draw_bar(void)
{
    const seq_trk_t *k = sel_trk();
    char b[32], *q;
    uint32_t bar = (uint32_t)bar_cur(), b0 = bar * SEQ_BAR, st = step_ticks(), ns = SEQ_BAR / st, i, s = 0;
    uint32_t cs = seq_step_tick >= b0 && seq_step_tick < b0 + SEQ_BAR ? (seq_step_tick - b0) / st : 0xFFFFu;
    int32_t x;
    int lo = 127, hi = 0;
    b[0] = 0;
    q = cat(b, "Bar ");
    itoa_s((int32_t)bar + 1, q);
    q = cat(q + str_len(q), "/");
    itoa_s(seq_song.bars, q);
    x = cv_text(8, 0, &FONT_B, b, K_TEXT);
    if (seq_loop) {                             /* the loop: a badge, and the bar framed in its colour */
        cv_round(x + 8, 2, text_w(&FONT_XS, "LOOP ON") + 8, 16, 5, K_PLAYC);
        x = cv_text(x + 12, 3, &FONT_XS, "LOOP ON", K_BG) + 4;
    }
    if (moving()) {                             /* MOVE mode: a badge */
        cv_round(x + 8, 2, text_w(&FONT_XS, "MOVE") + 8, 16, 5, K_ACC);
        x = cv_text(x + 12, 3, &FONT_XS, "MOVE", K_BG) + 4;
    }
    b[0] = 0;
    itoa2((uint32_t)seq_sel + 1u, b);
    q = cat(b + 2, " ");
    track_name(seq_sel, q);
    text_fit(x + 10, 3, 230 - x - 10, &FONT_XS, b, K_SELC);
    for (i = 0; i < (uint32_t)seq_sel; i++)
        s += seq_song.trk[i].nev;
    for (i = s; i < s + k->nev; i++) {          /* the notes' span in this bar, an octave at least */
        const seq_ev_t *e = &seq_song.ev[i];
        if (e->tick >= b0 + SEQ_BAR || e->tick + e->len <= b0)
            continue;
        lo = e->note < lo ? e->note : lo;
        hi = e->note > hi ? e->note : hi;
    }
    for (i = 0; i < NKEYS; i++)                 /* and the keys held, so their rows show */
        if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel) {
            lo = ui.key_pick[i] < lo ? ui.key_pick[i] : lo;
            hi = ui.key_pick[i] > hi ? ui.key_pick[i] : hi;
        }
    if (hi < lo) {
        lo = 54;
        hi = 66;
    } else if (hi - lo < 12) {
        lo = (hi + lo) / 2 - 6;
        hi = lo + 12;
    }
    if (seq_loop)
        cv_round(2, 18, 236, 94, 5, K_PLAYC);
    cv_round(4, 20, 232, 90, 4, K_PANEL);
    for (i = 0; i < ns; i++) {                  /* the steps: the beats brighter, the step selected lit */
        int32_t sx = 8 + (int32_t)(224u * i / ns), sw = (int32_t)(224u * (i + 1u) / ns) - (int32_t)(224u * i / ns);
        if (i == cs)
            cv_rect(sx, 22, sw, 86, seq_step ? mix(K_PANEL, K_ACC, 5) : K_SEL_T);
        cv_rect(sx, 22, 1, 86, i * st % SEQ_PPQN == 0 ? K_DIM : K_LINE);
    }
    for (i = 0; i < NKEYS; i++)                 /* a key held: its row lit across the bar */
        if ((ui.keys >> i & 1u) && ui.key_trk[i] == seq_sel)
            cv_rect(8, 22 + 81 - (ui.key_pick[i] - lo) * 80 / (hi - lo), 224, 4, mix(K_PANEL, K_TEXT, 4));
    for (i = s; i < s + k->nev; i++) {
        const seq_ev_t *e = &seq_song.ev[i];
        int32_t ex, ew, ey;
        uint32_t end;
        int held;
        uint32_t t0;
        uint16_t c;
        if (e->tick >= b0 + SEQ_BAR || e->tick + e->len <= b0)   /* also the notes held over from before */
            continue;
        t0 = e->tick < b0 ? b0 : e->tick;
        end = e->tick + e->len > b0 + SEQ_BAR ? b0 + SEQ_BAR : e->tick + e->len;
        ex = 8 + (int32_t)(224u * (t0 - b0) / SEQ_BAR);
        ew = (int32_t)(224u * (end - t0) / SEQ_BAR);
        ey = 22 + 81 - (int32_t)((e->note - lo) * 80 / (hi - lo));
        held = ui.keys && key_held_note(e->note);
        c = held ? K_TEXT : is_drum(k) ? K_DRUMC : K_ACC;
        if (held && len_picked(e))              /* LENGTH's notes, picked by the keys held: outlined */
            cv_rect(ex - 1, ey - 2, (ew < 3 ? 2 : ew - 1) + 4, 8, K_ACC);
        cv_rect(ex + 1, ey, ew < 3 ? 2 : ew - 1, 4, c);
        if (e->tick + e->len > b0 + SEQ_BAR)    /* held into the next bar: > at its end */
            chevron(ex + (ew < 3 ? 2 : ew - 1) + 2, ey, 1, c);
        if (e->tick < b0)                       /* held over from the bar before: < at its start */
            chevron(ex + 1, ey, -1, c);
    }
    if (seq_playing && !seq_counting && seq_tick >= b0 && seq_tick < b0 + SEQ_BAR)
        cv_rect(8 + (int32_t)(224u * (seq_tick - b0) / SEQ_BAR), 22, 1, 86, seq_rec ? K_RECC : K_PLAYC);
    help_text(6, 114, &FONT_XS, moving() ? MOVE_HELP1 : BAR_HELP1, K_DIM, 1);
    help_text(6, 128, &FONT_XS, moving() ? MOVE_HELP2 : BAR_HELP2, K_DIM, 1);
}

/* MIX: sixteen strips; the four the knobs move are marked */
static void draw_mix(void)
{
    int t, bank = seq_sel / 4;
    for (t = 0; t < SEQ_NTRK; t++) {
        const seq_trk_t *k = &seq_song.trk[t];
        int32_t x = 2 + t * 15, h = (int32_t)k->vol * 96 / 127, lv = lvl16(k->chan) * 96 / 16;
        char b[4];
        int inb = t / 4 == bank;
        cv_round(x, 6, 13, 100, 3, inb ? K_SEL_T : K_PANEL);
        if (lv)
            cv_rect(x + 2, 104 - lv, 9, lv, mix(K_PANEL, K_PLAYC, 8));
        cv_rect(x + 1, 104 - h, 11, 2, k->mute ? K_DIM : t == seq_sel ? K_ACC : K_TEXT);
        itoa_s(t + 1, b);
        text_c(x + 7, 110, &FONT_XS, b, t == seq_sel ? K_SELC : K_DIM);
        if (k->solo)
            text_c(x + 7, 124, &FONT_XS, "S", K_ACC);
        else if (k->mute)
            text_c(x + 7, 124, &FONT_XS, "M", K_RECC);
    }
}

/* SONGS: the slots, sixteen at a time (the page of the one highlighted), and the room left */
static void draw_songs(void)
{
    int s, first = ui.slot_cur / 16 * 16;
    char b[40], *q;
    for (s = first; s < first + 16 && s < SEQ_NSONGS; s++) {
        const slot_info_t *i = &slot_info[s];
        int32_t x = ((s - first) / 8) * 120 + 2, y = ((s - first) % 8) * 14 + 1;
        int cur = s == ui.slot_cur, in_use = s == set.song;
        cv_round(x, y, 116, 13, 3, cur ? K_SEL_T : K_PANEL);
        itoa2((uint32_t)s + 1u, b);
        cv_text(x + 4, y, &FONT_XS, b, in_use ? K_ACC : K_DIM);
        if (i->used) {
            b[0] = 0;                           /* bars and notes ("4b 120n") */
            itoa_s(i->bars, b);
            q = cat(b + str_len(b), "b ");
            itoa_s(i->nev, q);
            cat(q + str_len(q), "n");
            cv_text(x + 22, y, &FONT_XS, b, cur ? K_TEXT : K_DIM);
        } else {
            cv_text(x + 22, y, &FONT_XS, "empty", K_DIM);
        }
        if (in_use)
            cv_round(x + 116 - 9, y + 4, 5, 5, 2, song_dirty() ? K_ACC : K_PLAYC);
    }
    b[0] = 0;
    q = cat(b, "page ");
    itoa_s(first / 16 + 1, q);
    q = cat(q + str_len(q), "/");
    itoa_s(SEQ_NSONGS / 16, q);
    q = cat(q + str_len(q), "   free ");
    itoa_s((int32_t)(plat_song_free() * PLAT_SECTOR_BYTES / 1024u), q);
    q = cat(q + str_len(q), " of ");
    itoa_s((int32_t)(plat_song_sectors() * PLAT_SECTOR_BYTES / 1024u), q);
    cat(q + str_len(q), " KB");
    cv_text(6, 114, &FONT_XS, b, K_DIM);
    help_text(4, 128, &FONT_XS, SONGS_HELP, K_DIM, 1);    /* 4 px margins: the help is a little wider */
}

#define SETUP_HELP1 "[GLO] voices, click, lights, colours"
#define SETUP_HELP2 "[GLO] MIDI settings"
#define UPDATE_HELP "[OCT-] + [OCT+] held 5 s: update mode"
static void draw_setup(void)
{
    char b[40], *q;
    cv_text(8, 4, &FONT_B, "XA " OM_VERSION, K_TEXT);
    cv_text(8, 24, &FONT_XS, "XA synth + sequencer, 16 tracks", K_DIM);
    b[0] = 0;
    q = cat(b, "CPU ");
    itoa_s((int32_t)plat_cpu_pct(), q);
    q = cat(q + str_len(q), "%   voices ");
    itoa_s(gm_voices_used, q);
    q = cat(q + str_len(q), "+");
    itoa_s(gm_drums_used, q);
    q = cat(q + str_len(q), "   xruns ");
    itoa_s((int32_t)plat_xruns(), q);
    cv_text(8, 48, &FONT_S, b, K_TEXT);
    b[0] = 0;
    q = cat(b, "song ");
    itoa_s(seq_song.nev, q);
    q = cat(q + str_len(q), " notes, ");
    itoa_s((int32_t)song_bytes(&seq_song), q);
    cat(q + str_len(q), " B");
    cv_text(8, 70, &FONT_S, b, K_DIM);
    help_text(8, 96, &FONT_XS, ui.kpage[V_SETUP] ? SETUP_HELP2 : SETUP_HELP1, K_DIM, 1);
    help_text(8, 112, &FONT_XS, UPDATE_HELP, K_DIM, 1);
}

static void draw_main(void)
{
    uint32_t h = main_sig();
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    cv_begin(240, MAIN_H, K_BG);
    switch (ui.view) {
    case V_SONG: draw_song(); break;
    case V_TRACK: draw_track(); break;
    case V_MIX: draw_mix(); break;
    case V_SONGS: draw_songs(); break;
    case V_BAR: draw_bar(); break;
    default: draw_setup(); break;
    }
    cv_blit(0, MAIN_Y);
}

static void draw_knobs(void)
{
    const uint8_t *kn = view_knobs();
    uint32_t h = hash(hash(2166136261u, ui.view | (uint32_t)ui.kpage[ui.view] << 4 | (uint32_t)ui.touched << 8 |
                                            (uint32_t)set.theme << 16 | (uint32_t)moving() << 24), seq_sel), i;
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)knob_get(kn[i]));
    h = hash(hash(h, (uint32_t)now_touch), sel_trk()->prog);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    cv_round(4, 2, 232, KNB_H - 6, 6, K_PANEL);
    if (now_touch && ui.touched == 4 && !is_drum(sel_trk())) {   /* the ALGORITHM knob: the program, whole */
        char b[32], *q;
        b[0] = 0;
        itoa_s(sel_trk()->prog + 1, b);
        q = cat(b + str_len(b), " ");
        cat(q, gm_prog_name(sel_trk()->prog));
        text_c(120, 8, &FONT_XS, "PROGRAM", K_DIM);
        text_c(120, 26, &FONT_M, b, K_ACC);
        cv_blit(0, KNB_Y);
        return;
    }
    for (i = 0; i < 4; i++) {
        int k = kn[i], lo, hi, v;
        int32_t x = (int32_t)i * 60, cx = x + 30, bw;
        int hot = now_touch && ui.touched == (int)i;
        char t[24];
        if (k == K_NONE)
            continue;
        if (i)
            cv_rect(x, 14, 1, KNB_H - 30, K_LINE);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        text_c(cx, 6, &FONT_XS, knob_name(k), hot ? K_TEXT : K_DIM);
        t[0] = 0;
        knob_text(k, v, t);
        {
            const char *q = t;
            int lower = 0;
            for (; *q; q++)
                lower |= *q >= 'a' && *q <= 'z';
            if (lower || text_w(&FONT_M, t) > 56)
                text_c(cx, 26, &FONT_B, t, hot ? K_ACC : K_TEXT);
            else
                text_c(cx, 22, &FONT_M, t, hot ? K_ACC : K_TEXT);
        }
        bw = hi > lo ? (int32_t)(44 * (v - lo) / (hi - lo)) : 0;
        cv_round(cx - 22, 50, 44, 6, 3, K_LINE);
        if (lo < 0) {
            int32_t m = cx - 22 + 44 * (0 - lo) / (hi - lo), e = cx - 22 + bw;
            cv_round(e < m ? e : m, 50, (e < m ? m - e : e - m) + 6, 6, 3, hot ? K_ACC : K_SELC);
        } else if (bw) {
            cv_round(cx - 22, 50, bw < 6 ? 6 : bw, 6, 3, hot ? K_ACC : K_SELC);
        }
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0;
    static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_EDIT, B_FX, B_SEL, B_GLO, B_HOME};
    int blink = (ui.frame / 8u) & 1u;
    if (!(ui.view == V_BAR && seq_loop && blink))   /* the bar view's loop: HOME blinks */
        b |= 1u << VIEW_BTN[ui.view];
    if (moving())                               /* MOVE mode: SEL lit */
        b |= 1u << B_SEL;
    if (seq_playing && !seq_counting)
        b |= seq_tick % SEQ_PPQN < SEQ_PPQN / 2 ? 1u << B_PLAY : 0u;
    if (seq_rec && (!seq_counting || blink))
        b |= 1u << B_REC;
    if (seq_step)
        b |= 1u << B_SEQ;
    if (sel_trk()->mute)
        b |= 1u << B_ENV;
    if (sel_trk()->solo)
        b |= 1u << B_LFO;
    if (seq_undo_ok && !seq_step)
        b |= 1u << B_ARP;
    if (song_dirty())
        b |= blink ? 1u << B_SAVE : 0u;
    if (ui.oct < 0)
        b |= 1u << B_OCTDN;
    if (ui.oct > 0)
        b |= 1u << B_OCTUP;
    k = ui.keys;
    if (!set.leds) {
        b = 0;
        k = 0;
    }
    plat_play_red(seq_rec);
    plat_glow(set.leds);
    plat_leds(b, k);
#if SMK_KNOBS
    smk_pads();
    plat_smk_leds((ui.arp_on ? 1u << SMK_B_ARP : 0u) | (ui.arp_page ? 1u << SMK_B_RIGHT : 0u) |
                  (ui.fbank ? 1u << SMK_B_FADER_BANK : 0u) | (ui.kbank ? 1u << SMK_B_KNOB_BANK : 0u));
#endif
}

/* the settings save by themselves, a few seconds after a change, when nothing is touched and the
 * sequencer is stopped (a flash erase silences the audio for a moment) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    if (!ui.set_dirty || seq_playing || ui.btn || ui.keys || plat_ms() - ui.act_t < AUTOSAVE_QUIET)
        return;
    if (settings_save() == 0)
        ui.set_dirty = 0;
}

void ui_init(void)
{
    uint8_t keep = seq_sel;
    memset(&ui, 0, sizeof ui);
    ui.touched = -1;
    ui.saved_changes = seq_changes;
    ui.slot_cur = set.song;
    memset(ui.snd, 64, sizeof ui.snd);
    ui.arp_mode = ARP_UP;
    ui.arp_oct = 1;
    ui.arp_rate = 3;                            /* 1/16 */
    ui.arp_gate = 50;
    memset(&arp, 0, sizeof arp);
    seq_sel = keep;
    thm = &THEME[set.theme < NTHEMES ? set.theme : 0];
    lcd_fill(0, 0, 240, 240, K_BG);
}

static void bar_follow(void)                    /* step recording off the bar: the page goes with it */
{
    if (ui.view == V_BAR && seq_step && seq_idle() && seq_step_tick / SEQ_BAR != (uint32_t)bar_cur() &&
        seq_step_tick / SEQ_BAR < seq_song.bars)
        ui.bar = (uint8_t)(seq_step_tick / SEQ_BAR);
}

void ui_frame(void)
{
    input();
    bar_follow();
    pending();
    autosave();
    draw_header();
    draw_main();
    draw_knobs();
    leds();
    ui.frame++;
}

void ui_input_only(void) { input(); }

#ifdef OM_HOST
/* the host's "fitcheck": every knob's name and value, the families beside a track's note count, the
 * lines of help, in the room the screen gives them. Prints what does not fit; returns how many. */
static int fit1(const char *what, const felucca_font_t *f, const char *t, int32_t room)
{
    int32_t w = help_text(0, 0, f, t, 0, 0);
    if (w <= room)
        return 0;
    printf("does not fit: %s \"%s\" %d px, room %d\n", what, t, (int)w, (int)room);
    return 1;
}
int ui_fit_check(void)
{
    int bad = 0, k, v, lo, hi, p;
    char t[48];
    uint8_t keep = seq_song.bars;
    seq_song.bars = SEQ_MAXBARS;                 /* the widest the values get */
    for (k = K_TEMPO; k <= K_START; k++) {
        const char *q;
        int lower;
        bad += fit1("knob name", &FONT_XS, knob_name(k), 58);
        knob_range(k, &lo, &hi);
        if (k == K_STEP || k == K_START)
            hi = SEQ_BAR / 6;
        for (v = lo; v <= hi; v++) {
            t[0] = 0;
            knob_text(k, v, t);
            for (q = t, lower = 0; *q; q++)
                lower |= *q >= 'a' && *q <= 'z';
            if (lower || text_w(&FONT_M, t) > 56)   /* as draw_knobs: the big font, else the bold */
                bad += fit1("knob value", &FONT_B, t, 58);
        }
    }
    seq_song.bars = keep;
    for (p = 0; p < 128; p += 8)                 /* TRACK: the family, then the notes at the right */
        bad += fit1("family (TRACK)", &FONT_S, gm_family_name(p), 232 - 16 - text_w(&FONT_S, "8192 notes"));
    bad += fit1("BAR help", &FONT_XS, BAR_HELP1, 228);
    bad += fit1("BAR help", &FONT_XS, BAR_HELP2, 228);
    bad += fit1("MOVE help", &FONT_XS, MOVE_HELP1, 228);
    bad += fit1("MOVE help", &FONT_XS, MOVE_HELP2, 228);
    bad += fit1("SONGS help", &FONT_XS, SONGS_HELP, 232);
    bad += fit1("step help", &FONT_XS, SEQ_HELP, 226);
    bad += fit1("SETUP help", &FONT_XS, SETUP_HELP1, 228);
    bad += fit1("SETUP help", &FONT_XS, UPDATE_HELP, 228);
    bad += fit1("message", &FONT_B, "NOT SAVED [SEL] LOAD ANYWAY", 224);
    bad += fit1("message", &FONT_B, "DELETE SONG? HOLD [ARP] AGAIN", 224);
    bad += fit1("SONGS row", &FONT_XS, "128b 8192n", 116 - 22 - 10);
    bad += fit1("SETUP", &FONT_S, "CPU 100%   voices 48+16   xruns 9999", 232);
    bad += fit1("SETUP", &FONT_S, "song 8192 notes, 32768 B", 232);
    bad += fit1("SONGS free", &FONT_XS, "page 4/4   free 281 of 281 KB", 228);
    return bad;
}
#endif
