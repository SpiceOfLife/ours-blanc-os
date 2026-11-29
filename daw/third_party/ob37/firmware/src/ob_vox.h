/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 2.1: VOICE, a singing voice (the 17th instrument of the modeling engine).
 *
 * A source-filter voice, as Klatt's and the formant singers before it: a glottal source (a saw, darkened by TONE,
 * a second one a little off by CHOIR) and breath noise, through three formants (state-variable band-passes in
 * parallel, signs alternating) set by the vowel and the size of the mouth (MOUTH). The consonants are a schedule
 * over the first ~100 ms of a syllable: a closure (silence, or a voice bar for G D B), a burst of noise at the
 * place of the stop (K velar ~1.8 kHz, T alveolar ~4 kHz, P labial ~0.9 kHz), aspiration (K T P), a hiss
 * (S ~6 kHz, SH ~3.5 kHz, Z voiced), breath through the vowel (H), a nasal murmur (N M), a flap (R), a glide (Y W),
 * then the formants move from the consonant's place to the vowel's (GLIDE).
 *
 * The syllable: the pads (the vocal pad map below) pick a consonant and a vowel; a key sings it. While keys are
 * held a new syllable is sung on them at once (a vowel alone: the mouth just moves to it).
 *
 * Included by ob_model.h after mv_t. */

/* the pads, as on the keyboard: the top row the consonants, the bottom row the vowels, N, the voicing mark, W */
enum { VC_NONE, VC_K, VC_S, VC_T, VC_N, VC_H, VC_M, VC_Y, VC_R, VC_W, VC_G, VC_Z, VC_D, VC_B, VC_P, NVC };
enum { VV_A, VV_I, VV_U, VV_E, VV_O, VV_N, NVV };
static const uint8_t VOX_TOP[8] = {VC_K, VC_S, VC_T, VC_N, VC_H, VC_M, VC_Y, VC_R};   /* the top row, left to right */
#define VOX_PAD_DK 6u                            /* the bottom row: A I U E O N, then the voicing mark, then W */
#define VOX_PAD_W 7u
static volatile uint8_t vox_c, vox_v = VV_A;     /* main: the syllable the keys sing */
static volatile uint32_t vox_trig;               /* main: counts the syllables picked (held notes sing a new one) */
static uint32_t vox_ms;                          /* main: when it was picked (the screen's mouth) */
static uint8_t vox_hc, vox_dk;                   /* main: the consonant pad held (VC_*), the voicing mark's taps */

static const uint16_t VF1[NVV] = {750, 300, 350, 480, 520, 280};
static const uint16_t VF2[NVV] = {1250, 2250, 1350, 1900, 900, 1200};
static const uint16_t VF3[NVV] = {2650, 3000, 2400, 2600, 2500, 2500};
static const uint8_t VOX_VOICED[NVC] = {0, VC_G, VC_Z, VC_D, VC_N, VC_B, VC_M, VC_Y, VC_R, VC_W, VC_G, VC_Z, VC_D, VC_B, VC_P};

/* ---- the schedule of a syllable at t ms: the voice's and the noise's level (Q15), where the noise is (Hz; 0:
 * through the formants: aspiration), where the formants start (the consonant's place, Hz; 0: from where they were)
 * and when they start to move (ms) */
