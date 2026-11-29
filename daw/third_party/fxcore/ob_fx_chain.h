/* SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-ours-blanc */
/* ob_fx_chain.h — the ours-blanc effects (ob_fx.h) as one stereo chain for an app or a plug-in: float in, float out,
 * any sample rate. The same sound as OURS-BLANC 37's keys through their effects: one insert (DRIVE -> WAH -> PHASER,
 * EQ), then the room (CHORUS -> DELAY -> REVERB) by the send amounts (CHORUS, DLY MIX, REV MIX); the dry sound passes.
 *
 *   obfx_chain_t *c = malloc(sizeof *c);          (about 270 KB: OBFX_SCALE 3, rates up to 132 kHz)
 *   obfx_chain_init(c, 48000);                    (the keyboard's defaults; c->fx[...] = 0..127 to change a knob)
 *   obfx_chain_process(c, left, right, frames);   (in place; the audio thread)
 *   obfx_chain_load_ir_wav(c, bytes, size);       (an IR loader: a cabinet, a room ...; not the audio thread)
 *   obfx_chain_free(c); free(c);
 *
 * The IR loader (ob_ir.h; OBFX_NO_IR leaves it out): between the insert and the room. obfx_chain_load_ir from a
 * non-audio thread; c->ir[] its knobs. obfx_chain_free at the end (it holds the IR's memory).
 *
 * Levels: 1.0f is the keyboard's full scale (32768 inside; a played chord sits around 0.5). Knobs are read every 32 frames: change them from any thread
 * (single bytes). obfx_chain_reset clears the tails (not from the audio thread while it runs). */
#ifndef OB_FX_CHAIN_H
#define OB_FX_CHAIN_H
#ifndef OBFX_SCALE
#define OBFX_SCALE 3                             /* the lines long enough for the keyboard's room up to 132 kHz */
#endif
#include "ob_fx.h"
#ifndef OBFX_NO_IR
#include "ob_ir.h"
#endif

/* IR (the IR loader, after the EQ, before the sends): its knobs (c->ir[], 0..127) */
enum { OBFX_IR_MIX, OBFX_IR_LEVEL, OBFX_IR_LOCUT, OBFX_IR_HICUT, OBFX_IR_LENGTH, OBFX_NIR };
static const uint8_t OBFX_IR_DEF[OBFX_NIR] = {127, 76, 0, 127, 127};
static const char *const OBFX_IR_NAME[OBFX_NIR] = {"IR MIX", "IR LEVEL", "IR LO CUT", "IR HI CUT", "IR LENGTH"};
static float obfx_ir_level_db(uint32_t v) { return ((float)v - 76.f) * 50.f / 127.f; }          /* -30 .. +20 dB */
static float obfx_ir_locut_hz(uint32_t v) { return 20.f * powf(15.f, (float)v / 127.f); }       /* 20 (off) .. 300 Hz */
static float obfx_ir_hicut_hz(uint32_t v) { return 2000.f * powf(10.f, (float)v / 127.f); }     /* 2k .. 20k (off) */
static float obfx_ir_length_ms(uint32_t v) { return v >= 127u ? 0.f : 5.f * powf(2000.f, (float)v / 127.f); }   /* 5 ms .. all */

#ifndef OBFX_UNIT
#define OBFX_UNIT 32768.0f                       /* float 1.0 = this inside: the keyboard's full scale (its DAC) */
#endif

typedef struct {
    /* the knobs (0..127; OBFX_* indices), as on OURS-BLANC 37's FX pages */
    volatile uint8_t fx[OBFX_NFX], sh[OBFX_NSH], eq[OBFX_NEQ], dl[OBFX_NDL];
    volatile uint8_t ir[OBFX_NIR];               /* the IR loader's (OBFX_IR_*) */
    volatile uint8_t on;                         /* 0: bypassed (the tails still ring out) */
    volatile int32_t pedal;                      /* WAH PEDAL: 0..127 (an expression pedal, the mod wheel) */
    volatile uint32_t bpm;                       /* for DLY TIME 0..5 (synced) */
    uint32_t fs;
    obfx_room_t room;
    obfx_ins_t ins;
    obfx_eq_t eqs;
    obfx_lines_t lines;
#ifndef OBFX_NO_IR
    obfx_irfx_t irfx;
#endif
} obfx_chain_t;

