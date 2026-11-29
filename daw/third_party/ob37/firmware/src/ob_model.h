/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37: the modeling engine. Seventeen instruments on ten algorithms (1.7: the accordion's free reeds; 2.1: a singing voice), integers only (Q15 signals, Q16
 * delay lengths), after the classic designs: Karplus-Strong plucked strings (Jaffe & Smith's extensions: pluck
 * position, damping), a hammered pair of stiff strings for the piano (0.7: dispersion, two-stage decay, soundboard knock), a modal tine piano, modal mallets, and the waveguide wind and bowed
 * instruments of Perry Cook and Gary Scavone's STK (clarinet, flute, brass, bowed string), rewritten here in fixed
 * point. Included by app.c after the voice structure. */
#pragma once
#ifdef DINGHY_HOST
#define POOL
#else
#define POOL __attribute__((section(".pool")))
#endif
static int32_t isqrt32(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return (int32_t)r;
}
static inline int16_t msat16(int32_t x) { return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }

#define NMP 14
enum { MP_INSTR, MP_TONE, MP_DECAY, MP_POS, MP_EXC, MP_BODY, MP_NOISE,
       MP_DET, MP_INH, MP_VRATE, MP_VDEP, MP_TREM, MP_VSENS, MP_LEVEL };
enum { T_PLUCK, T_PIANO, T_EP, T_MODAL, T_CLAR, T_FLUTE, T_BRASS, T_BOW, T_REED, T_VOX, NTYPE };
enum { I_GUITAR, I_HARP, I_KOTO, I_BASS, I_EPIANO, I_PIANO, I_MARIMBA, I_VIBES, I_BELL, I_STEELPAN,
       I_FLUTE, I_CLARINET, I_BRASS, I_VIOLIN, I_CELLO, I_ACCORDION, I_VOICE, NINSTR };   /* (2.1: the voice) */   /* (1.7: the accordion last: the
                                                                                   presets keep their numbers) */
static const char *const INAME[NINSTR] = {"GUITAR", "HARP", "KOTO", "BASS", "E.PIANO", "PIANO", "MARIMBA", "VIBES",
                                          "BELL", "STEELPAN", "FLUTE", "CLARINET", "BRASS", "VIOLIN", "CELLO", "ACCORDION", "VOICE"};
static const uint8_t ITYPE[NINSTR] = {T_PLUCK, T_PLUCK, T_PLUCK, T_PLUCK, T_EP, T_PIANO, T_MODAL, T_MODAL, T_MODAL,
                                      T_MODAL, T_FLUTE, T_CLAR, T_BRASS, T_BOW, T_BOW, T_REED, T_VOX};
/* each instrument as it ships: MP_TONE .. MP_LEVEL, then the faders' ATTACK DECAY SUSTAIN RELEASE */
static const uint8_t IDEF[NINSTR][NMP - 1 + 4] = {
    /*        TON DEC POS EXC BOD NZ  DET INH VRT VDP TRM VSN LVL   A   D   S   R */
    /* GUITAR  */ {70, 92, 25, 70, 60, 10,  0,  0, 60,  0,  0, 70, 100,  0, 60, 127, 40},
    /* HARP    */ {80,100, 60, 40, 40,  0,  0,  0, 60,  0,  0, 70, 100,  0, 60, 127, 95},
    /* KOTO    */ {95, 88, 12, 95, 50, 20,  0,  0, 60,  0,  0, 70, 100,  0, 60, 127, 80},
    /* BASS    */ {45, 85, 30, 60, 50,  0,  0,  0, 60,  0,  0, 60, 110,  0, 60, 127, 30},
    /* E.PIANO */ {60, 85, 50, 60, 45, 20, 20,  0, 60,  0,  0, 80, 100,  0, 60, 127, 40},
    /* PIANO   */ {75,105, 20, 70, 50, 20, 25, 30, 60,  0,  0, 85, 100,  0, 60, 127, 50},
    /* MARIMBA */ {70, 50, 50, 60, 70, 30,  0, 10, 60,  0,  0, 70, 100,  0, 60, 127, 60},
    /* VIBES   */ {75, 95, 50, 50, 60, 15,  0,  0, 60,  0, 60, 70, 100,  0, 60, 127, 90},
    /* BELL    */ {85,110, 60, 70, 50, 10,  0, 30, 60,  0,  0, 60, 100,  0, 60, 127,110},
    /* STEELPAN*/ {70, 70, 50, 70, 50, 15,  0, 15, 60,  0,  0, 70, 100,  0, 60, 127, 60},
    /* FLUTE   */ {60, 60, 34, 70, 50, 18,  0,  0, 55, 25,  0, 60, 100, 12, 60, 110, 25},
    /* CLARINET*/ {50, 60, 50, 70, 50, 20,  0,  0, 55, 15,  0, 60, 100, 10, 60, 115, 20},
    /* BRASS   */ {70, 60, 50, 75, 60, 10,  0,  0, 55, 20,  0, 70, 100, 15, 60, 110, 25},
    /* VIOLIN  */ {60, 60, 30, 60, 60,  5,  0,  0, 60, 30,  0, 60, 100, 25, 60, 115, 30},
    /* CELLO   */ {50, 60, 30, 65, 70,  5,  0,  0, 55, 25,  0, 60, 100, 30, 60, 115, 35},
    /* ACCORD. */ {72, 60, 64, 70, 55, 14, 48, 60, 55,  0,  0, 35, 100,  8, 60, 120, 18},   /* POS: the register (8'),
                                                                                       DET: the musette, INH: the bite */
    /* VOICE   */ {64, 64, 50, 40, 60, 20,  0, 50, 60, 35,  0, 60, 100, 10, 60, 120, 25},   /* DECAY: the consonants,
                                                                                       POS: the mouth, INH: the glide */
};
/* the knob names: bank A's POSITION, EXCITE, BODY read as what they are on each algorithm */
static const char *const MPN_POS[NTYPE] = {"PLUCK POS", "HAMMER POS", "BARK", "MATERIAL", "REED", "JET", "LIPS", "BOW POS",
                                           "REGISTER", "MOUTH"};
static const char *const MPN_EXC[NTYPE] = {"HARDNESS", "HARDNESS", "HARDNESS", "HARDNESS", "BREATH", "BREATH", "BREATH",
                                           "BOW PRES", "BELLOWS", "EFFORT"};
