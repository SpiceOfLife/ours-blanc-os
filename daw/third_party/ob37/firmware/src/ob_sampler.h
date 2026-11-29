/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 1.5: the sampler.
 *
 * The bank: USRFLASH 0xC2000..0xE9FFF (160 KiB; SLOOP's sample slots on the FM-1 family). Sector 0 is the index, the
 * samples follow, each from a sector boundary: 8-bit mu-law (G.711), mono, 11.025 / 16 / 22.05 kHz, read straight
 * from flash by the audio interrupt (the plain XIP window, fm1_flash.h). Up to NSMPL samples, about 7 s at 22 kHz.
 * A sample comes from
 *   - the sound itself (resampling): SAVE held + SEQ REC arms it, the take starts with the first sound, SEQ REC again
 *     (or a full bank) ends it. The synth, the drums and the looper are recorded after the effects, the metronome is not;
 *   - a computer: tools/sampler.html sends a file over USB-MIDI SysEx (F0 7D 4F 42 cmd ... F7, below).
 * Every new sample is analysed: its pitch (YIN) gives the root note and cents, so it plays in tune on the keys; its
 * onsets give up to NSLC slices for SLICE mode.
 *
 * The engine (ENG_SAMPLE): KEYS (pitched, plays to its end while held), LOOP (START..END over and over while held),
 * SLICE (C3 upward: one slice a key, at the sample's own pitch), ONE-SHOT (pitched, plays to the end whatever the key
 * does). START / END / TUNE / FINE / TONE / REVERSE / SLICES per preset; the faders are the amp envelope.
 *
 * The SysEx protocol (7-bit bytes between F0 and F7; numbers 7 bits a byte, low first; data packed 7 in 8: a byte of
 * high bits, then up to 7 bytes of low bits). Every command is answered with F0 7D 4F 42 (cmd | 0x40) status ... F7,
 * status 0 = ok:
 *   01 HELLO                         -> ver_major ver_minor n free(3)
 *   02 LIST                          -> n, per sample: len(3) rate(3) root cents nslice name(12)
 *   03 BEGIN len(3) rate(3) name(12) -> (erases the space) ok
 *   04 DATA offset(3) packed...      -> ok offset_next(3); a wrong offset: status 2 + the one expected
 *   05 END crc(5)                    -> ok index root cents nslice (CRC-32 of the mu-law bytes)
 *   06 DELETE (the last sample)  07 CLEAR (all)                                          */
#define SMP_LO 0x000C2000u
#define SMP_HI 0x000EA000u
#define SMP_DATA (SMP_LO + 0x1000u)
#define NSMPL 16u
#define NSLC 16u
#define SMP_MAGIC 0x4D53424Fu                   /* "OBSM" */
typedef struct {
    uint32_t off, len;                          /* flash offset, bytes (= samples) */
    uint16_t rate;                              /* Hz */
    uint8_t root, cents;                        /* the pitch it was played at: MIDI note, cents + 50 */
    uint8_t nslice, flags, pad[2];
    uint32_t slice[NSLC];                       /* onsets, samples from the start */
    char name[12];
} smp_ent_t;
typedef struct { uint32_t magic, n, crc, pad; smp_ent_t e[NSMPL]; } smp_bank_t;
typedef char smp_bank_fits[sizeof(smp_bank_t) <= 4096u ? 1 : -1];
static smp_bank_t sbank;
static int16_t *smp_scratch;                    /* main: the canvas (cv_px), free between frames: 8 KiB of it for the analysis */
static const int16_t ulaw_t[256] = {   /* G.711 mu-law -> 16 bit */
    -32124, -31100, -30076, -29052, -28028, -27004, -25980, -24956, -23932, -22908, -21884, -20860, -19836, -18812, -17788, -16764,
    -15996, -15484, -14972, -14460, -13948, -13436, -12924, -12412, -11900, -11388, -10876, -10364, -9852, -9340, -8828, -8316,
    -7932, -7676, -7420, -7164, -6908, -6652, -6396, -6140, -5884, -5628, -5372, -5116, -4860, -4604, -4348, -4092,
    -3900, -3772, -3644, -3516, -3388, -3260, -3132, -3004, -2876, -2748, -2620, -2492, -2364, -2236, -2108, -1980,
    -1884, -1820, -1756, -1692, -1628, -1564, -1500, -1436, -1372, -1308, -1244, -1180, -1116, -1052, -988, -924,
    -876, -844, -812, -780, -748, -716, -684, -652, -620, -588, -556, -524, -492, -460, -428, -396,
    -372, -356, -340, -324, -308, -292, -276, -260, -244, -228, -212, -196, -180, -164, -148, -132,
    -120, -112, -104, -96, -88, -80, -72, -64, -56, -48, -40, -32, -24, -16, -8, 0,
    32124, 31100, 30076, 29052, 28028, 27004, 25980, 24956, 23932, 22908, 21884, 20860, 19836, 18812, 17788, 16764,
    15996, 15484, 14972, 14460, 13948, 13436, 12924, 12412, 11900, 11388, 10876, 10364, 9852, 9340, 8828, 8316,
    7932, 7676, 7420, 7164, 6908, 6652, 6396, 6140, 5884, 5628, 5372, 5116, 4860, 4604, 4348, 4092,
    3900, 3772, 3644, 3516, 3388, 3260, 3132, 3004, 2876, 2748, 2620, 2492, 2364, 2236, 2108, 1980,
    1884, 1820, 1756, 1692, 1628, 1564, 1500, 1436, 1372, 1308, 1244, 1180, 1116, 1052, 988, 924,
    876, 844, 812, 780, 748, 716, 684, 652, 620, 588, 556, 524, 492, 460, 428, 396,
    372, 356, 340, 324, 308, 292, 276, 260, 244, 228, 212, 196, 180, 164, 148, 132,
    120, 112, 104, 96, 88, 80, 72, 64, 56, 48, 40, 32, 24, 16, 8, 0,
};

/* ---- the storage: the flash (sliced: the sound goes on) or, on the host, an array */
#ifdef DINGHY_HOST
static uint8_t host_smp[SMP_HI - SMP_LO];
static const uint8_t *smp_ptr(uint32_t off) { return host_smp + (off - SMP_LO); }
static int smp_erase(uint32_t off) { memset(host_smp + (off - SMP_LO), 0xFF, 4096u); return 0; }
static int smp_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) host_smp[off - SMP_LO + i] &= p[i];
    return 0;
}
#else
static const uint8_t *smp_ptr(uint32_t off) { return (const uint8_t *)FM1_XIP(off); }
/* Not sliced: on the SMK-37's flash a sliced page program took seconds and an upload came back with a bad CRC. An
 * erase (~50 ms, the interrupts off) comes only where the sound is off or about to start (an upload, PREPARING); a
 * page (<1 ms) fits in the audio's 5.8 ms half. Each one is read back. */