static void obfx_chain_reset(obfx_chain_t *c)
{
    uint32_t k;
    uint8_t *p = (uint8_t *)&c->ins;
    for (k = 0; k < sizeof c->ins; k++) p[k] = 0;
    p = (uint8_t *)&c->eqs;
    for (k = 0; k < sizeof c->eqs; k++) p[k] = 0;
    obfx_room_clear(&c->room, &c->lines, c->fs);
}

static void obfx_chain_init(obfx_chain_t *c, uint32_t fs)
{
    uint32_t k;
    uint8_t *p = (uint8_t *)c;
    for (k = 0; k < sizeof *c; k++) p[k] = 0;
    for (k = 0; k < OBFX_NFX; k++) c->fx[k] = OBFX_FX_DEF[k];
    for (k = 0; k < OBFX_NSH; k++) c->sh[k] = OBFX_SH_DEF[k];
    for (k = 0; k < OBFX_NEQ; k++) c->eq[k] = OBFX_EQ_DEF[k];
    for (k = 0; k < OBFX_NDL; k++) c->dl[k] = OBFX_DL_DEF[k];
    for (k = 0; k < OBFX_NIR; k++) c->ir[k] = OBFX_IR_DEF[k];
    c->on = 1; c->pedal = 64; c->bpm = 120; c->fs = fs ? fs : 44100u;
#ifndef OBFX_NO_IR
    obfx_irfx_init(&c->irfx, c->fs);
#endif
    obfx_chain_reset(c);
}

/* a new rate (not while processing): the IR is dropped (load it again for the rate) */
static void obfx_chain_set_rate(obfx_chain_t *c, uint32_t fs)
{
    if (fs == c->fs) return;
    c->fs = fs;
#ifndef OBFX_NO_IR
    obfx_irfx_free(&c->irfx); obfx_irfx_init(&c->irfx, fs);
#endif
    obfx_chain_reset(c);
}

#ifndef OBFX_NO_IR
/* an IR (ch[nch]: 1 or 2 channels of frames samples at rate; 0 frames: none). A non-audio thread. 0: no memory. */
static int obfx_chain_load_ir(obfx_chain_t *c, const float *const *ch, uint32_t nch, uint32_t frames, double rate)
{
    obfx_irc_t *ir = frames ? obfx_irc_new(ch, nch, frames, rate, c->fs, 0) : 0;
    if (frames && !ir) return 0;
    obfx_irfx_set(&c->irfx, ir);
    return 1;
}
/* a WAV file's bytes as the IR */
static int obfx_chain_load_ir_wav(obfx_chain_t *c, const uint8_t *d, size_t n)
{
    float *x; uint32_t fr, ch, k; double sr; const float *p[2]; int ok;
    if (!obfx_wav_read(d, n, &x, &fr, &ch, &sr)) return 0;
    for (k = 0; k < 2u; k++) p[k] = x + (size_t)(k < ch ? k : 0u) * fr;
    ok = obfx_chain_load_ir(c, p, ch > 2u ? 2u : ch, fr, sr);
    free(x);
    return ok;
}
static void obfx_chain_free(obfx_chain_t *c) { obfx_irfx_free(&c->irfx); }
#else
static void obfx_chain_free(obfx_chain_t *c) { (void)c; }
#endif

/* the int32 heart: frames interleaved L R at the keyboard's level, in place (what the keyboard's fx_process does
 * with the keys alone) */
