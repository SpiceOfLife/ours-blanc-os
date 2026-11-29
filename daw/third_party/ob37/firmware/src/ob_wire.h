/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37: wireframe pictures of the sound, turning slowly on the HOME page. Each instrument (and the analog
 * synth) is a small 3D model built from a few shapes (boxes, rings, lathed outlines, extruded outlines, lines) into
 * a vertex and an edge list, then rotated, projected and drawn with lines. Units: about -110..110. */
#pragma once

#define WV_MAX 900u
#define WE_MAX 1700u
static int16_t wv[WV_MAX][3];
static uint16_t we[WE_MAX][2];
static uint32_t wnv, wne;

static uint32_t wpt(int32_t x, int32_t y, int32_t z)
{
    if (wnv >= WV_MAX) return WV_MAX - 1u;
    wv[wnv][0] = (int16_t)x; wv[wnv][1] = (int16_t)y; wv[wnv][2] = (int16_t)z;
    return wnv++;
}
static void wln(uint32_t a, uint32_t b)
{
    if (wne >= WE_MAX) return;
    we[wne][0] = (uint16_t)a; we[wne][1] = (uint16_t)b; wne++;
}
static void wseg(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1)
{
    uint32_t a = wpt(x0, y0, z0);
    wln(a, wpt(x1, y1, z1));
}
static void wbox(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1)
{
    uint32_t b = wnv, i;
    for (i = 0; i < 8u; i++) wpt(i & 1u ? x1 : x0, i & 2u ? y1 : y0, i & 4u ? z1 : z0);
    for (i = 0; i < 8u; i++) {
        if (!(i & 1u)) wln(b + i, b + i + 1u);
        if (!(i & 2u)) wln(b + i, b + i + 2u);
        if (!(i & 4u)) wln(b + i, b + i + 4u);
    }
}
/* a ring of n points, radius rx / ry, in the plane across axis ax (0: x, 1: y, 2: z) */
static uint32_t wring(int32_t cx, int32_t cy, int32_t cz, int32_t rx, int32_t ry, uint32_t ax, uint32_t n)
{
    uint32_t b = wnv, i;
    for (i = 0; i < n; i++) {
        uint32_t ph = (0xFFFFFFFFu / n) * i;
        int32_t s = (sine(ph) * rx) >> 15, c = (sine(ph + 0x40000000u) * ry) >> 15;
        if (ax == 0u) wpt(cx, cy + c, cz + s);
        else if (ax == 1u) wpt(cx + s, cy, cz + c);
        else wpt(cx + s, cy + c, cz);
    }
    for (i = 0; i < n; i++) wln(b + i, b + (i + 1u) % n);
    return b;
}
/* a lathe: profile (position along the axis, radius) pairs turned around axis ax through (cx, cy, cz) */
static void wlathe(int32_t cx, int32_t cy, int32_t cz, uint32_t ax, const int16_t (*pr)[2], uint32_t np, uint32_t n)
{
    uint32_t k, i, prev = 0;
    for (k = 0; k < np; k++) {
        int32_t at = pr[k][0], r = pr[k][1];
        uint32_t b = wring(ax == 0u ? cx + at : cx, ax == 1u ? cy + at : cy, ax == 2u ? cz + at : cz, r, r, ax, n);
        if (k) for (i = 0; i < n; i++) wln(prev + i, b + i);
        prev = b;
    }
}
/* an outline in x / y (mirrored about x = 0 when sym), as two faces at z0 and z1 joined every step */
static void wextrude(const int16_t (*pt)[2], uint32_t np, int sym, int32_t sx, int32_t sy, int32_t z0, int32_t z1,
                     uint32_t step)
{
    uint32_t n = sym ? 2u * np - 2u : np, i, b = wnv;
    for (i = 0; i < n; i++) {                   /* the outline, closed */
        int32_t x, y;
        if (i < np) { x = pt[i][0]; y = pt[i][1]; }
        else { x = -pt[2u * np - 2u - i][0]; y = pt[2u * np - 2u - i][1]; }
        wpt(x * sx >> 8, y * sy >> 8, z0);
        wpt(x * sx >> 8, y * sy >> 8, z1);
    }
    for (i = 0; i < n; i++) {
        uint32_t a = b + 2u * i, c = b + 2u * ((i + 1u) % n);
        wln(a, c); wln(a + 1u, c + 1u);
        if (i % step == 0u) wln(a, a + 1u);
    }
}

