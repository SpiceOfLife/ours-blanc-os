/* SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-ours-blanc */
/* ob_ir.h — the ours-blanc IR loader: convolution with an impulse response (a speaker cabinet, a room, a hall, a
 * spring, any WAV), for the apps and plug-ins (not the keyboards: it needs memory they do not have). C99 / C++, float.
 *
 * Copyright (C) 2026 Yusuke Omura (ours-blanc).
 *
 * The convolver (obfx_irc_t): no latency at all, any length (up to OBFX_IR_MAX_SEC), steady CPU:
 *   taps 0 .. 63        direct, sample by sample
 *   taps 64 .. 1023     FFT blocks of 64   (overlap-save, a frequency-domain delay line)
 *   taps 1024 .. 8191   FFT blocks of 512  (the work of a block spread over the next 512 samples)
 *   taps 8192 ..        FFT blocks of 4096 (likewise over 4096)
 * One or two IR channels (mono: both sides through the same IR; stereo: left through the first, right through the
 * second). It is built off the audio thread (obfx_irc_new: resampled to the session's rate with a windowed sinc, the
 * silent tail cut, the level normalised) and then handed to the audio thread.
 *
 * The effect (obfx_irfx_t): a convolver plus MIX, LEVEL, LOW CUT, HIGH CUT and LENGTH, and the hand-over: obfx_irfx_set
 * from any one non-audio thread; the audio thread fades from the old IR to the new in 20 ms and gives the old one back
 * (obfx_irfx_collect frees it, as does the next obfx_irfx_set). No allocation, lock or free on the audio thread.
 *
 *   obfx_irfx_t fx; obfx_irfx_init(&fx, 48000);
 *   obfx_irfx_set(&fx, obfx_irc_new(chans, 2, frames, fileRate, 48000, 0));   // UI thread
 *   fx.mix = 1; fx.level_db = 0; ...                                           // any thread
 *   obfx_irfx_process(&fx, L, R, n);                                           // audio thread, in place
 *   obfx_irfx_free(&fx);                                                       // the end (not while processing) */
#ifndef OB_IR_H
#define OB_IR_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef OBFX_IR_MAX_SEC
#define OBFX_IR_MAX_SEC 10.0                     /* the longest IR kept (seconds): a long hall is about 6 */
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define OBFX_XCHG(p, v) _InterlockedExchangePointer((void *volatile *)(p), (void *)(v))
#define OBFX_CAS(p, o, v) (_InterlockedCompareExchangePointer((void *volatile *)(p), (void *)(v), (void *)(o)) == (void *)(o))
#else
#define OBFX_XCHG(p, v) __atomic_exchange_n((p), (v), __ATOMIC_ACQ_REL)
#define OBFX_CAS(p, o, v) __extension__({ __typeof__(o) obfx_o_ = (o); __atomic_compare_exchange_n((p), &obfx_o_, (v), 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE); })
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- an FFT (radix 2, complex, in place) */
typedef struct { float re, im; } obfx_cpx_t;
typedef struct { uint32_t n; obfx_cpx_t *tw; uint32_t *rev; } obfx_fft_t;

static int obfx_fft_init(obfx_fft_t *f, uint32_t n)
{
    uint32_t i, b = 0, k;
    f->n = n;
    f->tw = (obfx_cpx_t *)malloc(sizeof(obfx_cpx_t) * (n / 2u));
    f->rev = (uint32_t *)malloc(sizeof(uint32_t) * n);
    if (!f->tw || !f->rev) return 0;
    while ((1u << b) < n) b++;
    for (i = 0; i < n / 2u; i++) {
        double a = -6.283185307179586 * (double)i / (double)n;
        f->tw[i].re = (float)cos(a); f->tw[i].im = (float)sin(a);
    }
    for (i = 0; i < n; i++) {
        uint32_t r = 0;
        for (k = 0; k < b; k++) if (i & (1u << k)) r |= 1u << (b - 1u - k);
        f->rev[i] = r;
    }
    return 1;
}
static void obfx_fft_free(obfx_fft_t *f) { free(f->tw); free(f->rev); f->tw = 0; f->rev = 0; }

