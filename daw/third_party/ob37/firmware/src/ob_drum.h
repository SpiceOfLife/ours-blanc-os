/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 1.3: a drum machine on the pads (FADER BANK). Sixteen drums made the analog way (as the TR-808 and
 * TR-909 make theirs): a sine or square with a pitch sweep for the kick, toms, conga and zap; tone plus filtered noise
 * for the snare; noise in bursts for the clap; six detuned squares (the 808's "metal") through a high-pass for the
 * hats and cymbals; two squares for the cowbell. Kits: 808, 909 (punchier), LO-FI (the 808 crushed). Each pad: TUNE,
 * DECAY, TONE, LEVEL, PAN. Included by app.c after the synth. */
#pragma once

#define NDRUM 16u
enum { D_KICK, D_SNARE, D_CLAP, D_RIM, D_LTOM, D_MTOM, D_HTOM, D_COW,
       D_CH, D_OH, D_CRASH, D_RIDE, D_SHAKER, D_CLAVE, D_CONGA, D_ZAP };
static const char *const DNAME[NDRUM] = {"KICK", "SNARE", "CLAP", "RIM", "LOW TOM", "MID TOM", "HI TOM", "COWBELL",
                                         "CL.HAT", "OP.HAT", "CRASH", "RIDE", "SHAKER", "CLAVE", "CONGA", "ZAP"};
static const char *const DSHORT[NDRUM] = {"KCK", "SNR", "CLP", "RIM", "LT", "MT", "HT", "COW",
                                          "CH", "OH", "CRS", "RDE", "SHK", "CLV", "CNG", "ZAP"};
static const uint8_t DGM[NDRUM] = {36, 38, 39, 37, 41, 45, 48, 56, 42, 46, 49, 51, 70, 75, 63, 54};   /* GM, channel 10 */
static const uint8_t DCOL[NDRUM][3] = {{240, 80, 63}, {242, 194, 48}, {245, 140, 60}, {200, 200, 210},
    {91, 134, 224}, {91, 160, 224}, {91, 190, 224}, {200, 150, 80}, {61, 187, 128}, {61, 210, 160}, {152, 119, 216},
    {120, 110, 230}, {148, 184, 58}, {230, 91, 159}, {201, 130, 87}, {45, 183, 191}};
#define NKIT 3u
static const char *const KITNAME[NKIT] = {"808", "909", "LO-FI"};

/* each drum (the 808 kit): its tone (Hz, 0: none; the second oscillator's ratio Q8 and level Q8; the wave 0 sine
 * 1 square), its pitch sweep (depth Q8 x the pitch, time ms), the tone's decay (ms), the noise (level Q8, decay ms,
 * high-pass and low-pass in Hz), the metal (0 / 1), a clap's bursts (0 / 1) */
typedef struct { uint16_t f0, r2; uint8_t l2, wave; uint16_t pd, pt, td; uint8_t nl; uint16_t nd, hp, lp; uint8_t metal, clap; } dvoice_def_t;
static const dvoice_def_t DDEF[NDRUM] = {
    /*            f0   r2  l2 w   pd  pt    td  nl   nd    hp     lp  mt cl */
    /* KICK  */ {  50,   0,  0, 0, 600, 45,  650, 40,   4,  200, 6000, 0, 0},
    /* SNARE */ { 185, 474,140, 0,  80, 12,  140,200, 190, 1400, 9000, 0, 0},
    /* CLAP  */ {   0,   0,  0, 0,   0,  1,    1,255, 240,  900, 2600, 0, 1},
    /* RIM   */ {1700,  72,150, 0,   0,  1,   26, 50,  12, 2000, 9000, 0, 0},
    /* LTOM  */ {  85,   0,  0, 0, 150, 70,  420, 30,  60,  300, 3000, 0, 0},
    /* MTOM  */ { 125,   0,  0, 0, 150, 60,  360, 30,  50,  400, 3500, 0, 0},
    /* HTOM  */ { 180,   0,  0, 0, 150, 50,  300, 30,  40,  500, 4000, 0, 0},
    /* COW   */ { 540, 379,230, 1,   0,  1,  330,  0,   1, 1000, 4000, 0, 0},
    /* CH    */ {   0,   0,  0, 0,   0,  1,    1,180,  48, 7000,16000, 1, 0},
    /* OH    */ {   0,   0,  0, 0,   0,  1,    1,140, 380, 7000,16000, 1, 0},
    /* CRASH */ {   0,   0,  0, 0,   0,  1,    1,130,1300, 4500,16000, 1, 0},
    /* RIDE  */ {3300, 382, 60, 0,   0,  1,  320, 90, 950, 6000,14000, 1, 0},
    /* SHAKE */ {   0,   0,  0, 0,   0,  1,    1,220,  85, 6000,15000, 0, 0},
    /* CLAVE */ {2500,   0,  0, 0,   0,  1,   45,  0,   1, 1000, 8000, 0, 0},
    /* CONGA */ { 370,   0,  0, 0,  90, 18,  190,  0,   1, 1000, 8000, 0, 0},
    /* ZAP   */ { 110,   0,  0, 0,3000, 70,  240,  0,   1, 1000, 8000, 0, 0}};
/* the kits: decays (Q8), pitch sweep (Q8), noise (Q8), crushed */
static const uint16_t KDEC[NKIT] = {256, 180, 256}, KPD[NKIT] = {256, 420, 256}, KNZ[NKIT] = {256, 300, 256};

typedef struct {
    uint8_t on, d, clap;
    uint32_t ph, ph2, mph[6], minc[6], inc0, incd, inc2r;
    int32_t pe, te, ne, kp, kt, kn;             /* the sweep's, the tone's, the noise's levels (Q24) and their falls (Q16) */
    int32_t hpz, lpz, chp, clp, gl, gr, l2, nl, metal, crush, hold, holdc;
    uint32_t t, wave;
    uint32_t wait;                              /* 1.7: the samples before it starts (the metronome's hits) */
} dv_t;
static dv_t dv[NDRUM];                          /* one voice a drum: a pad struck again starts it over */
static volatile uint32_t drum_trig[NDRUM];      /* main: a count per drum; vel and the knobs alongside */
static volatile uint8_t drum_vel[NDRUM];
static uint32_t drum_seen[NDRUM];
static uint32_t dnz = 0x3D2A1F07u;
static const uint8_t *volatile DP;              /* main: the pads' knobs (TUNE DECAY TONE LEVEL PAN) x 16 */
static volatile uint8_t dkit_now, dvol_now = 100;
static const uint8_t *volatile drum_dp[NDRUM];  /* 1.4, main: each hit's knobs and kit (the looper's: as recorded) */
static volatile uint8_t drum_kit[NDRUM];

static int32_t fall_q16(uint32_t ms) { return (int32_t)(10254u / (ms < 1u ? 1u : ms)) + 1; }   /* -60 dB in ms */
static uint32_t hz_coef(uint32_t hz)            /* a one-pole's coefficient for hz: w / (1 + w), w = 2 pi f / fs (Q15) */
{ uint32_t w = hz * 4669u / 1000u; return (w << 15) / (32768u + w); }

static void drum_start(uint32_t d, uint32_t vel)
{
    const dvoice_def_t *f = &DDEF[d];
    const uint8_t *k = (drum_dp[d] ? drum_dp[d] : DP) + d * 5u;
    dv_t *v = &dv[d];
    uint32_t kit = (drum_dp[d] ? drum_kit[d] : dkit_now) % NKIT, i, tune = k[0] > 48u ? 24u : k[0];
    int32_t dec = 64 + (int32_t)k[1], tone = (int32_t)k[2] - 64;   /* DECAY: x 0.25 .. x 4 (as dec^2 / 64^2) */
    uint32_t dsc = (uint32_t)(dec * dec) * KDEC[kit] >> 14;         /* Q8: x 0.25 .. x 2.2, 256 at the middle */
    uint32_t lvl = (uint32_t)k[3] * vel, pan = k[4] > 127u ? 64u : k[4];
    v->d = (uint8_t)d; v->clap = f->clap; v->wave = f->wave;
    v->inc0 = (uint32_t)(((uint64_t)f->f0 * 97391u * SEMIQ16[tune]) >> 16);
    v->incd = (v->inc0 >> 8) * (uint32_t)((f->pd * KPD[kit] >> 8) * (128 + tone) >> 7);
    v->inc2r = f->r2;
    v->ph = v->ph2 = 0;
    v->pe = 1 << 24; v->kp = fall_q16(f->pt);
    v->te = f->f0 ? 1 << 24 : 0; v->kt = fall_q16(f->td * dsc >> 8);
    v->ne = f->nl ? 1 << 24 : 0; v->kn = fall_q16(f->nd * dsc >> 8);
    v->nl = (int32_t)(f->nl * KNZ[kit] >> 8); if (v->nl > 255) v->nl = 255;
    v->l2 = f->l2;
    v->chp = (int32_t)hz_coef((uint32_t)f->hp * (uint32_t)(128 + tone) >> 7);
    v->clp = (int32_t)hz_coef((uint32_t)f->lp * (uint32_t)(128 + tone / 2) >> 7);
    v->hpz = v->lpz = 0;
    v->metal = f->metal;
    for (i = 0; i < 6u; i++) {                  /* the 808's six squares, 205 .. 800 Hz, with the tune */
        static const uint16_t MH[6] = {205, 304, 370, 523, 540, 800};
        v->minc[i] = (uint32_t)(((uint64_t)MH[i] * 97391u * SEMIQ16[tune]) >> 16);
    }
    lvl = lvl * dvol_now / 127u;                /* (127 x 127 x 127 / 127 max) */
    v->gl = (int32_t)(lvl * (127u - pan) >> 6);
    v->gr = (int32_t)(lvl * pan >> 6);          /* (centre: both x ~1) */
    v->crush = kit == 2u; v->hold = 0; v->holdc = 0;
    v->t = 0; v->on = 1; v->wait = 0;
    if (d == D_CH && dv[D_OH].on) dv[D_OH].ne >>= 4;   /* the closed hat chokes the open one */
}

static void drum_render(int32_t *out, uint32_t n)
{
    uint32_t d, i;
    for (d = 0; d < NDRUM; d++) {               /* new hits (from the main loop) */
        uint32_t c = drum_trig[d];
        if (c != drum_seen[d]) { drum_seen[d] = c; drum_start(d, drum_vel[d]); }
    }
    for (d = 0; d < NDRUM; d++) {
        dv_t *v = &dv[d];
        if (!v->on) continue;
        for (i = v->wait < n ? v->wait : 0u, v->wait = 0; i < n; i++) {
            int32_t s = 0;
            if (v->te) {                        /* the tone, its pitch swept down */
                uint32_t inc = v->inc0 + (uint32_t)(((int64_t)v->incd * (v->pe >> 9)) >> 15);
                int32_t a, b = 0;
                v->ph += inc;
                a = v->wave ? ((v->ph >> 31) ? -26000 : 26000) : sine(v->ph);
                if (v->l2) {
                    v->ph2 += (inc >> 8) * v->inc2r;
                    b = v->wave ? ((v->ph2 >> 31) ? -26000 : 26000) : sine(v->ph2);
                    a = (a * (256 - v->l2 / 2) + b * v->l2) >> 8;
                }
                s += (int32_t)(((int64_t)a * (v->te >> 9)) >> 15);
                v->pe -= (int32_t)(((int64_t)v->pe * v->kp) >> 16);
                v->te -= (int32_t)(((int64_t)v->te * v->kt) >> 16) + 1;
                if (v->te < 0) v->te = 0;
            }
            if (v->ne) {                        /* the noise (or the metal), band-passed */
                int32_t x, e = v->ne;
                if (v->metal) {
                    uint32_t k; x = 0;
                    for (k = 0; k < 6u; k++) { v->mph[k] += v->minc[k]; x += (v->mph[k] >> 31) ? -18000 : 18000; }
                } else { dnz = dnz * 1664525u + 1013904223u; x = (int32_t)dnz >> 17; }
                v->hpz += ((x - v->hpz) * v->chp) >> 15;
                x -= v->hpz;
                v->lpz += ((x - v->lpz) * v->clp) >> 15;
                x = v->lpz;
                if (v->clap && v->t < 1323u) {  /* the clap: three bursts 10 ms apart, then the tail */
                    uint32_t ph = v->t % 441u;
                    e = (int32_t)((1 << 24) - (int32_t)ph * 38000);
                    if (e < 0) e = 0;
                }
                s += (int32_t)(((int64_t)x * v->nl >> 8) * (e >> 9) >> 15) * 2;
                v->ne -= (int32_t)(((int64_t)v->ne * v->kn) >> 16) + 1;
                if (v->ne < 0) v->ne = 0;
            }
            if (v->crush) {                     /* LO-FI: 11 kHz, 6 bits */
                if (v->holdc++ & 3u) s = v->hold; else v->hold = s = (s >> 10) << 10;
            }
            s = s * 5 >> 3;                     /* (as loud as the synth) */
            out[2u * i] += (s * v->gl) >> 14;
            out[2u * i + 1u] += (s * v->gr) >> 14;
            v->t++;
        }
        if (!v->te && !v->ne) v->on = 0;
    }
}
