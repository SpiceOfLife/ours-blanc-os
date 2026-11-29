/* 1.8: DRONE, a held sound of its own, apart from the keys, the presets, the loop and the sequencers.
 *
 * One to four tones (the root and a chord over it: CHORD), each two oscillators a little apart (DETUNE), one
 * leaning left, one right; a wave from sine through triangle and saw to a pulse (WAVE); two one-pole low-passes a
 * side (FILTER) that a slow sweep moves (MOVE); a fade in and out (SWELL); its own level (LEVEL) and a soft drive
 * (DRIVE). It sends to the effects' CHORUS, DELAY and REVERB by its own amounts (the faders on its page), whether
 * the sound on the keys has its effects on or not, and is heard dry besides. The keys, the loop and the sequencers
 * never change it; it is never recorded into the loop.
 *
 * On the keyboard: CHORD tapped: the drone on / off (its LED lit while on). CHORD held: K1..K8 and the faders are
 * the drone's, a key sets its root, and the screen shows it. The apps: the DRONE tab (the same page, latched).
 *
 * Included twice by app.c: first (OB_DRONE_UI undefined) the sound, before the effects; then the page and its
 * knobs, after the screen's helpers. */
#ifndef OB_DRONE_UI

enum { DR_NOTE, DR_CHORD, DR_WAVE, DR_DETUNE, DR_FILTER, DR_MOVE, DR_SWELL, DR_LEVEL, DR_CHO, DR_DLY, DR_REV, DR_DRIVE };
static const uint8_t DR_DEF[NDR] = {38, 1, 70, 40, 72, 45, 60, 90, 40, 0, 70, 0};
static const uint8_t DR_MIN[NDR] = {24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
#define DR_NCH 10u
static const uint8_t DR_MAX[NDR] = {72, DR_NCH - 1u, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127};
static const char *const DRCHN[DR_NCH] = {"UNISON", "5TH", "OCTAVE", "5TH+OCT", "MAJOR", "MINOR", "SUS4", "MAJ7",
                                          "MIN7", "OPEN 9"};
static const int8_t DRCH[DR_NCH][3] = {{-1, -1, -1}, {7, -1, -1}, {12, -1, -1}, {7, 12, -1}, {4, 7, -1}, {3, 7, -1},
                                      {5, 7, -1}, {4, 7, 11}, {3, 7, 10}, {7, 14, -1}};

static volatile uint8_t dr_on;                   /* main: the drone wanted on */
static int32_t dr_amp;                           /* audio: the fade, Q15 */
static int32_t dr_rq8 = 38 << 8;                 /* audio: the root (glides), semitones Q8 */
static uint32_t dr_ph[8], dr_inc[8], dr_n;       /* audio: the oscillators (2 a tone), how many sound */
static int32_t dr_f[4], dr_g, dr_gq, dr_dg;      /* audio: the low-passes (L, L, R, R); their coefficient; the gain; drive */
static uint32_t dr_lph, dr_w0, dr_wm;            /* audio: the sweep's phase; the wave's segment and mix (Q15) */
static int32_t dr_cm, dr_dm, dr_rm;              /* audio: the sends, Q15 */

static inline uint32_t dr_live(void) { return dr_on || dr_amp > 0; }
static uint32_t dr_cost(void) { return dr_live() ? 4u + dr_n * 5u : 0u; }   /* (of the voices' budget) */
/* the effects must run for the sends: on, and something sent */
static inline uint32_t dr_sends(void) { return dr_live() && (set.dr[DR_CHO] | set.dr[DR_DLY] | set.dr[DR_REV]); }

static void dr_defaults(void) { memcpy(set.dr, DR_DEF, NDR); }
static void dr_check(void)
{
    uint32_t i;
    for (i = 0; i < NDR; i++) if (set.dr[i] < DR_MIN[i] || set.dr[i] > DR_MAX[i]) set.dr[i] = DR_DEF[i];
}

static void drone_ctl(void)                      /* audio, a block: the fade, the glide, the tones, the filter */
{
    const uint8_t *p = set.dr;
    uint32_t t, j, sw = p[DR_SWELL];
    int32_t tgt = dr_on ? 32767 : 0, step, cut, lf, d;
    step = (int32_t)(32767u * BLK / (1100u + sw * sw * 33u));   /* 25 ms .. 12 s */
    if (step < 1) step = 1;
    if (dr_amp < tgt) { dr_amp += step; if (dr_amp > tgt) dr_amp = tgt; }
    else if (dr_amp > tgt) { dr_amp -= step; if (dr_amp < 0) dr_amp = 0; }
    if (!dr_live()) return;
    if (dr_amp == 0 && dr_on) dr_rq8 = (int32_t)p[DR_NOTE] << 8;   /* (from silence: at the note at once) */
    dr_rq8 += (((int32_t)p[DR_NOTE] << 8) - dr_rq8) >> 4;          /* (else a short glide) */
    dr_n = 1;
    for (j = 0; j < 3u; j++) if (DRCH[p[DR_CHORD] % DR_NCH][j] >= 0) dr_n++;
    for (t = 0; t < dr_n; t++) {
        int32_t iv = t ? DRCH[p[DR_CHORD] % DR_NCH][t - 1u] : 0;
        uint32_t inc = inc_pitch(dr_rq8 + (iv << 8)), dd = ((inc >> 10) * (uint32_t)p[DR_DETUNE]) >> 4;
        dd = dd * (t + 2u) >> 1;                 /* (each tone a little further apart: no beating in step) */
        dr_inc[2u * t] = inc + dd; dr_inc[2u * t + 1u] = inc - dd;
    }
    dr_lph += 400000u + (uint32_t)p[DR_MOVE] * 9000u;   /* the sweep: ~0.13 .. 0.5 Hz */
    lf = (int32_t)(dr_lph >> 16) - 32768; lf = lf < 0 ? -lf : lf; lf = lf * 2 - 32768;   /* (a triangle) */
    cut = 30 * 256 + (int32_t)p[DR_FILTER] * 192 + ((lf >> 7) * (int32_t)p[DR_MOVE] >> 3);   /* note Q8 */
    if (cut < 0) cut = 0;
    if (cut > 127 * 256) cut = 127 * 256;
    dr_g = (int32_t)FCOEF[cut >> 8] + ((((int32_t)FCOEF[(cut >> 8) + 1] - (int32_t)FCOEF[cut >> 8]) * (cut & 255)) >> 8);
    dr_g = dr_g * 3 >> 1;                        /* (the table is for 2x: a one-pole here) */
    if (dr_g > 30000) dr_g = 30000;
    if (p[DR_WAVE] < 43u) { dr_w0 = 0; dr_wm = (uint32_t)p[DR_WAVE] * 32767u / 42u; }
    else if (p[DR_WAVE] < 86u) { dr_w0 = 1; dr_wm = (uint32_t)(p[DR_WAVE] - 43u) * 32767u / 42u; }
    else { dr_w0 = 2; dr_wm = (uint32_t)(p[DR_WAVE] - 86u) * 32767u / 41u; }
    d = (int32_t)(((uint32_t)dr_amp * p[DR_LEVEL]) >> 7);         /* Q15 */
    dr_gq = (d * 22000 / (int32_t)(dr_n + 1u)) >> 15;   /* (a tone's peak: ~22000 / (tones + 1)) */
    dr_dg = (int32_t)p[DR_DRIVE];
    dr_cm = (int32_t)p[DR_CHO] * 220; dr_dm = (int32_t)p[DR_DLY] * 220; dr_rm = (int32_t)p[DR_REV] * 200;
}

static inline int32_t dr_wave(uint32_t ph)       /* sine -> triangle -> saw -> pulse */
{
    int32_t s = (int32_t)(ph >> 16) - 32768, t = s < 0 ? -s : s, a, b;
    t = t * 2 - 32767;                           /* triangle */
    if (dr_w0 == 0u) { a = sine(ph); b = t; }
    else if (dr_w0 == 1u) { a = t; b = s; }
    else { a = s; b = ph < 0x80000000u ? 26000 : -26000; }
    return a + (((b - a) * (int32_t)dr_wm) >> 15);
}
static inline void drone_tick(int32_t *l, int32_t *r)   /* audio, a sample: the drone, dry */
{
    uint32_t i;
    int32_t a = 0, b = 0, xl, xr;
    for (i = 0; i < 2u * dr_n; i += 2u) {
        dr_ph[i] += dr_inc[i]; dr_ph[i + 1u] += dr_inc[i + 1u];
        a += dr_wave(dr_ph[i]); b += dr_wave(dr_ph[i + 1u]);
    }
    xl = a - (a >> 2) + (b >> 2); xr = b - (b >> 2) + (a >> 2);   /* (one leaning left, one right) */
    dr_f[0] += ((xl - dr_f[0]) * dr_g) >> 15; dr_f[1] += ((dr_f[0] - dr_f[1]) * dr_g) >> 15;
    dr_f[2] += ((xr - dr_f[2]) * dr_g) >> 15; dr_f[3] += ((dr_f[2] - dr_f[3]) * dr_g) >> 15;
    xl = (dr_f[1] * dr_gq) >> 15; xr = (dr_f[3] * dr_gq) >> 15;   /* (the pair: up to 65534 a tone) */
    if (dr_dg) {                                 /* DRIVE: up to x9, rounded off */
        xl = soft_clip((xl * (16 + dr_dg)) >> 4, 9000); xr = soft_clip((xr * (16 + dr_dg)) >> 4, 9000);
    }
    *l = xl; *r = xr;
}

#else /* OB_DRONE_UI: the page */

static uint8_t dr_latch;                         /* the apps' DRONE tab: the page held open */
static uint32_t dr_t_down, dr_used;              /* main: CHORD went down at; a knob, fader or key used meanwhile */
static int dr_page(void)                         /* the drone's page is up (its knobs are the drone's) */
{
    if (dr_latch) return 1;
    return (fm1_in.buttons >> BTN_ENV & 1u) && (dr_used || fm1_ms - dr_t_down > 250u);
}
static const char *const NNAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const DRKN[NDR] = {"NOTE", "CHORD", "WAVE", "DETUNE", "FILTER", "MOVE", "SWELL", "LEVEL",
                                      "CHORUS", "DELAY", "REVERB", "DRIVE"};
static const char *dr_knob_info(uint32_t i, char *val, uint32_t *v, uint32_t *max)   /* K1..K8, faders 8..11 */
{
    uint32_t x = set.dr[i % NDR];
    char *q;
    i %= NDR;
    *v = x - DR_MIN[i]; *max = DR_MAX[i] - DR_MIN[i];
    if (i == DR_NOTE) { q = cat(val, NNAME[x % 12u]); catn(q, (int32_t)(x / 12u) - 1); }
    else if (i == DR_CHORD) cat(val, DRCHN[x % DR_NCH]);
    else if (i == DR_WAVE) cat(val, x < 22u ? "SINE" : x < 64u ? "TRIANGLE" : x < 107u ? "SAW" : "PULSE");
    else if (i == DR_SWELL) {                    /* the fade's time, as above */
        uint32_t ms = (1100u + x * x * 33u) * 1000u / 44100u;
        q = catn(val, (int32_t)(ms / 1000u));
        q = cat(q, ".");
        cat(catn(q, (int32_t)(ms % 1000u / 100u)), "s");
    }
    else catn(val, (int32_t)x);
    return DRKN[i];
}
static void dr_turn(uint32_t i, int32_t e)       /* a knob (0..7) or, 8..11, a fader's value (e: 0..127) */
{
    int32_t v;
    if (i >= 8u) { v = (int32_t)e; set.dr[i] = (uint8_t)v; return; }
    v = (int32_t)set.dr[i] + (i == DR_NOTE || i == DR_CHORD ? e : step_of(e));
    set.dr[i] = (uint8_t)(v < DR_MIN[i] ? DR_MIN[i] : v > DR_MAX[i] ? DR_MAX[i] : v);
}
static void dr_say(uint32_t i)
{
    char m[40], val[24], *q;
    uint32_t v, mx;
    const char *n = dr_knob_info(i, val, &v, &mx);
    q = cat(cat(m, "DRONE "), n);
    cat(cat(q, " "), val);
    say(m, 1200u, RGB(120, 200, 190));
}
static void dr_toggle(void)
{
    dr_on ^= 1u;
    say(dr_on ? "DRONE ON" : "DRONE OFF", 800u, RGB(120, 200, 190));
}

static void draw_drone(void)                     /* the tones as rings breathing with the sweep; the knobs below */
{
    static const uint16_t COL = RGB(120, 200, 190);
    uint32_t t, k, n = 1, mx;
    int32_t lf = (int32_t)(dr_lph >> 16) - 32768, amp = dr_amp;
    char s[40], val[24], *q;
    cv_begin(240, 240, C_BG);
    lf = lf < 0 ? -lf : lf;
    for (k = 0; k < 3u; k++) if (DRCH[set.dr[DR_CHORD] % DR_NCH][k] >= 0) n++;
    for (t = 0; t < n; t++) {                    /* a ring a tone: the higher, the smaller; the sweep moves them */
        int32_t iv = t ? DRCH[set.dr[DR_CHORD] % DR_NCH][t - 1u] : 0;
        int32_t r = 58 - iv * 2 + (amp > 0 ? (int32_t)(((lf >> 11) * (int32_t)set.dr[DR_MOVE]) >> 9) : 0);
        int32_t a;
        uint16_t c = amp > 0 ? (t ? RGB(90, 160, 200) : COL) : C_TRACK;
        for (a = 0; a < 40; a++) {
            uint32_t p0 = (uint32_t)a * 107374182u, p1 = p0 + 107374182u;
            cv_line(120 + ((sine(p0) * r) >> 15), 98 + ((sine(p0 + 0x40000000u) * r) >> 15),
                    120 + ((sine(p1) * r) >> 15), 98 + ((sine(p1 + 0x40000000u) * r) >> 15), c);
        }
    }
    dr_knob_info(DR_NOTE, val, &t, &mx);
    cv_text(120 - text_w(&FONT_L, val) / 2, 82, &FONT_L, val, amp > 0 ? C_INK : C_DIMT);
    cv_text(6, 0, &FONT_L, "DRONE", COL);
    cv_text(204 - text_w(&FONT_S, dr_on ? "ON" : "OFF"), 8, &FONT_S, dr_on ? "ON" : "OFF", dr_on ? COL : C_DIMT);
    draw_batt(210, 10);
    q = cat(s, DRCHN[set.dr[DR_CHORD] % DR_NCH]); q = cat(q, "  ");
    dr_knob_info(DR_WAVE, val, &t, &mx); cat(q, val);
    cv_text(6, 166, &FONT_S, s, C_INK);
    {                                            /* the rest, short: two to a row; the sends last */
        static const uint8_t WH[5] = {DR_FILTER, DR_MOVE, DR_DETUNE, DR_LEVEL, DR_SWELL};
        static const char *const SN[5] = {"FLT ", "MOVE ", "DET ", "LVL ", "SWL "};
        for (k = 0; k < 5u; k++) {
            dr_knob_info(WH[k], val, &t, &mx);
            cat(cat(s, SN[k]), val);
            cv_text(k & 1u ? 124 : 6, 184 + (int32_t)(k >> 1) * 18, &FONT_S, s, WH[k] == DR_LEVEL ? COL : C_DIMT);
        }
    }
    q = cat(s, "FX ");
    q = catn(q, set.dr[DR_CHO]); q = cat(q, "/"); q = catn(q, set.dr[DR_DLY]); q = cat(q, "/"); catn(q, set.dr[DR_REV]);
    cv_text(124, 220, &FONT_S, s, set.dr[DR_CHO] | set.dr[DR_DLY] | set.dr[DR_REV] ? COL : C_DIMT);
    draw_msg();
    cv_blit(0, 0);
}

#endif
