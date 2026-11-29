/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 1.0: a 4-operator FM engine (in the manner of Yamaha's 4-op instruments: the DX21 / DX100 / TX81Z
 * and reface DX): four sine operators, phase-modulating each other along one of 12 algorithms, operator 4 feeding
 * back on itself. Each operator: a frequency ratio, an output level, a decay; the faders are the envelope (ATTACK,
 * DECAY as a scale on every operator's decay, SUSTAIN of the carriers, RELEASE); the modulators sustain at MOD SUS.
 * A library of voices (BANK A K1) sets everything at once. Included by app.c after env_step. */
#pragma once

#define NFM 21
enum { FM_VOICE, FM_ALGO, FM_FB, FM_BRIGHT, FM_VELMOD, FM_DET, FM_LEVEL,
       FM_R1, FM_L1, FM_R2, FM_L2, FM_R3, FM_L3, FM_R4,
       FM_L4, FM_D1, FM_D2, FM_D3, FM_D4, FM_MSUS, FM_KS };
static const char *const FMPN[NFM] = {"FM VOICE", "ALGORITHM", "FEEDBACK", "BRIGHT", "VEL>MOD", "DETUNE", "LEVEL",
                                      "OP1 RATIO", "OP1 LEVEL", "OP2 RATIO", "OP2 LEVEL", "OP3 RATIO", "OP3 LEVEL",
                                      "OP4 RATIO", "OP4 LEVEL", "OP1 DECAY", "OP2 DECAY", "OP3 DECAY", "OP4 DECAY",
                                      "MOD SUS", "KEY SCALE"};
#define NFMR 23u
static const uint16_t FMRATIO[NFMR] = {128, 181, 256, 362, 443, 512, 640, 768, 896, 1024, 1152, 1280, 1536, 1792,
                                       2048, 2304, 2560, 2816, 3072, 3328, 3584, 3840, 4096};   /* Q8 */
static const char *const FMRN[NFMR] = {"0.5", "0.71", "1", "1.41", "1.73", "2", "2.5", "3", "3.5", "4", "4.5", "5",
                                       "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
/* the algorithms: who modulates each operator (bit k-1 = operator k), and the carriers */
#define NALGO 12u
static const uint8_t FMMOD[NALGO][4] = {
    {2, 4, 8, 0},   /*  1  4>3>2>1 */
    {2, 12, 0, 0},  /*  2  (3+4)>2>1 */
    {6, 0, 8, 0},   /*  3  (2 + 4>3)>1 */
    {6, 8, 0, 0},   /*  4  (4>2 + 3)>1 */
    {2, 0, 8, 0},   /*  5  2>1, 4>3 */
    {8, 8, 8, 0},   /*  6  4>(1, 2, 3) */
    {0, 0, 8, 0},   /*  7  4>3, 2, 1 */
    {0, 0, 0, 0},   /*  8  1, 2, 3, 4 */
    {0, 4, 8, 0},   /*  9  4>3>2, 1 */
    {4, 4, 8, 0},   /* 10  4>3>(1, 2) */
    {14, 0, 0, 0},  /* 11  (2 + 3 + 4)>1 */
    {2, 4, 8, 0}};  /* 12  4>3>2>1, 4 also heard */
static const uint8_t FMCAR[NALGO] = {1, 1, 1, 1, 5, 7, 7, 15, 3, 3, 1, 9};

/* the voice library: NFM - 1 values (FM_ALGO .. FM_KS; ALGO 0-based, ratios as indices), then A D S R */
#define NFMV 11u
static const char *const FMVNAME[NFMV] = {"DX E.PIANO", "BELL", "FM BASS", "BRASS", "ORGAN", "MARIMBA", "PAD", "CLAV",
                                          "LEAD", "KALIMBA", "TUBULAR"};
static const uint8_t FMVDEF[NFMV][NFM - 1 + 4] = {
    /*            AL FB BRI VM DET LVL  R1  L1  R2  L2  R3  L3  R4  L4  D1  D2  D3  D4 MSUS KS    A   D   S   R */
    /* E.PIANO */ { 4,  0, 64, 90, 10, 100,  2,127,  2, 78,  2,100, 20, 80, 108, 82,104, 58,  10, 60,   0, 64,  0, 52},
    /* BELL    */ { 4,  0, 64, 60,  6, 100,  2,127,  8, 88,  5,100, 10, 80, 112, 98,116, 94,  30, 40,   0, 64,  0,100},
    /* BASS    */ { 2, 70, 64, 80,  0, 110,  2,127,  2, 94,  2, 72,  2, 60,  96, 62, 70, 66,  26, 30,   0, 64, 80, 26},
    /* BRASS   */ { 1, 60, 64, 70,  6, 105,  2,127,  2, 92,  2, 60,  2, 52, 127,100,100,100, 100, 40,  28, 64,110, 40},
    /* ORGAN   */ { 7, 30, 64,  0,  4,  95,  0,108,  2,127,  5,100,  7, 88, 127,127,127,127, 127,  0,   0, 64,127, 10},
    /* MARIMBA */ { 4,  0, 64, 70,  0, 110,  2,127,  9, 84,  9, 68,  2, 60,  82, 40, 60, 30,   0, 40,   0, 64,  0, 40},
    /* PAD     */ { 9, 30, 64, 30, 50, 100,  2,127,  2,120,  2, 72,  5, 52, 127,127,110,110,  90, 30,  70, 64,110, 90},
    /* CLAV    */ { 2, 40, 64,100,  0, 100,  2,127,  7, 92,  2, 84, 11, 60,  76, 54, 60, 44,  10, 50,   0, 64,  0, 20},
    /* LEAD    */ { 0,110, 64, 40,  4, 100,  2,127,  2, 70,  2, 80,  2, 90, 127,127,127,127, 110, 20,   0, 64,120, 30},
    /* KALIMBA */ { 6,  0, 64, 70,  0, 127,  2,120, 12, 75,  7, 95, 12, 70,  86, 50, 70, 40,   0, 50,   0, 64,  0, 40},
    /* TUBULAR */ { 4,  0, 64, 50,  4, 100,  2,127,  8, 80,  3, 92, 12, 74, 116,100,112, 96,  20, 30,   0, 64,  0,110}};

static void fm_apply(uint8_t *fm, uint8_t *p, uint32_t vc)   /* a voice of the library -> the knobs (and the faders) */
{
    uint32_t i;
    vc %= NFMV;
    fm[FM_VOICE] = (uint8_t)vc;
    for (i = 1; i < NFM; i++) fm[i] = FMVDEF[vc][i - 1u];
    if (p) for (i = 0; i < 4u; i++) p[P_AA + i] = FMVDEF[vc][NFM - 1u + i];
}

/* ---- the per-voice state (the audio interrupt's) */
typedef struct {
    uint32_t ph[4];
    int32_t env[4], amp[4];         /* the operators' envelopes (Q24), last block's output gain (Q15) */
    uint8_t est[4];
    int32_t fb1, fb2;               /* operator 4's last two outputs (the feedback) */
    int32_t gain[4];                /* each operator's level at the note, Q15 (velocity, key scaling, BRIGHT in) */
    int32_t vel;
} fmv_t;
static fmv_t fmv[NV];
/* 1.1: a sine table in RAM for the operators (one read instead of the polynomial; 2048 points: spurs ~-66 dB) */
static int16_t fmsin[2048];
static void fm_init(void) { uint32_t i; for (i = 0; i < 2048u; i++) fmsin[i] = (int16_t)sine(i << 21); }
#define FSIN(ph) ((int32_t)fmsin[(ph) >> 21])

static void fm_start(uint32_t v, const uint8_t *fp, int32_t pitch, uint32_t vel)
{
    fmv_t *f = &fmv[v];
    uint32_t k, car = FMCAR[fp[FM_ALGO] % NALGO];
    int32_t note = pitch >> 8;
    static const uint8_t LI[4] = {FM_L1, FM_L2, FM_L3, FM_L4};
    for (k = 0; k < 4u; k++) {
        int32_t l = fp[LI[k]];
        if (!(car >> k & 1u)) {             /* a modulator: BRIGHT, softer when played softly, less up high */
            l += ((int32_t)fp[FM_BRIGHT] - 64) / 2;
            l -= (127 - (int32_t)vel) * fp[FM_VELMOD] / 400;
            if (note > 48) l -= (note - 48) * fp[FM_KS] / 96;
        }
        l = l < 0 ? 0 : l > 127 ? 127 : l;
        f->gain[k] = l ? FMLV[l] : 0;
        f->ph[k] = 0; f->env[k] = 0; f->est[k] = 1; f->amp[k] = 0;
    }
    f->fb1 = f->fb2 = 0;
    f->vel = (int32_t)vel;
}

/* 32 frames of one voice: p = the part's analog patch (its faders: the envelope), gate = the key */
static void fm_block(uint32_t v, const uint8_t *fp, const uint8_t *p, int32_t pitch, uint32_t gate, int32_t *out, uint32_t n)
{
    fmv_t *f = &fmv[v];
    uint32_t algo = fp[FM_ALGO] % NALGO, car = FMCAR[algo], k, i, inc[4], nc = 0;
    static const uint8_t RI[4] = {FM_R1, FM_R2, FM_R3, FM_R4}, DI[4] = {FM_D1, FM_D2, FM_D3, FM_D4};
    static const int32_t NORM[5] = {0, 32767, 20000, 15000, 12000};   /* (several carriers: a little less each) */
    int32_t a0[4], a1[4], fbk = (int32_t)fp[FM_FB], lvl;
    for (k = 0; k < 4u; k++) {
        static const int8_t DS[4] = {0, 2, -2, 4};   /* DETUNE: the operators a little apart */
        uint32_t b = inc_pitch(pitch + DS[k] * (int32_t)fp[FM_DET] / 8);
        uint64_t x = ((uint64_t)b * FMRATIO[fp[RI[k]] % NFMR]) >> 8;
        int32_t d = (int32_t)fp[DI[k]] + ((int32_t)p[P_AD] - 64) / 2, sus;
        inc[k] = x > 0x60000000u ? 0u : (uint32_t)x;   /* (nothing above ~16 kHz) */
        d = d < 0 ? 0 : d > 127 ? 127 : d;
        sus = (int32_t)((car >> k & 1u) ? p[P_AS] : fp[FM_MSUS]) << 17;
        f->env[k] = env_step(f->env[k], &f->est[k], gate, ENVC[p[P_AA] & 127u], ENVC[d], sus, ENVC[p[P_AR] & 127u]);
        a0[k] = f->amp[k];
        a1[k] = inc[k] ? (int32_t)(((int64_t)(f->env[k] >> 9) * f->gain[k]) >> 15) : 0;
        f->amp[k] = a1[k];
        if (car >> k & 1u) nc++;
    }
    lvl = ((NORM[nc] * f->vel) >> 7) * fp[FM_LEVEL] >> 7;   /* Q15 */
    lvl = lvl * 23 >> 6;                        /* (1.1: -3 dB, as loud as the other engines) */
    {
        /* (1.1: the loop straight: each operator's modulators as masks, the amplitude ramped by adding, a silent
         * operator skipped) */
        const uint8_t *mm = FMMOD[algo];
        uint32_t m0 = mm[0], m1 = mm[1], m2 = mm[2], ph0 = f->ph[0], ph1 = f->ph[1], ph2 = f->ph[2], ph3 = f->ph[3];
        int32_t c0 = car & 1u, c1 = car >> 1 & 1u, c2 = car >> 2 & 1u, c3 = car >> 3 & 1u;
        int32_t g0 = a0[0] << 5, g1 = a0[1] << 5, g2 = a0[2] << 5, g3 = a0[3] << 5;   /* Q20 */
        int32_t d0 = a1[0] - a0[0], d1 = a1[1] - a0[1], d2 = a1[2] - a0[2], d3 = a1[3] - a0[3];
        int32_t fb1 = f->fb1, fb2 = f->fb2;
        int on0 = a0[0] | a1[0], on1 = a0[1] | a1[1], on2 = a0[2] | a1[2], on3 = a0[3] | a1[3];
        for (i = 0; i < n; i++) {
            int32_t o0 = 0, o1 = 0, o2 = 0, o3 = 0, md, y;
            ph0 += inc[0]; ph1 += inc[1]; ph2 += inc[2]; ph3 += inc[3];
            if (on3) o3 = (FSIN(ph3 + (uint32_t)(((fb1 + fb2) >> 1) * fbk) * 1024u) * (g3 >> 5)) >> 15;
            fb2 = fb1; fb1 = o3;
            if (on2) { md = (m2 & 8u) ? o3 : 0; o2 = (FSIN(ph2 + (uint32_t)(md << 8) * 1024u) * (g2 >> 5)) >> 15; }
            if (on1) { md = ((m1 & 4u) ? o2 : 0) + ((m1 & 8u) ? o3 : 0); o1 = (FSIN(ph1 + (uint32_t)(md << 8) * 1024u) * (g1 >> 5)) >> 15; }
            if (on0) { md = ((m0 & 2u) ? o1 : 0) + ((m0 & 4u) ? o2 : 0) + ((m0 & 8u) ? o3 : 0); o0 = (FSIN(ph0 + (uint32_t)(md << 8) * 1024u) * (g0 >> 5)) >> 15; }
            g0 += d0; g1 += d1; g2 += d2; g3 += d3;
            y = (c0 ? o0 : 0) + (c1 ? o1 : 0) + (c2 ? o2 : 0) + (c3 ? o3 : 0);
            out[i] += (y * lvl) >> 15;
        }
        f->ph[0] = ph0; f->ph[1] = ph1; f->ph[2] = ph2; f->ph[3] = ph3; f->fb1 = fb1; f->fb2 = fb2;
    }
}