/* inv: 0 forward, 1 inverse (unscaled) */
static void obfx_fft(const obfx_fft_t *f, obfx_cpx_t *x, int inv)
{
    uint32_t n = f->n, i, len;
    for (i = 0; i < n; i++) {
        uint32_t r = f->rev[i];
        if (r > i) { obfx_cpx_t t = x[i]; x[i] = x[r]; x[r] = t; }
    }
    for (len = 2; len <= n; len <<= 1) {
        uint32_t half = len >> 1, step = n / len, s, j;
        for (s = 0; s < n; s += len)
            for (j = 0; j < half; j++) {
                obfx_cpx_t w = f->tw[j * step], *a = x + s + j, *b = a + half, t;
                if (inv) w.im = -w.im;
                t.re = b->re * w.re - b->im * w.im; t.im = b->re * w.im + b->im * w.re;
                b->re = a->re - t.re; b->im = a->im - t.im;
                a->re += t.re; a->im += t.im;
            }
    }
}

/* ---------------------------------------------------------------- the convolver */
#define OBFX_IR_DIRECT 64u                       /* direct taps (and the tick: every 64 samples) */
#define OBFX_IR_NST 3                            /* FFT stages */
#define OBFX_IR_ACC 32768u                       /* the output's ring (> 2 x the last stage's start) */

typedef struct {
    uint32_t N, S, P, T;                         /* block, first tap, partitions, ticks per block (N / 64) */
    obfx_fft_t fft;                              /* of 2N */
    obfx_cpx_t *H[2];                            /* the IR's spectra: P x (N + 1) per IR channel */
    obfx_cpx_t *fdl[2];                          /* the input's spectra: P x (N + 1) per side (a ring) */
    obfx_cpx_t *acc[2];                          /* a block's output spectrum being summed: N + 1 per side */
    float *x[2];                                 /* the last 2N input samples per side */
    obfx_cpx_t *work;                            /* 2N */
    uint32_t head, fill, chunk, busy;            /* newest fdl slot; samples in this block; work in hand */
    uint64_t blk_t;                              /* the block in hand began at this sample */
} obfx_irst_t;

typedef struct {
    uint32_t nch, len, fs;                       /* IR channels (1, 2), taps, rate */
    float h0[2][OBFX_IR_DIRECT];                 /* the direct taps, reversed */
    float hist[2][2u * OBFX_IR_DIRECT];          /* the input, twice (for a straight read) */
    uint32_t hw;
    uint32_t nst;
    obfx_irst_t st[OBFX_IR_NST];
    float *out[2];                               /* OBFX_IR_ACC per side */
    uint64_t t;
} obfx_irc_t;

static void obfx_irc_free(obfx_irc_t *c)
{
    uint32_t s, k;
    if (!c) return;
    for (s = 0; s < OBFX_IR_NST; s++) {
        obfx_irst_t *q = &c->st[s];
        obfx_fft_free(&q->fft);
        for (k = 0; k < 2u; k++) { free(q->H[k]); free(q->fdl[k]); free(q->acc[k]); free(q->x[k]); }
        free(q->work);
    }
    free(c->out[0]); free(c->out[1]);
    free(c);
}

static void obfx_irc_reset(obfx_irc_t *c)       /* silence (not while processing) */
{
    uint32_t s, k;
    memset(c->hist, 0, sizeof c->hist); c->hw = 0; c->t = 0;
    for (k = 0; k < 2u; k++) memset(c->out[k], 0, sizeof(float) * OBFX_IR_ACC);
    for (s = 0; s < c->nst; s++) {
        obfx_irst_t *q = &c->st[s];
        for (k = 0; k < 2u; k++) {
            memset(q->fdl[k], 0, sizeof(obfx_cpx_t) * q->P * (q->N + 1u));
            memset(q->x[k], 0, sizeof(float) * 2u * q->N);
        }
        q->head = q->fill = q->chunk = q->busy = 0; q->blk_t = 0;
    }
}