static int smp_erase(uint32_t off)
{
    uint32_t took, i;
    const uint8_t *q = smp_ptr(off);              /* (the erase dropped those cache lines) */
    if (!flash_ok) return -1;
    if (fl_erase4k(off, &took)) return -2;
    for (i = 0; i < 4096u; i++) if (q[i] != 0xFFu) return -3;
    return 0;
}
static int smp_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    if (!flash_ok) return -1;
    if (fl_write(off, p, n)) return -2;
    return fl_verify_xip(off, p, n) ? -3 : 0;
}
#endif

static uint32_t smp_crc(const uint8_t *p, uint32_t n, uint32_t c)   /* CRC-32 (zlib's), bitwise */
{
    uint32_t i, k;
    c = ~c;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8u; k++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}
static uint8_t ulaw_enc(int32_t x)
{
    uint32_t sign = 0, exp = 7, mant, mask;
    if (x < 0) { x = -x; sign = 0x80u; }
    if (x > 32635) x = 32635;
    x += 0x84;
    for (mask = 0x4000u; exp > 0 && !((uint32_t)x & mask); exp--, mask >>= 1) ;
    mant = ((uint32_t)x >> (exp + 3)) & 0x0Fu;
    return (uint8_t)~(sign | exp << 4 | mant);
}
static uint32_t smp_end(void)                   /* the first byte after the last sample */
{
    return sbank.n ? sbank.e[sbank.n - 1u].off + sbank.e[sbank.n - 1u].len : SMP_DATA;
}
static uint32_t smp_next(void) { return (smp_end() + 0xFFFu) & ~0xFFFu; }   /* where a new one starts */
static uint32_t smp_free(void) { return SMP_HI > smp_next() ? SMP_HI - smp_next() : 0u; }
static uint32_t sbank_crc(void) { return smp_crc((const uint8_t *)sbank.e, sizeof sbank.e, sbank.n); }
static void smp_init(void)
{
    uint32_t i;
#ifdef DINGHY_HOST
    memset(host_smp, 0xFF, sizeof host_smp);
    {
        const char *in = getenv("DINGHY_SMP_IN");   /* (a bank saved by an earlier run) */
        FILE *f = in ? fopen(in, "rb") : 0;
        if (f) { if (fread(host_smp, 1, sizeof host_smp, f) != sizeof host_smp) {} fclose(f); }
    }
#else
    fl_plain_window_init();                     /* the data area through the cache as it is, not decrypted (it read as garbage) */
#endif
    memcpy(&sbank, smp_ptr(SMP_LO), sizeof sbank);
    if (sbank.magic != SMP_MAGIC || sbank.n > NSMPL || sbank.crc != sbank_crc()) memset(&sbank, 0, sizeof sbank);
    for (i = 0; i < sbank.n; i++)
        if (sbank.e[i].off < SMP_DATA || sbank.e[i].off + sbank.e[i].len > SMP_HI || !sbank.e[i].rate) { sbank.n = i; break; }
}
static int smp_save_index(void)
{
    uint8_t *page = (uint8_t *)smp_scratch;     /* (the canvas: free while it is not drawn) */
    int rc;
    lcd_sync();
    sbank.magic = SMP_MAGIC; sbank.crc = sbank_crc();
    memcpy(page, &sbank, sizeof sbank);
    if ((rc = smp_erase(SMP_LO)) != 0) return rc;
    rc = smp_prog(SMP_LO, page, sizeof sbank);
#ifdef DINGHY_HOST
    {
        const char *out = getenv("DINGHY_SMP_OUT");
        FILE *f = out ? fopen(out, "wb") : 0;
        if (f) { fwrite(host_smp, 1, sizeof host_smp, f); fclose(f); }
        printf("%6u ms  sample bank saved (%u samples)\n", fm1_ms, sbank.n);
    }
#endif
    return rc;
}
static int smp_prepare(uint32_t at, uint32_t len)   /* erase [at, at + len) (whole sectors) */
{
    uint32_t o;
    for (o = at; o < at + len && o < SMP_HI; o += 0x1000u) {
        int rc = smp_erase(o);
        if (rc) return rc;
#ifndef DINGHY_HOST
        fm1_wdt_feed();
#endif
    }
    return 0;
}

