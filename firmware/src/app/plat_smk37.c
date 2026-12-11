/* SPDX-License-Identifier: GPL-3.0-only */
/* XA347 platform on the M-Vave SMK-37 Pro: plat.h over the SMK input HAL (hal/smk_input.h, from genkigenki's
 * Felucca smk37 layer), the panel map, USB rings and storage. Part of the unity build (main.c), after the HAL,
 * usb.c, storage.c, lcd.c and panel.c; replaces plat_fm1.c. By Luxman, with Claude.
 *
 * The controls (smk37-port.yaml): the 14 FM-1 buttons on the SMK's printed ones (panel.c PANEL_DEFAULT), the
 * FM-1's knobs on K1..K8 (K1 the MASTER pot as a virtual one, K2 SELECT, K3 ALGORITHM, K4 PRESETS, K5..K8
 * KNOB 1..4), the middle 27 keys the FM-1's; the SMK's own: the 10 outer keys, the 16 pads, the 4 faders, the
 * wheels, KNOB BANK, FADER BANK, < and > (plat.h SMK_*; the app decides what they do, ui.c). */

uint32_t plat_ms(void) { return fm1_ms; }

uint32_t plat_buttons(void)
{
    uint32_t raw = fm1_in.buttons, out = 0, i;
    for (i = 0; i < NB; i++)
        if (raw & (1u << panel.btn[i]))
            out |= 1u << i;
    return out;
}

/* the SMK's own buttons (smk_input.h ids 0..3), unless HARDWARE CALIBRATION gave one an FM-1 label */
static int smk_btn_free(uint32_t id)
{
    uint32_t b;
    for (b = 0; b < NB; b++)
        if (panel.btn[b] == id)
            return 0;
    return 1;
}
uint32_t plat_smk_buttons(void)
{
    static const uint8_t ID[SMK_NB] = {SMK_BTN_KNOB_BANK, SMK_BTN_FADER_BANK, SMK_BTN_LEFT, SMK_BTN_RIGHT, 6};   /* 6: ARP */
    uint32_t raw = fm1_in.buttons, out = 0, i;
    for (i = 0; i < SMK_NB; i++)
        if ((raw & (1u << ID[i])) && smk_btn_free(ID[i]))
            out |= 1u << i;
    return out;
}

uint32_t plat_keys(void) { return fm1_in.notes & ((1u << NKEYS) - 1u); }
int plat_key_vel(int key)
{
    return key >= 0 && key < (int)NKEYS ? fm1_in.key_vel[SMK_KEY_F3 + (uint32_t)key] : 0;
}
int32_t plat_outer_key(void) { return smk_extkey_take(); }
int32_t plat_pad(void) { return smk_pad_take(); }

int32_t plat_enc(int role)
{
    if (role < 0 || role >= NE)
        return 0;
    return fm1_enc_take(panel.enc[role]) * panel.dir[role];
}

static volatile uint32_t master_q12 = 2048;
uint32_t plat_master(void) { return master_q12; }

/* the battery: the SMK's divider reads on mux C, its levels not measured yet: a bolt over USB, else nothing */
static int32_t batt_raw;
int plat_battery(void)
{
    if (usb.config && !usb.suspended)
        return 4;
    return -1;
}

/* the faders: their readings settle in the first frames after power-on */
int plat_fader(int i)
{
    if (i < 0 || i > 3 || fm1_in.frames < 200u)
        return -1;
    return fm1_in.fader[i];
}

/* the wheels (mux C addresses 4 = pitch, 5 = mod), self-calibrating as genkigenki's layer (main.c smk_wheels):
 * the pitch wheel's rest is its centre, taken at power-on and followed slowly while it rests; each range grows
 * to what the wheel has reached (the travel is short: raw ~445..640 pitch, ~474..629 mod on a unit). Called
 * often (plat_bend), so the centre's drift follows in time */
static int32_t smk_bend14, smk_modw7;
static void smk_wheels(void)
{
    enum { DEAD = 12, SPAN0 = 80, MOD_LO = 485, MOD_HI = 615 };
    static int32_t pc, plo, phi, mlo, mhi, rest;
    int32_t p = fm1_in.wheel[0], m = fm1_in.wheel[1], d, b, mw;
    if (fm1_in.frames < 300u)                       /* (the readings settle) */
        return;
    if (!pc) {
        pc = p;
        plo = p - SPAN0;
        phi = p + SPAN0;
        mlo = m < MOD_LO ? m : MOD_LO;
        mhi = m > MOD_HI ? m : MOD_HI;
    }
    if (p < plo)
        plo = p;
    if (p > phi)
        phi = p;
    if (m < mlo)
        mlo = m;
    if (m > mhi)
        mhi = m;
    d = p - pc;
    if (d > -DEAD && d < DEAD) {
        b = 0;
        if (++rest > 200) {                          /* resting: the centre follows a slow drift */
            pc += d > 0 ? 1 : d < 0 ? -1 : 0;
            rest = 0;
        }
    } else {
        rest = 0;
        b = d > 0 ? (d - DEAD) * 8191 / (phi - pc - DEAD > 1 ? phi - pc - DEAD : 1)
                  : (d + DEAD) * 8192 / (pc - plo - DEAD > 1 ? pc - plo - DEAD : 1);
        b = clamp(b, -8192, 8191);
    }
    mw = mhi - m <= DEAD ? 0 : (mhi - m - DEAD) * 127 / (mhi - mlo - DEAD > 1 ? mhi - mlo - DEAD : 1);
    smk_bend14 = b;
    smk_modw7 = clamp(mw, 0, 127);
}
int plat_bend(void)
{
    smk_wheels();
    return (int)smk_bend14;
}
int plat_modw(void) { return (int)smk_modw7; }

