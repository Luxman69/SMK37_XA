/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host test of firmware/src/storage.c against a simulated NOR flash:
 * erase -> 0xFF, program can only clear bits, page writes must not wrap. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static uint8_t nor[0x100000];
static int fail_after = -1;            /* torn-write injection: stop after N programs */

#include "../firmware/hal/fm1_flash_map.h"   /* XA347: the SMK-37 map (BOARD_SMK37 1), its allow-list and guard */
static int guard_bad;                  /* an erase / program the RAM driver would refuse */
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase_raw(uint32_t off)
{
    if (!FL_GUARD(off, 4096u)) {
        printf("erase refused at %#x\n", off);
        guard_bad++;
        return -1;
    }
    memset(nor + off, 0xFF, 4096);
    return 0;
}
static void st_stock_release(void);
static int st_erase(uint32_t off)      /* as main.c: the stock marker goes before the first erase in USRFLASH */
{
    if (off >= FL_SMP_LO && off < FL_SMP_HI)
        st_stock_release();
    return st_erase_raw(off);
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    if (!FL_GUARD(off, n)) {
        printf("program refused at %#x\n", off);
        guard_bad++;
        return -1;
    }
    if (fail_after == 0)
        return -9;
    if (fail_after > 0)
        fail_after--;
    if ((off & 0xFFu) + n > 256u) {
        printf("page wrap at %#x\n", off);
        exit(1);
    }
    for (i = 0; i < n; i++)
        nor[off + i] &= s[i];
    return 0;
}
#include "../firmware/src/app/plat.h"     /* FM1-GM: the object map */
#include "../firmware/src/storage.c"
#define OBJ_PROJECT0 OBJ_PANEL                 /* FM1-GM: the objects are the settings and the panel */
#define OBJ_SETTINGS OBJ_SET