/* ---- analysis: the pitch (YIN on 1024 samples from the loudest part) and the onsets */
static uint32_t smp_pitch(const smp_ent_t *e, uint32_t *root, uint32_t *cents)   /* 1: found */
{
    enum { W = 1024, TMAX = 800, TMIN = 16 };
    const uint8_t *p = smp_ptr(e->off);
    int16_t *x = smp_scratch;
    uint32_t i, best = 0, at = 0, t, tau = 0;
    uint64_t cum = 0;
    int32_t d[3] = {0, 0, 0};
    if (e->len < W + TMAX + 4u) return 0;
    for (i = 0; i + W + TMAX < e->len; i += 512u) {   /* the loudest 1024 (in steps of 512) */
        uint32_t k, s = 0;
        for (k = 0; k < W; k += 8u) { int32_t v = ulaw_t[p[i + k]]; s += (uint32_t)(v < 0 ? -v : v) >> 4; }
        if (s > best) { best = s; at = i; }
    }
    if (best < 64u * 16u) return 0;             /* (near silence) */
    lcd_sync();
    for (i = 0; i < W + TMAX; i++) x[i] = (int16_t)(ulaw_t[p[at + i]] >> 6);
    {
        uint32_t *df = (uint32_t *)(void *)(smp_scratch + 2048);   /* (after x: TMAX + 1 words) */
        for (t = 1; t <= TMAX; t++) {
            uint32_t s = 0;
            for (i = 0; i < W; i++) { int32_t q = x[i] - x[i + t]; s += (uint32_t)(q * q); }
            df[t] = s;
        }
        uint32_t th;
        for (th = 15u; th <= 35u && !tau; th += 20u) {   /* the cumulative-mean-normalised difference: the first dip under
                                                           0.15 (then 0.35) */
            cum = 0;
            for (t = 1; t <= TMAX; t++) {
                cum += df[t];
                if (t < TMIN || !cum) continue;
                if ((uint64_t)df[t] * t * 100u < th * cum) {
                    while (t + 1u <= TMAX && df[t + 1u] < df[t]) t++;
                    tau = t;
                    break;
                }
            }
        }
        if (!tau) return 0;
        d[0] = (int32_t)(df[tau - 1u] >> 8); d[1] = (int32_t)(df[tau] >> 8); d[2] = (int32_t)((tau < TMAX ? df[tau + 1u] : df[tau]) >> 8);
    }
    {
        int32_t den = d[0] - 2 * d[1] + d[2], tq8 = (int32_t)tau << 8;
        if (den > 0) {                          /* parabolic: the dip between the samples */
            int32_t off = (d[0] - d[2]) * 64 / den * 2;   /* ((d0 - d2) / 2 den samples, Q8) */
            if (off > 128) off = 128;
            if (off < -128) off = -128;
            tq8 += off;
        }
        {
            uint32_t fq8 = ((uint32_t)e->rate << 16) / (uint32_t)tq8;   /* Hz, Q8 */
            int32_t n16 = 69 * 65536 + 12 * (ilog2q16(fq8) - ilog2q16(440u << 8)), r;
            if (n16 < 0) n16 = 0;
            r = (n16 + 32768) >> 16;
            if (r > 127) r = 127;
            *root = (uint32_t)r;
            *cents = (uint32_t)(50 + (((n16 - (r << 16)) * 100) >> 16));
        }
    }
    return 1;
}
static uint32_t smp_onsets(smp_ent_t *e)         /* onsets in blocks of 128: a jump to 2.5 x the last 4, at 1/16 of the peak */
{
    const uint8_t *p = smp_ptr(e->off);
    uint32_t nb = e->len / 128u, b, k, peak = 0, n = 0, last = 0, hist[4] = {0, 0, 0, 0};
    for (b = 0; b < nb; b++) {
        uint32_t s = 0;
        for (k = 0; k < 128u; k += 4u) { int32_t v = ulaw_t[p[b * 128u + k]]; s += (uint32_t)(v < 0 ? -v : v); }
        if (s > peak) peak = s;
    }
    for (b = 0; b < nb && n < NSLC; b++) {
        uint32_t s = 0, avg = (hist[0] + hist[1] + hist[2] + hist[3]) / 4u;
        for (k = 0; k < 128u; k += 4u) { int32_t v = ulaw_t[p[b * 128u + k]]; s += (uint32_t)(v < 0 ? -v : v); }
        if (s * 16u > peak && s * 2u > avg * 5u && (n == 0 || b * 128u - last >= 2048u)) {
            e->slice[n++] = b * 128u;
            last = b * 128u;
        }
        hist[b & 3u] = s;
    }
    e->nslice = (uint8_t)n;
    return n;
}
static void smp_analyse(smp_ent_t *e)
{
    uint32_t root = 60, cents = 50;
    if (!smp_pitch(e, &root, &cents)) { root = 60; cents = 50; e->flags |= 1u; }   /* (unpitched: plays at C4) */
    e->root = (uint8_t)root; e->cents = (uint8_t)cents;
    smp_onsets(e);
}
static int smp_add(uint32_t off, uint32_t len, uint32_t rate, const char *name)   /* the index's new entry; -1 full */
{
    smp_ent_t *e;
    uint32_t i;
    if (sbank.n >= NSMPL || len < 64u) return -1;
    e = &sbank.e[sbank.n];
    memset(e, 0, sizeof *e);
    e->off = off; e->len = len; e->rate = (uint16_t)rate;
    for (i = 0; i < 11u && name[i]; i++) e->name[i] = name[i];
    smp_analyse(e);
    sbank.n++;
    smp_save_index();
    return (int)sbank.n - 1;
}