/* the outlines */
static const int16_t VIOLIN_OL[][2] = {{0, 58}, {12, 57}, {22, 52}, {27, 42}, {26, 30}, {20, 18}, {16, 8}, {17, -2},
                                        {24, -12}, {31, -24}, {33, -38}, {29, -50}, {20, -58}, {8, -62}, {0, -63}};
static const int16_t GUITAR_OL[][2] = {{0, 52}, {16, 50}, {26, 42}, {28, 30}, {24, 18}, {20, 10}, {24, 0}, {34, -12},
                                        {38, -28}, {34, -44}, {22, -55}, {0, -58}};
static const int16_t GRAND_OL[][2] = {{-60, -45}, {60, -45}, {60, -10}, {48, 18}, {28, 42}, {8, 72}, {-12, 100},
                                       {-40, 110}, {-60, 104}};
static const int16_t BELL_PR[][2] = {{62, 3}, {56, 16}, {44, 22}, {26, 25}, {8, 30}, {-12, 38}, {-28, 50}, {-38, 58},
                                      {-42, 60}};
static const int16_t PAN_PR[][2] = {{-22, 4}, {-20, 24}, {-14, 44}, {-6, 60}, {0, 70}, {-40, 70}};
static const int16_t FLUTE_PR[][2] = {{-120, 6}, {-60, 6}, {0, 6}, {60, 6}, {115, 5}};
static const int16_t CLAR_PR[][2] = {{-122, 3}, {-112, 6}, {-60, 7}, {0, 7}, {50, 8}, {72, 12}, {86, 20}, {94, 27}};
static const int16_t TRUMPET_BELL[][2] = {{30, 6}, {55, 8}, {72, 13}, {84, 22}, {90, 30}};

static void wire_strings(int32_t n, int32_t x0, int32_t x1, int32_t ylo, int32_t yhi, int32_t z)
{
    int32_t i;
    for (i = 0; i < n; i++) {
        int32_t x = n > 1 ? x0 + (x1 - x0) * i / (n - 1) : x0;
        wseg(x, ylo, z, x, yhi, z);
    }
}
static void wire_bowed(int32_t s)            /* violin (s = 256) or cello (bigger, with its spike) */
{
    wextrude(VIOLIN_OL, sizeof VIOLIN_OL / sizeof VIOLIN_OL[0], 1, s, s, -8 * s >> 8, 8 * s >> 8, 3);
    wbox(-5 * s >> 8, 58 * s >> 8, 6 * s >> 8, 5 * s >> 8, 112 * s >> 8, 12 * s >> 8);   /* neck */
    wring(0, 120 * s >> 8, 9 * s >> 8, 7 * s >> 8, 7 * s >> 8, 0, 8);                   /* scroll */
    wire_strings(4, -4 * s >> 8, 4 * s >> 8, -40 * s >> 8, 112 * s >> 8, 14 * s >> 8);
    wseg(-12 * s >> 8, -16 * s >> 8, 14 * s >> 8, 12 * s >> 8, -16 * s >> 8, 14 * s >> 8);   /* bridge */
    wseg(-14 * s >> 8, 2 * s >> 8, 9 * s >> 8, -11 * s >> 8, -24 * s >> 8, 9 * s >> 8);     /* f-holes */
    wseg(14 * s >> 8, 2 * s >> 8, 9 * s >> 8, 11 * s >> 8, -24 * s >> 8, 9 * s >> 8);
    if (s > 256) wseg(0, -63 * s >> 8, 0, 0, -100 * s >> 8, 0);                          /* the spike */
    wseg(-70, 20, 30, 80, -40, 30); wseg(-70, 24, 30, 80, -36, 30);                        /* the bow */
}
static void wire_mallets(int vib)            /* marimba / vibraphone: graduated bars over their tubes */
{
    int32_t i;
    for (i = 0; i < 10; i++) {
        int32_t x = -90 + i * 20, len = 54 - i * 3, tube = 70 - i * 5;
        wbox(x - 6, 20, -len / 2, x + 6, 26, len / 2);
        wseg(x, 16, 0, x, 16 - tube, 0);
        wring(x, 16 - tube, 0, 5, 5, 1, 6);
        if (vib) wring(x, 16, 0, 5, 5, 1, 6);
    }
    wseg(-100, 18, -30, 100, 18, -30); wseg(-100, 18, 30, 100, 18, 30);   /* rails */
    if (vib) wseg(-100, 16, 0, 100, 16, 0);                                /* the fans' rod */
    wseg(-100, 18, -30, -100, -80, -30); wseg(100, 18, -30, 100, -80, -30);
    wseg(-100, 18, 30, -100, -80, 30); wseg(100, 18, 30, 100, -80, 30);
}

