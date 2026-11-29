/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 1.7: ten generative sequencers on the GLOBE screen (GLOBE held + K1: METRO, then these). Each is a
 * small simulation that plays the synth (the sound in use, through play / stop), the drums, or both (fader 4), and
 * sends what it plays on MIDI channel 2:
 *    1 SLIME MOLD   a network grows from the centre to food; pulses run along its tubes, a note at each food
 *    2 PENDULUM     double pendulums (or a Newton's cradle): a note as a bob crosses its line, at each collision
 *    3 L-SYSTEM     a plant grows toward the sun: a branch's angle its pitch, a leaf's size its velocity
 *    4 RIPPLE TANK  drops ring out: a note where a ring meets a wall; buoys sound where two rings add up
 *    5 BOIDS        a flock swims over areas of chord tones: an area sounds while birds are in it; a predator
 *    6 MARBLE       marbles roll over hills and valleys: a note at each contour line they cross
 *    7 BREATH       breath (the mod wheel, the apps' microphone, or a steady one) and heartbeat (taps) as the clock
 *    8 SAND         grains fall and pile up; avalanches play notes, chords, fills by their size; the glass drains
 *    9 PLANETARIUM  planets on their orbits: notes at conjunctions and aspects, a comet bends their paths
 *   10 LIFE         Conway's life whose cells inherit their parents' pitch, mutate, grow old and soften
 * Knobs: K1 SPEED, K2..K5 the sequencer's own, K6 KEY, K7 SCALE (K8 the volume, as everywhere). Faders: LEVEL,
 * LENGTH, RANGE (octaves), DRUMS (synth / both / drums). Pads: the bottom row touches the field at its column (harder:
 * higher up), the top row RESET, two actions, FREEZE, the previous / next sequencer. SEQ PLAY starts and stops it.
 * Integers only. The state lives in .noinit (seq_mem: one sequencer at a time), set up on entering one. */
#pragma once

#define SQ_FY 22                                 /* the field: 240 x 184 from row 22 */
#define SQ_FW 240
#define SQ_FH 184
enum { SQ_SPEED, SQ_A, SQ_B, SQ_C, SQ_D, SQ_KEY, SQ_SCALE };
enum { SF_LEVEL, SF_LEN, SF_RANGE, SF_DRUMS };
static const char *const SEQNAME[NSEQ] = {"SLIME MOLD", "PENDULUM", "L-SYSTEM", "RIPPLE TANK", "BOIDS", "MARBLE",
                                          "BREATH & HEART", "SAND", "PLANETARIUM", "LIFE"};
static const char *const SQKN[NSEQ][4] = {
    {"FOOD", "GROWTH", "DECAY", "PULSE"},        {"PENDULUMS", "GRAVITY", "FRICTION", "LENGTH"},
    {"BRANCHING", "ANGLE", "WIND", "SUN"},       {"BUOYS", "RAIN", "DAMPING", "REFLECT"},
    {"COHESION", "ALIGN", "SEPARATE", "AREAS"},  {"GRAVITY", "FRICTION", "MARBLES", "CONTOUR"},
    {"BREATHS/MIN", "NOTES/BEAT", "STEP", "HEART"}, {"FLOW", "STEEP", "COLOURS", "DRAIN"},
    {"PLANETS", "ORBITS", "ASPECTS", "COMETS"},  {"DENSITY", "GENERATION", "MUTATION", "LIFESPAN"}};
/* K1..K7: the lowest and the highest each can be (K1 0..127 = 40..200 BPM, K6 the key, K7 the scale) */
static const uint8_t SQMIN[NSEQ][4] = {{3, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {0, 0, 0, 3},
                                       {0, 0, 1, 0}, {4, 1, 1, 50}, {0, 2, 1, 0}, {2, 0, 0, 0}, {0, 0, 0, 4}};
static const uint8_t SQMAXV[NSEQ][4] = {{12, 127, 127, 127}, {4, 127, 127, 127}, {127, 127, 127, 127},
                                        {8, 127, 127, 2}, {127, 127, 127, 7}, {127, 127, 3, 127},
                                        {16, 4, 3, 140}, {127, 6, 4, 127}, {6, 3, 3, 127}, {127, 3, 127, 64}};
static const uint8_t SQDEF[NSEQ][NSQK] = {
    {50, 6, 70, 40, 60, 0, 0},  {40, 2, 64, 20, 64, 9, 4}, {50, 70, 60, 30, 30, 2, 0}, {50, 5, 40, 50, 1, 7, 6},
    {50, 60, 60, 60, 5, 0, 1},  {40, 70, 25, 2, 60, 5, 2}, {50, 8, 2, 1, 72, 0, 3},   {50, 60, 4, 4, 60, 9, 5},
    {40, 5, 1, 2, 40, 2, 4},    {60, 45, 1, 25, 24, 0, 7}};
static const uint8_t SQF_DEF[4] = {100, 50, 40, 20};
static const uint16_t SQCOL[NSEQ] = {RGB(240, 200, 60), RGB(120, 200, 255), RGB(110, 210, 110), RGB(80, 170, 255),
                                     RGB(240, 150, 90), RGB(200, 160, 255), RGB(250, 110, 140), RGB(230, 190, 120),
                                     RGB(255, 220, 120), RGB(120, 240, 200)};
static const char *const KEYNAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const SCLNAME[8] = {"MAJOR", "MINOR", "DORIAN", "LYDIAN", "PENTA", "MIN PENTA", "WHOLE", "HIRAJOSHI"};
static const uint8_t SCL[8][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10},
                                  {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 7, 9, 0, 0},  {0, 3, 5, 7, 10, 0, 0},
                                  {0, 2, 4, 6, 8, 10, 0}, {0, 2, 3, 7, 8, 0, 0}};
static const uint8_t SCLN[8] = {7, 7, 7, 7, 5, 5, 6, 5};
/* a colour for each scale step (the field's dots, the pads) */
static const uint16_t DEGCOL[8] = {RGB(255, 90, 80), RGB(255, 170, 60), RGB(250, 230, 80), RGB(120, 230, 100),
                                   RGB(80, 220, 220), RGB(90, 150, 255), RGB(180, 110, 255), RGB(255, 120, 220)};
static const uint8_t DMAP[8] = {0, 8, 1, 9, 3, 4, 2, 7};   /* a step's drum: KICK CH SNARE OH RIM LTOM CLAP COWBELL */

/* ---------------------------------------------------------------- the state */
typedef struct { uint8_t x, y, amt, deg, on; uint8_t pad[3]; } sm_food_t;
typedef struct { uint8_t x, y, tgt, len, on; uint8_t path[48][2]; } sm_tip_t;
typedef struct { uint8_t food, len, on, dir; int32_t pos; uint8_t path[48][2]; } sm_pulse_t;
typedef struct {
    uint8_t tube[23][30];
    sm_food_t food[12];
    sm_tip_t tip[8];
    sm_pulse_t pulse[8];
    uint32_t t_grow, t_decay, t_food;
    uint8_t sx, sy;
} seq_slime_t;
typedef struct {
    int32_t a1, a2, w1, w2;                      /* Q12 radians, Q12 rad/s */
    int32_t lastx1, lastx2;
    uint32_t t_hit;
    int16_t trail[24][2];
    uint8_t ti;
} pd_t;
typedef struct {
    pd_t p[3];
    int32_t u[5], v[5];                          /* the cradle: each ball's offset (Q12 px) and speed */
    uint32_t t_hit[5];
} seq_pend_t;
typedef struct { int16_t x0, y0, x1, y1; uint8_t depth, ang, len, leaf, tip, gen; uint32_t t_next; } ls_seg_t;
typedef struct {
    ls_seg_t s[120];
    uint32_t n, t_bloom, sun_ph, t_wilt, t_clk;
    int32_t sunx;                                /* -1: the sun moves by itself */
    uint32_t t_touch;
} seq_lsys_t;
typedef struct { int16_t x, y; int32_t r; int32_t amp; uint16_t hit; uint8_t on; } rp_ring_t;
typedef struct { int16_t x, y; uint8_t deg, lit; int32_t h; uint32_t t_hit; } rp_buoy_t;
typedef struct { rp_ring_t r[12]; rp_buoy_t b[8]; uint32_t t_rain; } seq_ripple_t;
typedef struct { int32_t x, y, vx, vy; } bd_t;
typedef struct { int16_t x, y; uint8_t deg, n, on, was; uint32_t t_on, t_drum; } bd_area_t;
typedef struct {
    bd_t b[28];
    bd_area_t a[7];
    int32_t px, py; uint8_t pred, pred_auto; uint32_t t_pred, pph;
} seq_boids_t;
typedef struct { int32_t x, y, vx, vy; int32_t lev; uint32_t t_hit, t_slow; int16_t tr[16][2]; uint8_t ti; } mb_t;
typedef struct { int8_t h[23][30]; mb_t m[3]; uint8_t dig; } seq_marble_t;
typedef struct {
    uint8_t hist[120], hi;
    uint32_t t_samp, t_beat, t_note, beat_ms, taps[5], ntap, t_tap;
    int32_t b, b_prev, deg, ph, ext, t_ext, wheel_seen, t_wheel, src, beat_flash, sub;
} seq_bio_t;
typedef struct { int16_t c, y, vy; uint8_t col, on; } sd_grain_t;
typedef struct {
    uint8_t h[60];
    uint8_t stk[60][12];                         /* each column's grains' colours, 2 bits each, 48 deep */
    sd_grain_t g[40];
    int32_t fx;                                  /* the funnel's column */
    uint32_t t_spawn, moved, colmask, t_fill, fills, t_drain;
    uint8_t cascade, flash;
} seq_sand_t;
typedef struct { uint32_t ph; int32_t w, dw; uint8_t deg; uint32_t t_lit; } pl_t;
typedef struct {
    pl_t p[6];
    uint32_t pair_last[15];                      /* each pair's angle apart, last step (for the crossings) */
    int32_t cx, cy, cvx, cvy; uint8_t comet; uint32_t t_comet, t_line; uint8_t la, lb;
} seq_planet_t;
typedef struct {
    uint8_t age[18][24], deg[18][24], nage[18][24], ndeg[18][24];
    uint32_t t_step, col, gens, t_empty;
} seq_life_t;
typedef union {
    seq_slime_t sm; seq_pend_t pd; seq_lsys_t ls; seq_ripple_t rp; seq_boids_t bd; seq_marble_t mb; seq_bio_t bi;
    seq_sand_t sd; seq_planet_t pl; seq_life_t lf;
} seq_mem_t;
#ifdef DINGHY_HOST
static seq_mem_t seq_mem;
#else
static seq_mem_t seq_mem __attribute__((section(".noinit.seq")));   /* (RAM and the pool are full; set up on entry) */
#endif

static uint8_t seq_run, seq_frozen, seq_app_now = 255;   /* seq_app_now: the one seq_mem holds */
static uint32_t seq_t_last, seq_acc, seq_rs = 0x2545F491u, seq_notes, seq_flash[8];
static int32_t seq_ext_breath = -1;              /* the apps: the microphone's level (0..127), -1: none */
static uint32_t seq_ext_t;
static struct { uint8_t note, on; uint32_t t_off; } seq_off[24];
static uint8_t seq_held[128];                    /* notes held by a sequencer (BOIDS' areas) */

static uint32_t srnd(void) { seq_rs = seq_rs * 1664525u + 1013904223u; return seq_rs >> 8; }
static int32_t srange(int32_t n) { return n > 0 ? (int32_t)(srnd() % (uint32_t)n) : 0; }
static int32_t iabs(int32_t v) { return v < 0 ? -v : v; }
static uint8_t *SQ(void) { return set.sq[(set.gapp - 1u) % NSEQ]; }
static uint32_t seq_beat_ms(void) { return 60000u / (40u + (uint32_t)SQ()[SQ_SPEED] * 160u / 127u); }
static int32_t seq_range(void) { uint32_t r = 1u + (uint32_t)set.sqf[SF_RANGE] * 3u / 127u; return (int32_t)(SCLN[SQ()[SQ_SCALE] % 8u] * r); }
static uint32_t seq_note_of(int32_t deg)
{
    uint32_t sc = SQ()[SQ_SCALE] % 8u, n = SCLN[sc], oct, base = 48u + (SQ()[SQ_KEY] % 12u);
    int32_t r = seq_range(), note;
    if (r > 14) base -= 12u;                     /* (3, 4 octaves: from an octave lower) */
    while (deg < 0) deg += (int32_t)n;
    if (deg >= r) deg = r - 1 - (deg - r) % (int32_t)n;   /* (past the top: folded back) */
    if (deg < 0) deg = 0;
    oct = (uint32_t)deg / n;
    note = (int32_t)(base + oct * 12u + SCL[sc][(uint32_t)deg % n]);
    return note > 120 ? 120u : (uint32_t)note;
}
static void seq_offs_service(int all)
{
    uint32_t i;
    for (i = 0; i < 24u; i++)
        if (seq_off[i].on && (all || (int32_t)(fm1_ms - seq_off[i].t_off) >= 0)) {
            seq_off[i].on = 0;
            if (!seq_held[seq_off[i].note]) stop(seq_off[i].note);
            midi_send(0x81u, seq_off[i].note, 0);
        }
}
static void seq_release_all(void)
{
    uint32_t n;
    seq_offs_service(1);
    for (n = 0; n < 128u; n++) if (seq_held[n]) { seq_held[n] = 0; stop(n); midi_send(0x81u, n, 0); }
}
static uint32_t seq_vel(int32_t v)
{
    v = v * (int32_t)set.sqf[SF_LEVEL] / 127;
    return (uint32_t)(v < 1 ? 1 : v > 127 ? 127 : v);
}
/* a note on a scale step: the synth and / or the drums (fader 4), dur in ms (0: the LENGTH fader's) */
static void seq_note(int32_t deg, int32_t vel, uint32_t dur, int32_t drum)
{
    uint32_t v = seq_vel(vel), n = seq_note_of(deg), dm = set.sqf[SF_DRUMS], i, slot = 24u;
    if (deg < 0) deg = 0;
    seq_notes++;
    seq_flash[(uint32_t)deg % 8u] = fm1_ms | 1u;
    if (dm > 42u) drum_hit(drum >= 0 ? (uint32_t)drum : DMAP[(uint32_t)deg % 8u], v, &set.dp[0][0], set.dkit);
    if (dm > 84u) return;
    if (!dur) dur = 40u + (uint32_t)set.sqf[SF_LEN] * seq_beat_ms() / 64u;
    for (i = 0; i < 24u; i++) {
        if (seq_off[i].on && seq_off[i].note == n) { slot = i; break; }   /* (the same note again: retrigger) */
        if (!seq_off[i].on && slot == 24u) slot = i;
    }
    if (slot == 24u) {                          /* (all busy: the one ending first goes now) */
        uint32_t best = 0;
        for (i = 1; i < 24u; i++) if ((int32_t)(seq_off[i].t_off - seq_off[best].t_off) < 0) best = i;
        slot = best;
        stop(seq_off[slot].note); midi_send(0x81u, seq_off[slot].note, 0);
    } else if (seq_off[slot].on) { stop(n); midi_send(0x81u, n, 0); }
    play(n, v);
    midi_send(0x91u, n, v);
    seq_off[slot].note = (uint8_t)n; seq_off[slot].on = 1; seq_off[slot].t_off = fm1_ms + dur;
}
static void seq_hold(int32_t deg, int32_t vel, int on)   /* a note held until let go (BOIDS) */
{
    uint32_t n = seq_note_of(deg), dm = set.sqf[SF_DRUMS];
    if (dm > 84u) return;
    if (on && !seq_held[n]) { seq_held[n] = 1; play(n, seq_vel(vel)); midi_send(0x91u, n, seq_vel(vel)); seq_notes++; seq_flash[(uint32_t)deg % 8u] = fm1_ms | 1u; }
    else if (!on && seq_held[n]) { seq_held[n] = 0; stop(n); midi_send(0x81u, n, 0); }
}

/* ---------------------------------------------------------------- drawing helpers */
static void sq_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t x = r, y = 0, e = 1 - r;
    CV_YIELD_CHECK();
    if (r <= 0) { if (cx >= x0 && cx <= x1 && cy >= y0 && cy <= y1) cv_pset(cx, cy, c); return; }
    while (x >= y) {
        int32_t px[8] = {cx + x, cx - x, cx + x, cx - x, cx + y, cx - y, cx + y, cx - y};
        int32_t py[8] = {cy + y, cy + y, cy - y, cy - y, cy + x, cy + x, cy - x, cy - x};
        uint32_t k;
        for (k = 0; k < 8u; k++) if (px[k] >= x0 && px[k] <= x1 && py[k] >= y0 && py[k] <= y1) cv_pset(px[k], py[k], c);
        y++;
        if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
    }
}
static uint16_t sq_dim(uint16_t c, uint32_t a)   /* a colour at a of 255 */
{
    uint32_t r = (c >> 11) * a / 255u, g = ((c >> 5) & 63u) * a / 255u, b = (c & 31u) * a / 255u;
    return (uint16_t)(r << 11 | g << 5 | b);
}
static uint16_t sq_degcol(int32_t deg) { return DEGCOL[(uint32_t)(deg < 0 ? 0 : deg) % 8u]; }
static int32_t sq_ydeg(int32_t y)                /* a height in the field -> a scale step (higher: higher) */
{
    int32_t r = seq_range();
    return (SQ_FH - 1 - (y < 0 ? 0 : y > SQ_FH - 1 ? SQ_FH - 1 : y)) * r / SQ_FH;
}

/* ================================================================ 1 SLIME MOLD */
static void sm_food_new(seq_slime_t *m, int32_t x, int32_t y)
{
    uint32_t i;
    for (i = 0; i < 12u; i++) if (!m->food[i].on) break;
    if (i == 12u) return;
    if (x < 0) { do { x = srange(30); y = srange(23); } while (iabs(x - m->sx) + iabs(y - m->sy) < 6); }
    m->food[i].x = (uint8_t)x; m->food[i].y = (uint8_t)y; m->food[i].on = 1;
    m->food[i].amt = 200; m->food[i].deg = (uint8_t)sq_ydeg(y * 8 + 4);
}
static void sm_tip_new(seq_slime_t *m, uint32_t i)
{
    uint32_t f, nf = 0, pick = 255;
    sm_tip_t *t = &m->tip[i];
    for (f = 0; f < 12u; f++) if (m->food[f].on && (uint32_t)srange((int32_t)++nf) == 0u) pick = f;
    t->on = pick != 255u;
    if (!t->on) return;
    t->tgt = (uint8_t)pick; t->x = m->sx; t->y = m->sy; t->len = 0;
}
static void sm_init(seq_slime_t *m)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    m->sx = 15; m->sy = 11;
    for (i = 0; i < SQ()[SQ_A]; i++) sm_food_new(m, -1, 0);
    for (i = 0; i < 8u; i++) sm_tip_new(m, i);
}
static void sm_step(seq_slime_t *m, uint32_t dt)
{
    uint32_t i, k, nfood = 0, grow = 260u - (uint32_t)SQ()[SQ_B] * 2u, spd = 4u + (uint32_t)SQ()[SQ_D] * 36u / 127u;
    spd = spd * (40u + (uint32_t)SQ()[SQ_SPEED] * 160u / 127u) / 120u;
    for (i = 0; i < 12u; i++) nfood += m->food[i].on;
    if (nfood < SQ()[SQ_A] && fm1_ms - m->t_food > 1500u) { m->t_food = fm1_ms; sm_food_new(m, -1, 0); }
    if (fm1_ms - m->t_grow >= grow) {           /* the tips: a cell toward their food, wandering */
        m->t_grow = fm1_ms;
        for (i = 0; i < 8u; i++) {
            sm_tip_t *t = &m->tip[i];
            sm_food_t *f;
            int32_t dx, dy;
            if (!t->on) { sm_tip_new(m, i); continue; }
            f = &m->food[t->tgt];
            if (!f->on) { sm_tip_new(m, i); continue; }
            dx = (int32_t)f->x - t->x; dy = (int32_t)f->y - t->y;
            if (srange(100) < 62) { t->x = (uint8_t)(t->x + (dx > 0) - (dx < 0)); t->y = (uint8_t)(t->y + (dy > 0) - (dy < 0)); }
            else { int32_t nx = (int32_t)t->x + srange(3) - 1, ny = (int32_t)t->y + srange(3) - 1;
                   if (nx >= 0 && nx < 30) t->x = (uint8_t)nx; if (ny >= 0 && ny < 23) t->y = (uint8_t)ny; }
            if (t->len < 48u) { t->path[t->len][0] = t->x; t->path[t->len][1] = t->y; t->len++; }
            if (m->tube[t->y][t->x] < 150u) m->tube[t->y][t->x] = 150u;
            if (iabs((int32_t)f->x - t->x) <= 1 && iabs((int32_t)f->y - t->y) <= 1) {   /* found: a pulse runs it */
                for (k = 0; k < 8u; k++) if (!m->pulse[k].on || m->pulse[k].food == t->tgt) break;
                if (k == 8u) k = (uint32_t)srange(8);
                memcpy(m->pulse[k].path, t->path, sizeof t->path);
                m->pulse[k].len = t->len; m->pulse[k].food = t->tgt; m->pulse[k].on = 1; m->pulse[k].dir = 1;
                m->pulse[k].pos = 0;
                sm_tip_new(m, i);
            } else if (t->len >= 48u) sm_tip_new(m, i);
        }
    }
    if (fm1_ms - m->t_decay >= 100u) {          /* the tubes fade where nothing runs */
        uint32_t d = 1u + (uint32_t)SQ()[SQ_C] / 16u, y, x;
        m->t_decay = fm1_ms;
        for (y = 0; y < 23u; y++) for (x = 0; x < 30u; x++) m->tube[y][x] = (uint8_t)(m->tube[y][x] > d ? m->tube[y][x] - d : 0u);
    }
    for (k = 0; k < 8u; k++) {                  /* the pulses: there and back, a note at each end */
        sm_pulse_t *p = &m->pulse[k];
        int32_t end;
        if (!p->on || p->len < 2u) { p->on = 0; continue; }
        end = ((int32_t)p->len - 1) << 8;
        p->pos += (p->dir ? 1 : -1) * (int32_t)(spd * dt * 256u / 1000u);
        {
            int32_t c = p->pos >> 8;
            if (c >= 0 && c < (int32_t)p->len) m->tube[p->path[c][1]][p->path[c][0]] = 230;
        }
        if (p->dir && p->pos >= end) {
            sm_food_t *f = &m->food[p->food];
            p->pos = end; p->dir = 0;
            if (!f->on) { p->on = 0; continue; }
            seq_note(f->deg, 50 + f->amt / 3, 0, -1);
            f->amt = (uint8_t)(f->amt > 10u + SQ()[SQ_C] / 4u ? f->amt - 10u - SQ()[SQ_C] / 4u : 0u);
            if (!f->amt) { f->on = 0; p->on = 0; }   /* (eaten: the tube withers, a new one grows elsewhere) */
        } else if (!p->dir && p->pos <= 0) {
            p->pos = 0; p->dir = 1;
            seq_note(0, 40, 0, 0);
        }
    }
}
static void sm_draw(seq_slime_t *m)
{
    uint32_t x, y, i;
    uint16_t c = SQCOL[0];
    for (y = 0; y < 23u; y++) for (x = 0; x < 30u; x++) {
        uint32_t s = m->tube[y][x];
        if (s > 12u) cv_rect((int32_t)x * 8 + 2, SQ_FY + (int32_t)y * 8 + 2, 5, 5, sq_dim(c, 40u + s * 3u / 4u));
    }
    for (i = 0; i < 12u; i++) if (m->food[i].on) {
        sm_food_t *f = &m->food[i];
        disc(f->x * 8 + 4, SQ_FY + f->y * 8 + 4, 2 + f->amt / 50, sq_degcol(f->deg));
    }
    for (i = 0; i < 8u; i++) if (m->tip[i].on) cv_rect(m->tip[i].x * 8 + 3, SQ_FY + m->tip[i].y * 8 + 3, 3, 3, C_INK);
    for (i = 0; i < 8u; i++) if (m->pulse[i].on) {
        sm_pulse_t *p = &m->pulse[i];
        int32_t cidx = p->pos >> 8;
        if (cidx >= 0 && cidx < (int32_t)p->len) disc(p->path[cidx][0] * 8 + 4, SQ_FY + p->path[cidx][1] * 8 + 4, 3, C_WHITE);
    }
    disc(m->sx * 8 + 4, SQ_FY + m->sy * 8 + 4, 5, C_INK);
}
static void sm_touch(seq_slime_t *m, int32_t x, int32_t y) { sm_food_new(m, x / 8 > 29 ? 29 : x / 8, y / 8 > 22 ? 22 : y / 8); }

