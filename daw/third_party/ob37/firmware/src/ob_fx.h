/* SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-ours-blanc */
/* ob_fx.h — the ours-blanc effects, shared by every ours-blanc music app (OURS-BLANC 37 firmware, iOS / Mac apps and
 * plug-ins, web, handhelds). Written for OURS-BLANC 37 (the SMK-37 Pro firmware) and moved here unchanged: at
 * 44.1 kHz it gives the keyboard's sound bit for bit.
 *
 * Copyright (C) 2026 Yusuke Omura (ours-blanc). Inside OURS-BLANC 37 it is under the GPL-3.0 like the rest of that
 * firmware; ours-blanc's own apps use it under ours-blanc's own terms.
 *
 * The chain:   INSERT (one per source: DRIVE -> WAH -> PHASER, mono; then EQ) -> sends ->
 *              ROOM   (shared: CHORUS -> DELAY (PING-PONG / REVERSE) -> REVERB (ROOM HALL PLATE SPRING SHIMMER))
 * Knobs are 0..127 bytes, as on the keyboard (OBFX_* indices below). Samples are int32 at the keyboard's level
 * (about +-16000 full scale; ob_fx_chain.h does float). Header only, C99, no allocation, no libc.
 *
 * Sample rate: the room and the inserts take the rate (obfx_room_clear, obfx_ins_consts). At 44100 everything is the
 * keyboard's; at other rates the times, rates and filter corners are scaled to match. The buffers are sized for
 * 44.1 / 48 kHz; define OBFX_SCALE 2 (3, 4) before including for up to 88.2 (132, 176) kHz; ob_fx_chain.h uses 3.
 *
 * Tables: FCOEF (a state-variable filter's f per MIDI note, Q15, 2x oversampled) and LFOINC (per OBFX_LFO_DIV
 * samples): define OBFX_FCOEF / OBFX_LFOINC to use your own copies (the firmware's ob_tables.h), else ob_fx_tables.h. */
#ifndef OB_FX_H
#define OB_FX_H
#include <stdint.h>

#define OBFX_VERSION "1.1.0"                     /* the sound: OURS-BLANC 37 2.0 (with REVERSE DELAY) */

#ifndef OBFX_SCALE
#define OBFX_SCALE 1u
#endif
#ifndef OBFX_POOL
#define OBFX_POOL                                 /* the firmware: a linker section for the big buffers */
#endif
#if !defined(OBFX_FCOEF) || !defined(OBFX_LFOINC)
#include "ob_fx_tables.h"
#endif
#ifndef OBFX_LFO_DIV
#define OBFX_LFO_DIV 32u                          /* LFOINC's step is per this many samples */
#endif

/* ---- the knobs (0..127 unless said) */
enum { OBFX_DRV, OBFX_GAIN, OBFX_TONE, OBFX_WAH, OBFX_WRATE, OBFX_WRES, OBFX_WRANGE,
       OBFX_PH, OBFX_PRATE, OBFX_CHO, OBFX_CRATE, OBFX_DTIME, OBFX_DFB, OBFX_DMIX,
       OBFX_RTYPE, OBFX_RSIZE, OBFX_RTONE, OBFX_RPRE, OBFX_RMIX, OBFX_NFX };
enum { OBFX_S_AMT, OBFX_S_INT, OBFX_NSH };       /* SHIMMER: AMOUNT, INTERVAL (0..5) */
enum { OBFX_EQ_LOW, OBFX_EQ_MID, OBFX_EQ_HIGH, OBFX_EQ_FREQ, OBFX_NEQ };   /* 64: flat */
enum { OBFX_DL_TYPE, OBFX_DL_TONE, OBFX_NDL };   /* DELAY: TYPE (0 PING-PONG, 1 REVERSE), TONE */
enum { OBFX_DRV_OFF, OBFX_DRV_OVERDRIVE, OBFX_DRV_DISTORT, OBFX_DRV_FUZZ, OBFX_DRV_BITCRUSH };
enum { OBFX_WAH_OFF, OBFX_WAH_AUTO, OBFX_WAH_TOUCH, OBFX_WAH_PEDAL };
enum { OBFX_REV_ROOM, OBFX_REV_HALL, OBFX_REV_PLATE, OBFX_REV_SPRING, OBFX_REV_SHIMMER };
enum { OBFX_RUN_CHORUS = 1, OBFX_RUN_DELAY = 2, OBFX_RUN_REVERB = 4 };

static const uint8_t OBFX_FX_DEF[OBFX_NFX] = {0, 40, 80, 0, 40, 70, 50, 0, 40, 50, 30, 60, 50, 40, 1, 70, 64, 20, 45};
static const uint8_t OBFX_FX_MAX[OBFX_NFX] = {4, 127, 127, 3, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 4, 127, 127, 127, 127};
static const uint8_t OBFX_SH_DEF[OBFX_NSH] = {60, 0}, OBFX_SH_MAX[OBFX_NSH] = {127, 5};
static const uint8_t OBFX_EQ_DEF[OBFX_NEQ] = {64, 64, 64, 64};
static const uint8_t OBFX_DL_DEF[OBFX_NDL] = {0, 55}, OBFX_DL_MAX[OBFX_NDL] = {1, 127};
#ifdef OBFX_NAMES
static const char *const OBFX_FX_NAME[OBFX_NFX] = {"DRIVE", "GAIN", "TONE", "WAH", "WAH RATE", "WAH RESO", "WAH RANGE",
    "PHASER", "PH.RATE", "CHORUS", "CH.RATE", "DLY TIME", "DLY FDBK", "DLY MIX", "REVERB", "REV SIZE", "REV TONE",
    "PRE-DLY", "REV MIX"};