/* 1.0: an FM algorithm: the four operators as boxes, the carriers at the bottom over the output bar, each
 * modulator above what it modulates, the lines between them, operator 4's feedback as a loop beside it. The
 * boxes' edges are kept apart (wfm_e) so each can glow with its own envelope */
static uint32_t wfm_e[5];                      /* edges: [0, wfm_e[0]) the lines; box k: [wfm_e[k], wfm_e[k + 1]) */
static void wire_fm(uint32_t algo)
{
    int32_t lvl[4], x[4], y[4], cnt[4] = {0, 0, 0, 0}, idx[4], k, j;
    uint32_t car = FMCAR[algo % NALGO], b0 = wnv;
    for (k = 0; k < 4; k++) {                  /* how far from the output: a carrier 0, its modulator 1, ... */
        lvl[k] = 0;
        for (j = 0; j < k; j++)
            if (FMMOD[algo % NALGO][j] >> k & 1u && lvl[j] + 1 > lvl[k]) lvl[k] = lvl[j] + 1;
        idx[k] = cnt[lvl[k]]++;
    }
    {
        int32_t ml = 0, yb;
        for (k = 0; k < 4; k++) if (lvl[k] > ml) ml = lvl[k];
        yb = -28 - ml * 23;                    /* (the picture centred: its reach decides its size) */
        for (k = 0; k < 4; k++) {
            x[k] = (idx[k] * 2 - (cnt[lvl[k]] - 1)) * 30;
            y[k] = yb + 40 + lvl[k] * 46;
        }
        b0 = (uint32_t)(yb + 1000);
    }
    wseg(-54, (int32_t)b0 - 1000, 0, 54, (int32_t)b0 - 1000, 0);   /* the output */
    for (k = 0; k < 4; k++) {
        if (car >> k & 1u) wseg(x[k], y[k] - 16, 0, x[k], (int32_t)b0 - 1000, 0);
        for (j = 0; j < 4; j++)
            if (FMMOD[algo % NALGO][j] >> k & 1u) wseg(x[k], y[k] - 16, 0, x[j], y[j] + 16, 0);
    }
    {                                          /* operator 4's feedback */
        uint32_t r = wring(x[3] + 30, y[3], 0, 11, 11, 2, 12);
        (void)r;
    }
    wfm_e[0] = wne;
    for (k = 0; k < 4; k++) {
        wbox(x[k] - 16, y[k] - 16, -16, x[k] + 16, y[k] + 16, 16);
        wfm_e[k + 1] = wne;
    }
}
static void wire_build(uint32_t what)        /* 0: the analog synth; 1 + instrument; 100 + an FM algorithm */
{
    if (what >= 100u) { wire_fm(what - 100u); return; }
    {
    uint32_t i;
    switch (what) {
    case 0:                                     /* the analog synth: keys, a panel of knobs, a wave above it */
        wbox(-100, -14, -6, 100, 0, 34);
        for (i = 1; i < 15u; i++) wseg(-100 + (int32_t)i * 200 / 15, 0, 6, -100 + (int32_t)i * 200 / 15, 0, 34);
        for (i = 0; i < 10u; i++)
            if (i % 7u != 2u && i % 7u != 6u) wbox(-93 + (int32_t)i * 20, 0, 6, -86 + (int32_t)i * 20, 6, 22);
        wbox(-100, -14, -36, 100, 22, -6);
        for (i = 0; i < 5u; i++) { wring(-64 + (int32_t)i * 32, 22, -21, 9, 9, 1, 10); wseg(-64 + (int32_t)i * 32, 22, -21, -64 + (int32_t)i * 32 + 6, 22, -27); }
        for (i = 0; i < 3u; i++) {             /* a saw wave floating above */
            int32_t x0 = -66 + (int32_t)i * 44;
            wseg(x0, 50, -21, x0 + 44, 80, -21);
            wseg(x0 + 44, 80, -21, x0 + 44, 50, -21);
        }
        break;
    case 1 + I_GUITAR: case 1 + I_BASS: {
        int bass = what == 1u + I_BASS;
        int32_t s = bass ? 230 : 256, top = bass ? 150 : 128;
        wextrude(GUITAR_OL, sizeof GUITAR_OL / sizeof GUITAR_OL[0], 1, s + 40, s, -10, 10, 2);
        wring(0, 18, 10, 10, 10, 2, 12);       /* sound hole */
        wbox(-6, 46, 6, 6, top, 12);
        wbox(-9, top, 4, 9, top + 22, 10);
        wire_strings(bass ? 4 : 6, -4, 4, -30, top + 18, 14);
        wbox(-16, -34, 10, 16, -28, 14);       /* bridge */
        break;
    }
    case 1 + I_HARP: {
        uint32_t k, prev = 0;
        wseg(-50, -100, 0, -50, 92, 0); wseg(-46, -100, 0, -46, 92, 0);   /* the column */
        for (k = 0; k <= 10u; k++) {            /* the neck, curving */
            int32_t x = -50 + (int32_t)k * 10, y = 92 + (int32_t)(((k * (10u - k)) * 3u) / 2u) - (int32_t)k * 4;
            uint32_t p = wpt(x, y, 0);
            if (k) wln(prev, p);
            prev = p;
        }
        wseg(-50, -100, -8, 50, 52, -8); wseg(-50, -100, 8, 50, 52, 8);   /* the sound box */
        wseg(-50, -100, -8, -50, -100, 8); wseg(50, 52, -8, 50, 52, 8);
        for (k = 1; k < 10u; k++) {
            int32_t x = -50 + (int32_t)k * 10, ytop = 92 + (int32_t)(((k * (10u - k)) * 3u) / 2u) - (int32_t)k * 4;
            int32_t ybot = -100 + (x + 50) * 152 / 100;
            wseg(x, ybot, 0, x, ytop, 0);
        }
        break;
    }
    case 1 + I_KOTO: {
        int32_t k;
        wbox(-115, -10, -24, 115, 4, 24);
        for (k = 0; k < 13; k++) {
            int32_t z = -20 + k * 40 / 12, xb = -60 + ((k * 37) % 90);
            wseg(-105, 8, z, 105, 8, z);
            wseg(xb - 4, 4, z, xb, 12, z); wseg(xb, 12, z, xb + 4, 4, z);   /* the bridges */
        }
        break;
    }
    case 1 + I_EPIANO: {
        wbox(-100, -10, -30, 100, 16, 30);
        for (i = 1; i < 15u; i++) wseg(-100 + (int32_t)i * 200 / 15, 16, 10, -100 + (int32_t)i * 200 / 15, 16, 30);
        for (i = 0; i < 16u; i++) wseg(-90 + (int32_t)i * 12, 16, -24, -90 + (int32_t)i * 12, 30, -24 + (int32_t)(i % 3u) * 4);   /* tines */
        wseg(-100, 16, -30, -100, 40, -30); wseg(100, 16, -30, 100, 40, -30); wseg(-100, 40, -30, 100, 40, -30);
        wseg(-90, -10, -22, -90, -80, -22); wseg(90, -10, -22, 90, -80, -22);
        wseg(-90, -10, 22, -90, -80, 22); wseg(90, -10, 22, 90, -80, 22);
        break;
    }
    case 1 + I_PIANO: {                         /* a grand, seen with its lid up */
        uint32_t k, n = sizeof GRAND_OL / sizeof GRAND_OL[0], b = wnv;
        for (k = 0; k < n; k++) { wpt(GRAND_OL[k][0], 0, GRAND_OL[k][1]); wpt(GRAND_OL[k][0], 14, GRAND_OL[k][1]); }
        for (k = 0; k < n; k++) {
            wln(b + 2u * k, b + 2u * ((k + 1u) % n)); wln(b + 2u * k + 1u, b + 2u * ((k + 1u) % n) + 1u);
            wln(b + 2u * k, b + 2u * k + 1u);
        }
        b = wnv;
        for (k = 0; k < n; k++) wpt(GRAND_OL[k][0], 14 + (GRAND_OL[k][0] + 60) * 7 / 10, GRAND_OL[k][1]);
        for (k = 0; k < n; k++) wln(b + k, b + (k + 1u) % n);
        wseg(40, 14, 10, 40, 14 + 70, 10);     /* the prop */
        wbox(-60, 6, -62, 60, 14, -45);        /* the keys */
        for (k = 1; k < 12u; k++) wseg(-60 + (int32_t)k * 10, 14, -62, -60 + (int32_t)k * 10, 14, -45);
        wseg(-50, 0, -40, -50, -70, -40); wseg(50, 0, -40, 50, -70, -40); wseg(-30, 0, 90, -30, -70, 90);
        break;
    }
    case 1 + I_MARIMBA: wire_mallets(0); break;
    case 1 + I_VIBES: wire_mallets(1); break;
    case 1 + I_BELL:
        wlathe(0, 0, 0, 1, BELL_PR, sizeof BELL_PR / sizeof BELL_PR[0], 14);
        wring(0, 72, 0, 9, 9, 2, 10);          /* the crown */
        wseg(0, 62, 0, 0, -30, 0); wring(0, -36, 0, 6, 6, 2, 8);   /* the clapper */
        break;
    case 1 + I_STEELPAN:
        wlathe(0, 0, 0, 1, PAN_PR, sizeof PAN_PR / sizeof PAN_PR[0], 18);
        for (i = 0; i < 8u; i++) {             /* the note areas */
            uint32_t ph = (0xFFFFFFFFu / 8u) * i;
            wring((sine(ph) * 48) >> 15, -6, (sine(ph + 0x40000000u) * 48) >> 15, 9, 9, 1, 8);
        }
        wring(0, -18, 0, 12, 12, 1, 8);
        break;
    case 1 + I_FLUTE:
        wlathe(0, 0, 0, 0, FLUTE_PR, sizeof FLUTE_PR / sizeof FLUTE_PR[0], 8);
        wring(-95, 6, 0, 3, 3, 1, 6);          /* the embouchure */
        for (i = 0; i < 7u; i++) wring(-20 + (int32_t)i * 18, 7, 0, 4, 4, 1, 6);
        wseg(-10, 9, 0, 110, 9, 0);            /* the key rod */
        break;
    case 1 + I_CLARINET:
        wlathe(0, 0, 0, 0, CLAR_PR, sizeof CLAR_PR / sizeof CLAR_PR[0], 8);
        for (i = 0; i < 7u; i++) wring(-70 + (int32_t)i * 18, 8, 0, 3, 3, 1, 6);
        wseg(-60, 10, 0, 50, 10, 0);
        break;
    case 1 + I_BRASS: {                         /* a trumpet: the wrap, three valves, the bell */
        wseg(-110, 0, 0, -30, 0, 0);
        wseg(-30, 0, 0, -30, 0, -26); wseg(-30, 0, -26, 40, 0, -26); wseg(40, 0, -26, 40, 0, 0); wseg(40, 0, 0, 30, 0, 0);
        wseg(-30, -14, 0, 40, -14, 0); wseg(-30, -14, 0, -30, 0, 0);
        for (i = 0; i < 3u; i++) {
            int32_t x = -8 + (int32_t)i * 16;
            wring(x, 22, 0, 5, 5, 1, 8); wring(x, -18, 0, 5, 5, 1, 8);
            wseg(x - 5, 22, 0, x - 5, -18, 0); wseg(x + 5, 22, 0, x + 5, -18, 0);
            wseg(x, 22, 0, x, 32, 0); wring(x, 32, 0, 4, 4, 1, 6);
        }
        wlathe(0, 0, 0, 0, TRUMPET_BELL, sizeof TRUMPET_BELL / sizeof TRUMPET_BELL[0], 12);
        wring(-110, 0, 0, 4, 4, 0, 6);         /* the mouthpiece */
        break;
    }
    case 1 + I_VIOLIN: wire_bowed(256); break;
    case 1 + I_CELLO: wire_bowed(340); break;
    case 1 + I_ACCORDION: {                     /* 1.7: the treble side and its keys, the bellows' folds, the bass side */
        int32_t x0 = -40, x1 = 44;
        wbox(-100, -62, -22, -44, 62, 22);
        for (i = 0; i < 11u; i++) wseg(-100, -54 + (int32_t)i * 11, 22, -112, -54 + (int32_t)i * 11, 22);   /* the keys */
        wseg(-112, -58, 22, -112, 62, 22);
        for (i = 0; i <= 8u; i++) {             /* the folds: rings in and out */
            int32_t x = x0 + (x1 - x0) * (int32_t)i / 8, r = i & 1u ? 50 : 60, d = i & 1u ? 16 : 22;
            uint32_t b = wnv;
            wpt(x, -r, -d); wpt(x, r, -d); wpt(x, r, d); wpt(x, -r, d);
            wln(b, b + 1u); wln(b + 1u, b + 2u); wln(b + 2u, b + 3u); wln(b + 3u, b);
            if (i) { wln(b, b - 4u); wln(b + 1u, b - 3u); wln(b + 2u, b - 2u); wln(b + 3u, b - 1u); }
        }
        wbox(48, -58, -22, 92, 58, 22);
        for (i = 0; i < 12u; i++) wring(92, -40 + (int32_t)(i / 3u) * 26, -12 + (int32_t)(i % 3u) * 12, 4, 4, 0, 6);   /* the bass buttons */
        break;
    }
    case 1 + I_VOICE: {                         /* 2.1: a head: rings for its outline, a mouth, the throat */
        for (i = 0; i < 5u; i++) {
            int32_t y = -70 + (int32_t)i * 32, r = i == 0u ? 34 : i == 4u ? 30 : 50;
            wring(0, y, 0, r, r, 1, 10);
        }
        wring(0, 46, 50, 18, 6, 2, 10);         /* the mouth */
        wring(0, 90, 0, 22, 22, 1, 8);          /* the throat */
        wseg(0, 62, 0, 0, 90, 0);
        break;
    }
    }
    }
}