/* ================================================================ 2 PENDULUM (and the cradle) */
#define Q12(x) ((int32_t)((x) * 4096))
static int32_t q12m(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 12); }
static int32_t q12d(int32_t a, int32_t b)        /* a / b in Q12, no 64-bit division */
{
    int32_t q, r;
    if (!b) return 0;
    q = a / b; r = a % b;
    if (iabs(q) > 500000) return q > 0 ? 0x7FFFFFF : -0x7FFFFFF;
    if (iabs(r) < 500000) return q * 4096 + r * 4096 / b;   /* (|r| < |b|) */
    return q * 4096 + r / (b / 4096 ? b / 4096 : 1);
}
static int32_t qsin(int32_t a) { return sine((uint32_t)a * 166886u) >> 3; }   /* Q12 radians -> Q12 */
static int32_t qcos(int32_t a) { return sine((uint32_t)a * 166886u + 0x40000000u) >> 3; }
static uint32_t pd_count(void) { return SQ()[SQ_A] < 1u ? 1u : SQ()[SQ_A]; }
static void pd_init(seq_pend_t *m)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 3u; i++) {                  /* all nearly the same: they drift apart (chaos) */
        m->p[i].a1 = Q12(2.1) + (int32_t)i * 3; m->p[i].a2 = Q12(2.6) - (int32_t)i * 2;
        m->p[i].w1 = m->p[i].w2 = 0;
    }
    m->u[0] = -Q12(30);                         /* the cradle: the first ball drawn back */
}
static void pd_lens(int32_t *l1, int32_t *l2)
{
    uint32_t n = pd_count() > 3u ? 1u : pd_count();
    int32_t tot = n == 1u ? 84 : n == 2u ? 64 : 52, r = 40 + SQ()[SQ_D] * 80 / 127;   /* LENGTH: l2 / l1 0.4 .. 1.6 */
    *l1 = tot * 100 / (100 + r); *l2 = tot - *l1;
}
static void pd_step(seq_pend_t *m, uint32_t dt)
{
    uint32_t n = pd_count(), i, sub, steps = 1u + (uint32_t)SQ()[SQ_SPEED] * 6u / 127u;
    int32_t g = Q12(3) + (int32_t)SQ()[SQ_B] * Q12(14) / 127, fr = (int32_t)SQ()[SQ_C];
    int32_t l1, l2, h = Q12(0.0025);
    (void)dt;
    pd_lens(&l1, &l2);
    if (n == 4u) {                              /* Newton's cradle: five balls, hard collisions */
        int32_t w2 = 10 + g / 1200, e = 4000 - fr * 3 - srange(60);   /* w^2 (1/s^2); restitution: never quite the same */
        for (sub = 0; sub < steps * 4u; sub++) {
            for (i = 0; i < 5u; i++) { m->v[i] -= q12m(w2 * m->u[i], h); m->u[i] += q12m(m->v[i], h); }
            for (i = 0; i < 4u; i++)
                if (m->u[i] > m->u[i + 1u] && m->v[i] > m->v[i + 1u]) {
                    int32_t a = m->v[i], b = m->v[i + 1u], imp = iabs(a - b);
                    m->v[i] = q12m(b, e); m->v[i + 1u] = q12m(a, e);
                    m->u[i] = m->u[i + 1u] = (m->u[i] + m->u[i + 1u]) / 2;
                    if (fm1_ms - m->t_hit[i] > 50u && imp > Q12(4)) {
                        m->t_hit[i] = fm1_ms;
                        seq_note((int32_t)i * 2, 30 + (imp > Q12(160) ? 97 : imp / 6750), 0, (int32_t)DMAP[i]);
                    }
                }
        }
        {
            int32_t e2 = 0;
            for (i = 0; i < 5u; i++) e2 += iabs(m->v[i]) / 64 + iabs(m->u[i]) / 64;
            if (e2 < 600) { m->u[0] = -Q12(30); for (i = 0; i < 5u; i++) m->v[i] = 0; }   /* (at rest: again) */
        }
        return;
    }
    for (i = 0; i < n; i++) {
        pd_t *p = &m->p[i];
        int32_t x1, x2;
        for (sub = 0; sub < steps * 4u; sub++) {
            int32_t d = p->a1 - p->a2, sd = qsin(d), cd = qcos(d), c2 = qcos(2 * d), den, n1, n2, al1, al2;
            int32_t w1s = q12m(p->w1, p->w1), w2s = q12m(p->w2, p->w2), L1 = l1 * 4096 / 50, L2 = l2 * 4096 / 50;
            den = Q12(3) - c2;
            n1 = -q12m(3 * g, qsin(p->a1)) - q12m(g, qsin(p->a1 - 2 * p->a2)) - 2 * q12m(sd, q12m(w2s, L2) + q12m(q12m(w1s, L1), cd));
            n2 = 2 * q12m(sd, 2 * q12m(w1s, L1) + 2 * q12m(g, qcos(p->a1)) + q12m(q12m(w2s, L2), cd));
            al1 = q12d(n1, q12m(L1, den)); al2 = q12d(n2, q12m(L2, den));
            p->w1 += q12m(al1, h); p->w2 += q12m(al2, h);
            p->w1 -= p->w1 * fr / 120000; p->w2 -= p->w2 * fr / 120000;
            if (p->w1 > Q12(30)) p->w1 = Q12(30); else if (p->w1 < -Q12(30)) p->w1 = -Q12(30);
            if (p->w2 > Q12(30)) p->w2 = Q12(30); else if (p->w2 < -Q12(30)) p->w2 = -Q12(30);
            p->a1 += q12m(p->w1, h); p->a2 += q12m(p->w2, h);
        }
        x1 = q12m(l1, qsin(p->a1)); x2 = x1 + q12m(l2, qsin(p->a2));
        if (((x2 >= 0) != (p->lastx2 >= 0)) && fm1_ms - p->t_hit > 60u) {   /* the lower bob crosses its line */
            int32_t y2 = -(q12m(l1, qcos(p->a1)) + q12m(l2, qcos(p->a2))), sp = iabs(p->w2) / 300;
            p->t_hit = fm1_ms;
            seq_note(sq_ydeg((l1 + l2 - y2) * SQ_FH / (2 * (l1 + l2))) + (int32_t)i * 2, 40 + (sp > 87 ? 87 : sp), 0, (int32_t)DMAP[(i * 3u) % 8u]);
        }
        if (((x1 >= 0) != (p->lastx1 >= 0)) && iabs(p->w1) > Q12(1.5) && fm1_ms - p->t_hit > 60u) {   /* the upper one: lower */
            p->t_hit = fm1_ms;
            seq_note((int32_t)i, 45, 0, 0);
        }
        p->lastx1 = x1; p->lastx2 = x2;
    }
}
static void pd_pivot(uint32_t i, uint32_t n, int32_t *px, int32_t *py)
{
    *px = n == 1u ? 120 : n == 2u ? 64 + (int32_t)i * 112 : 42 + (int32_t)i * 78;
    *py = SQ_FY + (n == 1u ? 92 : 80);
}
static void pd_draw(seq_pend_t *m)
{
    uint32_t n = pd_count(), i, k;
    int32_t l1, l2;
    pd_lens(&l1, &l2);
    if (n == 4u) {
        for (i = 0; i < 5u; i++) {
            int32_t rx = 72 + (int32_t)i * 24, bx = rx + m->u[i] / 4096, by = SQ_FY + 140;
            cv_line(rx, SQ_FY + 30, bx, by, C_DIMT);
            disc(bx, by, 11, sq_degcol((int32_t)i * 2));
            disc(bx, by, 8, fm1_ms - m->t_hit[i] < 90u || (i && fm1_ms - m->t_hit[i - 1u] < 90u) ? C_WHITE : C_BG);
        }
        cv_rect(50, SQ_FY + 28, 140, 3, C_INK);
        return;
    }
    for (i = 0; i < n; i++) {
        pd_t *p = &m->p[i];
        int32_t px, py, x1, y1, x2, y2;
        pd_pivot(i, n, &px, &py);
        for (k = 0; k < 84u; k += 4u) cv_pset(px, py + (int32_t)k - 40, C_TRACK);
        x1 = px + q12m(l1, qsin(p->a1)); y1 = py + q12m(l1, qcos(p->a1));
        x2 = x1 + q12m(l2, qsin(p->a2)); y2 = y1 + q12m(l2, qcos(p->a2));
        p->trail[p->ti][0] = (int16_t)x2; p->trail[p->ti][1] = (int16_t)y2; p->ti = (uint8_t)((p->ti + 1u) % 24u);
        for (k = 0; k < 24u; k++) cv_pset(p->trail[k][0], p->trail[k][1], sq_dim(SQCOL[1], 60u + (uint32_t)((k + 24u - p->ti) % 24u) * 8u));
        cv_line(px, py, x1, y1, C_DIMT); cv_line(x1, y1, x2, y2, C_DIMT);
        disc(px, py, 2, C_INK);
        disc(x1, y1, 4, SQCOL[1]);
        disc(x2, y2, 5, fm1_ms - p->t_hit < 90u ? C_WHITE : sq_degcol((int32_t)i * 2 + 1));
    }
}
static void pd_touch(seq_pend_t *m, int32_t x, int32_t y)   /* a push: the nearest pendulum, toward where touched */
{
    uint32_t n = pd_count(), i, best = 0;
    int32_t px, py, bd = 99999;
    if (n == 4u) { m->u[0] = -Q12(10 + y / 6); return; }
    for (i = 0; i < n; i++) { pd_pivot(i, n, &px, &py); if (iabs(px - x) < bd) { bd = iabs(px - x); best = i; } }
    pd_pivot(best, n, &px, &py);
    m->p[best].w2 += (x - px) * Q12(0.12);
    m->p[best].w1 -= (y + SQ_FY - py) * Q12(0.05);
}