static const char *const OBFX_DRV_NAME[5] = {"OFF", "OVERDRIVE", "DISTORT", "FUZZ", "BITCRUSH"};
static const char *const OBFX_WAH_NAME[4] = {"OFF", "AUTO", "TOUCH", "PEDAL"};
static const char *const OBFX_REV_NAME[5] = {"ROOM", "HALL", "PLATE", "SPRING", "SHIMMER"};
static const char *const OBFX_SHI_NAME[6] = {"OCT UP", "5TH UP", "OCT+5TH", "2 OCT UP", "4TH UP", "OCT DOWN"};
static const char *const OBFX_DLT_NAME[2] = {"PING-PONG", "REVERSE"};
static const char *const OBFX_DSYNC_NAME[6] = {"1/16", "1/8T", "1/8", "1/8.", "1/4T", "1/4"};
static const char *const OBFX_EQ_NAME[OBFX_NEQ] = {"LOW", "MID", "HIGH", "MID FREQ"};
#endif

/* ---- the room's buffers (int16, as on the keyboard: 84 KB at OBFX_SCALE 1) */
#define OBFX_CBUF (2048u * OBFX_SCALE)            /* chorus: 46 ms */
#define OBFX_DBUF (16384u * OBFX_SCALE)           /* delay: 0.74 s a side, kept at half the rate */
#define OBFX_PDBUF (2048u * OBFX_SCALE)           /* the reverb's pre-delay: 46 ms */
#define OBFX_SHBUF (2048u * OBFX_SCALE)           /* SHIMMER's shifter line */
#define OBFX_CTOT ((1116u + 1188u + 1277u + 1356u) * OBFX_SCALE)
#define OBFX_ATOT ((556u + 441u + 579u + 464u) * OBFX_SCALE)
#define OBFX_STOT ((37u + 53u + 71u + 97u) * OBFX_SCALE)

static const uint16_t OBFX_CLEN[4] = {1116, 1188, 1277, 1356}, OBFX_ALEN[4] = {556, 441, 579, 464};
static const uint16_t OBFX_SLEN[4] = {37, 53, 71, 97};   /* SPRING: a dispersive chain (the chirp) */
static const uint8_t OBFX_DSYNC_Q[6] = {6, 8, 12, 18, 16, 24};   /* DLY TIME 0..5: of a quarter, in 24ths */
static const int32_t OBFX_SHRATE[6] = {65536, 32659, 130851, 196608, 21944, -32768};   /* (ratio - 1), Q16 */

/* the room's lines (big: on the keyboard in their own RAM) and its state (small). OBFX_LINES_VAR: the name of one
 * static obfx_lines_t this header then defines in OBFX_POOL (the keyboard: one room, addressed directly) */
typedef struct {
    int16_t cbuf[OBFX_CBUF], dbl[OBFX_DBUF], dbr[OBFX_DBUF], pdbuf[OBFX_PDBUF], shbuf[OBFX_SHBUF];
    int16_t comb[OBFX_CTOT], ap[OBFX_ATOT], sp[OBFX_STOT];
} obfx_lines_t;
typedef struct {
#ifndef OBFX_LINES_VAR
    obfx_lines_t *ln;                             /* (the keyboard: OBFX_LINES_VAR, no pointer) */
#endif
#ifndef OBFX_FIXED_RATE
    uint16_t coff[4], aoff[4], soff[4], alen[4], slen[4], cmax[4];   /* (the keyboard: all constant) */
#endif
    uint16_t comb_i[4], ap_i[4], sp_i[4];
    int32_t comb_lp[4];
    uint32_t cw, dw, pdw, cho_ph, sh_w, sh_ph, d_ph, rd_p;
    int32_t sh_out, sh_lp, sh_dc, d_in, d_pl, d_pr, d_cl, d_cr, dlp_l, dlp_r, rv_hp, rv_dcl, rv_dcr;
#ifndef OBFX_FIXED_RATE
    uint32_t fs, shmask;                          /* the rate; the shifter's window - 1 */
    int32_t rq;                                   /* 44100 / fs, Q15 (32768: the keyboard's rate) */
#endif
} obfx_room_t;
#ifdef OBFX_LINES_VAR
static obfx_lines_t OBFX_LINES_VAR OBFX_POOL;   /* (the one room's lines, defined here) */
#define OBFX_LN(r) ((void)(r), &OBFX_LINES_VAR)
#else
#define OBFX_LN(r) ((r)->ln)
#endif
#ifdef OBFX_FIXED_RATE                           /* the keyboard: 44.1 kHz only, the room's layout constant (no RAM) */
static const uint16_t OBFX_COFF_K[4] = {0, 1116u * OBFX_SCALE, 2304u * OBFX_SCALE, 3581u * OBFX_SCALE};
static const uint16_t OBFX_AOFF_K[4] = {0, 556u * OBFX_SCALE, 997u * OBFX_SCALE, 1576u * OBFX_SCALE};
static const uint16_t OBFX_SOFF_K[4] = {0, 37u * OBFX_SCALE, 90u * OBFX_SCALE, 161u * OBFX_SCALE};
#define OBFX_R_COFF(r, k) OBFX_COFF_K[k]
#define OBFX_R_AOFF(r, k) OBFX_AOFF_K[k]
#define OBFX_R_SOFF(r, k) OBFX_SOFF_K[k]
#define OBFX_R_ALEN(r, k) ((uint32_t)OBFX_ALEN[k])
#define OBFX_R_SLEN(r, k) ((uint32_t)OBFX_SLEN[k])
#define OBFX_R_CMAX(r, k) ((uint32_t)OBFX_CLEN[k] * OBFX_SCALE)
#define OBFX_R_RQ(r) 32768
#define OBFX_R_SHMASK(r) 2047u
#else
#define OBFX_R_COFF(r, k) ((r)->coff[k])
#define OBFX_R_AOFF(r, k) ((r)->aoff[k])
#define OBFX_R_SOFF(r, k) ((r)->soff[k])
#define OBFX_R_ALEN(r, k) ((r)->alen[k])
#define OBFX_R_SLEN(r, k) ((r)->slen[k])
#define OBFX_R_CMAX(r, k) ((r)->cmax[k])
#define OBFX_R_RQ(r) ((r)->rq)
#define OBFX_R_SHMASK(r) ((r)->shmask)
#endif