/* the wireframe of a group, turned by ang about y (and tilted toward the viewer), centred at (cx, cy) */
static void wire_draw(uint32_t v0, uint32_t v1, uint32_t e0, uint32_t e1, int32_t cx, int32_t cy, int32_t scale,
                      uint32_t ang, uint16_t col)
{
    static int16_t sx[WV_MAX], sy[WV_MAX];
    int32_t sa = sine(ang), ca = sine(ang + 0x40000000u), st = 9000, ct = 31500;   /* tilt about 16 degrees */
    uint32_t i;
    for (i = v0; i < v1; i++) {
        int32_t x = wv[i][0], y = wv[i][1], z = wv[i][2];
        int32_t x1 = (x * ca + z * sa) >> 15, z1 = (z * ca - x * sa) >> 15;
        int32_t y2 = (y * ct - z1 * st) >> 15, z2 = (y * st + z1 * ct) >> 15;
        int32_t d = 420 + z2;                   /* perspective */
        if (d < 120) d = 120;
        sx[i] = (int16_t)(cx + x1 * scale / d);
        sy[i] = (int16_t)(cy - y2 * scale / d);
    }
    for (i = e0; i < e1; i++) cv_line(sx[we[i][0]], sy[we[i][0]], sx[we[i][1]], sy[we[i][1]], col);
}