/* resample one channel with a windowed sinc (Blackman, 32 zero crossings a side; lowpassed when going down) */
static float *obfx_ir_resample(const float *x, uint32_t n, double from, double to, uint32_t *outn)
{
    double ratio = to / from, cut = ratio < 1.0 ? ratio : 1.0;
    uint32_t m = (uint32_t)floor((double)n * ratio + 0.5), i;
    const int Z = 32;
    float *y;
    if (m < 1u) m = 1u;
    y = (float *)malloc(sizeof(float) * m);
    if (!y) return 0;
    if (from == to) { memcpy(y, x, sizeof(float) * n); *outn = n; return y; }
    for (i = 0; i < m; i++) {
        double pos = (double)i / ratio, acc = 0.0;
        int c = (int)floor(pos), half = (int)ceil(Z / cut), k;
        for (k = c - half + 1; k <= c + half; k++) {
            double d = pos - k, u, w, s;
            if (k < 0 || k >= (int)n) continue;
            u = d * cut;
            if (fabs(u) >= Z) continue;
            s = u == 0.0 ? 1.0 : sin(3.141592653589793 * u) / (3.141592653589793 * u);
            w = 0.42 + 0.5 * cos(3.141592653589793 * u / Z) + 0.08 * cos(6.283185307179586 * u / Z);
            acc += x[k] * s * w * cut;
        }
        y[i] = (float)acc;
    }
    *outn = m;
    return y;
}

/* a convolver for an IR: ch[nch] (1 or 2) channels of len samples at src_fs, for a session at fs. max_sec 0: the
 * default (OBFX_IR_MAX_SEC). The IR's level is normalised (its energy). Not on the audio thread. 0: out of memory. */