static const char *const MPN_BODY[NTYPE] = {"BODY", "BODY", "BELL", "RESONATOR", "BORE", "BORE", "BELL", "BODY", "CASSOTTO", "CHEST"};
static const char *const MPN_B[7] = {"DETUNE", "STRETCH", "VIB RATE", "VIB DEPTH", "TREMOLO", "VEL SENS", "LEVEL"};
static const char *mp_name(uint32_t i, uint32_t type)
{
    static const char *const A[7] = {"INSTRUMENT", "TONE", "DECAY", "", "", "", "NOISE"};
    if (i == MP_POS) return MPN_POS[type % NTYPE];
    if (i == MP_EXC) return MPN_EXC[type % NTYPE];
    if (i == MP_BODY) return MPN_BODY[type % NTYPE];
    if (type == T_VOX && i == MP_NOISE) return "BREATH";   /* 2.1: the voice */
    if (type == T_VOX && i == MP_DET) return "CHOIR";
    if (type == T_VOX && i == MP_INH) return "GLIDE";
    if (type == T_VOX && i == MP_DECAY) return "CONSONANT";
    if (i == MP_NOISE) return type >= T_CLAR && type <= T_BRASS ? "TURBULENCE" : type == T_BOW ? "BOW NOISE" : type == T_REED ? "AIR" : "NOISE";
    if (type == T_REED && i == MP_DET) return "MUSETTE";
    if (type == T_REED && i == MP_INH) return "BITE";
    if (type == T_REED && i == MP_DECAY) return "SPEAK";
    return i < 7u ? A[i] : MPN_B[i - 7u];
}
/* 1.6: the knobs grouped as in ours-blanc Modeler: BANK A how the instrument is played (PLUCK, HAMMER, STRIKE, BREATH,
 * BOW: what excites it), BANK B the object itself and its body (STRING, TINE, RESONATOR, BORE) and the output. The
 * stored order (MP_*, the presets) stays as it was. */
static const uint8_t MKNOB[2][7] = {
    {MP_INSTR, MP_EXC, MP_POS, MP_NOISE, MP_VSENS, MP_VRATE, MP_VDEP},
    {MP_DECAY, MP_TONE, MP_INH, MP_DET, MP_BODY, MP_TREM, MP_LEVEL}};
static const char *mp_page(uint32_t bank, uint32_t type)
{
    static const char *const A[NTYPE] = {"PLUCK", "HAMMER", "HAMMER", "STRIKE", "BREATH", "BREATH", "BREATH", "BOW", "BELLOWS", "SINGER"};
    static const char *const B[NTYPE] = {"STRING", "STRING", "TINE", "RESONATOR", "BORE", "BORE", "BORE", "STRING", "REEDS", "MOUTH"};
    return bank ? B[type % NTYPE] : A[type % NTYPE];
}
/* the body resonance of each instrument, as a MIDI note (the band-pass of BODY) and its gain */
static const uint8_t IBODY[NINSTR] = {45, 52, 50, 38, 60, 48, 55, 57, 60, 60, 72, 60, 60, 64, 52, 66, 60};
static const uint16_t IGAIN[NINSTR] = {170, 150, 210, 190, 50, 165, 80, 60, 60, 60, 110, 90, 70, 120, 120, 200, 120};   /* Q7 */

/* modal partials: ratio (Q12), level (Q8), decay (Q8 of the instrument's time) */
static const uint16_t MRATIO[5][4] = {{4096, 16097, 37274, 8192}, {4096, 16302, 36864, 8192},
                                      {2048, 4096, 4846, 8192}, {4096, 8192, 12288, 8233}, {4096, 8192, 29286, 4111}};
static const uint8_t MLEVEL[5][4] = {{255, 90, 30, 12}, {255, 76, 26, 12}, {128, 255, 180, 128}, {255, 150, 76, 76},
                                     {255, 64, 0, 100}};
static const uint8_t MDECAY[5][4] = {{255, 90, 30, 128}, {255, 102, 38, 154}, {255, 160, 128, 100},
                                     {255, 180, 100, 180}, {255, 150, 20, 255}};
/* (row 4: the tine piano: fundamental, second, the tine's bell, a detuned twin) */

/* ---- the per-voice state */
#define MLEN 2048u
#define MMASK (MLEN - 1u)
static int16_t mline1[NV][MLEN] POOL, mline2[NV][MLEN] POOL;
typedef struct {
    uint8_t type, instr, on;
    uint32_t w;
    int32_t l1, l2;                 /* delay lengths, Q16 samples */
    int32_t g, a;                   /* loop gain, tone (one-pole) coefficient, Q15 */
    int32_t lp, lp2, z1, dcx, dcy;  /* filter states */
    int32_t r1, r2, c1, c2;         /* brass lips: a two-pole resonator, Q14 coefficients */
    int32_t bp1, bp2, bf;           /* the body band-pass (Chamberlin), its coefficient */
    uint32_t mph[4], minc[4];
    int32_t mamp[4];                /* Q24 */
    uint32_t mdec[4];               /* Q16 a block */
    int32_t amp;                    /* output level, Q15 */
    int32_t nz;                     /* attack noise (mallet, hammer), Q15, decays */
    uint32_t trem_ph, vib_ph;
    /* 0.7, the piano: the dispersion allpasses' states (two strings x 3), their coefficient, the second string's
     * gain, the hammer (time since the strike, its half-sine's step, how long it presses, the strike-point comb) */
    int32_t ax1[3], ay1[3], ax2[3], ay2[3], pc, g2, nlp, iy1, iy2;   /* iy: the allpass interpolators' outputs */
    uint32_t ht, hd;                /* time since the strike; the strike point's echo (2 x its distance), samples */
    int32_t yh, ys, vh, hpe, hce, hcv;   /* 0.8, the hammer: its place, the string's under it (Q8 of 1/16 um), its speed;
                                            the felt's p (Q8) and its force -> wave / -> slowing gains (log2, Q16) */
    uint32_t hend;                  /* when the hammer left the string */
    uint8_t hon, damped;            /* the hammer on the string; the damper down (the key let go) */
    int32_t gd, lvl;                /* the loop gain with the damper on; a running level (for the end of the note) */
    int32_t trem0;                  /* 1.6: the tremolo's gain at the end of the last block (ramped from, no steps) */
} mv_t;
static int16_t hring[NV][512];      /* the hammer's force, for its echo from the near end of the string */
static int32_t mv_env0;            /* 1.6: set by the caller: the envelope at the end of the last block (env is ramped
                                       from it over the block, sample by sample: no step at the block's edge) */
static uint8_t mv_gate, mv_rel;     /* set by the caller before mv_block: the key is down, the RELEASE fader (the
                                       piano's damper) */