/* ================================================================ 3 L-SYSTEM */
static void ls_seed(seq_lsys_t *m, int32_t x)
{
    ls_seg_t *s = &m->s[0];
    m->n = 1; m->t_bloom = 0; m->t_wilt = 0;
    s->x0 = (int16_t)x; s->y0 = SQ_FH - 4; s->x1 = (int16_t)x; s->y1 = SQ_FH - 18;
    s->depth = 0; s->ang = 64; s->len = 14; s->leaf = 2; s->tip = 1; s->gen = 0; s->t_next = fm1_ms + seq_beat_ms();
}
static void ls_init(seq_lsys_t *m) { memset(m, 0, sizeof *m); m->sunx = -1; ls_seed(m, 120); }
static int32_t ls_sunx(seq_lsys_t *m)
{
    if (m->sunx >= 0) return m->sunx;
    return 120 + (sine(m->sun_ph) * 100 >> 15);
}
static void ls_grow(seq_lsys_t *m, ls_seg_t *t, uint32_t beat)
{
    int32_t sx = ls_sunx(m), dx = sx - t->x1, dy = 8 - t->y1, sun_ang, bend, wind = SQ()[SQ_C], k;
    uint32_t nb = 1u, b;
    /* the sun's direction as 0..255 (64 = straight up), roughly: atan of dx / -dy */
    sun_ang = 64 - (dx * 32) / (iabs(dy) + iabs(dx) + 1);
    if (srange(127) < (int32_t)SQ()[SQ_A] && m->n + 2u < 120u && t->depth < 9u) nb = 2u;
    t->tip = 0;
    for (b = 0; b < nb; b++) {
        ls_seg_t *s;
        int32_t a, len, dev;
        if (m->n >= 120u) break;
        s = &m->s[m->n++];
        bend = (sun_ang - (int32_t)t->ang) / 5;   /* toward the light */
        a = (int32_t)t->ang + bend + srange(13) - 6;
        if (nb == 2u) a += (b ? 1 : -1) * (6 + (int32_t)SQ()[SQ_B] * 36 / 127);   /* ANGLE: the fork */
        if (a < 8) a = 8; if (a > 120) a = 120;
        len = t->len * (nb == 2u ? 80 : 92) / 100;
        if (len < 5) len = 5;
        s->x0 = t->x1; s->y0 = t->y1;
        {
            int32_t cx = sine(((uint32_t)a << 24) + 0x40000000u), sy = sine((uint32_t)a << 24);   /* cos, sin of a / 256 turn */
            s->x1 = (int16_t)(t->x1 + len * cx / 32767);
            s->y1 = (int16_t)(t->y1 - len * sy / 32767);
        }
        if (s->x1 < 2) s->x1 = 2; if (s->x1 > SQ_FW - 3) s->x1 = SQ_FW - 3;
        if (s->y1 < 4) s->y1 = 4;
        s->ang = (uint8_t)a; s->len = (uint8_t)len; s->depth = (uint8_t)(t->depth + (nb == 2u)); s->leaf = 1; s->tip = 1;
        s->gen = (uint8_t)(t->gen + 1u);
        /* its rhythm: a quarter, an eighth or a sixteenth by its depth; the wind pushes it about */
        k = (int32_t)(beat >> (s->depth % 3u));
        k += srange(1 + (int32_t)beat * wind / 400) - (int32_t)beat * wind / 800;
        s->t_next = fm1_ms + (uint32_t)(k < 30 ? 30 : k);
        dev = (int32_t)s->ang - 64;             /* the angle -> the pitch: upright the middle, leaning out higher */
        seq_note(seq_range() / 2 + dev * seq_range() / 112, 35 + t->leaf * 12, 0, (int32_t)DMAP[s->depth % 8u]);
    }
}
static void ls_step(seq_lsys_t *m, uint32_t dt)
{
    uint32_t i, beat = seq_beat_ms(), grown = 0;
    m->sun_ph += (uint32_t)dt * (2000u + (uint32_t)SQ()[SQ_D] * 9000u);
    if (m->sunx >= 0 && fm1_ms - m->t_touch > 8000u) m->sunx = -1;
    if (m->t_wilt) {                            /* withering: then a new seed */
        if (fm1_ms - m->t_wilt > beat * 4u) ls_seed(m, 30 + srange(180));
        return;
    }
    if (fm1_ms - m->t_clk >= beat / 4u) {       /* on each sixteenth, the tip most overdue grows (one: a plant takes its time) */
        uint32_t best = 999;
        int32_t late = -1;
        m->t_clk = fm1_ms;
        for (i = 0; i < m->n; i++) {
            ls_seg_t *s = &m->s[i];
            if (s->tip && (int32_t)(fm1_ms - s->t_next) > late) { late = (int32_t)(fm1_ms - s->t_next); best = i; }
        }
        if (best < m->n) {
            if (m->n >= 119u) m->s[best].tip = 0;
            else { ls_grow(m, &m->s[best], beat); grown++; }
        }
        for (i = 0; i < m->n; i++) if (m->s[i].leaf && m->s[i].leaf < 7u && !srange(12)) m->s[i].leaf++;   /* (the leaves grow) */
    }
    (void)grown;
    if (!m->t_bloom) {
        uint32_t tips = 0;
        for (i = 0; i < m->n; i++) tips += m->s[i].tip;
        if (m->n >= 119u || !tips) m->t_bloom = fm1_ms | 1u;
    } else if (fm1_ms - m->t_bloom > beat * 2u) {   /* in full bloom: a last chord from its leaves, then it wilts */
        uint32_t k = 0;
        for (i = m->n; i-- > 0 && k < 4u;) if (m->s[i].leaf > 3u) { seq_note(seq_range() / 2 + ((int32_t)m->s[i].ang - 64) * seq_range() / 112, 60, beat * 2u, -1); k++; }
        m->t_wilt = fm1_ms | 1u; m->t_bloom = 0;
    }
}
static void ls_draw(seq_lsys_t *m)
{
    uint32_t i, sway = m->t_wilt ? 0u : SQ()[SQ_C];
    int32_t sx = ls_sunx(m), wob = (sine(fm1_ms * 3000000u) * (int32_t)sway) >> 19;
    uint16_t leafc = m->t_wilt ? RGB(150, 110, 50) : RGB(110, 220, 90);
    disc(sx, SQ_FY + 10, 7, RGB(255, 210, 80));
    cv_rect(0, SQ_FY + SQ_FH - 4, 240, 2, RGB(120, 90, 60));
    for (i = 0; i < m->n; i++) {
        ls_seg_t *s = &m->s[i];
        int32_t w0 = wob * s->depth / 4, w1 = wob * (s->depth + 1) / 4;
        cv_line(s->x0 + w0, SQ_FY + s->y0, s->x1 + w1, SQ_FY + s->y1, sq_dim(RGB(170, 140, 90), 255u - s->depth * 12u));
        if (s->leaf > 1u && (s->tip || s->depth > 2u)) disc(s->x1 + w1, SQ_FY + s->y1, s->leaf / 2, s->tip && (int32_t)(fm1_ms - s->t_next) > -60 ? C_WHITE : leafc);
    }
}
static void ls_touch(seq_lsys_t *m, int32_t x, int32_t y) { (void)y; m->sunx = x; m->t_touch = fm1_ms; }