static obfx_irc_t *obfx_irc_new(const float *const *ch, uint32_t nch, uint32_t len, double src_fs, double fs, double max_sec)
{
    static const uint32_t NS[OBFX_IR_NST] = {64u, 512u, 4096u}, SS[OBFX_IR_NST] = {64u, 1024u, 8192u},
                          ES[OBFX_IR_NST] = {1024u, 8192u, 0xffffffffu};
    obfx_irc_t *c;
    float *h[2] = {0, 0};
    uint32_t k, s, n = 0, maxn, L = 0;
    double e = 0.0, peak = 0.0, g;
    if (!ch || !len || nch < 1u || fs < 8000.0 || src_fs < 1000.0) return 0;
    if (nch > 2u) nch = 2u;
    c = (obfx_irc_t *)calloc(1, sizeof *c);
    if (!c) return 0;
    c->nch = nch; c->fs = (uint32_t)(fs + 0.5);
    if (max_sec <= 0.0) max_sec = OBFX_IR_MAX_SEC;
    maxn = (uint32_t)(max_sec * fs);
    for (k = 0; k < nch; k++) {
        uint32_t lim = len;
        if ((double)lim > max_sec * src_fs + 64.0) lim = (uint32_t)(max_sec * src_fs + 64.0);
        h[k] = obfx_ir_resample(ch[k], lim, src_fs, fs, &n);
        if (!h[k]) goto fail;
    }
    if (n > maxn) n = maxn;
    /* the level: the energy (averaged over the channels) to that of a 0.7 impulse, as ours blanc FX's IR loader did */
    for (k = 0; k < nch; k++) for (s = 0; s < n; s++) { double v = h[k][s]; e += v * v; if (fabs(v) > peak) peak = fabs(v); }
    e /= nch;
    g = e > 1e-20 ? 0.7 / sqrt(e) : 1.0;
    /* the silent tail (below -100 dB of the peak) is cut */
    for (s = n; s > 0u; s--) {
        int loud = 0;
        for (k = 0; k < nch; k++) if (fabs(h[k][s - 1u]) > peak * 1e-5) loud = 1;
        if (loud) break;
    }
    L = s < 1u ? 1u : s;
    c->len = L;
    for (k = 0; k < 2u; k++) {
        const float *src = h[k < nch ? k : 0u];
        for (s = 0; s < OBFX_IR_DIRECT; s++) c->h0[k][OBFX_IR_DIRECT - 1u - s] = s < L ? (float)(src[s] * g) : 0.f;
    }
    c->nst = 0;
    for (s = 0; s < OBFX_IR_NST && L > SS[s]; s++) {
        obfx_irst_t *q = &c->st[s];
        uint32_t end = L < ES[s] ? L : ES[s], p, b, side;
        q->N = NS[s]; q->S = SS[s]; q->T = q->N / OBFX_IR_DIRECT;
        q->P = (end - q->S + q->N - 1u) / q->N;
        if (!obfx_fft_init(&q->fft, 2u * q->N)) goto fail;
        q->work = (obfx_cpx_t *)malloc(sizeof(obfx_cpx_t) * 2u * q->N);
        if (!q->work) goto fail;
        for (side = 0; side < 2u; side++) {
            q->fdl[side] = (obfx_cpx_t *)calloc((size_t)q->P * (q->N + 1u), sizeof(obfx_cpx_t));
            q->acc[side] = (obfx_cpx_t *)calloc(q->N + 1u, sizeof(obfx_cpx_t));
            q->x[side] = (float *)calloc(2u * q->N, sizeof(float));
            if (!q->fdl[side] || !q->acc[side] || !q->x[side]) goto fail;
        }
        for (k = 0; k < nch; k++) {
            q->H[k] = (obfx_cpx_t *)malloc(sizeof(obfx_cpx_t) * q->P * (q->N + 1u));
            if (!q->H[k]) goto fail;
            for (p = 0; p < q->P; p++) {
                for (b = 0; b < 2u * q->N; b++) {
                    uint32_t tap = q->S + p * q->N + b;
                    q->work[b].re = b < q->N && tap < end ? (float)(h[k][tap] * g) : 0.f;
                    q->work[b].im = 0.f;
                }
                obfx_fft(&q->fft, q->work, 0);
                memcpy(q->H[k] + (size_t)p * (q->N + 1u), q->work, sizeof(obfx_cpx_t) * (q->N + 1u));
            }
        }
        c->nst = s + 1u;
    }
    for (k = 0; k < 2u; k++) { c->out[k] = (float *)calloc(OBFX_IR_ACC, sizeof(float)); if (!c->out[k]) goto fail; }
    free(h[0]); free(h[1]);
    return c;
fail:
    free(h[0]); free(h[1]);
    obfx_irc_free(c);
    return 0;
}