/* ---- the engine */
/* (NSP: app.c) */
enum { SP_SMP, SP_MODE, SP_START, SP_END, SP_TUNE, SP_FINE, SP_TONE, SP_REV, SP_SLICES, SP_WHEEL };
enum { SM_KEYS, SM_LOOP, SM_SLICE, SM_ONESHOT, NSM };
static const uint8_t SP_DEF[NSP] = {0, SM_KEYS, 0, 127, 24, 50, 127, 0, 0, 0};
static const uint8_t SPMAX[NSP] = {NSMPL - 1u, NSM - 1u, 127, 127, 48, 100, 127, 1, 3, 1};
static const char *const SMNAME[NSM] = {"KEYS", "LOOP", "SLICE", "ONE-SHOT"};
static const char *const SPNAME[NSP] = {"SAMPLE", "MODE", "START", "END", "TUNE", "FINE", "TONE", "REVERSE", "SLICES", "WHEELS"};
typedef struct {
    uint32_t base;                              /* the sample's first byte (flash) */
    int32_t t;                                  /* how far it has played (samples; down from the end when REVERSE) */
    uint32_t frac, span, loop_a;                /* t's Q16 fraction, the range's length, its start */
    int32_t spd;                                /* the platter: samples a frame, Q16, signed (DJ: scratch, reverse) */
    int32_t anchor;                             /* where the hand took the record (t) */
    uint8_t on, loop, rev, oneshot, slice, smp, scr_seen;
    int32_t lp;
    uint16_t vel;
} sv_t;
static sv_t sv[NV];
/* 1.5, DJ (WHEELS: DJ): the pitch wheel is a hand on the record: away from the middle the sample follows the wheel
 * (scratch: forward, back, held still), let go and it spins up again; the mod wheel past half plays it backwards
 * (and back) from where it is. main: */