/* the room's settings for a block (obfx_room_consts) */
typedef struct {
    uint32_t rt, cinc, dt, pre, clen[4], drev;
    int32_t cdep, dfb, rfb, rd, rag, dtc, sh_fb, sh_wet, sh_rate, sdmix, srmix, chc;
} obfx_roomk_t;

/* an insert: DRIVE -> WAH -> PHASER, then EQ (state; obfx_insk_t: its settings) */
typedef struct { int32_t drv_lp, drv_hold, drv_cnt, w_lp, w_bp, w_env, ph_z[4], ph_y[4], ph_fb; uint32_t wah_ph, ph_ph; } obfx_ins_t;
typedef struct { uint32_t drv, wah, bits, hold, winc, pinc, on, any, eq; int32_t dg, dtone, wq, wlo, pmix, pfb, sens, pedal, cmix, dmix, rmix, el, em, eh, ef, ela, eha, rq; } obfx_insk_t;
typedef struct { int32_t lo[2], hi[2], sl[2], sb[2]; } obfx_eq_t;

/* ---- helpers */
static inline int16_t obfx_sat16(int32_t x) { return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
static inline int32_t obfx_soft_clip(int32_t x, int32_t lim)   /* a cubic soft clip to +-lim (x up to +-1.5 lim) */
{
    int32_t u, top = lim + (lim >> 1);
    if (x > top) x = top; else if (x < -top) x = -top;
    u = (x * (int32_t)(134217728u / (uint32_t)top)) >> 12;
    return (((3 * u - ((((u * u) >> 15) * u) >> 15)) >> 1) * lim) >> 15;
}
static inline int32_t obfx_tri(uint32_t ph) { uint32_t t = (ph & 0x80000000u) ? ~ph : ph; return (int32_t)(t >> 15) - 32768; }
#ifdef OBFX_FIXED_RATE                            /* the keyboard: always 44.1 kHz, no 64-bit division */
static inline uint32_t obfx_rq(uint32_t fs) { (void)fs; return 32768u; }
#else
static inline uint32_t obfx_rq(uint32_t fs) { return fs == 44100u || !fs ? 32768u : (uint32_t)((44100ull * 32768u + fs / 2u) / fs); }
#endif
/* a per-sample amount (a coefficient, an increment) at the keyboard's rate, for this rate */
static inline int32_t obfx_kc(int32_t rq, int32_t a) { return rq == 32768 ? a : (int32_t)(((int64_t)a * rq) >> 15); }   /* (shifts only) */
static inline uint32_t obfx_ku(int32_t rq, uint32_t a) { return rq == 32768 ? a : (uint32_t)(((uint64_t)a * (uint32_t)rq) >> 15); }
/* a number of samples at the keyboard's rate, for this rate */
#ifdef OBFX_FIXED_RATE
static inline uint32_t obfx_kn(const obfx_room_t *r, uint32_t n) { (void)r; return n; }
#else
static inline uint32_t obfx_kn(const obfx_room_t *r, uint32_t n) { return r->rq == 32768 ? n : (uint32_t)(((uint64_t)n * r->fs + 22050u) / 44100u); }
#endif

/* silence; also: set the rate and where the lines are (ln: an obfx_lines_t of the caller's) */
static void obfx_room_clear(obfx_room_t *r, obfx_lines_t *ln, uint32_t fs)
{
    /* (as the keyboard always did: the chorus' phase and the write positions run on; the lines are silent anyway) */
    uint32_t k, c = 0, a = 0, s = 0, cw = r->cw, dw = r->dw, pdw = r->pdw, cho = r->cho_ph;
    uint8_t *p = (uint8_t *)r;
    for (k = 0; k < sizeof *r; k++) p[k] = 0;
    p = (uint8_t *)ln;
    for (k = 0; k < sizeof *ln; k++) p[k] = 0;
#ifndef OBFX_LINES_VAR
    r->ln = ln;
#endif
    r->cw = cw & (OBFX_CBUF - 1u); r->dw = dw & (OBFX_DBUF - 1u); r->pdw = pdw & (OBFX_PDBUF - 1u); r->cho_ph = cho;
#ifndef OBFX_FIXED_RATE
    r->fs = fs ? fs : 44100u; r->rq = (int32_t)obfx_rq(r->fs);
    r->shmask = (r->fs > 132300u && OBFX_SCALE >= 4u ? 8192u : r->fs > 66150u && OBFX_SCALE >= 2u ? 4096u : 2048u) - 1u;
    for (k = 0; k < 4u; k++) {
        r->coff[k] = (uint16_t)c; r->aoff[k] = (uint16_t)a; r->soff[k] = (uint16_t)s;
        r->cmax[k] = (uint16_t)(OBFX_CLEN[k] * OBFX_SCALE);
        r->alen[k] = (uint16_t)obfx_kn(r, OBFX_ALEN[k]); if (r->alen[k] > OBFX_ALEN[k] * OBFX_SCALE) r->alen[k] = (uint16_t)(OBFX_ALEN[k] * OBFX_SCALE);
        r->slen[k] = (uint16_t)obfx_kn(r, OBFX_SLEN[k]); if (r->slen[k] > OBFX_SLEN[k] * OBFX_SCALE) r->slen[k] = (uint16_t)(OBFX_SLEN[k] * OBFX_SCALE);
        c += OBFX_CLEN[k] * OBFX_SCALE; a += OBFX_ALEN[k] * OBFX_SCALE; s += OBFX_SLEN[k] * OBFX_SCALE;
    }
#else
    (void)fs; (void)c; (void)a; (void)s;
#endif
}

static inline int32_t obfx_ap_step(obfx_room_t *r, uint32_t k, int32_t x, int32_t g)   /* a Schroeder allpass, g Q15 */
{
    int16_t *b = OBFX_LN(r)->ap + OBFX_R_AOFF(r, k);
    int32_t d = b[r->ap_i[k]], y = d - ((x * g) >> 15);
    b[r->ap_i[k]] = obfx_sat16(x + ((d * g) >> 15));
    if (++r->ap_i[k] >= OBFX_R_ALEN(r, k)) r->ap_i[k] = 0;
    return y;
}
static inline int32_t obfx_sp_step(obfx_room_t *r, uint32_t k, int32_t x)   /* the spring's short allpasses, g = 0.6 */
{
    int16_t *b = OBFX_LN(r)->sp + OBFX_R_SOFF(r, k);
    int32_t d = b[r->sp_i[k]], y = d - ((x * 19661) >> 15);
    b[r->sp_i[k]] = obfx_sat16(x + ((d * 19661) >> 15));
    if (++r->sp_i[k] >= OBFX_R_SLEN(r, k)) r->sp_i[k] = 0;
    return y;
}

/* DLY TIME: 0..5 the BPM's notes, 6..127 50 .. 740 ms (in frames at the rate) */
static uint32_t obfx_delay_frames(const obfx_room_t *r, uint32_t v, uint32_t bpm)
{
    uint32_t d;
    if (v < 6u) d = 2646000u / (bpm ? bpm : 96u) * OBFX_DSYNC_Q[v] / 24u;
    else d = 2205u + (v - 6u) * 252u;
    d = obfx_kn(r, d);
    return d > 2u * OBFX_DBUF - 8u ? 2u * OBFX_DBUF - 8u : d < 64u ? 64u : d;
}

/* ---- the EQ: LOW (a shelf under ~150 Hz), MID (a bell at MID FREQ, ~150 Hz .. ~4 kHz), HIGH (a shelf over ~5 kHz) */
static const int16_t OBFX_EQG[49] = {-3067,-3006,-2942,-2873,-2801,-2724,-2643,-2557,-2465,-2369,-2266,-2158,-2043,-1921,
    -1793,-1656,-1512,-1358,-1196,-1024,-842,-650,-445,-229,0,243,500,772,1061,1366,1690,2033,2396,2780,3188,3619,4077,
    4561,5074,5617,6193,6802,7448,8132,8857,9624,10437,11298,12210};   /* (dB / 2 - 12 -> gain - 1, Q12) */
static const uint16_t OBFX_EQLO_A[25] = {2673,2529,2393,2264,2141,2025,1915,1811,1713,1619,1531,1447,1368,1293,1222,1155,
    1091,1031,974,921,870,822,776,733,693};
static const uint16_t OBFX_EQHI_A[25] = {5369,5658,5961,6278,6609,6956,7319,7697,8092,8503,8931,9376,9839,10319,10816,
    11331,11863,12413,12979,13562,14160,14774,15401,16043,16696};
static inline uint32_t obfx_eq_half_db(uint32_t v) { return (v * 48u + 63u) / 127u; }

static void obfx_eq_consts(obfx_insk_t *k, const volatile uint8_t *q, uint32_t fs)
{
    uint32_t l = obfx_eq_half_db(q[OBFX_EQ_LOW]), h = obfx_eq_half_db(q[OBFX_EQ_HIGH]);
    int32_t rq = (int32_t)obfx_rq(fs);
    k->el = OBFX_EQG[l]; k->em = OBFX_EQG[obfx_eq_half_db(q[OBFX_EQ_MID])]; k->eh = OBFX_EQG[h];
    k->ela = obfx_kc(rq, l < 24u ? OBFX_EQLO_A[l] : 692); k->eha = obfx_kc(rq, h < 24u ? OBFX_EQHI_A[h] : 16700);
    k->ef = obfx_kc(rq, OBFX_FCOEF[50u + q[OBFX_EQ_FREQ] * 57u / 127u + 12u]);
    if (k->eha > 32000) k->eha = 32000;
    k->eq = k->el || k->em || k->eh;
}
static inline int32_t obfx_eq_step(obfx_eq_t *s, const obfx_insk_t *k, int32_t x, uint32_t c)   /* c: the side */
{
    int32_t h, y = x;
    s->lo[c] += ((x - s->lo[c]) * k->ela) >> 15;
    s->hi[c] += ((x - s->hi[c]) * k->eha) >> 15;
    s->sl[c] += (k->ef * s->sb[c]) >> 15;
    h = x - s->sl[c] - s->sb[c];
    if (h > 90000) h = 90000; else if (h < -90000) h = -90000;
    s->sb[c] += (k->ef * h) >> 15;
    if (s->sb[c] > 90000) s->sb[c] = 90000; else if (s->sb[c] < -90000) s->sb[c] = -90000;
    if (k->el) y += (s->lo[c] * k->el) >> 12;
    if (k->em) y += (s->sb[c] * k->em) >> 12;
    if (k->eh) y += ((x - s->hi[c]) * k->eh) >> 12;
    return y;
}

/* ---- an insert's settings: f the 19 knobs, on, pedal (0..127: WAH PEDAL), fs */
static void obfx_ins_consts(obfx_insk_t *k, const volatile uint8_t *f, uint32_t on, int32_t pedal, uint32_t fs)
{
    int32_t rq = (int32_t)obfx_rq(fs);
    k->on = on;
    k->eq = 0;
    k->rq = rq;
    if (!on) { k->any = k->drv = k->wah = 0; k->cmix = k->dmix = k->rmix = 0; return; }
    k->drv = f[OBFX_DRV] % 5u; k->wah = f[OBFX_WAH] % 4u;
    k->dg = 256 + (int32_t)f[OBFX_GAIN] * (k->drv == 1u ? 12 : k->drv == 2u ? 56 : 120);
    k->dtone = obfx_kc(rq, 2500 + (int32_t)f[OBFX_TONE] * 238);
    k->bits = 16u - (uint32_t)f[OBFX_GAIN] * 12u / 127u; k->hold = 1u + (127u - f[OBFX_TONE]) / 8u;
    if (rq != 32768) k->hold = (k->hold * 32768u + (uint32_t)rq / 2u) / (uint32_t)rq;   /* (the same rate in Hz; 32-bit) */
    k->wq = 32768 - (int32_t)f[OBFX_WRES] * 230; k->wlo = (50 + (int32_t)f[OBFX_WRANGE] * 20 / 127) << 8;
    k->winc = obfx_ku(rq, OBFX_LFOINC[(f[OBFX_WRATE] * 3u / 4u) & 127u] / OBFX_LFO_DIV); k->sens = 8 + (int32_t)f[OBFX_WRATE]; k->pedal = pedal;
    k->pmix = (int32_t)f[OBFX_PH] * 258; k->pfb = (int32_t)f[OBFX_PH] * 120;
    k->pinc = obfx_ku(rq, OBFX_LFOINC[(f[OBFX_PRATE] * 3u / 4u) & 127u] / OBFX_LFO_DIV);
    k->any = k->drv || k->wah || k->pmix;
    k->cmix = (int32_t)f[OBFX_CHO] * 200; k->dmix = (int32_t)f[OBFX_DMIX] * 200; k->rmix = (int32_t)f[OBFX_RMIX] * 160;
}

static inline int32_t obfx_ins_step(obfx_ins_t *s, const obfx_insk_t *k, int32_t m)   /* DRIVE -> WAH -> PHASER, mono */
{
    uint32_t j;
    if (k->drv == 4u) {                         /* BITCRUSH: fewer bits (GAIN), a lower rate (TONE) */
        if (++s->drv_cnt >= (int32_t)k->hold) { s->drv_cnt = 0; s->drv_hold = (m >> (16u - k->bits)) << (16u - k->bits); }
        m = s->drv_hold;
    } else if (k->drv) {
        int32_t x = (int32_t)(((int64_t)m * k->dg) >> 8);
        if (k->drv == 1u) x = obfx_soft_clip(x, 12000);   /* OVERDRIVE: round */
        else if (k->drv == 2u) x = x > 0 ? obfx_soft_clip(x, 10000) : obfx_soft_clip(x, 7000);   /* DISTORT */
        else { x = x > 6500 ? 6500 : x < -6500 ? -6500 : x; x = (x * 3) >> 1; }    /* FUZZ: square */
        s->drv_lp += ((x - s->drv_lp) * k->dtone) >> 15;   /* TONE */
        m = s->drv_lp;
    }
    if (k->wah) {                               /* a resonant band-pass: an LFO (AUTO), the playing (TOUCH), a pedal */
        int32_t c, note, hp, a = m < 0 ? -m : m;
        uint32_t fc;
        if (k->wah == 1u) { s->wah_ph += k->winc; c = (obfx_tri(s->wah_ph) + 32768) >> 1; }
        else if (k->wah == 2u) {
            s->w_env += (a - s->w_env) >> (a > s->w_env ? 6 : 11);
            c = s->w_env * k->sens >> 5;
            if (c > 32767) c = 32767;
        } else c = k->pedal * 258;
        note = k->wlo + ((c * (36 << 8)) >> 15) + (12 << 8);   /* 3 octaves; (+12: the table is 2x oversampled) */
        if (note > (127 << 8)) note = 127 << 8;
        fc = OBFX_FCOEF[note >> 8] + (((uint32_t)(OBFX_FCOEF[(note >> 8) + 1] - OBFX_FCOEF[note >> 8]) * (uint32_t)(note & 255)) >> 8);
        if (k->rq != 32768) fc = obfx_ku(k->rq, fc);
        s->w_lp += ((int32_t)fc * s->w_bp) >> 15;
        hp = m - s->w_lp - ((k->wq * s->w_bp) >> 14);
        if (hp > 60000) hp = 60000; else if (hp < -60000) hp = -60000;
        s->w_bp += ((int32_t)fc * hp) >> 15;
        if (s->w_bp > 60000) s->w_bp = 60000; else if (s->w_bp < -60000) s->w_bp = -60000;
        m = (s->w_bp * k->wq) >> 13;
    }
    if (k->pmix) {                              /* PHASER: four allpasses swept 200 Hz .. 2 kHz, feedback */
        int32_t ca, y = m + ((s->ph_fb * k->pfb) >> 15);
        if (y > 60000) y = 60000; else if (y < -60000) y = -60000;
        s->ph_ph += k->pinc;
        ca = -31850 + (((obfx_tri(s->ph_ph) + 32768) * 7300) >> 16);
        for (j = 0; j < 4u; j++) {
            int32_t o = ((ca * y) >> 15) + s->ph_z[j] - ((ca * s->ph_y[j]) >> 15);
            if (o > 60000) o = 60000; else if (o < -60000) o = -60000;
            s->ph_z[j] = y; s->ph_y[j] = o; y = o;
        }
        s->ph_fb = y;
        m += (y * k->pmix) >> 15;
        m = (m * 3) >> 2;
    }
    return m;
}

/* ---- the room's settings for a block. f: the 19 knobs whose ROOM part counts (rates, times, the reverb's kind and
 * size); sh SHIMMER's, dl DELAY's; bpm for a synced delay; sdmix / srmix (Q15): how much of the chorus goes on into
 * the delay and of the chorus + delay into the reverb (the insert's dmix / rmix). */
#ifndef OBFX_SH_C
#define OBFX_SH_C 12000
#endif
static void obfx_room_consts(obfx_room_t *r, obfx_roomk_t *q, const volatile uint8_t *f, const volatile uint8_t *sh,
                             const volatile uint8_t *dl, uint32_t bpm, int32_t sdmix, int32_t srmix)
{
    static const int32_t RS[5] = {150, 256, 200, 70, 256}, RFB0[5] = {19000, 22000, 21000, 20000, 21000},
                         RFB1[5] = {60, 82, 88, 70, 78};
    static const int32_t RAG[5] = {16384, 16384, 21300, 18000, 18000}, RDMP[5] = {0, 0, 6000, -4000, 3000};
    uint32_t k;
    q->drev = dl[OBFX_DL_TYPE] & 1u;
    q->dtc = obfx_kc(OBFX_R_RQ(r), 4000 + (int32_t)(dl[OBFX_DL_TONE] > 127u ? 55u : dl[OBFX_DL_TONE]) * 226);
    q->sh_wet = (int32_t)sh[OBFX_S_AMT] * 137; q->sh_rate = OBFX_SHRATE[sh[OBFX_S_INT] % 6u];
    q->rt = f[OBFX_RTYPE] % 5u;
    q->cdep = (int32_t)obfx_kn(r, (uint32_t)(40 + (int32_t)f[OBFX_CHO] * 2));
    q->chc = (int32_t)obfx_kn(r, 441u);
    q->cinc = obfx_ku(OBFX_R_RQ(r), 2000u + (uint32_t)f[OBFX_CRATE] * 3800u);
    q->dt = obfx_delay_frames(r, f[OBFX_DTIME], bpm);
    q->dfb = (int32_t)f[OBFX_DFB] * 220;
    q->sdmix = sdmix; q->srmix = srmix;
    q->rfb = RFB0[q->rt] + (int32_t)f[OBFX_RSIZE] * RFB1[q->rt];
    q->rd = 4000 + (int32_t)f[OBFX_RTONE] * 220 + RDMP[q->rt]; q->rag = RAG[q->rt];
    q->pre = obfx_kn(r, (uint32_t)f[OBFX_RPRE] * 16u);
    if (q->rd > 32767) q->rd = 32767;
    if (q->rd < 2000) q->rd = 2000;
    q->rd = obfx_kc(OBFX_R_RQ(r), q->rd); if (q->rd > 32767) q->rd = 32767;
    if (q->rfb > 32300) q->rfb = 32300;
    /* how much of the shifted tail goes back in: under what the hall leaves, so the tail always dies away */
    q->sh_fb = (int32_t)sh[OBFX_S_AMT] * OBFX_SH_C / 127 * (32767 - q->rfb) >> 12;
    if (q->pre > OBFX_PDBUF - 2u) q->pre = OBFX_PDBUF - 2u;
    for (k = 0; k < 4u; k++) {
        q->clen[k] = (uint32_t)((OBFX_CLEN[k] * RS[q->rt]) >> 8);
        q->clen[k] = obfx_kn(r, q->clen[k]); if (q->clen[k] > OBFX_R_CMAX(r, k)) q->clen[k] = OBFX_R_CMAX(r, k);
        if (r->comb_i[k] >= q->clen[k]) r->comb_i[k] = 0;
    }
}

/* ---- one frame through the room: cin / din / rin what goes into the chorus, the delay, the reverb (as the
 * keyboard sums them); run: OBFX_RUN_*; the wet sound is added to *ol / *or_ */
static inline void obfx_room_tick(obfx_room_t *r, const obfx_roomk_t *q, int32_t cin, int32_t din, int32_t rin,
                                  uint32_t run, int32_t *ol, int32_t *or_)
{
    int32_t wl = 0, wr = 0;
    if (run & OBFX_RUN_CHORUS) {                /* CHORUS: two taps swept in opposite directions */
        int32_t lf = obfx_tri(r->cho_ph), p0, p1, a, b, fr, cl, cr;
        OBFX_LN(r)->cbuf[r->cw] = obfx_sat16(cin);
        p0 = (q->chc << 8) + ((lf * q->cdep) >> 7);
        p1 = (q->chc << 8) - ((lf * q->cdep) >> 7);
        fr = p0 & 255; a = OBFX_LN(r)->cbuf[(r->cw - (uint32_t)(p0 >> 8)) & (OBFX_CBUF - 1u)]; b = OBFX_LN(r)->cbuf[(r->cw - (uint32_t)(p0 >> 8) - 1u) & (OBFX_CBUF - 1u)];
        cl = a + (((b - a) * fr) >> 8);
        fr = p1 & 255; a = OBFX_LN(r)->cbuf[(r->cw - (uint32_t)(p1 >> 8)) & (OBFX_CBUF - 1u)]; b = OBFX_LN(r)->cbuf[(r->cw - (uint32_t)(p1 >> 8) - 1u) & (OBFX_CBUF - 1u)];
        cr = a + (((b - a) * fr) >> 8);
        r->cw = (r->cw + 1u) & (OBFX_CBUF - 1u);
        r->cho_ph += q->cinc;
        wl += cl; wr += cr;
        din += (((cl + cr) >> 1) * q->sdmix) >> 15;
    }
    if (run & OBFX_RUN_DELAY) {                 /* DELAY: at half the rate, the two in between joined */
        int32_t yl, yr;
        r->d_in += din;
        if (r->d_ph && q->drev) {               /* REVERSE: the last DLY TIME backwards, two crossfaded heads */
            uint32_t W = q->dt >> 1, h, pa, pb;
            int32_t nl, nr, wa;
            if (W > OBFX_DBUF / 2u - 4u) W = OBFX_DBUF / 2u - 4u;
            if (W < 64u) W = 64u;
            h = W >> 1;
            if (r->rd_p >= W) r->rd_p = 0;
            pa = r->rd_p; pb = pa + h; if (pb >= W) pb -= W;
            wa = (int32_t)(pa < h ? pa : W - pa);
            nl = (OBFX_LN(r)->dbl[(r->dw - 1u - 2u * pa) & (OBFX_DBUF - 1u)] * wa + OBFX_LN(r)->dbl[(r->dw - 1u - 2u * pb) & (OBFX_DBUF - 1u)] * ((int32_t)h - wa)) / (int32_t)h;
            pa += h >> 1; if (pa >= W) pa -= W;
            pb = pa + h; if (pb >= W) pb -= W;
            wa = (int32_t)(pa < h ? pa : W - pa);
            nr = (OBFX_LN(r)->dbl[(r->dw - 1u - 2u * pa) & (OBFX_DBUF - 1u)] * wa + OBFX_LN(r)->dbl[(r->dw - 1u - 2u * pb) & (OBFX_DBUF - 1u)] * ((int32_t)h - wa)) / (int32_t)h;
            r->dlp_l += ((nl - r->dlp_l) * q->dtc) >> 15; r->dlp_r += ((nr - r->dlp_r) * q->dtc) >> 15;
            OBFX_LN(r)->dbl[r->dw] = obfx_sat16((r->d_in >> 1) + ((((r->dlp_l + r->dlp_r) >> 1) * q->dfb) >> 15));
            r->dw = (r->dw + 1u) & (OBFX_DBUF - 1u);
            if (++r->rd_p >= W) r->rd_p = 0;
            r->d_pl = r->d_cl; r->d_pr = r->d_cr; r->d_cl = r->dlp_l; r->d_cr = r->dlp_r; r->d_in = 0;
            yl = r->d_pl; yr = r->d_pr;
        } else if (r->d_ph) {                   /* PING-PONG */
            uint32_t ri = (r->dw - (q->dt >> 1)) & (OBFX_DBUF - 1u);
            int32_t nl = OBFX_LN(r)->dbl[ri], nr = OBFX_LN(r)->dbr[ri];
            r->dlp_l += ((nl - r->dlp_l) * q->dtc) >> 15; r->dlp_r += ((nr - r->dlp_r) * q->dtc) >> 15;
            OBFX_LN(r)->dbl[r->dw] = obfx_sat16((r->d_in >> 1) + ((r->dlp_r * q->dfb) >> 15));
            OBFX_LN(r)->dbr[r->dw] = obfx_sat16((r->dlp_l * q->dfb) >> 15);
            r->dw = (r->dw + 1u) & (OBFX_DBUF - 1u);
            r->d_pl = r->d_cl; r->d_pr = r->d_cr; r->d_cl = nl; r->d_cr = nr; r->d_in = 0;
            yl = r->d_pl; yr = r->d_pr;
        } else { yl = (r->d_pl + r->d_cl) >> 1; yr = (r->d_pr + r->d_cr) >> 1; }
        r->d_ph ^= 1u;
        wl += yl; wr += yr;
    }
    *ol += wl; *or_ += wr;
    if (run & OBFX_RUN_REVERB) {                /* REVERB: pre-delay, four damped combs, two allpasses a side */
        int32_t in = (rin + (((wl + wr) * q->srmix) >> 15)) >> 3, sum = 0, alt = 0, yl, yr;
        uint32_t k;
        OBFX_LN(r)->pdbuf[r->pdw] = obfx_sat16(in);
        in = OBFX_LN(r)->pdbuf[(r->pdw - q->pre) & (OBFX_PDBUF - 1u)];
        r->pdw = (r->pdw + 1u) & (OBFX_PDBUF - 1u);
        if (q->rt == 3u) {                      /* SPRING: thin, then the chirp */
            r->rv_hp += (in - r->rv_hp) >> 4;
            in = obfx_sp_step(r, 3, obfx_sp_step(r, 2, obfx_sp_step(r, 1, obfx_sp_step(r, 0, in - r->rv_hp))));
        }
        if (q->rt == 4u) in += (r->sh_out * q->sh_fb) >> 15;   /* SHIMMER: the tail shifted, back into the hall */
        for (k = 0; k < 4u; k++) {
            int16_t *cb = OBFX_LN(r)->comb + OBFX_R_COFF(r, k);
            int32_t y = cb[r->comb_i[k]];
            r->comb_lp[k] += ((y - r->comb_lp[k]) * q->rd) >> 15;
            cb[r->comb_i[k]] = obfx_sat16(in + ((r->comb_lp[k] * q->rfb) >> 15));
            if (++r->comb_i[k] >= q->clen[k]) r->comb_i[k] = 0;
            sum += y; alt += (k & 1u) ? -y : y;
        }
        yl = obfx_ap_step(r, 1, obfx_ap_step(r, 0, sum >> 1, q->rag), q->rag);
        yr = obfx_ap_step(r, 3, obfx_ap_step(r, 2, alt >> 1, q->rag), q->rag);
        if (q->rt == 4u) {                      /* the shifter: two taps sliding through the window at the interval's
                                                   rate, half a window apart, each faded by a triangle */
            const uint32_t SB = OBFX_R_SHMASK(r) + 1u, W = SB << 16, sh = SB == 2048u ? 10u : SB == 4096u ? 11u : 12u;
            uint32_t d1, d2, w1, w2;
            int32_t r1, r2, x;
            OBFX_LN(r)->shbuf[r->sh_w] = obfx_sat16((yl + yr) >> 1);
            r->sh_ph += (uint32_t)q->sh_rate;
            d1 = (W - 65536u) - (r->sh_ph & (W - 1u)); d2 = (d1 + W / 2u) & (W - 1u);
            w1 = (d1 < W / 2u ? d1 : W - d1) >> 16; w2 = SB / 2u - w1;
            {
                uint32_t i1 = d1 >> 16, i2 = d2 >> 16;
                int32_t f1 = (int32_t)(d1 & 0xFFFFu) >> 1, f2 = (int32_t)(d2 & 0xFFFFu) >> 1, a, b;
                a = OBFX_LN(r)->shbuf[(r->sh_w - i1) & OBFX_R_SHMASK(r)]; b = OBFX_LN(r)->shbuf[(r->sh_w - i1 - 1u) & OBFX_R_SHMASK(r)]; r1 = a + (((b - a) * f1) >> 15);
                a = OBFX_LN(r)->shbuf[(r->sh_w - i2) & OBFX_R_SHMASK(r)]; b = OBFX_LN(r)->shbuf[(r->sh_w - i2 - 1u) & OBFX_R_SHMASK(r)]; r2 = a + (((b - a) * f2) >> 15);
            }
            x = (r1 * (int32_t)w1 + r2 * (int32_t)w2) >> sh;
            r->sh_dc += (x - r->sh_dc) >> 9;
            x -= r->sh_dc;
            r->sh_lp += (x - r->sh_lp) >> 2;
            r->sh_out = r->sh_lp;
            r->sh_w = (r->sh_w + 1u) & OBFX_R_SHMASK(r);
            yl += (r->sh_out * q->sh_wet) >> 15; yr += (r->sh_out * q->sh_wet) >> 15;
        }
        r->rv_dcl += yl - (r->rv_dcl >> 10); r->rv_dcr += yr - (r->rv_dcr >> 10);
        *ol += yl - (r->rv_dcl >> 10); *or_ += yr - (r->rv_dcr >> 10);
    }
}

/* the sends of one source into the room, as the keyboard sums them (m: its mono, l / r: its sides; k its insert) */
static inline int32_t obfx_send_c(const obfx_insk_t *k, int32_t m) { return ((m >> 1) * (k->cmix >> 4)) >> 10; }
static inline int32_t obfx_send_d(const obfx_insk_t *k, int32_t m) { return ((m >> 1) * (k->dmix >> 4)) >> 10; }
static inline int32_t obfx_send_r(const obfx_insk_t *k, int32_t l, int32_t r) { return (((l + r) >> 2) * (k->rmix >> 4)) >> 9; }

#endif