typedef struct { int32_t va, na, nf, l1, l2, l3, tc; } vsched_t;
static void vox_sched(uint32_t c, uint32_t v, int32_t t, int32_t sk, vsched_t *s)
{
    int32_t front = v == VV_I || v == VV_E;
    int32_t c0 = 30 * sk >> 8;                   /* (the closure, ms, CONSONANT scales them all) */
    s->va = 32767; s->na = 0; s->nf = 0; s->l1 = s->l2 = s->l3 = 0; s->tc = 0;
    switch (c) {
    case VC_K: case VC_G: case VC_T: case VC_D: case VC_P: case VC_B: {
        int32_t vd = c == VC_G || c == VC_D || c == VC_B, b = 10 * sk >> 8, asp = vd ? 0 : 25 * sk >> 8;
        int32_t bf = c == VC_K || c == VC_G ? (front ? 2800 : 1800) : c == VC_T || c == VC_D ? 4000 : 900;
        if (c == VC_T && v == VV_I) { b = 60 * sk >> 8; bf = 3200; asp = 0; }   /* CHI: a hiss after the stop */
        if (c == VC_T && v == VV_U) { b = 50 * sk >> 8; bf = 6000; asp = 0; }   /* TSU */
        if ((c == VC_D) && (v == VV_I || v == VV_U)) { b = 40 * sk >> 8; bf = v == VV_I ? 3200 : 6000; }
        s->l1 = 250; s->l2 = c == VC_K || c == VC_G ? (front ? 2200 : 1500) : c == VC_T || c == VC_D ? 1800 : 800;
        s->l3 = 2500;
        s->tc = c0 + b + asp;
        if (t < c0) { s->va = vd ? 4000 : 0; s->na = 0; }   /* the closure (G D B: a voice bar) */
        else if (t < c0 + b) { s->va = vd ? 9000 : 0; s->na = 30000; s->nf = bf; }   /* the burst */
        else if (t < c0 + b + asp) { s->va = 0; s->na = 12000; s->nf = 0; }        /* aspiration */
        else if (t < s->tc + 10) s->va = (t - s->tc) * 3276;                         /* the voice comes in */
        break;
    }
    case VC_S: case VC_Z: {
        int32_t d = 95 * sk >> 8, sh = v == VV_I;
        s->tc = d;
        s->l1 = 280; s->l2 = sh ? 2200 : 1700; s->l3 = 2700;
        if (t < d) { s->va = c == VC_Z ? 8000 : 0; s->na = t < 15 ? t * 1500 : 22000; s->nf = sh ? 3500 : 6200; }
        else if (t < d + 10) s->va = (t - d) * 3276;
        break;
    }
    case VC_H: {
        int32_t d = 75 * sk >> 8;
        s->tc = d;
        if (t < d) { s->va = 0; s->na = 16000; s->nf = v == VV_I ? 3500 : v == VV_U ? 1300 : 0; }
        else if (t < d + 10) s->va = (t - d) * 3276;
        break;
    }
    case VC_N: case VC_M: {
        int32_t d = 60 * sk >> 8;
        s->tc = d;
        s->l1 = 260; s->l2 = c == VC_N ? 1700 : 850; s->l3 = 2300;
        if (t < d) s->va = 20000;
        break;
    }
    case VC_R: {
        int32_t d = 18 * sk >> 8;
        s->tc = d;
        s->l1 = 400; s->l2 = 1500; s->l3 = 1900;
        if (t < d) s->va = 12000;
        break;
    }
    case VC_Y: s->l1 = 300; s->l2 = 2250; s->l3 = 3000; s->tc = 15; break;
    case VC_W: s->l1 = 330; s->l2 = 750; s->l3 = 2400; s->tc = 15; break;
    default: break;
    }
}

static inline int32_t vox_hz2f(int32_t hz) { int32_t f = hz * 4669 / 1000; return f > 24000 ? 24000 : f < 30 ? 30 : f; }

/* the per-voice state, in the modeling voice's fields:
 *   mph[0], mph[1] the sources' phases; ht samples since the syllable; hd the syllable (c | v << 4); hend the
 *   vox_trig it was sung for; hon a fresh note (the voice fades in); minc[0..2] the formants' start (Hz), mdec[0..2]
 *   where they are now (Hz); mamp[0] the voice's level, mamp[1] the noise's (Q15, ramped); the filters: F1 lp/lp2,
 *   F2 z1/dcx, F3 dcy/r1, the noise's band-pass r2/c1, the source's tone c2 */