/* a stage's work for the block in hand: partitions [p0, p1) into the sum; on the last, back to time and out */
static void obfx_irst_mac(obfx_irc_t *c, obfx_irst_t *q, uint32_t p0, uint32_t p1, uint32_t maxtap)
{
    uint32_t side, p, b, B = q->N + 1u;
    for (side = 0; side < 2u; side++) {
        const obfx_cpx_t *H0 = q->H[c->nch > 1u ? side : 0u];
        obfx_cpx_t *a = q->acc[side];
        for (p = p0; p < p1; p++) {
            const obfx_cpx_t *h = H0 + (size_t)p * B, *x = q->fdl[side] + (size_t)((q->head + q->P - p) % q->P) * B;
            if (q->S + p * q->N >= maxtap) break;  /* LENGTH */
            for (b = 0; b < B; b++) {
                a[b].re += h[b].re * x[b].re - h[b].im * x[b].im;
                a[b].im += h[b].re * x[b].im + h[b].im * x[b].re;
            }
        }
    }
}
static void obfx_irst_finish(obfx_irc_t *c, obfx_irst_t *q)
{
    uint32_t side, b, N = q->N;
    float sc = 1.0f / (float)(2u * N);
    for (side = 0; side < 2u; side++) {
        obfx_cpx_t *w = q->work, *a = q->acc[side];
        uint64_t at = q->blk_t + q->S;
        for (b = 0; b <= N; b++) w[b] = a[b];
        for (b = 1; b < N; b++) { w[2u * N - b].re = a[b].re; w[2u * N - b].im = -a[b].im; }
        obfx_fft(&q->fft, w, 1);
        for (b = 0; b < N; b++) c->out[side][(uint32_t)(at + b) & (OBFX_IR_ACC - 1u)] += w[N + b].re * sc;
        memset(a, 0, sizeof(obfx_cpx_t) * (N + 1u));
    }
}
/* a block of the stage's input is complete: its spectrum into the delay line, the work begins */
static void obfx_irst_block(obfx_irc_t *c, obfx_irst_t *q, uint32_t maxtap)
{
    uint32_t side, b, N = q->N;
    q->head = (q->head + 1u) % q->P;
    for (side = 0; side < 2u; side++) {
        obfx_cpx_t *w = q->work;
        for (b = 0; b < 2u * N; b++) { w[b].re = q->x[side][b]; w[b].im = 0.f; }
        obfx_fft(&q->fft, w, 0);
        memcpy(q->fdl[side] + (size_t)q->head * (N + 1u), w, sizeof(obfx_cpx_t) * (N + 1u));
        memmove(q->x[side], q->x[side] + N, sizeof(float) * N);
    }
    q->blk_t = c->t - N;
    q->busy = 1; q->chunk = 0; q->fill = 0;
    if (q->T == 1u) { obfx_irst_mac(c, q, 0, q->P, maxtap); obfx_irst_finish(c, q); q->busy = 0; }
}
/* every 64 samples: a share of each stage's work in hand */
static void obfx_irc_tick(obfx_irc_t *c, uint32_t maxtap)
{
    uint32_t s;
    for (s = 0; s < c->nst; s++) {
        obfx_irst_t *q = &c->st[s];
        uint32_t p0, p1;
        if (!q->busy || q->T == 1u) continue;
        p0 = q->chunk * q->P / q->T; p1 = (q->chunk + 1u) * q->P / q->T;
        obfx_irst_mac(c, q, p0, p1, maxtap);
        if (++q->chunk == q->T) { obfx_irst_finish(c, q); q->busy = 0; }
    }
}

/* wet = the input through the IR; maxtap: LENGTH in samples (0: all). In place is fine. */
static void obfx_irc_process(obfx_irc_t *c, const float *inl, const float *inr, float *outl, float *outr, uint32_t n,
                             uint32_t maxtap)
{
    uint32_t i, s, k, dl = OBFX_IR_DIRECT;
    if (!maxtap || maxtap > c->len) maxtap = c->len;
    if (maxtap < dl) dl = maxtap;
    for (i = 0; i < n; i++) {
        float x[2] = {inl[i], inr[i]}, y[2];
        uint32_t side, pos = (uint32_t)c->t & (OBFX_IR_ACC - 1u);
        c->hist[0][c->hw] = c->hist[0][c->hw + OBFX_IR_DIRECT] = x[0];
        c->hist[1][c->hw] = c->hist[1][c->hw + OBFX_IR_DIRECT] = x[1];
        for (side = 0; side < 2u; side++) {
            const float *h = c->h0[side] + (OBFX_IR_DIRECT - dl), *hx = c->hist[side] + c->hw + OBFX_IR_DIRECT + 1u - dl;
            float a0 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
            for (k = 0; k + 4u <= dl; k += 4u) { a0 += h[k] * hx[k]; a1 += h[k + 1u] * hx[k + 1u]; a2 += h[k + 2u] * hx[k + 2u]; a3 += h[k + 3u] * hx[k + 3u]; }
            for (; k < dl; k++) a0 += h[k] * hx[k];
            y[side] = (a0 + a1) + (a2 + a3) + c->out[side][pos];
            c->out[side][pos] = 0.f;
        }
        c->hw = (c->hw + 1u) & (OBFX_IR_DIRECT - 1u);
        for (s = 0; s < c->nst; s++) { obfx_irst_t *q = &c->st[s]; q->x[0][q->N + q->fill] = x[0]; q->x[1][q->N + q->fill] = x[1]; }
        outl[i] = y[0]; outr[i] = y[1];
        c->t++;
        for (s = 0; s < c->nst; s++) if (++c->st[s].fill == c->st[s].N) obfx_irst_block(c, &c->st[s], maxtap);
        if (!(c->t & (OBFX_IR_DIRECT - 1u))) obfx_irc_tick(c, maxtap);
    }
}