/* ---------------------------------------------------------------- LEDs --- */
/* the 18 button LEDs are on / off (no glow level); PLAY (SEQ PLAY) lights green, its red LED (18) while
 * recording. The note keys have no LEDs on the SMK */
static void led_pos_init(void) {}
void plat_glow(int on) { (void)on; }
static uint8_t play_red;
void plat_play_red(int red) { play_red = (uint8_t)(red != 0); }
static uint32_t smk_lit;
void plat_smk_leds(uint32_t lit) { smk_lit = lit; }
void plat_leds(uint32_t buttons, uint32_t keys)
{
    uint8_t l[SMK_NLED] = {0};
    uint32_t i;
    (void)keys;
    for (i = 0; i < NB; i++) {
        uint32_t id = panel.btn[i];
        if (!((buttons >> i) & 1u) || id >= SMK_NLED)
            continue;
        if (i == B_PLAY && play_red)
            l[18] = 1;                               /* SEQ PLAY's red */
        else
            l[id] = 1;
    }
    {
        static const uint8_t ID[SMK_NB] = {SMK_BTN_KNOB_BANK, SMK_BTN_FADER_BANK, SMK_BTN_LEFT, SMK_BTN_RIGHT, 6};
        for (i = 0; i < SMK_NB; i++)
            if ((smk_lit >> i & 1u) && smk_btn_free(ID[i]))
                l[ID[i]] = 1;
    }
    for (i = 0; i < SMK_NLED; i++)
        fm1_led[i] = l[i];
}

/* The 16 RGB pads: WS2812-class LEDs on SPI1 group B (PC10), one SPI byte per LED bit (0xF0 = 1, 0xC0 = 0, MSB
 * first, GRB), 250 zero bytes of reset first (~300 us: the stock firmware's 43 us are too short for newer parts,
 * a glitch at the pin switch would then shift the chain by one). The frame goes out between screen transfers (LCD
 * CS high), blocking ~0.8 ms, and only when a colour changed (genkigenki's layer, lcd.c padled_*). */
#define PADLED_N 16u
#define PADLED_LATCH 250u
static uint8_t padled_buf[PADLED_LATCH + PADLED_N * 24u];
static uint32_t padled_grb[PADLED_N];
static uint8_t padled_dirty = 1;
/* hardware pad (0..7 top row, 8..15 bottom row, left to right) -> its place in the chain (stock table) */
static const uint8_t PADLED_SLOT[PADLED_N] = {0, 15, 14, 13, 12, 11, 10, 9, 1, 2, 3, 4, 5, 6, 7, 8};

void plat_pad_rgb(int pad, uint32_t rgb)
{
    uint32_t c = (rgb >> 8 & 0xFFu) << 16 | (rgb >> 16 & 0xFFu) << 8 | (rgb & 0xFFu);   /* -> GRB */
    if (pad >= 0 && pad < (int)PADLED_N && padled_grb[pad] != c) {
        padled_grb[pad] = c;
        padled_dirty = 1;
    }
}

void plat_pads_flush(void)
{
    uint32_t p, i;
    if (!padled_dirty)
        return;
    padled_dirty = 0;
    for (p = 0; p < PADLED_N; p++) {
        uint8_t *o = padled_buf + PADLED_LATCH + PADLED_SLOT[p] * 24u;
        for (i = 0; i < 24u; i++)
            o[i] = (padled_grb[p] >> (23u - i)) & 1u ? 0xF0u : 0xC0u;
    }
    lcd_sync();
    fm1_padled_send(padled_buf, sizeof padled_buf);
    fm1_lcd_wait();
    fm1_padled_done();
}

/* MIDI: Felucca's rings carry 4-byte USB-MIDI event packets, byte 0 = cable / CIN */
int plat_midi_in(uint32_t *pkt)
{
    if (mi_r == mi_w)
        return 0;
    *pkt = midi_in_q[mi_r % MQ];
    mi_r++;
    return 1;
}
void plat_midi_out(uint32_t pkt) { midi_out_event(pkt); }
/* the sequencer's MIDI out (from the render): a USB-MIDI packet, cable 0, CIN = the status's high nibble
 * (system real-time: CIN 0xF) */
void seq_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t cin = st >= 0xF0u ? 0xFu : st >> 4;
    plat_midi_out(cin | st << 8 | d1 << 16 | d2 << 24);
}

#include "plat_store.c"

static volatile uint32_t audio_cpu_pct, audio_xruns;
uint32_t plat_cpu_pct(void) { return audio_cpu_pct; }
uint32_t plat_xruns(void) { return audio_xruns; }