static inline int32_t ilog2q16(uint32_t x)        /* log2 x, Q16 (x > 0) */
{
    int32_t n = 31 - __builtin_clz(x), f, i;
    uint32_t mm = n < 16 ? x << (16 - n) : x >> (n - 16);   /* 65536 .. 131071 */
    f = (int32_t)(mm - 65536u); i = f >> 10;
    return (n << 16) + LOG2T[i] + ((((int32_t)LOG2T[i + 1] - (int32_t)LOG2T[i]) * (f & 1023)) >> 10);
}
static inline int32_t iexp2q16(int32_t x)         /* 2^(x / 65536), saturating at 2^30 */
{
    int32_t n, f, i, sh;
    uint32_t v;
    if (x < -(16 << 16)) return 0;
    if (x >= (30 << 16)) return 1 << 30;
    n = x >> 16; f = x & 65535; i = f >> 10;
    v = EXP2T[i] + (((EXP2T[i + 1] - EXP2T[i]) * (uint32_t)(f & 1023)) >> 10);   /* Q16 */
    sh = n - 16;
    if (sh >= 0) { if (sh >= 14) return 1 << 30; return (int32_t)(v << sh) > 0 && (v << sh) < (1u << 30) ? (int32_t)(v << sh) : 1 << 30; }
    return (int32_t)(v >> (-sh));
}
static mv_t mv[NV];
static uint32_t mnz = 0x2545F491u;
static inline int32_t mnoise(void) { mnz ^= mnz << 13; mnz ^= mnz >> 17; mnz ^= mnz << 5; return (int32_t)mnz >> 17; }   /* Q15 */
#include "ob_vox.h"                             /* 2.1: the voice (T_VOX) */

static inline int32_t dread(const int16_t *d, uint32_t w, int32_t len)   /* len Q16 samples ago, interpolated */
{
    uint32_t i = w - (uint32_t)(len >> 16);
    int32_t f = (len & 0xFFFF) >> 1, a = d[i & MMASK], b = d[(i - 1u) & MMASK];
    return a + (((b - a) * f) >> 15);
}
static inline int32_t per_q16(int32_t pitch)  /* the period of a pitch (note << 8), Q16 samples */
{
    int32_t n, fr;
    if (pitch < 0) pitch = 0;
    if (pitch > (130 << 8)) pitch = 130 << 8;
    n = pitch >> 8; fr = pitch & 255;
    return (int32_t)(PERQ16[n] - (((PERQ16[n] - PERQ16[n + 1]) >> 8) * (uint32_t)fr));
}
static inline int32_t clampl(int32_t l, int32_t lo)   /* keep a delay length inside the line */
{
    return l < lo ? lo : l > (int32_t)((MLEN - 4u) << 16) ? (int32_t)((MLEN - 4u) << 16) : l;
}
static int32_t loop_gain(int32_t per, uint32_t decay)   /* a loop of per samples that dies in TMS[decay] ms, Q15 */
{
    int32_t k = per / ((int32_t)TMS[decay & 127u] * 13);
    return k > 12000 ? 20768 : 32767 - k;
}
static int32_t loop_gain_ms(int32_t per, uint32_t ms)   /* as loop_gain, the time in ms */
{
    int32_t k = per / ((int32_t)(ms < 20u ? 20u : ms) * 13);
    return k > 12000 ? 20768 : 32767 - k;
}
static uint32_t block_decay(uint32_t ms)       /* a level that falls 60 dB in ms, applied once a 32-frame block, Q16 */
{
    uint32_t k = 327700u / (ms < 20u ? 20u : ms);
    return k > 60000u ? 5536u : 65536u - k;
}
static int32_t onepole_comp(int32_t a)         /* the delay of y += a (x - y) at low frequencies, Q16 samples */
{
    return (int32_t)(((uint32_t)(32768 - a) << 15) / (uint32_t)a) << 1;
}