/* ================================================================ 4 RIPPLE TANK */
#define RP_X0 4
#define RP_X1 235
#define RP_Y0 2
#define RP_Y1 181
static void rp_buoys(seq_ripple_t *m)
{
    uint32_t i, n = SQ()[SQ_A];
    for (i = 0; i < 8u; i++) {
        m->b[i].x = (int16_t)(30 + (int32_t)((i * 97u + 23u) % 181u));
        m->b[i].y = (int16_t)(20 + (int32_t)((i * 61u + 41u) % 142u));
        m->b[i].deg = (uint8_t)sq_ydeg(m->b[i].y);
        m->b[i].lit = (uint8_t)(i < n);
    }
}
static void rp_drop(seq_ripple_t *m, int32_t x, int32_t y, int32_t amp)
{
    uint32_t i, best = 0;
    for (i = 0; i < 12u; i++) { if (!m->r[i].on) { best = i; break; } if (m->r[i].amp < m->r[best].amp) best = i; }   /* (amp: Q8) */
    m->r[best].x = (int16_t)x; m->r[best].y = (int16_t)y; m->r[best].r = 0; m->r[best].amp = amp << 8; m->r[best].hit = 0; m->r[best].on = 1;
    seq_note(sq_ydeg(y), amp / 4, 0, 4);
}
static void rp_init(seq_ripple_t *m) { memset(m, 0, sizeof *m); rp_buoys(m); rp_drop(m, 120, 90, 255); }
static void rp_step(seq_ripple_t *m, uint32_t dt)
{
    uint32_t i, k, nb = SQ()[SQ_A], rain = SQ()[SQ_B], refl = SQ()[SQ_D];
    int32_t spd = 20 + (int32_t)SQ()[SQ_SPEED] * 100 / 127, damp = 10 + (int32_t)SQ()[SQ_C] * 90 / 127;
    for (i = 0; i < 8u; i++) m->b[i].lit = (uint8_t)(i < nb);
    if (rain && fm1_ms - m->t_rain > 300u + (uint32_t)(127u - rain) * 50u && !srange(4)) {
        m->t_rain = fm1_ms; rp_drop(m, RP_X0 + 8 + srange(RP_X1 - RP_X0 - 16), RP_Y0 + 8 + srange(RP_Y1 - RP_Y0 - 16), 140 + srange(115));
    }
    for (i = 0; i < 12u; i++) {
        rp_ring_t *r = &m->r[i];
        int32_t rr, d[8];
        if (!r->on) continue;
        r->r += spd * (int32_t)dt * 16 / 1000;   /* Q4 px */
        r->amp -= damp * (int32_t)dt * 256 / 1000;
        if (r->amp <= 8 << 8) { r->on = 0; continue; }
        rr = r->r >> 4;
        /* the walls: left, right, top, bottom; then (REFLECT 2) the far ones after a bounce */
        d[0] = r->x - RP_X0; d[1] = RP_X1 - r->x; d[2] = r->y - RP_Y0; d[3] = RP_Y1 - r->y;
        d[4] = d[0] + (RP_X1 - RP_X0); d[5] = d[1] + (RP_X1 - RP_X0); d[6] = d[2] + (RP_Y1 - RP_Y0); d[7] = d[3] + (RP_Y1 - RP_Y0);
        for (k = 0; k < (refl >= 2u ? 8u : 4u); k++)
            if (!(r->hit >> k & 1u) && rr >= d[k]) {
                int32_t w = k & 3u;
                r->hit |= (uint16_t)(1u << k);
                seq_note(w < 2 ? sq_ydeg(r->y) : (r->x - RP_X0) * seq_range() / (RP_X1 - RP_X0), (r->amp >> 8) / (k < 4u ? 2 : 3), 0, w < 2 ? 8 : 1);
            }
    }
    for (k = 0; k < nb; k++) {                  /* the buoys: lifted by every front passing; two at once: a note */
        rp_buoy_t *b = &m->b[k];
        int32_t h = 0;
        for (i = 0; i < 12u; i++) {
            rp_ring_t *r = &m->r[i];
            int32_t dd, cx[5], cy[5], j, nc = refl ? 5 : 1;
            if (!r->on) continue;
            cx[0] = r->x; cy[0] = r->y; cx[1] = 2 * RP_X0 - r->x; cy[1] = r->y; cx[2] = 2 * RP_X1 - r->x; cy[2] = r->y;
            cx[3] = r->x; cy[3] = 2 * RP_Y0 - r->y; cx[4] = r->x; cy[4] = 2 * RP_Y1 - r->y;
            for (j = 0; j < nc; j++) {
                dd = iabs(isqrt32((uint32_t)((b->x - cx[j]) * (b->x - cx[j]) + (b->y - cy[j]) * (b->y - cy[j]))) - (r->r >> 4));
                if (dd < 7) h += (r->amp >> 8) * (7 - dd) / 7 * (j ? 2 : 3) / 3;
            }
        }
        if (h > 300 && b->h <= 300 && fm1_ms - b->t_hit > 120u) { b->t_hit = fm1_ms; seq_note(b->deg, 50 + (h > 700 ? 77 : (h - 300) / 5), 0, 3); }
        b->h = h;
    }
}
static void rp_draw(seq_ripple_t *m)
{
    uint32_t i, k, refl = SQ()[SQ_D];
    int32_t y0 = SQ_FY + RP_Y0, y1 = SQ_FY + RP_Y1;
    cv_rect(RP_X0 - 1, y0 - 1, RP_X1 - RP_X0 + 3, 1, C_TRACK); cv_rect(RP_X0 - 1, y1 + 1, RP_X1 - RP_X0 + 3, 1, C_TRACK);
    cv_rect(RP_X0 - 1, y0, 1, RP_Y1 - RP_Y0 + 1, C_TRACK); cv_rect(RP_X1 + 1, y0, 1, RP_Y1 - RP_Y0 + 1, C_TRACK);
    for (i = 0; i < 12u; i++) {
        rp_ring_t *r = &m->r[i];
        uint16_t c;
        int32_t rr;
        if (!r->on) continue;
        c = sq_dim(SQCOL[3], (uint32_t)((r->amp >> 8) > 255 ? 255 : r->amp >> 8));
        rr = r->r >> 4;
        sq_ring(r->x, SQ_FY + r->y, rr, c, RP_X0, y0, RP_X1, y1);
        if (refl && (r->amp >> 8) > 60) {
            uint16_t c2 = sq_dim(SQCOL[3], (uint32_t)(r->amp >> 8) / 3u);
            sq_ring(2 * RP_X0 - r->x, SQ_FY + r->y, rr, c2, RP_X0, y0, RP_X1, y1);
            sq_ring(2 * RP_X1 - r->x, SQ_FY + r->y, rr, c2, RP_X0, y0, RP_X1, y1);
            sq_ring(r->x, SQ_FY + 2 * RP_Y0 - r->y, rr, c2, RP_X0, y0, RP_X1, y1);
            sq_ring(r->x, SQ_FY + 2 * RP_Y1 - r->y, rr, c2, RP_X0, y0, RP_X1, y1);
        }
    }
    for (k = 0; k < 8u; k++) if (m->b[k].lit) {
        rp_buoy_t *b = &m->b[k];
        int32_t lift = b->h / 120;
        disc(b->x, SQ_FY + b->y - lift, 4 + (lift > 4 ? 4 : lift), fm1_ms - b->t_hit < 120u ? C_WHITE : sq_degcol(b->deg));
    }
}
static void rp_touch(seq_ripple_t *m, int32_t x, int32_t y)
{
    rp_drop(m, x < RP_X0 + 2 ? RP_X0 + 2 : x > RP_X1 - 2 ? RP_X1 - 2 : x, y < RP_Y0 + 2 ? RP_Y0 + 2 : y > RP_Y1 - 2 ? RP_Y1 - 2 : y, 255);
}