/* ---------------------------------------------------------------- the effect */
typedef struct { float b0, b1, b2, a1, a2, z1[2], z2[2]; } obfx_bq_t;
static void obfx_bq_set(obfx_bq_t *q, int hp, double f, double fs)
{
    double w = 6.283185307179586 * f / fs, cw = cos(w), al = sin(w) / (2.0 * 0.7071067811865476), a0 = 1.0 + al;
    double b0 = hp ? (1.0 + cw) / 2.0 : (1.0 - cw) / 2.0, b1 = hp ? -(1.0 + cw) : 1.0 - cw;
    q->b0 = (float)(b0 / a0); q->b1 = (float)(b1 / a0); q->b2 = q->b0;
    q->a1 = (float)(-2.0 * cw / a0); q->a2 = (float)((1.0 - al) / a0);
}
static inline float obfx_bq_run(obfx_bq_t *q, int c, float x)
{
    float y = q->b0 * x + q->z1[c];
    q->z1[c] = q->b1 * x - q->a1 * y + q->z2[c];
    q->z2[c] = q->b2 * x - q->a2 * y;
    return y;
}

#define OBFX_IR_RETIRE 4
typedef struct {
    /* settings (any thread) */
    volatile float mix;                          /* 0..1 (1: the wet sound only) */
    volatile float level_db;                     /* the wet sound's level */
    volatile float lowcut_hz, highcut_hz;        /* on the wet sound (20 / 20000: off) */
    volatile float length_ms;                    /* 0: the whole IR */
    /* inside */
    uint32_t fs;
    obfx_irc_t *cur, *old, *keep;                /* the audio thread's: now, fading out, waiting to be given back */
    obfx_irc_t *volatile pending;                /* handed over, not yet taken */
    obfx_irc_t *volatile retired[OBFX_IR_RETIRE];/* given back, to be freed */
    uint32_t fade;                               /* samples into the cross-fade */
    float lc, hc;                                /* the filters' current settings */
    obfx_bq_t lo, hi;
    float g_mix, g_lvl;                          /* smoothed */
} obfx_irfx_t;
#define OBFX_IR_FADE 1024u                       /* (about 20 ms) */

static void obfx_irfx_init(obfx_irfx_t *f, uint32_t fs)
{
    memset((void *)f, 0, sizeof *f);
    f->mix = 1.f; f->level_db = 0.f; f->lowcut_hz = 20.f; f->highcut_hz = 20000.f; f->length_ms = 0.f;
    f->fs = fs ? fs : 48000u; f->lc = f->hc = -1.f; f->g_mix = 1.f; f->g_lvl = 1.f;
}
static void obfx_irfx_collect(obfx_irfx_t *f)  /* free what the audio thread gave back (a non-audio thread) */
{
    int k;
    for (k = 0; k < OBFX_IR_RETIRE; k++) { obfx_irc_t *r = (obfx_irc_t *)OBFX_XCHG(&f->retired[k], (obfx_irc_t *)0); if (r) obfx_irc_free(r); }
}
/* hand an IR to the audio thread (0: none: the effect passes the sound). A non-audio thread; the IR is the effect's now. */
static void obfx_irfx_set(obfx_irfx_t *f, obfx_irc_t *c)
{
    obfx_irc_t *was;
    static obfx_irc_t none_;                     /* (the "no IR" mark: len 0, never freed) */
    obfx_irfx_collect(f);
    was = (obfx_irc_t *)OBFX_XCHG(&f->pending, c ? c : &none_);
    if (was && was->len) obfx_irc_free(was);   /* (never taken: replaced) */
}
/* the session's rate changed, or the very start: what is not running can be swapped at once (not while processing) */
static void obfx_irfx_free(obfx_irfx_t *f)
{
    obfx_irc_t *p = (obfx_irc_t *)OBFX_XCHG(&f->pending, (obfx_irc_t *)0);
    if (p && p->len) obfx_irc_free(p);
    if (f->cur) obfx_irc_free(f->cur);
    if (f->old) obfx_irc_free(f->old);
    if (f->keep) obfx_irc_free(f->keep);
    f->cur = f->old = f->keep = 0;
    obfx_irfx_collect(f);
}
static int obfx_irfx_loaded(const obfx_irfx_t *f) { return f->cur != 0 || (f->pending && f->pending->len); }