static volatile uint8_t smp_scr_on, smp_scr_gen, smp_rev_fx;
static uint8_t sp_live = 1;
static int32_t sp_env0;                          /* 1.6: set by the caller: the envelope at the end of the last block (ramped from) */                      /* 1.6: set by the caller before sp_block: a voice the keys play (the DJ wheels) */
static volatile int32_t smp_scr_disp;           /* the wheel's travel, samples (+ forward) */
static volatile uint32_t smp_gen;               /* main: + 1 when the bank changes (the voices let go of it) */
static uint32_t smp_range(const smp_ent_t *e, const uint8_t *sp, uint32_t *a, uint32_t *b)
{
    uint32_t len = e->len;
    *a = len * (sp[SP_START] > 127u ? 127u : sp[SP_START]) / 128u;   /* (len < 2^18: 32 bits are enough) */
    *b = sp[SP_END] >= 127u ? len : len * sp[SP_END] / 127u;
    if (*b > len) *b = len;
    if (*b < *a + 64u) *b = *a + 64u < len ? *a + 64u : len;
    return *b - *a;
}
static void sp_start(uint32_t v, const uint8_t *sp, int32_t pitch, uint32_t vel)
{
    sv_t *s = &sv[v];
    const smp_ent_t *e;
    uint32_t a, b, mode = sp[SP_MODE] % NSM;
    s->on = 0;
    if (sp[SP_SMP] >= sbank.n) return;
    e = &sbank.e[sp[SP_SMP]];
    smp_range(e, sp, &a, &b);
    if (mode == SM_SLICE) {                     /* key C3 + k: slice k (the onsets, or SLICES equal parts) */
        uint32_t k = (uint32_t)((pitch >> 8) - 48 + 96) % 96u, ns = 0, i, st[NSLC + 1];
        if (sp[SP_SLICES] % 4u == 0u && e->nslice >= 2u) {
            for (i = 0; i < e->nslice; i++) if (e->slice[i] >= a && e->slice[i] < b) st[ns++] = e->slice[i];
        }
        if (ns < 2u) {
            uint32_t q = sp[SP_SLICES] % 4u == 2u ? 8u : sp[SP_SLICES] % 4u == 3u ? 16u : sp[SP_SLICES] % 4u == 1u ? 4u : 8u;
            for (i = 0, ns = q; i < q; i++) st[i] = a + (b - a) * i / q;
        }
        k %= ns;
        a = st[k];
        b = k + 1u < ns ? st[k + 1u] : b;
        if (b < a + 64u) b = a + 64u <= e->len ? a + 64u : e->len;
    }
    s->base = e->off; s->smp = sp[SP_SMP];
    s->loop_a = a; s->span = b - a; s->t = 0; s->frac = 0;
    s->loop = mode == SM_LOOP; s->oneshot = mode == SM_ONESHOT; s->slice = mode == SM_SLICE;
    s->rev = sp[SP_REV] & 1u;
    s->vel = (uint16_t)vel;
    s->lp = 0;
    s->spd = 0x7FFFFFFF;                        /* (the first block sets it: no spin-up at a note's start) */
    s->scr_seen = (uint8_t)(smp_scr_gen - 1u);
    s->on = 1;
}
static uint32_t sp_inc(const smp_ent_t *e, const uint8_t *sp, int32_t pitch, uint32_t slice)   /* Q16 steps a frame */
{
    int32_t x = ((int32_t)sp[SP_TUNE] - 24) * 256 + (((int32_t)sp[SP_FINE] - 50) * 256) / 100;
    uint32_t base = (uint32_t)e->rate * 65536u / 44100u;
    if (!slice) x += pitch - (int32_t)e->root * 256 - (((int32_t)e->cents - 50) * 256) / 100;
    return (uint32_t)(((uint64_t)base * (uint32_t)iexp2q16(x * 64 / 3 + (16 << 16))) >> 16);   /* (2^(x / 12 semitones), Q16) */
}
static void sp_block(uint32_t v, const uint8_t *sp, int32_t pitch, int32_t env, int32_t *out, uint32_t n)
{
    sv_t *s = &sv[v];
    const smp_ent_t *e;
    const uint8_t *p;
    uint32_t i, k = sp[SP_TONE] >= 127u ? 0u : ((uint32_t)sp[SP_TONE] + 4u) * ((uint32_t)sp[SP_TONE] + 4u) * 2u;
    int32_t amp, inc, want, dj = sp[SP_WHEEL] == 0u && sp_live;
    if (!s->on || s->smp >= sbank.n) { s->on = 0; return; }
    e = &sbank.e[s->smp];
    if (e->off != s->base) { s->on = 0; return; }   /* (the bank changed under it) */
    p = smp_ptr(s->base);
    inc = (int32_t)sp_inc(e, sp, pitch, s->slice);
    if (inc > (8 << 16)) inc = 8 << 16;
    want = dj && smp_rev_fx ? -inc : inc;       /* (DJ: the mod wheel past half: backwards) */
    if (s->spd == 0x7FFFFFFF) s->spd = want;
    if (dj && smp_scr_on) {                     /* scratch: follow the hand, at most 8 x */
        int32_t tgt;
        if (s->scr_seen != smp_scr_gen) { s->scr_seen = smp_scr_gen; s->anchor = s->t; }
        tgt = s->anchor + smp_scr_disp;
        {
            int32_t d = tgt - s->t, lim = 8 * (int32_t)n;   /* (32-bit: at most 8 x a block away counts) */
            if (d > lim) d = lim;
            if (d < -lim) d = -lim;
            want = (d * 65536 - (int32_t)s->frac) / (int32_t)n;
        }
        if (want > (8 << 16)) want = 8 << 16;
        if (want < -(8 << 16)) want = -(8 << 16);
        s->spd += (want - s->spd) / 2;
    } else s->spd += (want - s->spd) / (want > s->spd ? 6 : 3);   /* (let go: it spins up like a turntable) */
    int32_t a0 = s->oneshot ? 32767 : sp_env0, da;   /* (1.6: ramped from the last block's: no step) */
    amp = s->oneshot ? 32767 : env;             /* (a one-shot runs out by itself) */
    amp = (int32_t)(((int64_t)amp * s->vel) >> 7);
    a0 = (int32_t)(((int64_t)a0 * s->vel) >> 7);
    da = (amp - a0) / (int32_t)n;
    amp = a0;
    for (i = 0; i < n; i++) {
        uint32_t idx, nx;
        int32_t a, b, y, tot;
        if (s->t < 0) s->t = 0;
        if (s->t >= (int32_t)s->span) s->t = (int32_t)s->span - 1;
        idx = s->rev ? s->loop_a + s->span - 1u - (uint32_t)s->t : s->loop_a + (uint32_t)s->t;
        nx = s->rev ? (idx > s->loop_a ? idx - 1u : idx) : (idx + 1u < s->loop_a + s->span ? idx + 1u : idx);
        a = ulaw_t[p[idx]]; b = ulaw_t[p[nx]];
        y = a + (int32_t)(((int64_t)(b - a) * (int32_t)(s->frac >> 1)) >> 15);
        if (k) { s->lp += (int32_t)(((int64_t)(y - s->lp) * (int32_t)k) >> 15); y = s->lp; }
        out[i] += (int32_t)(((int64_t)y * amp) >> 15) * 13 >> 5;   /* (-8 dB: a voice as loud as the others) */
        amp += da;
        tot = (int32_t)s->frac + s->spd;        /* (signed: the platter may turn back) */
        s->t += tot >> 16;
        s->frac = (uint32_t)tot & 0xFFFFu;
        if (s->t >= (int32_t)s->span) {
            if (s->loop) s->t -= (int32_t)s->span;
            else if (dj && smp_scr_on) s->t = (int32_t)s->span - 1;   /* (scratching: the record's end holds) */
            else { s->on = 0; break; }
        } else if (s->t < 0) {
            if (s->loop) s->t += (int32_t)s->span;
            else if (dj && (smp_scr_on || smp_rev_fx)) { s->t = 0; s->frac = 0; if (!smp_scr_on) { s->on = 0; break; } }
            else s->t = 0;
        }
    }
}