/* ================================================================ 5 BOIDS */
static void bd_areas(seq_boids_t *m)
{
    static const uint8_t CT[7] = {0, 2, 4, 6, 8, 11, 9};   /* chord tones: root 3rd 5th 7th 9th 11th 13th (scale steps) */
    uint32_t i, n = SQ()[SQ_D];
    for (i = 0; i < 7u; i++) {
        bd_area_t *a = &m->a[i];
        a->on = (uint8_t)(i < n);
        a->x = (int16_t)(120 + (sine((uint32_t)i * (0xFFFFFFFFu / n) + 0x40000000u) * 78 >> 15));
        a->y = (int16_t)(92 - (sine((uint32_t)i * (0xFFFFFFFFu / n) + 0x40000000u + 0x40000000u) * 62 >> 15));
        a->deg = CT[i];
    }
}
static void bd_init(seq_boids_t *m)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 28u; i++) {
        m->b[i].x = (40 + srange(160)) << 8; m->b[i].y = (30 + srange(120)) << 8;
        m->b[i].vx = (srange(512) - 256) * 2; m->b[i].vy = (srange(512) - 256) * 2;
    }
    m->pred_auto = 0;
    bd_areas(m);
}
static void bd_step(seq_boids_t *m, uint32_t dt)
{
    uint32_t i, j, k;
    int32_t coh = SQ()[SQ_A], ali = SQ()[SQ_B], sep = SQ()[SQ_C], vmax = (60 + (int32_t)SQ()[SQ_SPEED]) << 8;   /* px/s Q8 */
    bd_areas(m);
    if (m->pred_auto) { m->pph += dt * 1100000u; m->px = 120 + (sine(m->pph) * 100 >> 15); m->py = 92 + (sine(m->pph * 2u + 0x30000000u) * 75 >> 15); m->pred = 1; }
    else if (m->pred && fm1_ms - m->t_pred > 1500u) m->pred = 0;
    for (i = 0; i < 28u; i++) {
        bd_t *b = &m->b[i];
        int32_t cx = 0, cy = 0, ax = 0, ay = 0, sx = 0, sy = 0, n = 0, sp;
        for (j = 0; j < 28u; j++) {
            bd_t *o = &m->b[j];
            int32_t dx = (o->x - b->x) >> 8, dy = (o->y - b->y) >> 8, d2 = dx * dx + dy * dy;
            if (j == i || d2 > 34 * 34) continue;
            cx += dx; cy += dy; ax += o->vx; ay += o->vy; n++;
            if (d2 < 11 * 11) { sx -= dx * 256 / (d2 + 1) * 8; sy -= dy * 256 / (d2 + 1) * 8; }
        }
        if (n) {
            b->vx += (cx / n) * coh / 4 + ((ax / n) - b->vx) * ali / 1200;
            b->vy += (cy / n) * coh / 4 + ((ay / n) - b->vy) * ali / 1200;
        }
        b->vx += sx * sep / 64; b->vy += sy * sep / 64;
        if (m->pred) {                          /* the predator: away, fast */
            int32_t dx = (b->x >> 8) - m->px, dy = (b->y >> 8) - m->py, d2 = dx * dx + dy * dy;
            if (d2 < 60 * 60) { b->vx += dx * 160000 / (d2 + 60); b->vy += dy * 160000 / (d2 + 60); }
        }
        if (b->x < (26 << 8)) b->vx += 2600;   /* the edges turn them */
        if (b->x > (214 << 8)) b->vx -= 2600;
        if (b->y < (22 << 8)) b->vy += 2600;
        if (b->y > (162 << 8)) b->vy -= 2600;
        sp = isqrt32((uint32_t)((b->vx >> 4) * (b->vx >> 4) + (b->vy >> 4) * (b->vy >> 4))) << 4;
        if (sp > vmax) { b->vx = b->vx * (vmax >> 8) / (sp >> 8); b->vy = b->vy * (vmax >> 8) / (sp >> 8); }
        if (sp < vmax / 4 && sp > 0) { b->vx = b->vx * 5 / 4; b->vy = b->vy * 5 / 4; }
    }
    for (i = 0; i < 28u; i++) {
        bd_t *b = &m->b[i];
        b->x += b->vx * (int32_t)dt / 1000; b->y += b->vy * (int32_t)dt / 1000;
        if (b->x < 2 << 8) b->x = 2 << 8; if (b->x > 237 << 8) b->x = 237 << 8;
        if (b->y < 2 << 8) b->y = 2 << 8; if (b->y > 181 << 8) b->y = 181 << 8;
    }
    for (k = 0; k < 7u; k++) {                  /* the areas: a note while there are birds in it */
        bd_area_t *a = &m->a[k];
        uint32_t n = 0;
        if (!a->on) { if (a->was) seq_hold(a->deg, 0, 0); a->was = 0; a->n = 0; continue; }
        for (i = 0; i < 28u; i++) {
            int32_t dx = (m->b[i].x >> 8) - a->x, dy = (m->b[i].y >> 8) - a->y;
            if (dx * dx + dy * dy < 24 * 24) n++;
        }
        if (n > a->n && fm1_ms - a->t_drum > 110u && set.sqf[SF_DRUMS] > 42u) { a->t_drum = fm1_ms; drum_hit(DMAP[k % 8u], 40u + n * 6u, &set.dp[0][0], set.dkit); seq_notes++; }
        if (n && !a->was && fm1_ms - a->t_on > 70u) { seq_hold(a->deg, 50 + (int32_t)n * 8, 1); a->was = 1; a->t_on = fm1_ms; }
        else if (!n && a->was && fm1_ms - a->t_on > 70u) { seq_hold(a->deg, 0, 0); a->was = 0; a->t_on = fm1_ms; }
        a->n = (uint8_t)n;
    }
}
static void bd_draw(seq_boids_t *m)
{
    uint32_t i;
    for (i = 0; i < 7u; i++) if (m->a[i].on) {
        bd_area_t *a = &m->a[i];
        uint16_t c = sq_degcol(a->deg);
        sq_ring(a->x, SQ_FY + a->y, 24, a->was ? c : sq_dim(c, 90), 0, SQ_FY, 239, SQ_FY + SQ_FH - 1);
        if (a->was) sq_ring(a->x, SQ_FY + a->y, 22 - (int32_t)(fm1_ms / 60u % 6u), sq_dim(c, 120), 0, SQ_FY, 239, SQ_FY + SQ_FH - 1);
    }
    for (i = 0; i < 28u; i++) {
        bd_t *b = &m->b[i];
        int32_t x = b->x >> 8, y = SQ_FY + (b->y >> 8), sp = isqrt32((uint32_t)((b->vx >> 6) * (b->vx >> 6) + (b->vy >> 6) * (b->vy >> 6))) + 1;
        cv_line(x, y, x - (b->vx >> 6) * 6 / sp, y - (b->vy >> 6) * 6 / sp, SQCOL[4]);
        cv_rect(x - 1, y - 1, 2, 2, C_INK);
    }
    if (m->pred) { cv_line(m->px - 5, SQ_FY + m->py - 5, m->px + 5, SQ_FY + m->py + 5, RGB(255, 70, 60)); cv_line(m->px - 5, SQ_FY + m->py + 5, m->px + 5, SQ_FY + m->py - 5, RGB(255, 70, 60)); }
}
static void bd_touch(seq_boids_t *m, int32_t x, int32_t y) { m->px = x; m->py = y; m->pred = 1; m->pred_auto = 0; m->t_pred = fm1_ms; }

/* ================================================================ 6 MARBLE */
static void mb_bump(seq_marble_t *m, int32_t cx, int32_t cy, int32_t a, int32_t r)   /* cells; a: height (+ / -) */
{
    int32_t x, y;
    for (y = 0; y < 23; y++) for (x = 0; x < 30; x++) {
        int32_t d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy), f, h;
        if (d2 >= r * r) continue;
        f = 256 - d2 * 256 / (r * r);
        h = m->h[y][x] + a * f * f / 65536;
        m->h[y][x] = (int8_t)(h > 127 ? 127 : h < -127 ? -127 : h);
    }
}
static int32_t mb_height(seq_marble_t *m, int32_t xq, int32_t yq)   /* Q8 px -> Q8 height, bilinear */
{
    int32_t x = xq / 8, y = yq / 8, cx = x >> 8, cy = y >> 8, fx = x & 255, fy = y & 255, h00, h10, h01, h11;
    if (cx < 0) { cx = 0; fx = 0; } if (cx > 28) { cx = 28; fx = 255; }
    if (cy < 0) { cy = 0; fy = 0; } if (cy > 21) { cy = 21; fy = 255; }
    h00 = m->h[cy][cx]; h10 = m->h[cy][cx + 1]; h01 = m->h[cy + 1][cx]; h11 = m->h[cy + 1][cx + 1];
    return ((h00 * (256 - fx) + h10 * fx) * (256 - fy) + (h01 * (256 - fx) + h11 * fx) * fy) >> 8;
}
static void mb_launch(seq_marble_t *m, uint32_t i)   /* from the summit */
{
    int32_t x, y, best = -999, bx = 15, by = 11;
    for (y = 1; y < 22; y++) for (x = 1; x < 29; x++) if (m->h[y][x] > best + srange(3)) { best = m->h[y][x]; bx = x; by = y; }
    m->m[i].x = (bx * 8 + 4 + srange(9) - 4) << 8; m->m[i].y = (by * 8 + 4 + srange(9) - 4) << 8;
    m->m[i].vx = (srange(2000) - 1000) * 4; m->m[i].vy = (srange(2000) - 1000) * 4;
    m->m[i].t_slow = fm1_ms;
}
static void mb_init(seq_marble_t *m)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 5u; i++) mb_bump(m, 3 + srange(24), 3 + srange(17), 30 + srange(60), 5 + srange(6));
    for (i = 0; i < 3u; i++) mb_bump(m, 3 + srange(24), 3 + srange(17), -(30 + srange(50)), 4 + srange(5));
    for (i = 0; i < 3u; i++) mb_launch(m, i);
}
static void mb_step(seq_marble_t *m, uint32_t dt)
{
    uint32_t i, n = SQ()[SQ_C], sub, steps = 1u + (uint32_t)SQ()[SQ_SPEED] / 32u;
    int32_t g = 200 + (int32_t)SQ()[SQ_A] * 14, fr = (int32_t)SQ()[SQ_B], sp = 6 + (int32_t)SQ()[SQ_D] * 34 / 127;
    for (i = 0; i < n && i < 3u; i++) {
        mb_t *b = &m->m[i];
        int32_t lev, v2;
        for (sub = 0; sub < steps; sub++) {
            int32_t gx = mb_height(m, b->x + (4 << 8), b->y) - mb_height(m, b->x - (4 << 8), b->y);
            int32_t gy = mb_height(m, b->x, b->y + (4 << 8)) - mb_height(m, b->x, b->y - (4 << 8));
            b->vx -= gx * g / 2048 * (int32_t)dt / 10; b->vy -= gy * g / 2048 * (int32_t)dt / 10;
            b->vx -= b->vx * fr / 4000; b->vy -= b->vy * fr / 4000;
            b->x += b->vx * (int32_t)dt / 1000; b->y += b->vy * (int32_t)dt / 1000;
            if (b->x < 2 << 8) { b->x = 2 << 8; b->vx = -b->vx / 2; } if (b->x > 237 << 8) { b->x = 237 << 8; b->vx = -b->vx / 2; }
            if (b->y < 2 << 8) { b->y = 2 << 8; b->vy = -b->vy / 2; } if (b->y > 181 << 8) { b->y = 181 << 8; b->vy = -b->vy / 2; }
        }
        lev = (mb_height(m, b->x, b->y) / 256 + 140) / sp;
        v2 = iabs(b->vx) + iabs(b->vy);
        if (lev != b->lev && fm1_ms - b->t_hit > 45u) {   /* a contour crossed */
            b->t_hit = fm1_ms;
            seq_note(lev * seq_range() / (280 / sp + 1), 35 + (v2 > 20000 ? 90 : v2 / 225), 0, (int32_t)DMAP[(uint32_t)lev % 8u]);
        }
        b->lev = lev;
        if (v2 > 1200) b->t_slow = fm1_ms;
        else if (fm1_ms - b->t_slow > 4000u) mb_launch(m, i);   /* (stuck: again from the top) */
    }
}
static void mb_draw(seq_marble_t *m)
{
    int32_t x, y, sp = 6 + (int32_t)SQ()[SQ_D] * 34 / 127;
    uint32_t i, n = SQ()[SQ_C];
    for (y = 0; y < 23; y++) for (x = 0; x < 30; x++) {
        int32_t h = m->h[y][x] + 128, l = (h + 12) / sp;
        cv_rect(x * 8, SQ_FY + y * 8, 8, 8, sq_dim(SQCOL[5], (uint32_t)(h / 5)));
        if (x < 29 && (m->h[y][x + 1] + 140) / sp != l) cv_rect(x * 8 + 7, SQ_FY + y * 8, 1, 8, sq_dim(SQCOL[5], 200));
        if (y < 22 && (m->h[y + 1][x] + 140) / sp != l) cv_rect(x * 8, SQ_FY + y * 8 + 7, 8, 1, sq_dim(SQCOL[5], 200));
    }
    for (i = 0; i < n && i < 3u; i++) {
        mb_t *b = &m->m[i];
        uint32_t k;
        b->tr[b->ti][0] = (int16_t)(b->x >> 8); b->tr[b->ti][1] = (int16_t)(b->y >> 8); b->ti = (uint8_t)((b->ti + 1u) & 15u);
        for (k = 0; k < 16u; k++) cv_pset(b->tr[k][0], SQ_FY + b->tr[k][1], C_DIMT);
        disc(b->x >> 8, SQ_FY + (b->y >> 8), 4, fm1_ms - b->t_hit < 80u ? C_WHITE : sq_degcol((int32_t)i * 3));
    }
}
static void mb_touch(seq_marble_t *m, int32_t x, int32_t y) { mb_bump(m, x / 8, y / 8, m->dig ? -40 : 40, 4); }