static void obfx_irfx_give_back(obfx_irfx_t *f, obfx_irc_t *c)
{
    int k;
    for (k = 0; k < OBFX_IR_RETIRE && c; k++) if (OBFX_CAS(&f->retired[k], (obfx_irc_t *)0, c)) c = 0;
    f->keep = c;                                 /* (all full: later) */
}

/* in place; the audio thread */
static void obfx_irfx_process(obfx_irfx_t *f, float *L, float *R, uint32_t n)
{
    float wl[64], wr[64], ol[64], orr[64];
    if (f->keep) { obfx_irc_t *k = f->keep; f->keep = 0; obfx_irfx_give_back(f, k); }
    if (!f->old && f->pending) {
        obfx_irc_t *p = (obfx_irc_t *)OBFX_XCHG(&f->pending, (obfx_irc_t *)0);
        if (p) {
            if (!p->len) p = 0;                  /* (the "none" mark) */
            if (p && p->fs != f->fs) { obfx_irfx_give_back(f, p); p = 0; }   /* (built for another rate: not used) */
            else {
                if (!f->cur) f->g_mix = 0.f;     /* from nothing: the wet sound fades in (the mix) */
                f->old = f->cur; f->cur = p; f->fade = 0;
            }
        }
    }
    if (!f->cur && !f->old) return;
    {
        float lc = f->lowcut_hz, hc = f->highcut_hz, ms = f->length_ms;
        float tmix = f->mix < 0.f ? 0.f : f->mix > 1.f ? 1.f : f->mix, tlvl = powf(10.f, f->level_db / 20.f);
        uint32_t maxtap = ms > 0.f ? (uint32_t)(ms * 0.001f * (float)f->fs) : 0u;
        if (maxtap == 0u && ms > 0.f) maxtap = 1u;
        if (lc != f->lc) { f->lc = lc; obfx_bq_set(&f->lo, 1, lc < 10.f ? 10.0 : lc, f->fs); }
        if (hc != f->hc) { f->hc = hc; obfx_bq_set(&f->hi, 0, hc > 0.45f * f->fs ? 0.45 * f->fs : hc, f->fs); }
        while (n) {
            uint32_t m = n > 64u ? 64u : n, i;
            if (f->cur) obfx_irc_process(f->cur, L, R, wl, wr, m, maxtap); else memset(wl, 0, sizeof wl), memset(wr, 0, sizeof wr);
            if (f->old && f->cur) {              /* one IR to another: a cross-fade of the two */
                obfx_irc_process(f->old, L, R, ol, orr, m, maxtap);
                for (i = 0; i < m; i++) {
                    float a = f->fade < OBFX_IR_FADE ? (float)(f->fade++) / (float)OBFX_IR_FADE : 1.f;
                    wl[i] = ol[i] + (wl[i] - ol[i]) * a; wr[i] = orr[i] + (wr[i] - orr[i]) * a;
                }
                if (f->fade >= OBFX_IR_FADE) { obfx_irfx_give_back(f, f->old); f->old = 0; }
            } else if (f->old) {                 /* an IR to none: the mix fades out, then it goes */
                obfx_irc_process(f->old, L, R, wl, wr, m, maxtap);
                tmix = 0.f;
            }
            for (i = 0; i < m; i++) {
                float gm, gl, yl, yr;
                f->g_mix += (tmix - f->g_mix) * 0.002f; f->g_lvl += (tlvl - f->g_lvl) * 0.002f;
                gm = f->g_mix; gl = f->g_lvl;
                yl = wl[i]; yr = wr[i];
                if (f->lc > 20.f) { yl = obfx_bq_run(&f->lo, 0, yl); yr = obfx_bq_run(&f->lo, 1, yr); }
                if (f->hc < 20000.f) { yl = obfx_bq_run(&f->hi, 0, yl); yr = obfx_bq_run(&f->hi, 1, yr); }
                L[i] += (yl * gl - L[i]) * gm; R[i] += (yr * gl - R[i]) * gm;
            }
            L += m; R += m; n -= m;
            if (f->old && !f->cur && f->g_mix < 1e-4f) { obfx_irfx_give_back(f, f->old); f->old = 0; break; }
        }
    }
}