/* ---- resampling: the audio interrupt (after the drums, before the metronome) feeds a ring, the main loop the flash */
enum { SR_IDLE, SR_WAIT, SR_REC };
static volatile uint8_t sr_state;
static uint8_t sr_ring[2048];                   /* (93 ms: the flash keeps up from the main loop and the screen's waits) */
static volatile uint32_t sr_w, sr_r;
static uint32_t sr_at, sr_wp, sr_lim, sr_ms;     /* main: the take's start, where it writes, its limit; when it began */
static uint8_t sr_over;                          /* the ring overflowed (the flash fell behind) */
#define SR_RATE 22050u
static void sr_tap(const int32_t *out, uint32_t n)   /* the audio interrupt: 44.1 kHz stereo -> 22.05 kHz mono mu-law */
{
    uint32_t i;
    if (sr_state == SR_IDLE) return;
    for (i = 0; i + 1u < n; i += 2u) {
        int32_t x = (out[2u * i] + out[2u * i + 1u] + out[2u * i + 2u] + out[2u * i + 3u]) / 4;
        if (sr_state == SR_WAIT) {
            if (x > 900 || x < -900) sr_state = SR_REC; else continue;
        }
        if (sr_w - sr_r >= sizeof sr_ring) { sr_over = 1; continue; }
        sr_ring[sr_w % sizeof sr_ring] = ulaw_enc(x * 3 / 2);   /* (+3.5 dB: the mix sits well under full scale) */
        sr_w++;
    }
}
static int sr_arm(void)                          /* SAVE + SEQ REC: erase the free space, then wait for the sound */
{
    if (sbank.n >= NSMPL || smp_free() < 0x4000u) return -1;
    sr_at = sr_wp = smp_next();
    sr_lim = SMP_HI;
    if (smp_prepare(sr_at, sr_lim - sr_at)) return -2;
    sr_w = sr_r = 0; sr_over = 0;
    sr_state = SR_WAIT;
    return 0;
}
static int sr_finish(void)                       /* the take into the bank: its index, or < 0 */
{
    uint32_t len;
    char name[12] = "REC ";
    const uint8_t *p;
    sr_state = SR_IDLE;
    len = sr_wp - sr_at;
    p = smp_ptr(sr_at);
    while (len > 2205u) {                       /* the quiet tail goes (a 0.1 s minimum) */
        int32_t v = ulaw_t[p[len - 1u]];
        if (v > 300 || v < -300) break;
        len--;
    }
    if (len < 2205u) return -1;
    name[4] = (char)('0' + (sbank.n + 1u) / 10u); name[5] = (char)('0' + (sbank.n + 1u) % 10u); name[6] = 0;
    return smp_add(sr_at, len, SR_RATE, name);
}
static int sr_poll(void)                         /* main loop: the ring to the flash; 1 when the bank is full */
{
    static uint8_t page[256];
    while (sr_w - sr_r >= 256u || (sr_state == SR_IDLE && sr_w != sr_r)) {
        uint32_t k = sr_w - sr_r < 256u ? sr_w - sr_r : 256u, i;
        if (sr_wp + k > sr_lim) return 1;
        for (i = 0; i < k; i++) page[i] = sr_ring[(sr_r + i) % sizeof sr_ring];
        if (smp_prog(sr_wp, page, k)) return 1;
        sr_wp += k; sr_r += k;
    }
    return sr_wp + 256u > sr_lim;
}