/* ================================================================ 7 BREATH & HEART */
static void bi_init(seq_bio_t *m) { memset(m, 0, sizeof *m); m->beat_ms = 60000u / 72u; m->wheel_seen = modw; }
static void bi_step(seq_bio_t *m, uint32_t dt)
{
    int32_t b, hr = SQ()[SQ_D], sub = SQ()[SQ_B], step = SQ()[SQ_C], r = seq_range();
    uint32_t bt;
    (void)dt;
    /* the breath: the apps' microphone, else the mod wheel (moved in the last 10 s), else a steady one (K2) */
    if ((int32_t)modw != m->wheel_seen) { m->wheel_seen = modw; m->t_wheel = (int32_t)(fm1_ms | 1u); }
    if (seq_ext_breath >= 0 && fm1_ms - seq_ext_t < 600u) { b = seq_ext_breath; m->src = 2; }
    else if (m->t_wheel && fm1_ms - (uint32_t)m->t_wheel < 10000u) { b = modw; m->src = 1; }
    else {
        m->ph += (int32_t)(dt * (uint32_t)SQ()[SQ_A] * 1193046u / 60u);   /* breaths a minute */
        b = 64 + (sine((uint32_t)m->ph) * 60 >> 15); m->src = 0;
    }
    m->b_prev = m->b; m->b += (b - m->b) / 4;
    if (fm1_ms - m->t_samp >= 100u) { m->t_samp = fm1_ms; m->hist[m->hi] = (uint8_t)m->b; m->hi = (uint8_t)((m->hi + 1u) % 120u); }
    /* the heart: the taps (the bottom pads, the screen), else K5; a little faster breathing in (as the heart does) */
    if (m->ntap >= 3u && fm1_ms - m->t_tap < 8000u) {
        uint32_t i, s = 0;
        for (i = 1; i < m->ntap && i < 5u; i++) s += m->taps[i - 1u] - m->taps[i];
        bt = s / (m->ntap < 5u ? m->ntap - 1u : 4u);
    } else bt = 60000u / (uint32_t)hr;
    if (m->b > m->b_prev) bt = bt * 97u / 100u;
    if (bt < 330u) bt = 330u; if (bt > 1500u) bt = 1500u;
    m->beat_ms = bt;
    if (fm1_ms - m->t_beat >= bt) {             /* lub-dub */
        m->t_beat = fm1_ms; m->beat_flash = 1; m->sub = 0; m->t_note = fm1_ms;
        if (set.sqf[SF_DRUMS] > 42u) { drum_hit(0, 70u + (uint32_t)m->b / 3u, &set.dp[0][0], set.dkit); seq_notes++; }
    }
    if (m->sub < sub && fm1_ms - m->t_note >= 0u && fm1_ms - m->t_beat >= (uint32_t)m->sub * bt / (uint32_t)sub) {
        int32_t up = m->b >= m->b_prev;        /* breathing in: up and louder; out: down and softer */
        m->deg += up ? step : -step;
        if (m->deg >= r) m->deg = r - 1 - (m->deg - r); if (m->deg < 0) m->deg = -m->deg;
        seq_note(m->deg, 30 + m->b * 85 / 127, bt / (uint32_t)sub, (int32_t)DMAP[(uint32_t)m->sub % 8u] == 0 ? 8 : (int32_t)DMAP[(uint32_t)m->sub % 8u]);
        m->sub++;
    }
}
static void bi_draw(seq_bio_t *m)
{
    static const char *const SRC[3] = {"BREATH: STEADY (K2)", "BREATH: MOD WHEEL", "BREATH: MICROPHONE"};
    uint32_t i, ph = fm1_ms - m->t_beat;
    int32_t r = 14 + (ph < 160u ? (int32_t)(160u - ph) / 16 : 0), px = -1, py = 0;
    char s[24];
    for (i = 0; i < 120u; i++) {                /* the breath, the last 12 s */
        uint32_t v = m->hist[(m->hi + i) % 120u];
        int32_t x = (int32_t)i * 2, y = SQ_FY + 96 - (int32_t)v * 80 / 127;
        if (px >= 0) cv_line(px, py, x, y, SQCOL[6]);
        px = x; py = y;
    }
    disc(196, SQ_FY + 140, r, RGB(250, 90, 110));
    disc(196 - r / 2, SQ_FY + 140 - r / 3, r / 2, RGB(250, 90, 110));
    px = -1;
    for (i = 0; i < 150u; i += 3u) {            /* the beat, an ECG trace: the last two beats */
        uint32_t back = (150u - i) * m->beat_ms * 2u / 150u, t = (ph + m->beat_ms * 4u - back % (m->beat_ms * 4u)) % m->beat_ms;
        int32_t y = SQ_FY + 140 - (t < 30u ? (int32_t)t / 3 : t < 60u ? 30 - (int32_t)t * 2 / 3 : t < 90u ? -10 + (int32_t)(t - 60u) / 3 : 0);
        if (px >= 0) cv_line(px, py, 10 + (int32_t)i, y, RGB(250, 90, 110));
        px = 10 + (int32_t)i; py = y;
    }
    cat(catn(s, (int32_t)(60000u / m->beat_ms)), " BPM");
    cv_text(10, SQ_FY + 112, &FONT_S, s, C_INK);
    cv_text(10, SQ_FY + 160, &FONT_S, SRC[m->src % 3], C_DIMT);
    cv_text(234 - text_w(&FONT_S, m->b >= m->b_prev ? "INHALE" : "EXHALE"), SQ_FY + 4, &FONT_S, m->b >= m->b_prev ? "INHALE" : "EXHALE", SQCOL[6]);
}
static void bi_touch(seq_bio_t *m, int32_t x, int32_t y)   /* a tap: a heartbeat */
{
    (void)x; (void)y;
    if (fm1_ms - m->t_tap > 2500u) m->ntap = 0;
    { uint32_t k; for (k = 4u; k > 0u; k--) m->taps[k] = m->taps[k - 1u]; }   /* (no memmove here) */
    m->taps[0] = fm1_ms; m->t_tap = fm1_ms;
    if (m->ntap < 5u) m->ntap++;
    m->t_beat = fm1_ms - m->beat_ms;            /* (the beat falls on the tap) */
}

/* ================================================================ 8 SAND */
#define SD_H 48u
static uint32_t sd_col(seq_sand_t *m, uint32_t c, uint32_t r) { return (m->stk[c][r >> 2] >> ((r & 3u) * 2u)) & 3u; }
static void sd_set(seq_sand_t *m, uint32_t c, uint32_t r, uint32_t v)
{
    uint8_t *p = &m->stk[c][r >> 2];
    *p = (uint8_t)((*p & ~(3u << ((r & 3u) * 2u))) | (v << ((r & 3u) * 2u)));
}
static void sd_init(seq_sand_t *m) { memset(m, 0, sizeof *m); m->fx = 30; }
static void sd_sound(seq_sand_t *m)            /* an avalanche over: its size plays */
{
    uint32_t n = m->moved, k, cm = m->colmask;
    int32_t base = (m->fx * seq_range()) / 60;
    if (!n) return;
    if (n <= 2u) seq_note(base + (int32_t)(cm & 2u ? 2 : cm & 4u ? 4 : 0), 55, 0, -1);
    else {
        int32_t v = 60 + (int32_t)(n > 40u ? 40u : n);
        seq_note(base, v, 0, -1); seq_note(base + 2, v - 10, 0, -1); seq_note(base + 4, v - 10, 0, -1);
        if (n > 5u) seq_note(base + 6, v - 15, 0, -1);
        if (n > 8u) { m->fills = n > 24u ? 8u : 4u; m->t_fill = fm1_ms; drum_hit(10, 100, &set.dp[0][0], set.dkit); }   /* a fill */
    }
    for (k = 0; k < 4u; k++) if (cm >> k & 1u) seq_flash[k * 2u] = fm1_ms | 1u;
    m->moved = 0; m->colmask = 0; m->flash = 8;
}
static void sd_step(seq_sand_t *m, uint32_t dt)
{
    uint32_t i, c, iter = 0, flow = 2u + (uint32_t)SQ()[SQ_A] * 28u / 127u, steep = SQ()[SQ_B], ncol = SQ()[SQ_C], max_h = 0;
    flow = flow * (40u + (uint32_t)SQ()[SQ_SPEED] * 160u / 127u) / 120u;
    if (fm1_ms - m->t_spawn >= 1000u / (flow ? flow : 1u)) {   /* the funnel lets one fall */
        m->t_spawn = fm1_ms;
        for (i = 0; i < 40u; i++) if (!m->g[i].on) {
            sd_grain_t *g = &m->g[i];
            g->on = 1; g->c = (int16_t)(m->fx + srange(3) - 1); g->y = 12 << 4; g->vy = 0; g->col = (uint8_t)srange((int32_t)ncol);
            if (g->c < 0) g->c = 0; if (g->c > 59) g->c = 59;
            break;
        }
    }
    for (i = 0; i < 40u; i++) {                 /* falling */
        sd_grain_t *g = &m->g[i];
        int32_t floor_y;
        if (!g->on) continue;
        g->vy += (int16_t)(dt * 3u); g->y += (int16_t)(g->vy * (int32_t)dt / 100);
        floor_y = ((int32_t)SQ_FH - 2 - (int32_t)m->h[g->c] * 3) << 4;
        if (g->y >= floor_y) {
            g->on = 0;
            if (m->h[g->c] < SD_H) { sd_set(m, (uint32_t)g->c, m->h[g->c], g->col); m->h[g->c]++; }
            if (g->col == 3u && set.sqf[SF_DRUMS] > 42u && !srange(3)) drum_hit(8, 30, &set.dp[0][0], set.dkit);   /* (a grain: a tick) */
            m->cascade = 1;
        }
    }
    while (m->cascade && iter < 60u) {          /* the pile settles: grains slide where it is too steep */
        uint32_t moved = 0;
        iter++;
        for (c = 0; c < 60u; c++) {
            int32_t l = c ? (int32_t)m->h[c - 1u] : 999, r = c < 59u ? (int32_t)m->h[c + 1u] : 999, h = m->h[c], to = -1;
            if (h - l > (int32_t)steep && (h - r <= (int32_t)steep || srange(2))) to = (int32_t)c - 1;
            else if (h - r > (int32_t)steep) to = (int32_t)c + 1;
            if (to < 0) continue;
            {
                uint32_t col = sd_col(m, c, (uint32_t)h - 1u);
                m->h[c]--; sd_set(m, (uint32_t)to, m->h[to], col); m->h[to]++;
                m->moved++; m->colmask |= 1u << col; moved++;
            }
        }
        if (!moved) { m->cascade = 0; sd_sound(m); }
    }
    for (c = 0; c < 60u; c++) if (m->h[c] > max_h) max_h = m->h[c];
    if (m->fills && fm1_ms - m->t_fill >= seq_beat_ms() / 4u) {   /* the fill: sixteenths on the snare */
        m->t_fill = fm1_ms; m->fills--;
        drum_hit(m->fills & 1u ? 1u : 4u + (m->fills & 2u), 60u + m->fills * 8u, &set.dp[0][0], set.dkit);
    }
    if (max_h >= SD_H - 2u && !m->t_drain) {   /* full: the glass drains (a crash, a fall) */
        uint32_t d = 6u + (uint32_t)SQ()[SQ_D] * 36u / 127u, r;
        m->t_drain = fm1_ms | 1u;
        for (c = 0; c < 60u; c++) {
            uint32_t h = m->h[c], k = h > d ? d : h;
            for (r = 0; r + k < h; r++) sd_set(m, c, r, sd_col(m, c, r + k));
            m->h[c] = (uint8_t)(h - k);
        }
        drum_hit(10, 127, &set.dp[0][0], set.dkit); drum_hit(0, 120, &set.dp[0][0], set.dkit);
        for (r = 0; r < 4u; r++) seq_note((int32_t)(12u - r * 3u), 90, seq_beat_ms() * 2u, -1);
    }
    if (m->t_drain && fm1_ms - m->t_drain > 800u) m->t_drain = 0;
    if (m->flash) m->flash--;
}
static void sd_draw(seq_sand_t *m)
{
    static const uint16_t GC[4] = {RGB(240, 200, 120), RGB(230, 120, 90), RGB(130, 190, 240), RGB(200, 200, 200)};
    uint32_t c, r;
    cv_line(m->fx * 4 - 20, SQ_FY + 2, m->fx * 4 - 2, SQ_FY + 12, C_DIMT);
    cv_line(m->fx * 4 + 22, SQ_FY + 2, m->fx * 4 + 4, SQ_FY + 12, C_DIMT);
    for (c = 0; c < 60u; c++) {                 /* the pile: runs of a colour as one block */
        uint32_t h = m->h[c], r0 = 0;
        for (r = 1; r <= h; r++)
            if (r == h || sd_col(m, c, r) != sd_col(m, c, r0)) {
                cv_rect((int32_t)c * 4, SQ_FY + SQ_FH - 2 - (int32_t)r * 3, 4, (int32_t)(r - r0) * 3, GC[sd_col(m, c, r0)]);
                r0 = r;
            }
    }
    for (c = 0; c < 40u; c++) if (m->g[c].on) cv_rect(m->g[c].c * 4 + 1, SQ_FY + (m->g[c].y >> 4), 2, 2, GC[m->g[c].col]);
    if (m->t_drain) cv_rect(0, SQ_FY + SQ_FH - 3, 240, 2, C_WHITE);
}
static void sd_touch(seq_sand_t *m, int32_t x, int32_t y) { (void)y; m->fx = x / 4 > 59 ? 59 : x / 4; }

/* ================================================================ 9 PLANETARIUM */
static const uint16_t PLM[4][6] = {{256, 512, 768, 1024, 1280, 1536},   /* the periods, x the inner one's (Q8) */
                                   {256, 512, 832, 1216, 1664, 2176},    /* (Kepler-ish: r^1.5) */
                                   {256, 414, 670, 1084, 1754, 2838},    /* golden */
                                   {256, 384, 512, 640, 768, 1024}};     /* 2 : 3 : 4 : 5 : 6 : 8 */