static void vox_start(mv_t *m)
{
    m->ht = 0; m->hd = (uint32_t)(vox_c | vox_v << 4); m->hend = vox_trig; m->hon = 1;
    m->mph[0] = 0; m->mph[1] = 0x40000000u;
    m->minc[0] = VF1[vox_v % NVV]; m->minc[1] = VF2[vox_v % NVV]; m->minc[2] = VF3[vox_v % NVV];
    m->mdec[0] = m->minc[0]; m->mdec[1] = m->minc[1]; m->mdec[2] = m->minc[2];
    m->mamp[0] = m->mamp[1] = 0;
    m->lp = m->lp2 = m->z1 = m->dcx = m->dcy = m->r1 = m->r2 = m->c1 = m->c2 = 0;
}
static void vox_block(mv_t *m, const uint8_t *mp, int32_t pitch, int32_t e0, int32_t de, int32_t gq, int32_t *out, uint32_t n)
{
    uint32_t i, c, v, k;
    int32_t t, sk, msz, gl, va0, na0, dva, dna, f[3], q[3] = {5900, 3900, 3300}, g[3], nfq, tc, inc, inc2, srcc, br;
    vsched_t s;
    if (m->hend != vox_trig) {                   /* a new syllable on a held note */
        m->hend = vox_trig; m->ht = 0; m->hd = (uint32_t)(vox_c | vox_v << 4); m->hon = 0;
        for (k = 0; k < 3u; k++) m->minc[k] = m->mdec[k];
    }
    c = m->hd & 15u; v = (m->hd >> 4) % NVV;
    t = (int32_t)(m->ht / 44u);                  /* ms */
    sk = 128 + (int32_t)mp[MP_DECAY] * 2;        /* CONSONANT: x0.5 .. x1.5 (Q8) */
    msz = 820 + (int32_t)mp[MP_POS] * 340 / 127; /* MOUTH: the formants x0.82 (deep) .. x1.16 (small) */
    gl = 25 + (int32_t)mp[MP_INH];               /* GLIDE: ms */
    vox_sched(c, v, t, sk, &s);
    if (m->hon && c == VC_NONE && t < 25) s.va = t * 1310;   /* (a vowel alone: in over 25 ms) */
    if (v == VV_N) { s.l1 = 0; }                 /* (N: the murmur below) */
    {                                            /* where the formants are now: from the place (or from where they
                                                    were) to the vowel, over GLIDE after the consonant */
        int32_t tg[3], fr[3], u;
        tg[0] = VF1[v] * msz / 1000; tg[1] = VF2[v] * msz / 1000; tg[2] = VF3[v] * msz / 1000;
        if (s.l1) { fr[0] = s.l1 * msz / 1000; fr[1] = s.l2 * msz / 1000; fr[2] = s.l3 * msz / 1000; }
        else { fr[0] = (int32_t)m->minc[0]; fr[1] = (int32_t)m->minc[1]; fr[2] = (int32_t)m->minc[2]; }
        tc = s.tc;
        u = t <= tc ? 0 : t >= tc + gl ? 256 : (t - tc) * 256 / gl;
        u = (u * u * (768 - 2 * u)) >> 16;       /* (an S-curve: 0 .. 256) */
        for (k = 0; k < 3u; k++) {
            int32_t hz = fr[k] + (((tg[k] - fr[k]) * u) >> 8);
            m->mdec[k] = (uint32_t)hz;
            f[k] = vox_hz2f(hz);
        }
    }
    g[0] = 19000 + (int32_t)mp[MP_BODY] * 108;   /* CHEST: the first formant's weight */ g[1] = v == VV_I ? 9000 : v == VV_U || v == VV_O ? 12000 : 18000; g[2] = v == VV_I ? 14000 : 7000;
    if (v == VV_N || (t < s.tc && (c == VC_N || c == VC_M))) { g[1] = 2500; g[2] = 1500; f[0] = vox_hz2f(260 * msz / 1000); }   /* nasal: the mouth shut */
    nfq = s.nf ? vox_hz2f(s.nf) : 0;
    if (nfq > 23000) nfq = 23000;
    va0 = m->mamp[0]; na0 = m->mamp[1];
    dva = (s.va - va0) / (int32_t)n; dna = (s.na - na0) / (int32_t)n;
    m->mamp[0] = s.va; m->mamp[1] = s.na;
    inc = (int32_t)inc_pitch(pitch);
    inc2 = inc + (int32_t)((((uint32_t)inc >> 10) * (uint32_t)mp[MP_DET]) >> 4);   /* CHOIR: a second voice, a little sharp */
    srcc = 3000 + (int32_t)mp[MP_TONE] * 180 + (int32_t)mp[MP_EXC] * 60;   /* TONE, EFFORT: the source's low-pass */
    br = (int32_t)mp[MP_NOISE] * 60;             /* BREATH: noise with the voice */
    for (i = 0; i < n; i++) {
        int32_t src, nz = mnoise(), x, y, h, b, env = e0 >> 1;
        m->mph[0] += (uint32_t)inc; m->mph[1] += (uint32_t)inc2;
        src = (int32_t)(m->mph[0] >> 16) - 32768;
        if (mp[MP_DET]) src = (src + (int32_t)(m->mph[1] >> 16) - 32768) >> 1;
        m->c2 += ((src - m->c2) * srcc) >> 15;
        x = (((m->c2 * va0) >> 15) + ((nz * br) >> 15) * va0 / 32767);
        if (!nfq) x += (nz * na0) >> 15;         /* aspiration: noise through the formants */
        y = 0;
        /* F1 */
        m->lp += (f[0] * m->lp2) >> 15; h = x - m->lp - ((q[0] * m->lp2) >> 15);
        if (h > 120000) h = 120000; else if (h < -120000) h = -120000;
        m->lp2 += (f[0] * h) >> 15; b = m->lp2;
        if (b > 120000) b = m->lp2 = 120000; else if (b < -120000) b = m->lp2 = -120000;
        y += (((b * q[0]) >> 15) * g[0]) >> 15;
        /* F2 */
        m->z1 += (f[1] * m->dcx) >> 15; h = x - m->z1 - ((q[1] * m->dcx) >> 15);
        if (h > 120000) h = 120000; else if (h < -120000) h = -120000;
        m->dcx += (f[1] * h) >> 15; b = m->dcx;
        if (b > 120000) b = m->dcx = 120000; else if (b < -120000) b = m->dcx = -120000;
        y -= (((b * q[1]) >> 15) * g[1]) >> 15;
        /* F3 */
        m->dcy += (f[2] * m->r1) >> 15; h = x - m->dcy - ((q[2] * m->r1) >> 15);
        if (h > 120000) h = 120000; else if (h < -120000) h = -120000;
        m->r1 += (f[2] * h) >> 15; b = m->r1;
        if (b > 120000) b = m->r1 = 120000; else if (b < -120000) b = m->r1 = -120000;
        y += (((b * q[2]) >> 15) * g[2]) >> 15;
        if (nfq) {                               /* a burst or a hiss: noise at its place */
            int32_t nx = (nz * na0) >> 15;
            m->r2 += (nfq * m->c1) >> 15; h = nx - m->r2 - ((14000 * m->c1) >> 15);
            m->c1 += (nfq * h) >> 15;
            if (m->c1 > 90000) m->c1 = 90000; else if (m->c1 < -90000) m->c1 = -90000;
            y += (m->c1 * 14000) >> 15;
        }
        out[i] += (((y * env) >> 14) * gq) >> 13;
        va0 += dva; na0 += dna; e0 += de;
    }
    m->ht += n;
    if (m->ht > 44u * 4000u) m->ht = 44u * 4000u;   /* (held on: no wrap) */
    m->lvl = s.va;
}