/* ---- the SysEx side */
static void smp_reply(uint32_t cmd, const uint8_t *a, uint32_t n);
static uint32_t up_at, up_len, up_wp, up_rate, up_on;
static char up_name[12];
static uint32_t rd7(const uint8_t *p, uint32_t k) { uint32_t v = 0, i; for (i = 0; i < k; i++) v |= (uint32_t)(p[i] & 0x7Fu) << (7u * i); return v; }
static uint8_t *wr7(uint8_t *p, uint32_t v, uint32_t k) { uint32_t i; for (i = 0; i < k; i++) *p++ = (uint8_t)(v >> (7u * i) & 0x7Fu); return p; }
static void smp_sysex(const uint8_t *f, uint32_t n)   /* f: the bytes between F0 and F7 (7D 4F 42 cmd ...) */
{
    uint8_t r[400], *q = r;
    uint32_t cmd, i;
    if (n < 4u || f[0] != 0x7Du || f[1] != 0x4Fu || f[2] != 0x42u) return;
    cmd = f[3]; f += 4; n -= 4;
    switch (cmd) {
    case 0x01:
        *q++ = 0; *q++ = 2; *q++ = 1; *q++ = (uint8_t)sbank.n;   /* (1.6: presets too, 10 / 11; 2.1) */ q = wr7(q, smp_free(), 3);
        break;
    case 0x02:
        *q++ = 0; *q++ = (uint8_t)sbank.n;
        for (i = 0; i < sbank.n; i++) {
            const smp_ent_t *e = &sbank.e[i];
            uint32_t k;
            q = wr7(q, e->len, 3); q = wr7(q, e->rate, 3);
            *q++ = e->root & 0x7Fu; *q++ = e->cents & 0x7Fu; *q++ = e->nslice & 0x7Fu;
            for (k = 0; k < 12u; k++) *q++ = (uint8_t)(e->name[k] & 0x7F);
        }
        break;
    case 0x03:
        if (n < 18u || sr_state != SR_IDLE || sbank.n >= NSMPL) { *q++ = 1; break; }
        up_len = rd7(f, 3); up_rate = rd7(f + 3, 3);
        for (i = 0; i < 12u; i++) up_name[i] = (char)f[6u + i];
        up_name[11] = 0;
        up_at = smp_next();
        if (up_len < 64u || up_at + up_len > SMP_HI || (up_rate != 11025u && up_rate != 16000u && up_rate != 22050u)) { *q++ = 3; break; }
        smp_gen++;
        if ((i = (uint32_t)-smp_prepare(up_at, up_len)) != 0u) { *q++ = 4; *q++ = (uint8_t)(i & 0x7Fu); break; }
        up_wp = up_at; up_on = 1;
        *q++ = 0;
        break;
    case 0x04: {
        static uint8_t buf[512];
        uint32_t off, k = 0;
        if (!up_on || n < 3u) { *q++ = 1; break; }
        off = rd7(f, 3); f += 3; n -= 3;
        if (off != up_wp - up_at) { *q++ = 2; q = wr7(q, up_wp - up_at, 3); break; }
        while (n && k < sizeof buf) {           /* 7 in 8 */
            uint32_t hi = *f++, g = n - 1u < 7u ? n - 1u : 7u;
            n--;
            for (i = 0; i < g && k < sizeof buf; i++) buf[k++] = (uint8_t)(f[i] | ((hi >> i) & 1u) << 7);
            f += g; n -= g;
        }
        if (up_wp + k > up_at + up_len) k = up_at + up_len - up_wp;
        if (k && (i = (uint32_t)-smp_prog(up_wp, buf, k)) != 0u) { *q++ = 4; *q++ = (uint8_t)i; break; }
        up_wp += k;
        *q++ = 0; q = wr7(q, up_wp - up_at, 3);
        break;
    }
    case 0x05: {
        uint32_t crc;
        int ix;
        if (!up_on || n < 5u || up_wp != up_at + up_len) { *q++ = 1; break; }
        crc = rd7(f, 5);
        up_on = 0;
        if ((i = smp_crc(smp_ptr(up_at), up_len, 0)) != crc) { *q++ = 5; q = wr7(q, i, 5); break; }   /* (and what it read) */
        ix = smp_add(up_at, up_len, up_rate, up_name);
        if (ix < 0) { *q++ = 6; break; }
        *q++ = 0; *q++ = (uint8_t)ix;
        *q++ = sbank.e[ix].root & 0x7Fu; *q++ = sbank.e[ix].cents & 0x7Fu; *q++ = sbank.e[ix].nslice & 0x7Fu;
        break;
    }
    case 0x06:
        if (sbank.n) { smp_gen++; sbank.n--; smp_save_index(); }
        *q++ = 0; *q++ = (uint8_t)sbank.n;
        break;
    case 0x07:
        smp_gen++; sbank.n = 0; smp_save_index();
        *q++ = 0;
        break;
    case 0x08: {                                /* (a check: 16 bytes at off, through the cache and over SPI, as nibbles) */
        uint8_t d[16];
        uint32_t off = n >= 3u ? rd7(f, 3) : 0u;
        if (off < SMP_LO || off + 16u > SMP_HI) { *q++ = 3; break; }
        *q++ = 0;
        for (i = 0; i < 16u; i++) { *q++ = smp_ptr(off)[i] >> 4; *q++ = smp_ptr(off)[i] & 15u; }
#ifdef DINGHY_HOST
        memcpy(d, smp_ptr(off), 16u);
#else
        if (st_read(off, d, 16u)) memset(d, 0, 16u);
#endif
        for (i = 0; i < 16u; i++) { *q++ = d[i] >> 4; *q++ = d[i] & 15u; }
        break;
    }
    default:
        *q++ = 1;
    }
    smp_reply(cmd, r, (uint32_t)(q - r));
}