static void pl_init(seq_planet_t *m)
{
    static const uint8_t PD[6] = {0, 4, 2, 7, 9, 11};
    uint32_t i;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 6u; i++) { m->p[i].ph = (uint32_t)srnd() << 8; m->p[i].deg = PD[i]; }
}
static void pl_step(seq_planet_t *m, uint32_t dt)
{
    static const uint32_t ASP[6] = {0u, 0x80000000u, 0x40000000u, 0xC0000000u, 0x55555555u, 0xAAAAAAAAu};
    static const uint8_t NA[4] = {1, 2, 4, 6};
    uint32_t n = SQ()[SQ_A], i, j, k, pi = 0, beat = seq_beat_ms(), na = NA[SQ()[SQ_C] % 4u];
    for (i = 0; i < n; i++) {                   /* the orbits; a zenith pass: a soft note */
        pl_t *p = &m->p[i];
        uint32_t T = beat * 2u * PLM[SQ()[SQ_B] % 4u][i] / 256u, old = p->ph;
        int32_t w = (int32_t)(0xFFFFFFFFu / (T ? T : 1u));
        p->w = w + p->dw;
        p->dw -= p->dw / 64;                    /* (a comet's pull fades) */
        p->ph += (uint32_t)p->w * dt;
        if ((old > 0xC0000000u) && (p->ph < 0x40000000u)) { seq_note(p->deg, 38, 0, 8); p->t_lit = fm1_ms; }
    }
    for (i = 0; i < n; i++) for (j = i + 1u; j < n; j++, pi++) {   /* the aspects: the angle apart crossing one */
        uint32_t d = m->p[i].ph - m->p[j].ph, was = m->pair_last[pi];
        for (k = 0; k < na; k++) {
            int32_t a = (int32_t)(was - ASP[k]), b = (int32_t)(d - ASP[k]);
            if ((a < 0) != (b < 0) && iabs(a) < 0x20000000 && iabs(b) < 0x20000000) {
                int32_t v = k == 0u ? 100 : k == 1u ? 80 : 60;
                seq_note(m->p[i].deg, v, beat, k == 0u ? 0 : k == 1u ? 1 : 3);
                seq_note(m->p[j].deg + (k == 0u ? 7 : 0), v - 10, beat, -1);
                m->la = (uint8_t)i; m->lb = (uint8_t)j; m->t_line = fm1_ms;
                m->p[i].t_lit = m->p[j].t_lit = fm1_ms;
            }
        }
        m->pair_last[pi] = d;
    }
    if (!m->comet && SQ()[SQ_D] && (uint32_t)srange(100000) < (uint32_t)SQ()[SQ_D] * dt / 8u) {   /* a comet */
        m->comet = 1; m->cx = -(10 << 8); m->cy = (20 + srange(140)) << 8; m->cvx = (60 + srange(60)) << 8; m->cvy = (srange(80) - 40) << 8;
        seq_note(seq_range() - 1, 70, beat / 2u, 11);
    }
    if (m->comet) {
        m->cx += m->cvx * (int32_t)dt / 1000; m->cy += m->cvy * (int32_t)dt / 1000;
        for (i = 0; i < n; i++) {               /* near a planet: it is pulled, ahead or behind */
            uint32_t r = 18u + i * 14u;
            int32_t px = 120 + (sine(m->p[i].ph) * (int32_t)r >> 15), py = 92 - (sine(m->p[i].ph + 0x40000000u) * (int32_t)r >> 15);
            int32_t dx = (m->cx >> 8) - px, dy = (m->cy >> 8) - py;
            if (dx * dx + dy * dy < 30 * 30) m->p[i].dw += m->p[i].w / 40 * (dx > 0 ? 1 : -1);
        }
        if ((m->cx >> 8) > 250 || (m->cy >> 8) < -10 || (m->cy >> 8) > 200) m->comet = 0;
    }
}
static void pl_draw(seq_planet_t *m)
{
    uint32_t n = SQ()[SQ_A], i;
    int32_t px[6], py[6];
    for (i = 0; i < n; i++) {
        uint32_t r = 18u + i * 14u, k;
        for (k = 0; k < 64u; k++) cv_pset(120 + (sine(k << 26) * (int32_t)r >> 15), SQ_FY + 92 - (sine((k << 26) + 0x40000000u) * (int32_t)r >> 15), C_TRACK);
        px[i] = 120 + (sine(m->p[i].ph) * (int32_t)r >> 15); py[i] = SQ_FY + 92 - (sine(m->p[i].ph + 0x40000000u) * (int32_t)r >> 15);
    }
    cv_line(120, SQ_FY + 4, 120, SQ_FY + 10, C_DIMT);   /* the zenith */
    if (fm1_ms - m->t_line < 300u && m->la < n && m->lb < n) cv_line(px[m->la], py[m->la], px[m->lb], py[m->lb], C_WHITE);
    disc(120, SQ_FY + 92, 8, RGB(255, 210, 90));
    for (i = 0; i < n; i++) disc(px[i], py[i], fm1_ms - m->p[i].t_lit < 150u ? 6 : 4, fm1_ms - m->p[i].t_lit < 150u ? C_WHITE : sq_degcol(m->p[i].deg));
    if (m->comet) {
        int32_t cx = m->cx >> 8, cy = SQ_FY + (m->cy >> 8);
        cv_line(cx, cy, cx - (m->cvx >> 13) * 3, cy - (m->cvy >> 13) * 3, RGB(160, 220, 255));
        disc(cx, cy, 2, C_WHITE);
    }
}
static void pl_touch(seq_planet_t *m, int32_t x, int32_t y)   /* a comet from where touched, toward the star */
{
    m->comet = 1; m->cx = x << 8; m->cy = y << 8; m->cvx = (120 - x) << 8; m->cvy = (92 - y) << 8;
}

/* ================================================================ 10 LIFE */
static void lf_fill(seq_life_t *m, uint32_t dens)
{
    uint32_t x, y;
    for (y = 0; y < 18u; y++) for (x = 0; x < 24u; x++) {
        int on = (uint32_t)srange(127) < dens / 2u;
        m->age[y][x] = (uint8_t)(on ? 1 + srange(4) : 0);
        m->deg[y][x] = (uint8_t)((17u - y) * (uint32_t)seq_range() / 18u);
    }
}
static void lf_init(seq_life_t *m) { memset(m, 0, sizeof *m); lf_fill(m, SQ()[SQ_A]); }
static void lf_gen(seq_life_t *m)
{
    uint32_t x, y, alive = 0, span = SQ()[SQ_D], mut = SQ()[SQ_C];
    for (y = 0; y < 18u; y++) for (x = 0; x < 24u; x++) {
        uint32_t n = 0, sum = 0, dy, dx, a = m->age[y][x];
        int32_t pd[3] = {0, 0, 0};
        for (dy = 0; dy < 3u; dy++) for (dx = 0; dx < 3u; dx++) {
            uint32_t yy = (y + 17u + dy) % 18u, xx = (x + 23u + dx) % 24u;
            if ((dy == 1u && dx == 1u) || !m->age[yy][xx]) continue;
            if (n < 3u) pd[n] = m->deg[yy][xx];
            n++; sum += m->deg[yy][xx];
        }
        m->ndeg[y][x] = m->deg[y][x];
        if (a) {                                /* survives with 2 or 3, older; past its span it dies */
            m->nage[y][x] = (uint8_t)((n == 2u || n == 3u) && a < span ? a + 1u : 0u);
        } else if (n == 3u) {                   /* born of three: their pitch (the middle one), sometimes mutated */
            int32_t d = pd[0] > pd[1] ? (pd[1] > pd[2] ? pd[1] : pd[0] > pd[2] ? pd[2] : pd[0]) : (pd[0] > pd[2] ? pd[0] : pd[1] > pd[2] ? pd[2] : pd[1]);
            if (srange(254) < (int32_t)mut) d += srange(5) - 2;
            if (d < 0) d = 0; if (d >= seq_range()) d = seq_range() - 1;
            m->nage[y][x] = 1; m->ndeg[y][x] = (uint8_t)d;
        } else m->nage[y][x] = (uint8_t)(!srange(4000) && mut ? 1 : 0);   /* (now and then a stray one) */
        (void)sum;
        alive += m->nage[y][x] != 0u;
    }
    memcpy(m->age, m->nage, sizeof m->age); memcpy(m->deg, m->ndeg, sizeof m->deg);
    m->gens++;
    if (!alive) { if (!m->t_empty) m->t_empty = fm1_ms | 1u; } else m->t_empty = 0;
}
static void lf_step(seq_life_t *m, uint32_t dt)
{
    static const uint8_t GE[4] = {4, 8, 12, 24};
    uint32_t y, played = 0, stepms = seq_beat_ms() / 4u, span = SQ()[SQ_D];
    (void)dt;
    if (fm1_ms - m->t_step < stepms) return;
    m->t_step = fm1_ms;
    m->col = (m->col + 1u) % 24u;
    for (y = 0; y < 18u && played < 3u; y++) {   /* the playhead: the column's cells, the young louder */
        uint32_t a = m->age[y][m->col];
        if (!a) continue;
        if (played && srange(3)) continue;
        seq_note(m->deg[y][m->col], 115 - (int32_t)(a * 90u / (span + 1u)), 0, (int32_t)DMAP[m->deg[y][m->col] % 8u]);
        played++;
    }
    if (m->col % GE[SQ()[SQ_B] % 4u] == 0u) lf_gen(m);
    if (m->t_empty && fm1_ms - m->t_empty > 3000u) { lf_fill(m, SQ()[SQ_A] > 20u ? SQ()[SQ_A] : 40u); m->t_empty = 0; }
}
static void lf_draw(seq_life_t *m)
{
    uint32_t x, y, span = SQ()[SQ_D];
    cv_rect((int32_t)m->col * 10, SQ_FY, 10, 180, C_TRACK);
    for (y = 0; y < 18u; y++) for (x = 0; x < 24u; x++) {
        uint32_t a = m->age[y][x];
        if (!a) continue;
        cv_rect((int32_t)x * 10 + 1, SQ_FY + (int32_t)y * 10 + 1, 8, 8, sq_dim(sq_degcol(m->deg[y][x]), 255u - a * 200u / (span + 1u)));
    }
}
static void lf_touch(seq_life_t *m, int32_t x, int32_t y)   /* an R-pentomino where touched, of that height's pitch */
{
    static const int8_t RP[5][2] = {{1, 0}, {2, 0}, {0, 1}, {1, 1}, {1, 2}};
    uint32_t k, cx = (uint32_t)(x / 10), cy = (uint32_t)(y / 10);
    for (k = 0; k < 5u; k++) {
        uint32_t xx = (cx + (uint32_t)RP[k][0]) % 24u, yy = (cy + (uint32_t)RP[k][1]) % 18u;
        m->age[yy][xx] = 1; m->deg[yy][xx] = (uint8_t)sq_ydeg(y);
    }
}