/* ---- note on (in the audio interrupt, at the voice's trigger) */
static void mv_start(uint32_t v, const uint8_t *mp, int32_t pitch, uint32_t vel)
{
    mv_t *m = &mv[v];
    uint32_t in = mp[MP_INSTR] % NINSTR, i, L;
    int32_t per = per_q16(pitch), hard = mp[MP_EXC], ve;
    int16_t *d1 = mline1[v], *d2 = mline2[v];
    m->instr = (uint8_t)in; m->type = ITYPE[in]; m->on = 1;
    m->trem0 = 0;                               /* (1.6) */
    ve = 127 - ((127 - (int32_t)vel) * mp[MP_VSENS] >> 7);            /* velocity through VEL SENS, 1..127 */
    m->amp = ve * (int32_t)IGAIN[in] * mp[MP_LEVEL] >> 7;             /* Q15-ish */
    m->a = 5000 + (int32_t)mp[MP_TONE] * 218;                         /* 0.15 .. 0.99 */
    m->lp = m->lp2 = m->z1 = m->dcx = m->dcy = m->r1 = m->r2 = m->bp1 = m->bp2 = 0;
    m->bf = FCOEF[IBODY[in]] * 2;
    m->nz = ((int32_t)mp[MP_NOISE] * ve) << 1;
    m->trem_ph = m->vib_ph = 0;
    switch (m->type) {
    case T_PIANO: {
        /* a struck, stiff string pair (after Bank / Smith / Valimaki's piano models): the hammer presses on the
         * strings for a moment (shorter and so brighter the harder it hits, and up the keyboard), at 1/16 .. 1/4 of
         * their length; three allpasses in each loop make the partials run sharp as on a real (stiff) string; the
         * loss filter takes the high partials away first; string 1 dies fast (the prompt sound), string 2, a little
         * off (DETUNE), rings on (the aftersound); low notes ring longer than high ones */
        int32_t n = pitch >> 8;
        uint32_t t60;
        if (n < 0) n = 0;
        if (n > 127) n = 127;
        m->pc = PNC[n];
        m->a = PNA[n];
        t60 = (uint32_t)TMS[mp[MP_DECAY] & 127u] * PNK[n] >> 8;
        m->g2 = loop_gain_ms(per, t60);
        m->g = loop_gain_ms(per, t60 / 5u);
        for (i = 0; i < 3u; i++) m->ax1[i] = m->ay1[i] = m->ax2[i] = m->ay2[i] = 0;
        /* the hammer (0.8): it leaves the action at a speed set by the key, 0.4 .. 5 m/s, and presses into the felt
         * until the string throws it back. TONE: a harder or softer felt (x 1/3 .. 3 its stiffness), HARDNESS: how
         * much harder it gets as it is squeezed (p +-0.3) */
        {
            int32_t vq = ve * ve >> 7, vms;          /* (velocity, curved) */
            vms = 102 + vq * 9;                       /* 0.4 .. 5 m/s, Q8: (ve / 127)^2 ~ (ve / 127)^1.6 */
            m->vh = vms * 363;                       /* m/s Q8 -> 1/16 um a sample, Q8 (x 362.8) */
            m->yh = m->ys = 0;
            m->hpe = (int32_t)PHP[n] + ((int32_t)hard - 70) * 77 / 64;
            m->hce = PHE[n] + ((int32_t)mp[MP_TONE] - 75) * 1630;   /* +-1.6 octaves of stiffness over the knob */
            m->hcv = PHV[n] + ((int32_t)mp[MP_TONE] - 75) * 1630;
            m->hon = 1; m->damped = 0; m->lvl = 32767; m->hend = 0xFFFF0000u;
        }
        m->hd = 2u * (uint32_t)((per >> 16) * (6 + (int32_t)mp[MP_POS] * 19 / 127) / 100);   /* strike point: 6 .. 25 % */
        if (m->hd > 511u) m->hd = 511u;
        if (m->hd < 2u) m->hd = 2u;
        m->ht = 0;
        m->amp = (int32_t)IGAIN[in] * mp[MP_LEVEL] * PNL[n] >> 8;   /* (the hammer brings the dynamics: no ve here) */
        for (i = 0; i < 512u; i++) hring[v][i] = 0;
        m->nlp = m->iy1 = m->iy2 = 0;
        m->nz = ((int32_t)mp[MP_NOISE] * ve) << 2;           /* the soundboard's knock */
        for (i = 0; i < MLEN; i++) d1[i] = d2[i] = 0;
        break;
    }
    case T_PLUCK: {
        int32_t pos, peak = (ve * 230) >> 0, lpe = 0, dark = 3000 + hard * 230;
        m->a = (127 - (int32_t)mp[MP_TONE]) * 258;   /* the loss: 0 = bright, 1 = the plain two-point average */
        m->l1 = clampl(per - m->a, 2 << 16);    /* (the average delays a / 2 samples: a in Q15 = that in Q16) */
        m->l2 = clampl(per - (per >> 11) * (int32_t)mp[MP_DET] / 8 - m->a, 2 << 16);
        m->g = loop_gain(per, mp[MP_DECAY]);
        L = (uint32_t)(m->l1 >> 16);
        pos = (int32_t)L * (4 + (int32_t)mp[MP_POS] * 46 / 127) / 100;   /* 4 .. 50 % along the string */
        if (pos < 1) pos = 1;
        {
        const int32_t up = (32767 << 8) / pos, dn = (int32_t)L > pos ? (32767 << 8) / ((int32_t)L - pos) : 0;   /* (1.6: the
                                                   slopes once, not two divisions a sample: a chord's onset ran late) */
        int32_t acc = 0;
        for (i = 0; i < L; i++) {               /* the string's shape when let go: a triangle peaked at the pluck point,
                                                   rough with noise as the plucking gets harder, smoothed by it */
            int32_t tri;
            if ((int32_t)i < pos) { tri = acc >> 8; acc += up; }
            else { if ((int32_t)i == pos) acc = 32767 << 8; tri = acc >> 8; acc -= dn; if (acc < 0) acc = 0; }
            int32_t x = (tri * (127 - hard) + mnoise() * hard) >> 7;
            lpe += ((x - lpe) * dark) >> 15;
            d1[(m->w - L + i) & MMASK] = msat16((lpe * peak) >> 15);
        }
        }
        break;
    }
    case T_EP: case T_MODAL: {
        uint32_t row = m->type == T_EP ? 4u : in - I_MARIMBA, inc0 = inc_pitch(pitch), T = TMS[mp[MP_DECAY] & 127u];
        for (i = 0; i < 4u; i++) {
            uint32_t r = MRATIO[row][i];
            int32_t lev = MLEVEL[row][i];
            if (i && r > 4096u) r = 4096u + (((r - 4096u) * (128u + mp[MP_INH])) >> 7);   /* INHARM: stretched */
            if (m->type == T_EP && i == 3u) r += (uint32_t)mp[MP_DET] >> 1;      /* the twin, a little off */
            if (m->type == T_EP && i == 2u) lev = (lev * (int32_t)mp[MP_BODY]) >> 6;   /* BELL */
            if (i == 2u || (m->type == T_MODAL && i == 1u)) lev = (lev * (32 + hard)) >> 7;   /* harder: brighter */
            if (m->type == T_MODAL && i) lev = (lev * (32 + (int32_t)mp[MP_POS])) >> 7;     /* MATERIAL */
            m->minc[i] = (uint32_t)(((uint64_t)inc0 * r) >> 12);
            m->mph[i] = 0;
            m->mamp[i] = m->minc[i] < 0x7000000u ? lev << 16 : 0;   /* (nothing above about 20 kHz) */
            {
                uint32_t t = (T * MDECAY[row][i]) >> 8;
                if (m->type == T_MODAL && i == 0u) t += (t * mp[MP_BODY]) >> 6;   /* RESONATOR: a longer fundamental */
                m->mdec[i] = block_decay(t);
            }
        }
        break;
    }
    case T_CLAR:
        m->l1 = clampl((per >> 1) - 54400, 2 << 16);
        for (i = 0; i < MLEN; i++) d1[i] = 0;
        break;
    case T_FLUTE:                               /* (STK overblows: the bore is 1.5 periods long) */
        m->l1 = clampl(per + (per >> 1) - (2 << 16), 4 << 16);
        m->l2 = clampl(m->l1 / 100 * (20 + (int32_t)mp[MP_POS] * 60 / 127), 2 << 16);
        for (i = 0; i < MLEN; i++) d1[i] = d2[i] = 0;
        break;
    case T_BRASS:
        m->l1 = clampl(per, 4 << 16);
        for (i = 0; i < MLEN; i++) d1[i] = 0;
        break;
    case T_BOW: {
        int32_t base = per - 52000, beta = 4 + (int32_t)mp[MP_POS] * 30 / 127;   /* bow 4 .. 34 % from the bridge */
        m->l2 = clampl(base / 100 * beta, 2 << 16);            /* bridge side */
        m->l1 = clampl(base - m->l2, 2 << 16);                 /* neck side */
        for (i = 0; i < MLEN; i++) d1[i] = d2[i] = 0;
        break;
    }
    case T_VOX: vox_start(m); break;            /* 2.1 */
    case T_REED:                                /* the reeds at rest; each starts at its own phase (they beat freely) */
        for (i = 0; i < 4u; i++) { m->mph[i] = mnz * (i + 1u) * 0x9E3779B9u; m->mamp[i] = 0; (void)mnoise(); }
        m->z1 = 0; m->lp = m->lp2 = 0; m->r1 = 0;
        break;
    }
}

/* ---- 32 frames of one voice: pitch (note << 8, bend and vibrato in), env (the ADSR, Q15: the breath or the bow,
 * and the gate on everything), mp: the part's model knobs */