static int check(const char *what, int ok)
{
    printf("%-46s %s\n", what, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}

/* the song store: a song is bytes, here a pattern from a seed */
static uint32_t fill_seed;
static void fill(uint8_t *dst, uint32_t from, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        dst[i] = (uint8_t)((from + i) * 7u + fill_seed * 13u + ((from + i) >> 9));
}
static int song_is(uint32_t slot, uint32_t seed, uint32_t len)   /* slot holds that song: 1 */
{
    uint32_t i;
    uint8_t want;
    if (ss_open(slot))
        return 0;
    for (i = 0; i < len; i++) {
        int c = ss_getc();
        fill_seed = seed;
        fill(&want, i, 1);
        if (c != want)
            return 0;
    }
    return ss_getc() == -1;
}
static int save(uint32_t slot, uint32_t seed, uint32_t len)
{
    fill_seed = seed;
    return ss_save(slot, len, fill, 4, 120, len / 3);
}

static int song_store_tests(void)
{
    int bad = 0, rc;
    uint32_t i, n;
    memset(nor, 0xFF, sizeof nor);
    ss_scan();
    bad += check("songs: an empty store", ss_free_sectors() == SS_NSEC && ss_open(0) < 0);
    bad += check("a small song saves", save(3, 1, 500) == 0 && song_is(3, 1, 500));
    bad += check("... in one sector", ss_info[3].nsec == 1 && ss_info[3].bytes == 500 && ss_free_sectors() == SS_NSEC - 1);
    bad += check("a song of three sectors", save(7, 2, 3 * SS_PAY - 5) == 0 && song_is(7, 2, 3 * SS_PAY - 5));
    bad += check("an empty song (0 bytes)", save(9, 3, 0) == 0 && song_is(9, 3, 0) && ss_info[9].used);
    ss_scan();                                   /* a reboot */
    bad += check("after a reboot: all three", song_is(3, 1, 500) && song_is(7, 2, 3 * SS_PAY - 5) && song_is(9, 3, 0) &&
                                              ss_info[7].nsec == 3 && ss_info[7].tempo == 120 && !ss_info[4].used);
    bad += check("a resave replaces it", save(7, 4, SS_PAY + 1) == 0 && song_is(7, 4, SS_PAY + 1));
    ss_scan();
    bad += check("... and frees the old sectors", song_is(7, 4, SS_PAY + 1) && ss_free_sectors() == SS_NSEC - 4);
    for (n = 1; n < 40; n++) {                   /* torn after n programs: the song before stays */
        fail_after = (int)n;
        save(7, 5, 2 * SS_PAY + 100);
        fail_after = -1;
        ss_scan();
        if (!song_is(7, 4, SS_PAY + 1) && !song_is(7, 5, 2 * SS_PAY + 100)) {
            printf("  torn after %u programs: neither song\n", n);
            bad++;
            break;
        }
        if (song_is(7, 5, 2 * SS_PAY + 100) && n < 17u + 17u + 2u) {   /* parts of 17 programs (16 payload pages, the header) and 2 */
            printf("  torn after %u programs: the new song, too early\n", n);
            bad++;
            break;
        }
        if (save(7, 4, SS_PAY + 1) != 0)
            bad++;
    }
    bad += check("torn saves keep the song before", n == 40 && song_is(3, 1, 500));
    for (i = 0; i < SS_NSEC; i++)                /* bit rot in song 3 */
        if (ss_slot[i] == 3)
            nor[ss_addr(i) + SS_HDR + 3] ^= 0x01;
    ss_scan();
    bad += check("a rotten song is gone, the others stay", !ss_info[3].used && song_is(7, 4, SS_PAY + 1));
    bad += check("delete", save(3, 6, 100) == 0 && save(3, 7, 200) == 0 && ss_delete(3) == 0 && ss_open(3) < 0);
    ss_scan();
    bad += check("... stays deleted (no older copy comes back)", !ss_info[3].used && ss_open(3) < 0);
    memset(nor, 0xFF, sizeof nor);
    ss_scan();
    for (i = 0; i < SS_NSLOTS && (rc = save(i, i, 2000)) == 0; i++)
        ;
    bad += check("64 small songs fit", i == SS_NSLOTS && ss_free_sectors() == SS_NSEC - SS_NSLOTS);
    bad += check("one too big for what is free is refused", save(0, 9, (SS_NSEC - SS_NSLOTS) * SS_PAY + 1) == -10 &&
                                                          song_is(0, 0, 2000));
    bad += check("one that just fits", save(0, 9, (SS_NSEC - SS_NSLOTS) * SS_PAY) == 0 &&
                                       song_is(0, 9, (SS_NSEC - SS_NSLOTS) * SS_PAY));
    for (i = 1; i < SS_NSLOTS; i++)
        ss_delete(i);
    bad += check("one song in (almost) the whole store", save(0, 10, (SS_NSEC - 8) * SS_PAY) == 0);
    ss_scan();
    bad += check("... loads", song_is(0, 10, (SS_NSEC - 8) * SS_PAY));
    {   /* the erases spread: many saves of one small song wear every sector about the same */
        static uint32_t erases[0x100];
        uint32_t lo = 0xFFFFFFFFu, hi = 0;
        memset(nor, 0xFF, sizeof nor);
        ss_scan();
        for (i = 0; i < 20u * SS_NSEC; i++) {
            uint32_t k;
            save(1, i, 300);
            for (k = 0; k < SS_NSEC; k++)
                if (ss_slot[k] == 1 && ss_gseq[k] == ss_cur[1])
                    erases[k]++;
        }
        for (i = 0; i < SS_NSEC; i++) {
            lo = erases[i] < lo ? erases[i] : lo;
            hi = erases[i] > hi ? erases[i] : hi;
        }
        bad += check("wear is spread over the sectors", lo >= 19 && hi <= 21);
    }
    return bad;
}

/* the SMK store's owner tag and the stock firmware's USRFLASH mapping */
static void stock_mapping(void)                /* the stock layout, as the stock firmware leaves it */
{
    uint32_t n;
    memset(nor + FL_SMP_LO, 0xFF, FL_STOCKTAG_HI - FL_SMP_LO);
    nor[FL_SMP_LO] = 0xA3;
    nor[FL_SMP_LO + 1] = 0x3A;
    for (n = 0; n < 8u; n++)
        memset(nor + FL_SMP_LO + 0x1000u + n * 0x5000u, 0x42, 0x29E3);
    memcpy(nor + FL_STOCKTAG_OFF, "usrdata", 8);
}
static int owner_tests(void)
{
    int bad = 0;
    char got[8];
    uint32_t a, junk = 1;
    memset(nor, 0xFF, sizeof nor);
    stock_mapping();
    memset(nor + FL_DATA_LO, 0x5A, FL_DATA_HI - FL_DATA_LO);   /* the stock app's VM data */
    memset(nor + FL_CAL_LO, 0x77, FL_CAL_HI - FL_CAL_LO);      /* calibration: never touched */
    st_owner_check();
    for (a = FL_DATA_LO; a < FL_DATA_HI; a++)
        if (a >= ST_OWNER_OFF + 16u || a < ST_OWNER_OFF)
            junk &= nor[a] == 0xFF;
    bad += check("first start: the stock VM data is cleared", (int)junk && st_owner_cleared);
    bad += check("... the tag is written", !memcmp(nor + ST_OWNER_OFF, "SMK37DATAXA\0\0\0\0\0", 16));
    bad += check("... an intact stock mapping is kept", st_stock_intact());
    for (a = FL_CAL_LO, junk = 1; a < FL_CAL_HI; a++)
        junk &= nor[a] == 0x77;
    bad += check("... the calibration untouched", (int)junk);
    st_save(OBJ_SET, "kept", 4);
    st_owner_cleared = 0;
    st_owner_check();
    bad += check("tagged: the store stays", !st_owner_cleared && st_load(OBJ_SET, got, 4) == 4 && !memcmp(got, "kept", 4));
    ss_scan();
    for (a = 0; a < SS_NSEC && ss_addr(a) < FL_SMP_LO; a++)   /* fill the VM's song sectors */
        save(a % SS_NSLOTS, a, 3000);
    bad += check("the first song in USRFLASH releases the stock marker",
                 save(63, 99, 3000) == 0 && !st_stock_tagged() && song_is(63, 99, 3000));
    memcpy(nor + ST_OWNER_OFF, "SMK37DATAFELUCCA", 16);           /* another firmware's store */
    st_owner_check();
    bad += check("another firmware's tag: cleared, retagged", st_owner_cleared && st_load(OBJ_SET, got, 4) < 0 &&
                                                              !memcmp(nor + ST_OWNER_OFF, "SMK37DATAXA", 11));
    memset(nor + FL_SMP_LO, 0x33, 0x2000);                        /* the marker over something else */
    memcpy(nor + FL_STOCKTAG_OFF, "usrdata", 8);
    st_owner_check();
    bad += check("the marker over anything but the stock mapping: released", !st_stock_tagged());
    return bad;
}

int main(void)
{
    char a[600], b[600], got[600];
    int bad = 0, n;
    memset(nor, 0xFF, sizeof nor);
    memset(a, 'A', sizeof a);
    memset(b, 'B', sizeof b);
    bad += check("empty flash loads nothing", st_load(OBJ_PROJECT0, got, sizeof got) < 0);
    bad += check("save A", st_save(OBJ_PROJECT0, a, sizeof a) == 0);
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("load returns A", n == (int)sizeof a && !memcmp(got, a, sizeof a));
    bad += check("save B", st_save(OBJ_PROJECT0, b, sizeof b) == 0);
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("load returns B (newer seq)", n == (int)sizeof b && !memcmp(got, b, sizeof b));
    fail_after = 1;                                  /* payload page 1 written, the rest torn */
    st_save(OBJ_PROJECT0, a, sizeof a);
    fail_after = -1;
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("torn save keeps B", n == (int)sizeof b && !memcmp(got, b, sizeof b));
    fail_after = 3;                                  /* all payload pages, header torn */
    st_save(OBJ_PROJECT0, a, sizeof a);
    fail_after = -1;
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("header not written keeps B", n == (int)sizeof b && !memcmp(got, b, sizeof b));
    bad += check("save A again", st_save(OBJ_PROJECT0, a, sizeof a) == 0);
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("load returns A", n == (int)sizeof a && !memcmp(got, a, sizeof a));
    nor[st_sector(OBJ_PROJECT0, 0) + ST_PAYLOAD_OFF + 10] ^= 0x01;   /* bit rot in one copy */
    nor[st_sector(OBJ_PROJECT0, 1) + ST_PAYLOAD_OFF + 10] ^= 0x01;
    n = st_load(OBJ_PROJECT0, got, sizeof got);
    bad += check("both copies corrupt -> nothing", n < 0);
    bad += check("other objects untouched", st_load(OBJ_SET, got, sizeof got) < 0);
    bad += check("settings save/load",
                 st_save(OBJ_SETTINGS, "hello", 5) == 0 && st_load(OBJ_SETTINGS, got, 5) == 5 && !memcmp(got, "hello", 5));
    bad += check("CRC-32 is zlib's (check value 0xCBF43926)", st_crc32("123456789", 9) == 0xCBF43926u);
    memset(nor, 0xFF, sizeof nor);
    st_save(OBJ_PANEL, a, sizeof a);
    st_save(OBJ_PANEL, b, sizeof b);              /* B is newer, in the other copy */
    {
        st_hdr_t h;
        int cur = st_current(OBJ_PANEL, &h);
        nor[st_sector(OBJ_PANEL, (uint32_t)cur) + ST_PAYLOAD_OFF + 300] ^= 0x10;   /* rot in the newer copy */
    }
    n = st_load(OBJ_PANEL, got, sizeof got);
    bad += check("newer copy rotten -> the older one loads", n == (int)sizeof a && !memcmp(got, a, sizeof a));
    bad += check("save over the rotten copy", st_save(OBJ_PANEL, b, sizeof b) == 0);
    n = st_load(OBJ_PANEL, got, sizeof got);
    bad += check("... loads the new data", n == (int)sizeof b && !memcmp(got, b, sizeof b));
    nor[st_sector(OBJ_PANEL, 0) + 8] ^= 0x01;    /* both headers broken */
    nor[st_sector(OBJ_PANEL, 1) + 8] ^= 0x01;
    bad += check("both headers broken -> nothing", st_load(OBJ_PANEL, got, sizeof got) < 0);
    bad += song_store_tests();
    {   /* XA347 map: the objects, the owner tag and the song sectors fill FL_DATA (0x9D000..0xBAFFF) and FL_SMP
         * (0xC2000..0xE9FFF) exactly, with no overlaps; nothing in a protected range */
        static uint8_t owner[0x100];             /* by sector */
        uint32_t o, c, i, ok = 1;
        memset(owner, 0, sizeof owner);
        for (o = 0; o < OBJ_NOBJ; o++)
            for (c = 0; c < 2; c++) {
                uint32_t a0 = st_sector(o, c);
                if (!FL_STORE_OK(a0, 4096) || owner[a0 >> 12]++)
                    ok = 0;
            }
        for (i = 0; i < SS_NSEC; i++) {
            uint32_t a0 = ss_addr(i);
            if (!FL_STORE_OK(a0, 4096) || !FL_GUARD(a0, 4096) || owner[a0 >> 12]++)
                ok = 0;
        }
        if (owner[ST_OWNER_OFF >> 12]++)
            ok = 0;
        for (i = 0; i < 0x100u; i++)             /* every sector of FL_DATA and FL_SMP used, nothing else */
            if (owner[i] != ((i >= (FL_DATA_LO >> 12) && i < (FL_DATA_HI >> 12)) ||
                             (i >= (FL_SMP_LO >> 12) && i < (FL_SMP_HI >> 12))))
                ok = 0;
        bad += check("objects, songs in the data areas, no overlaps", (int)ok);
    }
    bad += owner_tests();
    bad += check("no erase / program outside the allow-list", guard_bad == 0);
    printf("%s\n", bad ? "STORAGE TEST FAILED" : "storage test passed");
    return bad != 0;
}