static void obfx_chain_process_i32(obfx_chain_t *c, int32_t *lr, uint32_t n)
{
    while (n) {
        uint32_t m = n > 32u ? 32u : n, i, run;
        obfx_insk_t k = {0};
        obfx_roomk_t rk;
        obfx_ins_consts(&k, c->fx, c->on, c->pedal, c->fs);
        if (k.on) obfx_eq_consts(&k, c->eq, c->fs);
        obfx_room_consts(&c->room, &rk, c->fx, c->sh, c->dl, c->bpm, k.dmix, k.rmix);
        /* (bypassed: the room still runs while its tails ring: they decay into silence) */
        run = OBFX_RUN_CHORUS | OBFX_RUN_DELAY | OBFX_RUN_REVERB;
        if (k.on) run = (k.cmix ? OBFX_RUN_CHORUS : 0u) | (k.dmix ? OBFX_RUN_DELAY : 0u) | (k.rmix ? OBFX_RUN_REVERB : 0u);
        for (i = 0; i < m; i++) {                /* the insert and the EQ */
            int32_t kl = lr[2u * i], kr = lr[2u * i + 1u], km;
            km = (kl + kr) >> 1;
            if (k.any) { km = obfx_ins_step(&c->ins, &k, km); kl = kr = km; }
            if (k.eq) { kl = obfx_eq_step(&c->eqs, &k, kl, 0); kr = obfx_eq_step(&c->eqs, &k, kr, 1); }
            lr[2u * i] = kl; lr[2u * i + 1u] = kr;
        }
#ifndef OBFX_NO_IR
        if (k.on && (c->irfx.cur || c->irfx.old || c->irfx.pending)) {   /* the IR */
            float fl[32], fr[32];
            const float u = 1.0f / OBFX_UNIT;
            c->irfx.mix = (float)c->ir[OBFX_IR_MIX] / 127.f;
            c->irfx.level_db = obfx_ir_level_db(c->ir[OBFX_IR_LEVEL]);
            c->irfx.lowcut_hz = obfx_ir_locut_hz(c->ir[OBFX_IR_LOCUT]);
            c->irfx.highcut_hz = obfx_ir_hicut_hz(c->ir[OBFX_IR_HICUT]);
            c->irfx.length_ms = obfx_ir_length_ms(c->ir[OBFX_IR_LENGTH]);
            for (i = 0; i < m; i++) { fl[i] = (float)lr[2u * i] * u; fr[i] = (float)lr[2u * i + 1u] * u; }
            obfx_irfx_process(&c->irfx, fl, fr, m);
            for (i = 0; i < m; i++) {
                float l = fl[i] * OBFX_UNIT, r = fr[i] * OBFX_UNIT;
                lr[2u * i] = (int32_t)(l > 1048576.f ? 1048576.f : l < -1048576.f ? -1048576.f : l);
                lr[2u * i + 1u] = (int32_t)(r > 1048576.f ? 1048576.f : r < -1048576.f ? -1048576.f : r);
            }
        }
#endif
        for (i = 0; i < m; i++) {                /* the sends and the room */
            int32_t kl = lr[2u * i], kr = lr[2u * i + 1u], km = (kl + kr) >> 1, ol = kl, or_ = kr, cin, din, rin;
            cin = k.on ? obfx_send_c(&k, km) : 0;
            din = k.on ? obfx_send_d(&k, km) : 0;
            rin = k.on ? obfx_send_r(&k, kl, kr) : 0;
            obfx_room_tick(&c->room, &rk, cin, din, rin, run, &ol, &or_);
            lr[2u * i] = ol; lr[2u * i + 1u] = or_;
        }
        lr += 2u * m; n -= m;
    }
}

/* float, separate channels (right may be the same pointer as left for mono: the left of the result is kept) */
static void obfx_chain_process(obfx_chain_t *c, float *left, float *right, uint32_t n)
{
    int32_t buf[64];
    while (n) {
        uint32_t m = n > 32u ? 32u : n, i;
        for (i = 0; i < m; i++) {
            float l = left[i] * OBFX_UNIT, r = right[i] * OBFX_UNIT;
            l = l > 1048576.f ? 1048576.f : l < -1048576.f ? -1048576.f : l;   /* (+-32: inside int32's room) */
            r = r > 1048576.f ? 1048576.f : r < -1048576.f ? -1048576.f : r;
            buf[2u * i] = (int32_t)l; buf[2u * i + 1u] = (int32_t)r;
        }
        obfx_chain_process_i32(c, buf, m);
        for (i = 0; i < m; i++) {
            left[i] = (float)buf[2u * i] * (1.0f / OBFX_UNIT);
            if (right != left) right[i] = (float)buf[2u * i + 1u] * (1.0f / OBFX_UNIT);
        }
        left += m; right += m; n -= m;
    }
}

#endif