static void mv_block(uint32_t v, const uint8_t *mp, int32_t pitch, int32_t env, int32_t *out, uint32_t n)
{
    mv_t *m = &mv[v];
    int16_t *d1 = mline1[v], *d2 = mline2[v];
    uint32_t i, w = m->w;
    int32_t vib, trem = 32767, amp = m->amp, body = mp[MP_BODY] * 180, a = m->a;
    m->vib_ph += LFOINC[mp[MP_VRATE] & 127u];
    {
        uint32_t t = (m->vib_ph & 0x80000000u) ? ~m->vib_ph : m->vib_ph;
        vib = (((int32_t)(t >> 15) - 32768) * mp[MP_VDEP]) >> 14;      /* up to +-half a semitone (Q8) */
    }
    int32_t e0 = mv_env0, de = ((int32_t)env - mv_env0) / (int32_t)n, tr0;   /* (1.6: the ramps) */
    if (mp[MP_TREM]) {                          /* tremolo, about 5.5 Hz */
        uint32_t t;
        m->trem_ph += 17140000u;
        t = (m->trem_ph & 0x80000000u) ? ~m->trem_ph : m->trem_ph;
        trem = 32767 - ((((int32_t)(t >> 16)) * mp[MP_TREM]) >> 8);
    }
    tr0 = m->trem0 ? m->trem0 : trem; m->trem0 = trem;
    pitch += vib;
    switch (m->type) {
    case T_PIANO: {
        int32_t per = per_q16(pitch), nn = pitch >> 8, fr = pitch & 255, d, l1, l2, c = m->pc, g, g2, pk = 0;
        int32_t det = (per >> 11) * (int32_t)mp[MP_DET] / 8, nzl = (m->nz >> 4);
        int byp = c == 32767;
        /* the damper: the key let go (below F#6: the top keys have none, as on a piano) puts the felt on the strings */
        if (!mv_gate && (pitch >> 8) < 90 && !m->damped) m->damped = 1;
        if (m->damped) m->gd = loop_gain_ms(per, 30u + (uint32_t)mv_rel * 4u);   /* RELEASE: 30 .. 540 ms */
        g = m->damped ? m->gd : m->g; g2 = m->damped ? m->gd : m->g2;
        if (nn < 0) { nn = 0; fr = 0; }
        if (nn > 126) { nn = 126; fr = 255; }
        d = PND[nn] + (((PND[nn + 1] - PND[nn]) >> 8) * fr);  /* the filters' delay at the note: off the line */
        uint32_t i1, i2;
        int32_t f1, f2, h1, h2;
        l1 = clampl(per - d, 2 << 16); l2 = clampl(per - det - d, 2 << 16);
        m->l1 = l1; m->l2 = l2;
        /* the fractional delay by a first-order allpass (Jaffe & Smith), not a linear read: on a short string the
         * linear read's low-pass takes seconds off the high notes. The fraction kept in 0.1 .. 1.1 samples */
        i1 = (uint32_t)((l1 - 6554) >> 16); f1 = l1 - (int32_t)(i1 << 16);
        i2 = (uint32_t)((l2 - 6554) >> 16); f2 = l2 - (int32_t)(i2 << 16);
        h1 = (int32_t)(((uint32_t)(65536 - f1) << 15) / (uint32_t)(65536 + f1));   /* (1 - f) / (1 + f), Q15 */
        h2 = (int32_t)(((uint32_t)(65536 - f2) << 15) / (uint32_t)(65536 + f2));
        {                                       /* 1.6: the per-sample state in locals (the compiler reloaded it from m
                                                   every sample: the lines and out may alias it), back after the loop */
        int32_t iy1 = m->iy1, iy2 = m->iy2, lp1 = m->lp, lp2 = m->lp2, dcx = m->dcx, dcy = m->dcy, bp1 = m->bp1, bp2 = m->bp2;
        int32_t ax10 = m->ax1[0], ax11 = m->ax1[1], ax12 = m->ax1[2], ay10 = m->ay1[0], ay11 = m->ay1[1], ay12 = m->ay1[2];
        int32_t ax20 = m->ax2[0], ax21 = m->ax2[1], ax22 = m->ax2[2], ay20 = m->ay2[0], ay21 = m->ay2[1], ay22 = m->ay2[2];
        const int32_t bf = m->bf;
        uint32_t nzr = mnz;
#define PNOISE() (nzr ^= nzr << 13, nzr ^= nzr >> 17, nzr ^= nzr << 5, (int32_t)nzr >> 17)
        for (i = 0; i < n; i++) {
            int32_t x1, x2, y1, y2, e = 0, s;
            x1 = ((h1 * (d1[(w - i1) & MMASK] - iy1) + 16384) >> 15) + d1[(w - i1 - 1u) & MMASK]; iy1 = x1;
            x2 = ((h2 * (d2[(w - i2) & MMASK] - iy2) + 16384) >> 15) + d2[(w - i2 - 1u) & MMASK]; iy2 = x2;
            if (m->hon || m->ht < m->hend + m->hd) {   /* the hammer against the felt: F = K d^p; the string under it
                                                   moves with the force (F / 2Z), its echo from the near end (2 x the
                                                   strike point later, turned over) and what comes back round the loop.
                                                   (After it leaves, its echo still goes in: the force's wave nets out) */
                int32_t f = 0, er;
                if (m->hon) {
                    int32_t dd = (m->yh - m->ys) >> 8, dv = 0;
                    if (dd > 0) {
                        int32_t lg = (int32_t)(((int64_t)m->hpe * ilog2q16((uint32_t)dd)) >> 8);
                        f = iexp2q16(m->hce + lg); dv = iexp2q16(m->hcv + lg);
                        if (f > 32767) f = 32767;
                    }
                    m->vh -= dv; m->yh += m->vh;
                    if ((dd <= 0 && m->vh < 0) || m->ht > 1500u) {   /* thrown back off the string (or let go) */
                        m->hon = 0; m->hend = m->ht; f = 0;
#ifdef DINGHY_HOST
                        if (getenv("OB_HAMMER")) fprintf(stderr, "HAMMER note %d contact %u samples\n", pitch >> 8, m->ht);
#endif
                    }
                }
                er = m->ht >= m->hd ? hring[v][(m->ht - m->hd) & 511u] : 0;
                hring[v][m->ht & 511u] = (int16_t)f;
                e = f - er;                     /* the force's wave into the string, the near end's echo with it */
                if (m->hon) m->ys += ((e + ((x1 + x2) >> 1)) * 2642) >> 7;   /* (1 LSB of wave = 0.0806 x 1/16 um a sample) */
                m->ht++;
            }
            /* (rounding: a floor's half-LSB bias adds up to a DC offset of thousands in a loop that rings for seconds,
             * and plain rounding stalls the decay once a step is under half an LSB (-33 dB). The loss and the gain
             * round at random (unbiased, so the string dies away smoothly to the last bit) */
            uint32_t rr = (uint32_t)PNOISE() & 0x7FFFu, r2 = (rr * 7u + 12345u) & 0x7FFFu;
            lp1 += ((x1 - lp1) * a + (int32_t)rr) >> 15; y1 = lp1;   /* the loss */
            lp2 += ((x2 - lp2) * a + (int32_t)r2) >> 15; y2 = lp2;
            if (!byp) {                         /* dispersion: y = c (x - y[-1]) + x[-1], three a string */
                int32_t o;
                o = ((c * (y1 - ay10) + 16384) >> 15) + ax10; ax10 = y1; ay10 = o; y1 = o;
                o = ((c * (y1 - ay11) + 16384) >> 15) + ax11; ax11 = y1; ay11 = o; y1 = o;
                o = ((c * (y1 - ay12) + 16384) >> 15) + ax12; ax12 = y1; ay12 = o; y1 = o;
                o = ((c * (y2 - ay20) + 16384) >> 15) + ax20; ax20 = y2; ay20 = o; y2 = o;
                o = ((c * (y2 - ay21) + 16384) >> 15) + ax21; ax21 = y2; ay21 = o; y2 = o;
                o = ((c * (y2 - ay22) + 16384) >> 15) + ax22; ax22 = y2; ay22 = o; y2 = o;
            }
            d1[w & MMASK] = msat16(((y1 * g + (int32_t)r2) >> 15) + e);
            d2[w & MMASK] = msat16(((y2 * g2 + (int32_t)rr) >> 15) + e);
            w++;
            s = (x1 + x2) >> 1;
            { int32_t o = s - dcx + ((dcy * 32604 + 16384) >> 15); dcx = s; dcy = o; s = o; }   /* DC blocker */
            if (m->nz) {                        /* the soundboard's knock: low, short */
                m->nlp += ((((PNOISE() * nzl) >> 13) - m->nlp) * 2600) >> 15;
                s += m->nlp;
                m->nz -= (m->nz >> 10) + 1;
                if (m->nz < 0) m->nz = 0;
            }
            bp1 += (bf * bp2) >> 15;            /* the body: a band-pass */
            bp2 += (bf * (s - bp1 - bp2)) >> 15;
            y1 = s + ((bp2 * body) >> 15);
            y1 = (y1 * amp) >> 15;
            out[i] += y1;                       /* (no ADSR: the hammer, the strings and the damper make the envelope) */
            pk |= y1 < 0 ? -y1 : y1;
        }
#undef PNOISE
        mnz = nzr;
        m->iy1 = iy1; m->iy2 = iy2; m->lp = lp1; m->lp2 = lp2; m->dcx = dcx; m->dcy = dcy; m->bp1 = bp1; m->bp2 = bp2;
        m->ax1[0] = ax10; m->ax1[1] = ax11; m->ax1[2] = ax12; m->ay1[0] = ay10; m->ay1[1] = ay11; m->ay1[2] = ay12;
        m->ax2[0] = ax20; m->ax2[1] = ax21; m->ax2[2] = ax22; m->ay2[0] = ay20; m->ay2[1] = ay21; m->ay2[2] = ay22;
        }
        m->lvl = pk > m->lvl ? pk : m->lvl - (m->lvl >> 4);
        if (!m->hon && m->lvl < 3 && (m->damped || !mv_gate)) m->on = 0;   /* (silent: the voice is free) */
        (void)env;
        break;
    }
    case T_PLUCK: {
        int32_t per = per_q16(pitch), g = m->g, l1 = clampl(per - a, 2 << 16), l2 = m->l2;
        m->l1 = l1; m->l2 = l2;
        for (i = 0; i < n; i++) {
            int32_t x = dread(d1, w, l1), y;
            y = x + (((m->lp - x) * a) >> 16); m->lp = x;   /* x + a (x[-1] - x) / 2 */
            d1[w & MMASK] = msat16((y * g) >> 15);
            w++;
            m->bp1 += (m->bf * m->bp2) >> 15;   /* the body: a band-pass on the string */
            m->bp2 += (m->bf * (x - m->bp1 - m->bp2)) >> 15;
            y = x + ((m->bp2 * body) >> 15);
            out[i] += ((y >> 2) * (((amp >> 3) * (e0 >> 3)) >> 12)) >> 10;   /* (32-bit: amp x env as one gain, Q12) */
            e0 += de;
        }
        break;
    }
    case T_EP: case T_MODAL: {
        uint32_t k;
        int32_t bark = (int32_t)mp[MP_POS] * 3, ak[4], dk[4], gq, dg;
        {                                       /* (amp x env x tremolo as one gain, Q12, ramped: 32-bit a sample) */
            int32_t ga = (((amp >> 3) * (e0 >> 3)) >> 12) * (tr0 >> 3) >> 12, gb = (((amp >> 3) * (env >> 3)) >> 12) * (trem >> 3) >> 12;
            gq = ga; dg = (gb - ga) / (int32_t)n;
        }
        for (k = 0; k < 4u; k++) {              /* 1.6: each mode's decay ramped over the block (was a step a block) */
            int32_t nx = (int32_t)(((int64_t)m->mamp[k] * m->mdec[k]) >> 16);
            ak[k] = m->mamp[k] >> 8; dk[k] = ((nx >> 8) - ak[k]) / (int32_t)n;
        }
        for (i = 0; i < n; i++) {
            int32_t y = 0;
            for (k = 0; k < 4u; k++) {
                if (!m->mamp[k]) continue;
                m->mph[k] += m->minc[k];
                y += (sine(m->mph[k]) * (ak[k] >> 4)) >> 12;
                ak[k] += dk[k];
            }
            if (m->nz) {                        /* the mallet's or the hammer's click */
                y += (mnoise() * (m->nz >> 4)) >> 13;
                m->nz -= (m->nz >> 6) + 1;
                if (m->nz < 0) m->nz = 0;
            }
            if (m->type == T_EP) {              /* the pickup: an asymmetric bend makes the bark */
                int32_t ay = y < 0 ? -y : y;
                if (ay > 46000) { ay = 46000; y = y < 0 ? -46000 : 46000; }   /* (1.6: no wrap round: a loud note cracked) */
                y += (((y * ay) >> 15) * bark) >> 7;
            }
            out[i] += ((y >> 2) * gq) >> 10;
            gq += dg;
        }
        for (k = 0; k < 4u; k++) m->mamp[k] = (int32_t)(((int64_t)m->mamp[k] * m->mdec[k]) >> 16);
        (void)trem;
        if (!(m->mamp[0] >> 10) && !(m->mamp[1] >> 10)) m->on = 0;
        break;
    }
    case T_CLAR: {                              /* STK Clarinet, Q15 */
        int32_t l1 = clampl((per_q16(pitch) >> 1) - 54400, 2 << 16);   /* (the one-zero and the reed: 0.83 samples) */
        /* (the breath: 0.55 .. 0.85 of the envelope, ramped sample by sample below) */
        int32_t ng = (int32_t)mp[MP_NOISE] * 52, slope = -6000 - (int32_t)mp[MP_POS] * 60, x1 = m->z1;
        m->l1 = l1;
        for (i = 0; i < n; i++) {
            int32_t br = (((e0 >> 0) * (18000 + (int32_t)mp[MP_EXC] * 80)) >> 15), b, bore = dread(d1, w, l1), f, pd, r, o;
            b = br + ((((mnoise() * ng) >> 15) * br) >> 15); e0 += de;
            f = (bore + x1) >> 1; x1 = bore;                                  /* one-zero */
            f = m->lp + (((f - m->lp) * (a + 8000 > 32767 ? 32767 : a + 8000)) >> 15); m->lp = f;   /* TONE */
            pd = -((f * 31130) >> 15) - b;                                    /* -0.95 */
            r = 22938 + ((slope * pd) >> 15);                                 /* the reed: 0.7 - 0.3 pd */
            if (r > 32767) r = 32767; else if (r < -32767) r = -32767;
            o = b + ((pd * r) >> 15);
            d1[w & MMASK] = msat16(o);
            w++;
            o = bore + ((m->bp2 * body) >> 16);
            m->bp1 += (m->bf * m->bp2) >> 15; m->bp2 += (m->bf * (bore - m->bp1 - m->bp2)) >> 15;
            out[i] += (o * amp) >> 15;
        }
        m->z1 = x1;
        break;
    }
    case T_FLUTE: {                             /* STK Flute */
        int32_t per = per_q16(pitch), l1 = clampl(per + (per >> 1) - (2 << 16), 4 << 16);
        int32_t l2 = clampl(l1 / 100 * (20 + (int32_t)mp[MP_POS] * 60 / 127), 2 << 16);
        int32_t maxp = 36000 + (int32_t)mp[MP_EXC] * 50, breath = (env * maxp) >> 15, ng = (int32_t)mp[MP_NOISE] * 40;
        int32_t pole = 13000 + (127 - (int32_t)mp[MP_TONE]) * 100;           /* the bore's loss: darker when lower */
        m->l1 = l1; m->l2 = l2;
        for (i = 0; i < n; i++) {
            int32_t bore = dread(d1, w, l1) << 1, t, pd, j, o;   /* (the flute's lines hold half scale) */
            t = -(((32767 - pole) * bore) >> 15) + ((pole * m->lp) >> 15); m->lp = t;   /* one-pole, gain -1 */
            o = t - m->dcx + ((m->dcy * 32604) >> 15); m->dcx = t; m->dcy = o; t = o;   /* DC blocker */
            breath = (e0 * maxp) >> 15; e0 += de;   /* (1.6: ramped) */
            pd = breath + ((((mnoise() * ng) >> 15) * breath) >> 15) - (t >> 1);
            d2[w & MMASK] = msat16(pd >> 1);
            j = dread(d2, w, l2) << 1;                                        /* the jet */
            if (j > 49152) j = 49152; else if (j < -49152) j = -49152;         /* (beyond 1.5 the table is flat) */
            j = (int32_t)(((((int64_t)j * j) >> 15) * j) >> 15) - j;            /* x^3 - x */
            if (j > 32767) j = 32767; else if (j < -32767) j = -32767;
            pd = j + (t >> 1);
            d1[w & MMASK] = msat16(pd >> 1);
            w++;
            out[i] += (((bore * 9830) >> 15) * amp) >> 15;
        }
        break;
    }
    case T_BRASS: {                             /* the lips buzz (a pulse that narrows as the breath grows, so the
                                                   tone brightens with it) into a bore tuned to the note, out a bell */
        int32_t per = per_q16(pitch), l1 = clampl(per - onepole_comp(24000), 4 << 16);
        uint32_t inc = inc_pitch(pitch);
        int32_t maxp = 16000 + (int32_t)mp[MP_EXC] * 130, breath = (env * maxp) >> 15;
        int32_t thr = 30000 - ((breath * (40 + (int32_t)mp[MP_POS])) >> 7);   /* LIPS: tighter = brighter */
        int32_t gn = thr < 32000 ? (int32_t)((32767u << 15) / (uint32_t)(32768 - thr)) : 32767;
        int32_t fb = 24000 + (int32_t)mp[MP_BODY] * 50;                       /* BELL: how long the bore rings */
        if (thr < 2000) thr = 2000;
        m->l1 = l1;
        for (i = 0; i < n; i++) {
            int32_t sn, buzz, bore, x, y;
            m->trem_ph += inc;                  /* (the lips' phase) */
            sn = sine(m->trem_ph);
            buzz = sn > thr ? (int32_t)(((int64_t)(sn - thr) * gn) >> 15) : 0;
            buzz = (buzz * ((e0 * maxp) >> 15)) >> 15; e0 += de;   /* (1.6: the breath ramped) */
            bore = dread(d1, w, l1);
            m->lp += ((bore - m->lp) * 24000) >> 15;
            x = buzz + ((m->lp * fb) >> 15);
            d1[w & MMASK] = msat16(x);
            w++;
            y = x - m->dcx + ((m->dcy * 32604) >> 15); m->dcx = x; m->dcy = y;   /* the bell: a DC-free radiation */
            out[i] += (y * amp) >> 15;
        }
        break;
    }
    case T_VOX: vox_block(m, mp, pitch, e0, de, (amp * tr0) >> 15, out, n); break;   /* 2.1: the voice */
    case T_REED: {
        /* 1.7, the accordion: free reeds (after Millot & Cottier's and Tarnopolsky's free-reed models). Each reed is a
         * tongue swinging through its slot: it starts to swing as the bellows press (slower for a low reed, faster
         * the harder they press), and its swing grows with the pressure. Air passes only while the tongue is out of
         * the slot (|x| past the slot's edge, BITE), as much as the opening times the square root of the pressure:
         * short puffs twice a cycle, wider and so brighter as the swing grows; the pressure bends the tongue a little
         * into the slot (uneven puffs: the even partials). What is heard is the puffs' change (the radiation), through
         * the reed chamber (CASSOTTO: darker) and TONE. The reeds of a key: the 8' (always), a second and a third 8'
         * tuned sharp and flat (MUSETTE: dry .. wet, up to 40 cents), and a 16' or a 4' (REGISTER: 0 = the 16', the
         * middle the 8' alone, up = the 4'). BELLOWS: the pressure; the ADSR: the bellows over the note; TREMOLO: the
         * bellows shaken */
        uint32_t inc0 = inc_pitch(pitch), inc[4], k;
        int32_t det = mp[MP_DET], pos = mp[MP_POS], lev[4], a0[4], da[4], tgt, kspk;
        int32_t p0 = (e0 * (12000 + (int32_t)mp[MP_EXC] * 160)) >> 15, p1 = (env * (12000 + (int32_t)mp[MP_EXC] * 160)) >> 15;
        int32_t x0 = 2500 + (int32_t)mp[MP_INH] * 200, sq, off = p1 >> 4, cas = 26000 - (int32_t)mp[MP_BODY] * 150;
        int32_t ta = a + 6000 > 32767 ? 32767 : a + 6000, ng = (int32_t)mp[MP_NOISE] * 6, prev = m->z1, gq = (amp * tr0) >> 15;
        if (p1 < 0) p1 = 0;
        if (cas < 4000) cas = 4000;
        sq = isqrt32((uint32_t)p1 << 15);       /* sqrt(pressure), Q15 */
        inc[0] = inc0;
        inc[1] = inc0 + (uint32_t)(((uint64_t)inc0 * (uint32_t)(det * 12)) >> 16);            /* sharp (cents x ~38 / 4) */
        inc[2] = inc0 - (uint32_t)(((uint64_t)inc0 * (uint32_t)(det * 11)) >> 16);            /* flat */
        inc[3] = pos < 64 ? inc0 >> 1 : inc0 << 1;                                              /* the 16', the 4' */
        lev[0] = 256; lev[1] = det ? 210 : 0; lev[2] = det > 64 ? (det - 64) * 3 : 0;
        lev[3] = pos < 64 ? (64 - pos) * 4 : (pos - 64) * 3;
        if (inc[3] > 0x30000000u) lev[3] = 0;   /* (no 4' above ~3 kHz) */
        /* how fast a reed speaks: about 6 cycles at full pressure, longer softly (a block's step, Q15) */
        kspk = (int32_t)(inc0 / 24576u) * (p1 + 3000) / 15000 * (16 + (int32_t)mp[MP_DECAY]) / 76;   /* SPEAK (DECAY) */
        if (kspk > 16000) kspk = 16000;
        tgt = p1 < 600 ? 0 : 7000 + p1;          /* the swing the pressure sustains */
        if (tgt > 32000) tgt = 32000;
        for (k = 0; k < 4u; k++) {              /* the swings, ramped over the block */
            int32_t now = m->mamp[k], nx;
            int32_t kk = k == 3u && pos < 64 ? kspk / 2 : k == 3u ? kspk * 2 : kspk;   /* (the 16' slower, the 4' quicker) */
            if (kk > 20000) kk = 20000;
            nx = now + (int32_t)(((int64_t)(tgt - now) * (tgt < now ? 2 * kk : kk)) >> 15);   /* (it stops quicker than it starts) */
            a0[k] = now; da[k] = (nx - now) / (int32_t)n; m->mamp[k] = nx;
            if (!lev[k]) { a0[k] = da[k] = 0; }
        }
        for (i = 0; i < n; i++) {
            int32_t flow = 0, y;
            for (k = 0; k < 4u; k++) {
                int32_t x, o;
                if (!lev[k]) continue;
                m->mph[k] += inc[k];
                x = ((sine(m->mph[k]) * (a0[k] >> 1)) >> 14) + off;   /* the tongue */
                a0[k] += da[k];
                o = x > x0 ? x - x0 : x < -x0 ? (-x - x0) >> 3 : 0;   /* out of the slot: wide downstream,
                                                                             narrow back inside the chamber */
                o += (x >> 4);                                         /* (a little leaks round it) */
                flow += (o * lev[k]) >> 8;
            }
            flow = (flow * sq) >> 15;
            y = flow - ((prev * 29500) >> 15); prev = flow;            /* the radiation (a small source: d/dt, with
                                                                             the cassotto's lows) */
            y += ((mnoise() * ng) >> 15) * p1 >> 15;                  /* AIR */
            m->lp += ((y - m->lp) * cas) >> 15;                        /* the chamber */
            m->lp2 += ((m->lp - m->lp2) * ta) >> 15;                   /* TONE */
            m->bp1 += (m->bf * m->bp2) >> 15; m->bp2 += (m->bf * (m->lp2 - m->bp1 - m->bp2)) >> 15;
            y = m->lp2 + ((m->bp2 * body) >> 16);
            out[i] += (y * gq) >> 13;
        }
        m->z1 = prev;
        break;
    }
    case T_BOW: {                               /* STK Bowed */
        int32_t per = per_q16(pitch), base = per - 52000, beta = 4 + (int32_t)mp[MP_POS] * 30 / 127;
        int32_t l2 = clampl(base / 100 * beta, 2 << 16), l1 = clampl(base - l2, 2 << 16);
        int32_t maxv = 983 + (int32_t)mp[MP_EXC] * 52, bowv = (env * maxv) >> 15;   /* 0.03 .. 0.23 */
        int32_t slope = 5 * 32768 - (int32_t)mp[MP_EXC] * 900;                       /* 5 - 4 pressure (Q15) */
        int32_t sp = 13000 + (127 - (int32_t)mp[MP_TONE]) * 80;                      /* the string's loss */
        m->l1 = l1; m->l2 = l2;
        for (i = 0; i < n; i++) {
            int32_t br = dread(d2, w, l2), nut = -dread(d1, w, l1), bref, dv, s, s2, s4, t, nv, o;
            m->lp = (((32767 - sp) * ((br * 31130) >> 15)) >> 15) + ((sp * m->lp) >> 15);   /* one-pole, gain 0.95 */
            bref = -m->lp;
            bowv = (e0 * maxv) >> 15; e0 += de;   /* (1.6: ramped) */
            dv = bowv - (bref + nut);
            s = (int32_t)(((int64_t)dv * slope) >> 15); if (s < 0) s = -s;
            s += 24576;                                                        /* |slope x| + 0.75 */
            if (s > 32767 * 8) s = 32767 * 8;
            s2 = (int32_t)(((int64_t)s * s) >> 15); s4 = (int32_t)(((int64_t)s2 * s2) >> 15);
            t = s4 > 0 ? (int32_t)((1u << 30) / (uint32_t)s4) : 32112;          /* s^-4 */
            if (t > 32112) t = 32112; else if (t < 328) t = 328;               /* 0.01 .. 0.98 */
            nv = (dv * t) >> 15;
            d1[w & MMASK] = msat16(bref + nv);
            d2[w & MMASK] = msat16(nut + nv);
            w++;
            m->bp1 += (m->bf * m->bp2) >> 15; m->bp2 += (m->bf * (br - m->bp1 - m->bp2)) >> 15;
            o = br + ((m->bp2 * body) >> 15);
            out[i] += (o * amp) >> 14;
        }
        break;
    }
    }
    m->w = w;
}