/* ================================================================ the frame */
static void seq_enter(void)                      /* the sequencer set.gapp, from the start */
{
    uint32_t a = set.gapp;
    seq_release_all();
    seq_app_now = (uint8_t)a; seq_frozen = 0;
    seq_rs ^= fm1_ms * 2654435761u;
    switch (a) {
    case 1: sm_init(&seq_mem.sm); break;
    case 2: pd_init(&seq_mem.pd); break;
    case 3: ls_init(&seq_mem.ls); break;
    case 4: rp_init(&seq_mem.rp); break;
    case 5: bd_init(&seq_mem.bd); break;
    case 6: mb_init(&seq_mem.mb); break;
    case 7: bi_init(&seq_mem.bi); break;
    case 8: sd_init(&seq_mem.sd); break;
    case 9: pl_init(&seq_mem.pl); break;
    case 10: lf_init(&seq_mem.lf); break;
    default: break;
    }
    seq_t_last = fm1_ms; seq_acc = 0;
}
static void seq_service(void)                    /* the main loop (and while the screen is drawn): 10 ms steps */
{
    uint32_t now = fm1_ms, dt = now - seq_t_last;
    seq_t_last = now;
    seq_offs_service(0);
    if (!set.gapp || !seq_run || seq_frozen) return;
    if (seq_app_now != set.gapp) seq_enter();
    if (dt > 60u) dt = 60u;
    seq_acc += dt;
    while (seq_acc >= 10u) {
        seq_acc -= 10u;
        switch (set.gapp) {
        case 1: sm_step(&seq_mem.sm, 10); break;
        case 2: pd_step(&seq_mem.pd, 10); break;
        case 3: ls_step(&seq_mem.ls, 10); break;
        case 4: rp_step(&seq_mem.rp, 10); break;
        case 5: bd_step(&seq_mem.bd, 10); break;
        case 6: mb_step(&seq_mem.mb, 10); break;
        case 7: bi_step(&seq_mem.bi, 10); break;
        case 8: sd_step(&seq_mem.sd, 10); break;
        case 9: pl_step(&seq_mem.pl, 10); break;
        case 10: lf_step(&seq_mem.lf, 10); break;
        default: break;
        }
    }
}
static void seq_set_run(int on)
{
    if (on && seq_app_now != set.gapp) seq_enter();
    if (!on) seq_release_all();
    seq_run = (uint8_t)(on != 0); seq_t_last = fm1_ms;
}
static void seq_touch(int32_t x, int32_t y)      /* a touch on the field (0..239, 0..183): the pads, the apps' screen */
{
    if (!set.gapp) return;
    if (seq_app_now != set.gapp) seq_enter();
    if (x < 0) x = 0; if (x > SQ_FW - 1) x = SQ_FW - 1; if (y < 0) y = 0; if (y > SQ_FH - 1) y = SQ_FH - 1;
    switch (set.gapp) {
    case 1: sm_touch(&seq_mem.sm, x, y); break;
    case 2: pd_touch(&seq_mem.pd, x, y); break;
    case 3: ls_touch(&seq_mem.ls, x, y); break;
    case 4: rp_touch(&seq_mem.rp, x, y); break;
    case 5: bd_touch(&seq_mem.bd, x, y); break;
    case 6: mb_touch(&seq_mem.mb, x, y); break;
    case 7: bi_touch(&seq_mem.bi, x, y); break;
    case 8: sd_touch(&seq_mem.sd, x, y); break;
    case 9: pl_touch(&seq_mem.pl, x, y); break;
    case 10: lf_touch(&seq_mem.lf, x, y); break;
    default: break;
    }
}
static const char *const SQACT[NSEQ][2] = {      /* the top row's two actions (P10, P11) */
    {"MOVE HOME", "FEED ALL"}, {"KICK", "SYNC"}, {"NEW SEED", "BLOOM"}, {"BIG DROP", "STILL"}, {"PREDATOR", "SCATTER"},
    {"RAISE/DIG", "FROM THE TOP"}, {"BEAT", "HOLD BREATH"}, {"AVALANCHE", "DRAIN"}, {"COMET", "ALIGN"}, {"RANDOM", "GLIDERS"}};
static void seq_action(uint32_t a)               /* P10 (a = 0), P11 (a = 1) */
{
    uint32_t i;
    if (seq_app_now != set.gapp) seq_enter();
    say(SQACT[(set.gapp - 1u) % NSEQ][a & 1u], 900u, SQCOL[(set.gapp - 1u) % NSEQ]);
    switch (set.gapp * 2u + a) {
    case 2: seq_mem.sm.sx = (uint8_t)srange(30); seq_mem.sm.sy = (uint8_t)srange(23); break;
    case 3: for (i = 0; i < 12u; i++) if (seq_mem.sm.food[i].on) seq_mem.sm.food[i].amt = 255; break;
    case 4: for (i = 0; i < 3u; i++) { seq_mem.pd.p[i].w1 += Q12(6); seq_mem.pd.p[i].w2 -= Q12(4); } seq_mem.pd.v[0] -= Q12(400); break;
    case 5: pd_init(&seq_mem.pd); break;
    case 6: ls_seed(&seq_mem.ls, 30 + srange(180)); break;
    case 7: seq_mem.ls.t_bloom = (fm1_ms - seq_beat_ms() * 3u) | 1u; break;
    case 8: rp_drop(&seq_mem.rp, 120, 90, 400); break;
    case 9: for (i = 0; i < 12u; i++) seq_mem.rp.r[i].on = 0; break;
    case 10: seq_mem.bd.pred_auto ^= 1u; seq_mem.bd.pred = seq_mem.bd.pred_auto; break;
    case 11: for (i = 0; i < 28u; i++) { seq_mem.bd.b[i].vx = (srange(512) - 256) * 40; seq_mem.bd.b[i].vy = (srange(512) - 256) * 40; } break;
    case 12: seq_mem.mb.dig ^= 1u; say(seq_mem.mb.dig ? "PADS DIG" : "PADS RAISE", 900u, SQCOL[5]); break;
    case 13: for (i = 0; i < 3u; i++) mb_launch(&seq_mem.mb, i); break;
    case 14: bi_touch(&seq_mem.bi, 0, 0); break;
    case 15: seq_mem.bi.ph += 0x40000000; break;
    case 16: { uint32_t c = (uint32_t)seq_mem.sd.fx; if (seq_mem.sd.h[c] < SD_H) seq_mem.sd.h[c] = (uint8_t)(seq_mem.sd.h[c] + 6u > SD_H ? SD_H : seq_mem.sd.h[c] + 6u); seq_mem.sd.cascade = 1; } break;
    case 17: { uint32_t c; for (c = 0; c < 60u; c++) if (seq_mem.sd.h[c] < SD_H - 3u) { seq_mem.sd.h[c] = SD_H - 2u; break; } } break;
    case 18: pl_touch(&seq_mem.pl, 0, (int32_t)srange(180)); break;
    case 19: for (i = 0; i < 6u; i++) seq_mem.pl.p[i].ph = 0x10000000u * i; break;
    case 20: lf_fill(&seq_mem.lf, SQ()[SQ_A] > 10u ? SQ()[SQ_A] : 40u); break;
    case 21: for (i = 0; i < 4u; i++) { static const int8_t G[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}}; uint32_t k, x0 = (uint32_t)srange(22), y0 = (uint32_t)srange(16), d = (uint32_t)srange(seq_range());
               for (k = 0; k < 5u; k++) { seq_mem.lf.age[(y0 + (uint32_t)G[k][1]) % 18u][(x0 + (uint32_t)G[k][0]) % 24u] = 1; seq_mem.lf.deg[(y0 + (uint32_t)G[k][1]) % 18u][(x0 + (uint32_t)G[k][0]) % 24u] = (uint8_t)d; } } break;
    default: break;
    }
}
static void seq_knob(uint32_t k, int32_t e)      /* K1..K7 on a sequencer */
{
    uint8_t *q = SQ();
    uint32_t s = (set.gapp - 1u) % NSEQ, lo = 0, hi = 127;
    int32_t d1 = e > 0 ? 1 : -1, v;
    if (k >= 1u && k <= 4u) { lo = SQMIN[s][k - 1u]; hi = SQMAXV[s][k - 1u]; }
    if (k == SQ_KEY) hi = 11; if (k == SQ_SCALE) hi = 7;
    v = (int32_t)q[k] + (hi < 20u ? d1 : step_of(e));
    q[k] = (uint8_t)(v < (int32_t)lo ? (int32_t)lo : v > (int32_t)hi ? (int32_t)hi : v);
    if (set.gapp == 4u && k == 1u) rp_buoys(&seq_mem.rp);
}
static const char *seq_knob_info(uint32_t k, char *val)   /* a knob's name and value */
{
    uint8_t *q = SQ();
    uint32_t s = (set.gapp - 1u) % NSEQ;
    val[0] = 0;
    switch (k) {
    case 0: cat(catn(val, (int32_t)(40u + q[0] * 160u / 127u)), " BPM"); return "SPEED";
    case SQ_KEY: cat(val, KEYNAME[q[k] % 12u]); return "KEY";
    case SQ_SCALE: cat(val, SCLNAME[q[k] % 8u]); return "SCALE";
    default:
        if (s == 1u && k == 1u && q[k] == 4u) cat(val, "CRADLE");
        else if (s == 9u && k == 2u) { static const char *const G[4] = {"EVERY 4", "EVERY 8", "EVERY 12", "EVERY 24"}; cat(val, G[q[k] % 4u]); }
        else if (s == 8u && k == 2u) { static const char *const O[4] = {"HARMONIC", "KEPLER", "GOLDEN", "2:3:4:5"}; cat(val, O[q[k] % 4u]); }
        else if (s == 8u && k == 3u) { static const char *const A[4] = {"CONJUNCT", "+ OPPOSE", "+ SQUARE", "+ TRINE"}; cat(val, A[q[k] % 4u]); }
        else if (s == 3u && k == 4u) { static const char *const R[3] = {"NONE", "WALLS", "WALLS x2"}; cat(val, R[q[k] % 3u]); }
        else catn(val, (int32_t)q[k]);
        return SQKN[s][k - 1u];
    }
}
static void draw_seq(void)
{
    uint32_t s = (set.gapp - 1u) % NSEQ, k;
    uint16_t col = SQCOL[s];
    char t[48], v[24], *p;
    cv_begin(240, 240, C_BG);
    if (seq_app_now != set.gapp) seq_enter();
    switch (set.gapp) {
    case 1: sm_draw(&seq_mem.sm); break;
    case 2: pd_draw(&seq_mem.pd); break;
    case 3: ls_draw(&seq_mem.ls); break;
    case 4: rp_draw(&seq_mem.rp); break;
    case 5: bd_draw(&seq_mem.bd); break;
    case 6: mb_draw(&seq_mem.mb); break;
    case 7: bi_draw(&seq_mem.bi); break;
    case 8: sd_draw(&seq_mem.sd); break;
    case 9: pl_draw(&seq_mem.pl); break;
    case 10: lf_draw(&seq_mem.lf); break;
    default: break;
    }
    cv_rect(0, 0, 240, SQ_FY, C_BG);
    cv_rect(0, SQ_FY + SQ_FH, 240, 240 - SQ_FY - SQ_FH, C_BG);
    p = catn(t, (int32_t)s + 1);
    p = cat(p, " ");
    cat(p, SEQNAME[s]);
    cv_text(6, 4, &FONT_S, t, col);
    cv_text(204 - text_w(&FONT_S, seq_frozen ? "HOLD" : seq_run ? "PLAY" : "STOP"), 4, &FONT_S,
            seq_frozen ? "HOLD" : seq_run ? "PLAY" : "STOP", seq_run ? col : C_DIMT);
    draw_batt(210, 6);
    p = cat(t, KEYNAME[SQ()[SQ_KEY] % 12u]);
    p = cat(p, " ");
    p = cat(p, SCLNAME[SQ()[SQ_SCALE] % 8u]);
    p = cat(p, "  ");
    seq_knob_info(0, v);
    cat(p, v);
    cv_text(6, 210, &FONT_S, t, C_DIMT);
    cat(t, set.sqf[SF_DRUMS] > 84u ? "DRUMS" : set.sqf[SF_DRUMS] > 42u ? "SYNTH+DRUMS" : "SYNTH");
    cv_text(234 - text_w(&FONT_S, t), 210, &FONT_S, t, C_DIMT);
    if (lp_state != LP_EMPTY) draw_loop(222, 120, 216);
    else cv_text(6, 224, &FONT_S, "GLOBE+K1: METRO / SEQ", C_TRACK);
    (void)k;
    draw_msg();
    cv_blit(0, 0);
}
static void seq_pad_rgb(uint32_t k, uint32_t *r, uint32_t *g, uint32_t *b)   /* the pads' colours on a sequencer */
{
    uint16_t c = SQCOL[(set.gapp - 1u) % NSEQ];
    uint32_t cr = (uint32_t)(c >> 11) << 3, cg = (uint32_t)((c >> 5) & 63u) << 2, cb = (uint32_t)(c & 31u) << 3, sh = 4u;
    if (k >= 8u) {                              /* the bottom row: the field's columns, lit by the notes */
        uint32_t d = k - 8u, t = seq_flash[d] ? fm1_ms - seq_flash[d] : 9999u;
        uint16_t dc = DEGCOL[d];
        cr = (uint32_t)(dc >> 11) << 3; cg = (uint32_t)((dc >> 5) & 63u) << 2; cb = (uint32_t)(dc & 31u) << 3;
        sh = t < 90u ? 0u : 4u;
    } else if (k == 0u) { cr = cg = cb = 200u; sh = 4u; }
    else if (k == 3u) { cr = 80u; cg = 140u; cb = 255u; sh = seq_frozen ? 0u : 4u; }
    else if (k >= 4u && k < 6u) { cr = cg = cb = 120u; sh = 3u; }
    else if (k >= 6u) { cr = cg = cb = 0u; }
    *r = cr >> sh; *g = cg >> sh; *b = cb >> sh;
}
static void seq_pad(uint32_t pad, uint32_t vel)  /* a pad on a sequencer (0..7 the top row, 8..15 the bottom) */
{
    if (pad >= 8u) { seq_touch((int32_t)(pad - 8u) * 30 + 15, (int32_t)SQ_FH - 1 - (int32_t)vel * (SQ_FH - 1) / 127); return; }
    switch (pad) {
    case 0: seq_enter(); say("RESET", 700u, C_ACC); break;
    case 1: seq_action(0); break;
    case 2: seq_action(1); break;
    case 3: seq_frozen ^= 1u; if (seq_frozen) seq_offs_service(1); seq_t_last = fm1_ms; break;
    default: break;
    }
}
static void seq_defaults(void)
{
    memcpy(set.sq, SQDEF, sizeof set.sq); memcpy(set.sqf, SQF_DEF, sizeof set.sqf);
    set.gapp = 0; set.msnd = 0;
}