/* ---------------------------------------------------------------- a WAV reader (PCM 8/16/24/32, float 32/64) */
/* a WAV file's bytes -> *out: frames x channels, channel after channel (malloc'd: free it); 0 if not a WAV it reads */
static int obfx_wav_read(const uint8_t *d, size_t n, float **out, uint32_t *frames, uint32_t *chans, double *rate)
{
    size_t p = 12;
    uint32_t fmt = 0, ch = 0, bits = 0, sr = 0, i, c;
    const uint8_t *data = 0; size_t dn = 0;
    #define OBFX_U16(q) ((uint32_t)(q)[0] | (uint32_t)(q)[1] << 8)
    #define OBFX_U32(q) (OBFX_U16(q) | OBFX_U16((q) + 2) << 16)
    if (n < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0;
    while (p + 8 <= n) {
        uint32_t sz = OBFX_U32(d + p + 4);
        const uint8_t *b = d + p + 8;
        if (!memcmp(d + p, "fmt ", 4) && sz >= 16 && p + 8 + 16 <= n) {
            fmt = OBFX_U16(b); ch = OBFX_U16(b + 2); sr = OBFX_U32(b + 4); bits = OBFX_U16(b + 14);
            if (fmt == 0xfffeu && sz >= 26) fmt = OBFX_U16(b + 24);   /* WAVE_FORMAT_EXTENSIBLE */
        } else if (!memcmp(d + p, "data", 4)) { data = b; dn = sz; if (p + 8 + dn > n) dn = n - p - 8; }
        p += 8 + sz + (sz & 1u);
    }
    if (!data || !ch || !sr || (fmt != 1u && fmt != 3u)) return 0;
    {
        uint32_t bps = bits / 8u, nf;
        if (!bps || (fmt == 3u && bps != 4u && bps != 8u)) return 0;
        nf = (uint32_t)(dn / (bps * ch));
        *out = (float *)malloc(sizeof(float) * (nf ? nf : 1u) * ch);
        if (!*out) return 0;
        for (i = 0; i < nf; i++)
            for (c = 0; c < ch; c++) {
                const uint8_t *q = data + ((size_t)i * ch + c) * bps;
                float v;
                if (fmt == 3u) { if (bps == 4u) { float f; memcpy(&f, q, 4); v = f; } else { double g; memcpy(&g, q, 8); v = (float)g; } }
                else if (bps == 1u) v = ((float)q[0] - 128.f) / 128.f;
                else if (bps == 2u) v = (float)(int16_t)OBFX_U16(q) / 32768.f;
                else if (bps == 3u) v = (float)((int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24) >> 8) / 8388608.f;
                else v = (float)(int32_t)OBFX_U32(q) / 2147483648.f;
                (*out)[(size_t)c * nf + i] = v;
            }
        *frames = nf; *chans = ch; *rate = sr;
    }
    #undef OBFX_U16
    #undef OBFX_U32
    return 1;
}

#ifdef __cplusplus
}
#endif
#endif
