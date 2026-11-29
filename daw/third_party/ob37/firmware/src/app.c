/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37: firmware for the M-Vave SMK-37 Pro by ours-blanc (Yusuke Omura), built on SMK BASE (fc79), Dinghy
 * (zvenson), Felucca (Leo Kuroshita / Hugelton Instruments), SLOOP (isod89) and genkigenki's SMK-37 layer.
 *
 * Two things in one keyboard, switched with GLOBE (0.6: K1..K7 are the page's knobs, K8 the volume, everywhere):
 *
 *   SYNTH   a 16-voice analog-style subtractive synth or (VOICE: ENGINE) a 15-instrument physical-modeling engine
 *           or (1.0) a 4-operator FM engine (ob_fm.h: 12 algorithms, a library of 11 voices; BANK A the voice, B / C the
 *           operators' ratios, levels and decays).
 *           KNOB BANK (or LEFT / RIGHT) steps through the pages:
 *           1.2: the analog engine after the Minimoog: three oscillators (OSC3 on the keys or LO, a modulator), a
 *           mixer, the Moog transistor ladder (24 dB, EMPHASIS to self-oscillation; LP12 / BP12 / HP12 still there),
 *           the contour, the modulation mix (LFO -> OSC3 -> NOISE into the filter and the pitch). Its pages:
 *             OSC     K1 OSC1 WAVE K2 OSC2 WAVE K3 OSC2 TUNE K4 DETUNE K5 OSC3 WAVE K6 OSC3 TUNE K7 OSC3 MODE (KEY / LO)
 *             MIXER   K1 OSC1 K2 OSC2 K3 OSC3 K4 SUB K5 NOISE K6 PW K7 OVERLOAD
 *             FILTER  K1 CUTOFF K2 EMPHASIS K3 CONTOUR K4 F.ATTACK K5 F.DECAY K6 F.SUSTAIN K7 KEY TRACK
 *             MOD     K1 FILTER (LADDER LP12 BP12 HP12) K2 LFO RATE K3 MOD MIX K4 MOD>FILTER K5 MOD>PITCH K6 UNISON
 *                     K7 UNI DETUNE
 *             VOICE   K1 ENGINE K2 POLY/MONO/LEGATO K3 GLIDE K4 PRIORITY K5 COMBI K6 PART B K7 B LEVEL / SPLIT AT
 *             DRV/WAH K1 DRIVE (OVERDRIVE DISTORT FUZZ BITCRUSH) K2 GAIN K3 TONE K4 WAH (AUTO TOUCH PEDAL) K5 RATE / SENS
 *                     K6 WAH RESO K7 WAH RANGE
 *             MOD/DLY K1 PHASER K2 PH.RATE K3 CHORUS K4 CH.RATE K5 DLY TIME (1/16 .. 1/4 on the BPM, or 50 .. 740 ms)
 *                     K6 DLY FDBK K7 DLY MIX
 *             REVERB  K1 TYPE (ROOM HALL PLATE SPRING SHIMMER (1.5: the tail an octave up, fed back)) K2 SIZE K3 TONE K4 PRE-DLY K5 MIX
 *             faders  the amp envelope ATTACK DECAY SUSTAIN RELEASE, drawn while a fader moves
 *             pads    16 presets (bottom row 1-8, top row 9-16); the effects are part of a preset; FX: on / off
 *             mod wheel vibrato (the wah pedal when WAH is PEDAL), pitch wheel +-2 semitones, OCTAVE-/+ the octave
 *   METRO   Polygon Metronome: up to 4 tuplet layers at once. An N-tuplet is an N-gon in its own colour, pitched at
 *           base x N (3:2 a fifth, 5:4 a major third), the first beat accented, a click on the reference layer.
 *             K1 BPM  K2..K5 layers 1-4 (N, 0 = off)  K6 base pitch  K7 JI / ET
 *             faders  the layers' levels
 *             pads    top row 1-4: the reference layer, 5-8: tap tempo; bottom row: presets
 *   DRUMS   (1.3) FADER BANK: the pads play 16 analog drums (ob_drum.h; kits 808 / 909 / LO-FI), K1..K7 the kit and
 *           the last pad's TUNE DECAY TONE LEVEL PAN, the drum volume; recorded by the looper, MIDI channel 10.
 *   SAMPLER (1.5) VOICE ENGINE SAMPLE (ob_sampler.h): 16 samples in the flash, sent from tools/sampler.html over SysEx
 *           or resampled (SAVE held + SEQ REC: arm, record from the first sound, again: stop); BANK A SAMPLE MODE START
 *           END TUNE FINE TONE, BANK B REVERSE SLICES WHEELS (DJ: the pitch wheel scratches, the mod wheel past half
 *           plays it backwards; BEND: as the other engines).
 *   SEQ PLAY starts and stops the metronome in either mode, so you can play the synth against it.
 *   PRESETS  the sound you play is an edit buffer: knobs, faders, pages and FX change it, and the header shows
 *            "*" until it is saved. BT (SAVE) then a pad: save it to that pad (16 presets; BT again cancels). A pad
 *            alone: recall that preset (with unsaved changes, the first tap warns, a second tap within 3 s recalls).
 *            FX held + a pad: that preset back to its factory sound. Everything is kept over a power-off.
 *   LOOPER   a note looper (1.4: each note replays with the sound it was played with: both parts, their combination,
 *            the drum kit; up to 8 sounds in one loop, a preset change or a knob after it never touches what is
 *            recorded; 1.6: its effects too: the loop's notes through the DRIVE / WAH / PHASER and the CHORUS / DELAY /
 *            REVERB amounts it was recorded with, the room (times, the reverb's kind and size) one for both; the
 *            wheels move what the keys play; the pitch and mod wheels are recorded into a take and replayed on its
 *            layer's notes, as they were moved). 1.6: the mix comes down smoothly before the effects when many
 *            voices pile up (bus_level: no crackle from the limiter, no clipping inside the effects); a voice's
 *            envelope is ramped sample by sample, a voice taken for a new note fades out first (no clicks). SEQ REC: record the first take; again: close the loop and play;
 *            again: overdub (a new layer) / back to play. SEQ: stop / play. SEQ held + SEQ REC: undo the last
 *            layer. SEQ held 1.5 s: clear. With the metronome running the takes start on the next cycle (bar) and
 *            the loop is a whole number of bars, kept in step with the metronome. Up to 2048 notes.
 *   START    (1.4) "Hello" and the coffee cart (ob_splash.h, tools/gen_splash.py): the word rises in dots, the flowers
 *            in the basket sway, 5 s. OCT- and OCT+ held 1.5 s: shut down: the notes stop, the settings are saved, "Good Bye" and the
 *            closed cart for 5 s (the flowers, the curtain, the speed lines, the wheels move), then the screen goes dark and the lights out (the power switch may go off now);
 *            any button, key or pad wakes it ("Hello" again).
 *   battery  the header shows the battery (4 levels, as the stock firmware reads them) and a bolt on USB power.
 *   USB      class-compliant audio (16-bit stereo, 44.1 / 48 kHz: what the speaker plays, after the volume) and MIDI.
 *
 * Integers only (no FPU in this build), no 64-bit division. Tables: ob_tables.h (tools/gen_tables.py). */
#define APP_NAME "OURS-BLANC 37"
#define STORE_MAGIC 0x3742424Fu                 /* "OBB7" */
#define CV_MAX (240u * 240u)                    /* one full-screen canvas */
#define SMK_MASTER_FROM_APP 1                   /* 0.6: the volume is K8, set by the app (smk_master) */
static void app_idle(void);
#define LCD_IDLE app_idle
#define CV_YIELD app_idle                       /* 1.6: also while the screen is drawn (gfx.c) */
#include "platform.c"
#include "smk_wheel.h"
#ifdef DINGHY_HOST
static int32_t smk_master;                      /* (the device's: hal/smk_input.h) */
#endif
#include "ob_tables.h"
#ifndef FELUCCA_ID
#define FELUCCA_ID "HOST"
#endif

/* ================================================================ patches */
enum { P_WAVE, P_CUT, P_RES, P_FENV, P_DET, P_LRATE, P_LCUT,
       P_SUB, P_PW, P_FA, P_FD, P_FS, P_OSC2, P_NOISE,
       P_AA, P_AD, P_AS, P_AR, NP };
#define NPATCH 16u
#define NWAVE 5u                                /* SAW PULSE TRI, 1.2: SINE and the Minimoog's SHARKTOOTH */
typedef struct { uint8_t p[NP]; } patch_t;

static const patch_t FACTORY[8] = {
    /*  WV CUT RES ENV DET LRT LCT SUB PW  FA  FD  FS OSC2 NZ  AA  AD  AS  AR */
    {{0, 81, 60, 62,  0, 40,  0,110,  0, 16, 62,  0,127,  0, 16, 90,127, 26}},   /* 1 BASS (0.6: see FACT_AX) */
    {{0, 56, 72, 62,  8, 70,  0,  0,  0,  4, 58, 70,112,  0,  2, 60,116, 30}},   /* 2 LEAD (1.2: a Minimoog lead) */
    {{0, 50, 20, 30, 20, 30, 20, 20,  0, 90, 90, 80,127,  5, 85, 90,110, 95}},   /* 3 PAD */
    {{0, 38, 30, 84, 10, 50,  0, 20,  0, 34, 70, 56,116,  0, 24, 70,104, 42}},   /* 4 BRASS (1.2: Minimoog brass) */
    {{1, 35, 60, 85,  4, 50,  0, 20, 20,  0, 35,  0, 50,  0,  0, 45,  0, 40}},   /* 5 PLUCK */
    {{0, 35, 80, 10,  8, 75, 90,100,  0,  0, 50,100, 70,  0,  0, 50,110, 25}},   /* 6 WOBBLE */
    {{2, 90, 10, 10,  3, 65,  0,  0,  0, 20, 50,100, 40, 20, 30, 50,110, 45}},   /* 7 FLUTE */
    {{0, 70, 15, 20, 25, 35, 10, 10,  0, 60, 80,100,127,  0, 70, 80,115, 80}},   /* 8 STRINGS */
};
static const patch_t OLD_LEAD = {{1, 60, 40, 40, 10, 70, 0, 30, 40, 10, 60, 60, 90, 0, 5, 60, 110, 40}};   /* to 1.1 */
static const patch_t OLD_BRASS = {{0, 40, 25, 75, 12, 50, 0, 40, 0, 30, 60, 50, 110, 0, 25, 70, 100, 45}};
static const patch_t OLD_BASS = {{0, 30, 50, 70, 6, 40, 0, 90, 0, 0, 45, 10, 60, 0, 0, 50, 100, 20}};   /* to 0.5 */
static const patch_t INIT = {{0, 80, 20, 30, 8, 50, 0, 0, 0, 0, 60, 64, 64, 0, 2, 60, 110, 40}};
static const uint8_t PMAX[NP] = {NWAVE - 1u, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127,
                                 127, 127, 127, 127};
static const char *const PNAME[NP] = {"WAVE", "CUTOFF", "RESO", "ENV AMT", "DETUNE", "LFO RATE", "LFO>CUT",
                                      "SUB", "PW", "F.ATTACK", "F.DECAY", "F.SUSTAIN", "OSC2", "NOISE",
                                      "ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
static const char *const WNAME[NWAVE] = {"SAW", "PULSE", "TRI", "SINE", "SHARK"};
/* 0.6: BANK C, the analog voice's extras (kept per preset beside the patch) */
enum { X_W2, X_TUNE2, X_UNI, X_UDET, X_KTRK, X_FTYPE, X_FDRV, NAX };
static const uint8_t AX_DEF[NAX] = {0, 24, 0, 40, 96, 0, 0};   /* OSC2 as OSC1, in tune, no unison, key track +50% */
static const uint8_t XMAX[NAX] = {5, 48, 3, 127, 127, 3, 127};
static const char *const XNAME[NAX] = {"OSC2 WAVE", "OSC2 TUNE", "UNISON", "UNI DETUNE", "KEY TRACK", "FILTER", "F.DRIVE"};
static const char *const W2NAME[6] = {"SAME", "SAW", "PULSE", "TRI", "SINE", "SHARK"};
static const char *const FTNAME[4] = {"LP12", "BP12", "HP12", "LADDER"};   /* 1.2: LADDER, the Moog 24 dB */
/* 1.2, after the Minimoog: a third oscillator (it follows the keys, or LO: runs free as a modulator), OSC1's own
 * level, and the modulation mix (LFO -> OSC3 -> NOISE) into the filter (LFO>CUT, now MOD>FILTER) and the pitch */
enum { M_O1L, M_W3, M_T3, M_L3, M_O3M, M_MMIX, M_MPITCH, NMG };
static const uint8_t MG_DEF[NMG] = {127, 0, 24, 0, 0, 0, 0};
static const uint8_t MGMAX[NMG] = {127, 5, 48, 127, 1, 127, 127};

/* ================================================================ what survives a power-off */
#define NMP 14                                  /* the modeling engine's knobs (ob_model.h) */
#define NFM 21                                  /* the FM engine's (ob_fm.h) */
enum { ENG_ANALOG, ENG_MODEL, ENG_FM, ENG_SAMPLE, NENG };   /* 1.5: SAMPLE (ob_sampler.h) */
#define NSP 10                                  /* the sampler's knobs per preset (ob_sampler.h) */
enum { S_AMT, S_INT, NSH };                     /* 1.6: SHIMMER's knobs (below: their ranges) */
#define NSEQ 10u                                /* 1.7: the GLOBE screen's sequencers (ob_seq.h) */
#define NSQK 7u
#define NDL 2u                                  /* 2.0: the delay's TYPE (PING-PONG, REVERSE), TONE */
#define NEQ 4u                                  /* 1.9: the EQ: LOW MID HIGH, MID's frequency */
#define NDR 12u                                 /* 1.8: the drone's knobs */
#define SET_VER 1u                              /* (each version appends: an older save still loads) */
#define NLAYER 4u
static struct {
    uint8_t ver, mode, cur, bank;               /* mode 0 SYNTH, 1 METRO; cur = patch 0..15; bank 0 A, 1 B */
    int8_t oct;
    uint8_t ref, f0, snap, preset;
    uint8_t n[NLAYER], vol[NLAYER];
    uint16_t bpm;
    patch_t pt[NPATCH];
    /* v1 ends here: what follows was added in 0.2 (an older save loads without it, see app_main) */
    uint8_t fx_on, fx[7];
    uint8_t vmode[NPATCH], glide[NPATCH], prio[NPATCH];   /* 0 POLY 1 MONO 2 LEGATO; 0..127; 0 LAST 1 LOW 2 HIGH */
    patch_t ed;                                 /* the edit buffer: what plays */
    uint8_t ed_v, ed_g, ed_p, ed_dirty;         /* its voice page; 1 = changed since the last recall or save */
    /* 0.5: the engine (0 ANALOG, 1 MODEL), its model knobs, and the combination with a second preset (part B):
     * cmode 0 OFF, 1 LAYER, 2 SPLIT (part B below the split note); clevel: part B's level */
    uint8_t eng[NPATCH], mp[NPATCH][NMP], cmode[NPATCH], cpart[NPATCH], csplit[NPATCH], clevel[NPATCH];
    uint8_t ed_e, ed_mp[NMP], ed_c, ed_cp, ed_cs, ed_cl;
    uint8_t view;                               /* 0 HOME (the wireframe), 1 EDIT (the knob list) */
    /* 0.6: BANK C per preset, the effects per preset (fx_on / fx above: an older save's, read once), the volume */
    uint8_t ax[NPATCH][NAX], ed_ax[NAX];
    uint8_t pfx[NPATCH][19], pfxon[NPATCH], ed_fx[19], ed_fxon;
    uint8_t master;
    /* 1.0: the FM engine's knobs (ob_fm.h), per preset */
    uint8_t fm[NPATCH][NFM], ed_fm[NFM];
    /* 1.2: the Minimoog-style analog extras (above), per preset */
    uint8_t mg[NPATCH][NMG], ed_mg[NMG];
    /* 1.3: the drums (FADER BANK): the kit, their volume, the pad being edited, each pad's TUNE DECAY TONE LEVEL PAN */
    uint8_t dkit, dvol, dsel, dp[16][5];
    /* 1.5: the sampler's knobs (ob_sampler.h: the sample, its mode, start, end, tune, fine, tone, reverse, slices) */
    uint8_t sp[NPATCH][NSP], ed_sp[NSP];
    /* 1.6: SHIMMER's own knobs (REVERB page K6, K7), per preset: how much of the tail is shifted, by what interval */
    uint8_t psh[NPATCH][NSH], ed_sh[NSH];
    /* 1.7: the GLOBE screen: what it shows (0 METRO, 1..10 a sequencer), the metronome's sound (0 clicks, 1 the
     * drums), the sequencers' faders (LEVEL LENGTH RANGE DRUMS) and each one's K1..K7 */
    uint8_t gapp, msnd, sqf[4], sq[NSEQ][NSQK];
    /* 1.8: the drone's knobs (ob_drone.h: NOTE CHORD WAVE DETUNE FILTER MOVE SWELL LEVEL, the sends CHORUS DELAY
     * REVERB, DRIVE) */
    uint8_t dr[NDR];
    /* 1.9: the EQ (FX held + the faders), per preset, with its effects: LOW MID HIGH (64: flat), MID FREQ */
    uint8_t peq[NPATCH][NEQ], ed_eq[NEQ];
    /* 2.0: the DELAY+ page, per preset with its effects: the delay's TYPE (0 PING-PONG, 1 REVERSE), TONE */
    uint8_t pdl[NPATCH][NDL], ed_dl[NDL];
} set;
static const char *const SLOTN[NPATCH] = {"BASS", "LEAD", "PAD", "BRASS", "PLUCK", "WOBBLE", "FLUTE", "STRINGS",
                                         "USER 9", "USER 10", "USER 11", "USER 12", "USER 13", "USER 14", "USER 15",
                                         "USER 16"};
static void recall(uint32_t i)                  /* preset i -> the edit buffer */
{
    set.cur = (uint8_t)i;
    set.ed = set.pt[i];
    set.ed_v = set.vmode[i] % 3u; set.ed_g = set.glide[i]; set.ed_p = set.prio[i] % 3u;
    set.ed_e = set.eng[i] % NENG; memcpy(set.ed_mp, set.mp[i], NMP); memcpy(set.ed_fm, set.fm[i], NFM);
    memcpy(set.ed_mg, set.mg[i], NMG); memcpy(set.ed_sp, set.sp[i], NSP); memcpy(set.ed_sh, set.psh[i], NSH);
    set.ed_c = set.cmode[i] % 3u; set.ed_cp = set.cpart[i] % NPATCH; set.ed_cs = set.csplit[i]; set.ed_cl = set.clevel[i];
    memcpy(set.ed_ax, set.ax[i], NAX); memcpy(set.ed_fx, set.pfx[i], sizeof set.ed_fx); set.ed_fxon = set.pfxon[i] & 1u;
    memcpy(set.ed_eq, set.peq[i], NEQ); memcpy(set.ed_dl, set.pdl[i], NDL);
    set.ed_dirty = 0;
}
static void store_preset(uint32_t i)            /* the edit buffer -> preset i */
{
    set.pt[i] = set.ed;
    set.vmode[i] = set.ed_v; set.glide[i] = set.ed_g; set.prio[i] = set.ed_p;
    set.eng[i] = set.ed_e; memcpy(set.mp[i], set.ed_mp, NMP); memcpy(set.fm[i], set.ed_fm, NFM);
    memcpy(set.mg[i], set.ed_mg, NMG); memcpy(set.sp[i], set.ed_sp, NSP); memcpy(set.psh[i], set.ed_sh, NSH);
    set.cmode[i] = set.ed_c; set.cpart[i] = set.ed_cp; set.csplit[i] = set.ed_cs; set.clevel[i] = set.ed_cl;
    memcpy(set.ax[i], set.ed_ax, NAX); memcpy(set.pfx[i], set.ed_fx, sizeof set.ed_fx); set.pfxon[i] = set.ed_fxon;
    memcpy(set.peq[i], set.ed_eq, NEQ); memcpy(set.pdl[i], set.ed_dl, NDL);
    set.cur = (uint8_t)i;
    set.ed_dirty = 0;
}
static const char *const VMNAME[3] = {"POLY", "MONO", "LEGATO"}, *const PRNAME[3] = {"LAST", "LOW", "HIGH"};

/* 0.6: the effects, per preset, on three pages of BANK: DRIVE / WAH, MOD / DELAY, REVERB (the chain in this order) */
enum { F_DRV, F_GAIN, F_TONE, F_WAH, F_WRATE, F_WRES, F_WRANGE,
       F_PH, F_PRATE, F_CHO, F_CRATE, F_DTIME, F_DFB, F_DMIX,
       F_RTYPE, F_RSIZE, F_RTONE, F_RPRE, F_RMIX, NFX };
typedef char nfx_check[NFX == 19 ? 1 : -1];
static const uint8_t FX_DEF[NFX] = {0, 40, 80, 0, 40, 70, 50, 0, 40, 50, 30, 60, 50, 40, 1, 70, 64, 20, 45};
static const uint8_t FXMAX[NFX] = {4, 127, 127, 3, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 4, 127, 127, 127, 127};
/* 1.6: SHIMMER's knobs: AMOUNT (the shifted tail back into the hall, and heard), INTERVAL (what it is shifted by) */
static const uint8_t SH_DEF[NSH] = {60, 0}, SHMAX[NSH] = {127, 5};
static const char *const SHINAME[6] = {"OCT UP", "5TH UP", "OCT+5TH", "2 OCT UP", "4TH UP", "OCT DOWN"};
/* 1.9: the EQ: LOW (a shelf under ~150 Hz), MID (a bell at MID FREQ), HIGH (a shelf over ~5 kHz); 64 flat, +-12 dB */
enum { EQ_LOW, EQ_MID, EQ_HIGH, EQ_FREQ };
static const uint8_t EQ_DEF[NEQ] = {64, 64, 64, 64};
/* (the EQ's tables: ob_fx.h) */
static uint32_t eq_half_db(uint32_t v) { return (v * 48u + 63u) / 127u; }   /* 0..127 -> 0..48 (half dB from -12) */
static uint32_t eq_hz(uint32_t v)                 /* MID FREQ: ~150 Hz .. ~4 kHz (the note 50 .. 107) */
{
    static const uint16_t SEMI[12] = {1000, 1059, 1122, 1189, 1260, 1335, 1414, 1498, 1587, 1682, 1782, 1888};
    uint32_t n = 50u + v * 57u / 127u, f = 440u;
    int32_t d = (int32_t)n - 69;
    while (d >= 12) { f *= 2u; d -= 12; }
    while (d < 0) { f = f / 2u; d += 12; }
    return f * SEMI[d] / 1000u;
}
/* 2.0: DELAY+ (the last FX page): K1 DLY TYPE, K2 DLY TONE (the low-pass in the delay's loop; 55 as before) */
enum { DL_TYPE, DL_TONE };
static const uint8_t DL_DEF[NDL] = {0, 55}, DLMAX[NDL] = {1, 127};
static const char *const DLTNAME[2] = {"PING-PONG", "REVERSE"};
static void dl_defaults(void)
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) memcpy(set.pdl[i], DL_DEF, NDL);
    memcpy(set.ed_dl, DL_DEF, NDL);
}
static void eq_defaults(void)
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) memcpy(set.peq[i], EQ_DEF, NEQ);
    memcpy(set.ed_eq, EQ_DEF, NEQ);
}
/* 1.6: the effects' "room", one for the keys and the loop (the rest: each its own) */
#define FX_SHARED (1u << F_CRATE | 1u << F_DTIME | 1u << F_DFB | 1u << F_RTYPE | 1u << F_RSIZE | 1u << F_RTONE | 1u << F_RPRE)
static const char *const FXNAME[NFX] = {"DRIVE", "GAIN", "TONE", "WAH", "WAH RATE", "WAH RESO", "WAH RANGE",
                                        "PHASER", "PH.RATE", "CHORUS", "CH.RATE", "DLY TIME", "DLY FDBK", "DLY MIX",
                                        "REVERB", "REV SIZE", "REV TONE", "PRE-DLY", "REV MIX"};
static const char *const DRVNAME[5] = {"OFF", "OVERDRIVE", "DISTORT", "FUZZ", "BITCRUSH"};
static const char *const WAHNAME[4] = {"OFF", "AUTO", "TOUCH", "PEDAL"};
static const char *const REVNAME[5] = {"ROOM", "HALL", "PLATE", "SPRING", "SHIMMER"};   /* 1.5: SHIMMER */
static const char *const DSYNC[6] = {"1/16", "1/8T", "1/8", "1/8.", "1/4T", "1/4"};   /* DLY TIME 0..5: the BPM's */
#define NBANK 9u                                /* A, B, C, D, VOICE, DRIVE/WAH, MOD/DLY, REVERB (1.2: D), DELAY+ (2.0) */
enum { BK_A, BK_B, BK_C, BK_D, BK_VOICE, BK_FX1, BK_FX2, BK_FX3, BK_FX4 };
#define SET_V1_SIZE (offsetof_fx())
#define SET_V3_SIZE ((uint32_t)((const uint8_t *)&set.eng[0] - (const uint8_t *)&set))   /* 0.3 / 0.4 saves */
#define SET_ALIGN(n) (((n) + (uint32_t)__alignof__(set) - 1u) / (uint32_t)__alignof__(set) * (uint32_t)__alignof__(set))
#define SET_V19_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.pdl[0][0] - (const uint8_t *)&set))   /* 1.9 saves */
#define SET_V18_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.peq[0][0] - (const uint8_t *)&set))   /* 1.8 saves */
#define SET_V17_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.dr[0] - (const uint8_t *)&set))   /* 1.7 saves */
#define SET_V16_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.gapp - (const uint8_t *)&set))   /* 1.6 saves */
#define SET_V15_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.psh[0][0] - (const uint8_t *)&set))   /* 1.5 saves */
#define SET_V14_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.sp[0][0] - (const uint8_t *)&set))   /* 1.3 / 1.4 saves */
#define SET_V12_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.dkit - (const uint8_t *)&set))   /* 1.2 saves */
#define SET_V11_SIZE SET_ALIGN((uint32_t)((const uint8_t *)&set.mg[0][0] - (const uint8_t *)&set))   /* 1.0 / 1.1 saves
                                                                  (as long as their struct was: padded) */
#define SET_V9_SIZE ((uint32_t)((const uint8_t *)&set.fm[0][0] - (const uint8_t *)&set))  /* 0.6 .. 0.9 saves */
#define SET_V5_SIZE ((uint32_t)((const uint8_t *)&set.ax[0][0] - (const uint8_t *)&set))  /* 0.5 saves */
static void model_defaults(void);
static void drum_defaults(void);
static void sp_defaults(void);
static void sh_defaults(void);
static void seq_defaults(void);
static void dr_defaults(void);
static void eq_defaults(void);
static void dl_defaults(void);
static void factory_slot(uint32_t i);
static uint32_t offsetof_fx(void) { return (uint32_t)((const uint8_t *)&set.fx_on - (const uint8_t *)&set); }
static void voice_default(uint32_t i)            /* a patch's voice page as it ships */
{
    set.vmode[i] = i == 0u ? 1u : i == 1u ? 1u : 0u;   /* BASS and LEAD mono */
    set.glide[i] = i == 0u ? 56u : i == 1u ? 35u : 0u;
    set.prio[i] = 0;
}
static const uint8_t FX_OLD_DEF[7] = {50, 30, 60, 50, 40, 70, 45};   /* 0.2 .. 0.5: one set of effects for all */
static void fx_defaults(void)                   /* (an 0.1 save: the 0.2 fields) */
{
    uint32_t i;
    set.fx_on = 0;
    for (i = 0; i < 7u; i++) set.fx[i] = FX_OLD_DEF[i];
    for (i = 0; i < NPATCH; i++) voice_default(i);
}

static void set_defaults(void)
{
    uint32_t i;
    memset(&set, 0, sizeof set);
    set.ver = SET_VER;
    for (i = 0; i < NPATCH; i++) set.pt[i] = i < 8u ? FACTORY[i] : INIT;
    set.bpm = 96;
    set.n[0] = 4; set.n[1] = 3;
    for (i = 0; i < NLAYER; i++) set.vol[i] = 100;
    set.f0 = 3;                                 /* A3 = 220 Hz, as on the web */
    set.preset = 1;
    fx_defaults();
    model_defaults();
    for (i = 0; i < NPATCH; i++) factory_slot(i);
    set.master = 90;
    drum_defaults();
    sp_defaults();
    sh_defaults();
    seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    recall(0);
}

/* ================================================================ pitch */
static const uint32_t INC_C9[12] = {            /* MIDI 120..131 (C9..B9): f * 2^32 / 44100; lower octaves shift */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static uint32_t inc_note(int32_t n)
{
    if (n < 0) n = 0;
    if (n > 131) n = 131;
    return INC_C9[n % 12] >> (10 - n / 12);
}
static uint32_t inc_pitch(int32_t p)            /* p: semitones Q8 (MIDI note << 8) */
{
    uint32_t a, b;
    if (p < 0) p = 0;
    if (p > (130 << 8)) p = 130 << 8;
    a = inc_note(p >> 8);
    b = inc_note((p >> 8) + 1);
    return a + (uint32_t)(((b - a) >> 8) * (uint32_t)(p & 255));
}

static int32_t sine(uint32_t ph)                /* a full cycle over 2^32 -> -32767..32767 */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}

/* ================================================================ the synth (audio interrupt) */
#define NV 16u                                /* 0.9: 16 voices (was 8) */
#define BLK 32u                                 /* control rate: every 32 frames */
#define ENV1 (1 << 24)
typedef struct {
    volatile int32_t pitch;                     /* main: note << 8 (the target, when it glides) */
    int32_t cur;                                /* the pitch now, gliding toward pitch */
    volatile uint8_t gate, vel, trig;           /* main writes pitch and vel, then trig, then gate */
    uint8_t trig_seen, ast, fst;
    int32_t aenv, fenv;
    uint32_t ph1, ph2, ph3, phu[3];             /* phu: the unison copies of oscillator 1 */
    uint32_t ph4;                               /* 1.2: oscillator 3 */
    int32_t lad[4];                             /* 1.2: the ladder's four stages */
    int32_t lp, bp;
    volatile uint8_t part;                      /* main: 0 = part A (what is edited), 1 = part B (the layer / split), 2.. the looper's */
    uint8_t eng;                                /* the engine it started on */
    volatile uint8_t fade;                      /* 1.6: 1 = a new note on a voice still sounding: the old sound fades out over
                                                   this block, the note starts on the next (no crack); 2 (main: the CPU
                                                   guard) = fade out, then free */
    int32_t envp;                               /* 1.6: the envelope (aenv >> 9) at the end of the last block: ramped from */
    /* main only */
    uint8_t note;
    uint32_t age;
} voice_t;
static voice_t voice[NV];
/* the parts: their analog knobs, model knobs, engine, glide (Q16 a block). 0 and 1 are what the keys play (A, B: set by
 * the main loop every pass); 1.4: 2 .. NPART-1 are the looper's, two for each of its LP_NSND remembered sounds (a layer
 * plays with the sound it was recorded with, whatever is edited since) */
#define LP_NSND 8u
#define NPART (2u + 2u * LP_NSND)
static const uint8_t *volatile PP[NPART];
static const uint8_t *volatile PM[NPART];
static volatile uint8_t PENG[NPART];
static const uint8_t *volatile PF[NPART];       /* the FM knobs of each part */
static volatile uint32_t PGL[NPART];
static const uint8_t *volatile PX[NPART];       /* BANK C */
static const uint8_t *volatile PG[NPART];       /* 1.2: OSC3, the levels, the modulation */
static const uint8_t *volatile PS[NPART];       /* 1.5: the sampler's knobs */
#define P PP[0]
static volatile int32_t bend_q8, modw;          /* the pitch wheel (semitones Q8), the mod wheel 0..127 */
static volatile uint8_t vib_off;                 /* main: 1 = the mod wheel is the wah pedal, no vibrato */
static uint32_t lfo_ph[NPART], nz_seed = 0x1234567u, mw_ph;
/* 1.6: the wheels as the looper replays them, per remembered sound (Q8 semitones; 0..127) */
static volatile int32_t lp_bendq[8];
static volatile uint8_t lp_modw[8];
#include "ob_model.h"

static inline int32_t saw_blep(uint32_t ph, uint32_t inc)   /* a band-limited saw (polyBLEP), -32768..32767 */
{
    int32_t s = (int32_t)(ph >> 16) - 32768, w;
    uint32_t di = inc >> 13;
    if (!di) return s;
    if (ph < inc) {                             /* just wrapped */
        w = 4096 - (int32_t)(((ph >> 13) << 12) / di);
        if (w > 0) s += (w * w) >> 9;
    } else if (ph > 0u - inc) {                 /* about to wrap */
        w = 4096 - (int32_t)((((0u - ph) >> 13) << 12) / di);
        if (w > 0) s -= (w * w) >> 9;
    }
    return s;
}
static inline int32_t osc(uint32_t wave, uint32_t ph, uint32_t inc, uint32_t pwo)
{
    if (wave == 0u) return saw_blep(ph, inc);
    if (wave == 1u) return (saw_blep(ph, inc) - saw_blep(ph + pwo, inc)) >> 1;
    if (wave == 3u) return sine(ph);
    if (wave == 4u) {                           /* the Minimoog's sharktooth: between the triangle and the saw */
        uint32_t t = (ph & 0x80000000u) ? ~ph : ph;
        return (((int32_t)(t >> 15) - 32768) + saw_blep(ph, inc)) >> 1;
    }
    {
        uint32_t t = (ph & 0x80000000u) ? ~ph : ph;    /* triangle */
        return (int32_t)(t >> 15) - 32768;
    }
}

static int32_t env_step(int32_t e, uint8_t *st, uint32_t gate, uint32_t ca, uint32_t cd, int32_t sus, uint32_t cr)
{
    if (!gate && (*st == 1u || *st == 2u)) *st = 3;
    switch (*st) {
    case 1:                                     /* toward 1.25, stop at 1: an analog-ish curve */
        e += (int32_t)(((int64_t)(ENV1 + (ENV1 >> 2) - e) * ca) >> 16);
        if (e >= ENV1) { e = ENV1; *st = 2; }
        break;
    case 2:
        e += (int32_t)(((int64_t)(sus - e) * cd) >> 16);
        break;
    case 3:
        e -= (int32_t)(((int64_t)e * cr) >> 16);
        if (e < 256) { e = 0; *st = 0; }
        break;
    default:
        e = 0;
    }
    return e;
}

#include "ob_fm.h"
#include "ob_drum.h"
#include "ob_sampler.h"
static uint8_t drum_mode;                       /* FADER BANK: the pads play the drums */
static uint32_t drum_ms[NDRUM];                 /* when each was last struck (the screen, the pads' lights) */
static int32_t pbus[BLK];                       /* the piano voices, summed: into the soundboard */
static uint8_t pbus_on;
static volatile uint8_t pedal;                  /* main: the sustain pedal (MIDI CC64): the dampers up */
static void soundboard(int32_t *out);
static volatile uint16_t vcost[NV], pcost[NPART];   /* 1.6: (the device) what each voice took in the last block, and
                                                      the most a voice of each part took lately: timer ticks */
static void voice_faded(voice_t *vo, uint32_t v)   /* 1.6: after a block that faded the voice out */
{
    if (vo->fade == 2u) {                       /* (the CPU guard's: free) */
        mv[v].on = 0; sv[v].on = 0; vo->ast = 0; vo->aenv = 0; vo->envp = 0; vo->gate = 0; vo->fade = 0;
    } else if (vo->fade == 1u) {                /* (a new note next block: the old one silent now) */
        mv[v].on = 0; sv[v].on = 0; vo->envp = 0;
    }
}
static void synth_block(int32_t *kout, int32_t *lout)   /* 1.6: the keys' voices into kout, the loop's into lout */
{
    static struct { uint32_t wave, wave2, wave3, pwo, nu, ftype, lo3, inc3lo; int32_t lfo, vib, q, w2, ws, wn, sus_a, sus_f,
             tune2, tune3, udet, kt, w1, w3, drv, dinv, mmix, mpitch, kres; } k[NPART];   /* (static: not on the
                                                                                    interrupt's stack) */
    uint32_t v, i, pt, used = 3u, starts = 0, mstarts = 0;
    for (v = 0; v < NV; v++) used |= 1u << (voice[v].part % NPART);   /* 1.4: only the parts that sound */
    mw_ph += 17140000u;                         /* 1.6: the mod wheel's vibrato: its own LFO, 5.5 Hz (the patch's LFO
                                                   can be slow or off: the wheel always works) */
    for (pt = 0; pt < NPART; pt++) {            /* each part's analog constants for this block */
        const uint8_t *p = PP[pt];
        uint32_t t;
        if (!(used >> pt & 1u) || !p || !PX[pt] || !PG[pt]) continue;
        k[pt].wave = p[P_WAVE] < NWAVE ? p[P_WAVE] : 0u;
        k[pt].w2 = p[P_OSC2]; k[pt].ws = p[P_SUB]; k[pt].wn = p[P_NOISE] >> 1;
        k[pt].sus_a = (int32_t)p[P_AS] << 17; k[pt].sus_f = (int32_t)p[P_FS] << 17;   /* 127 << 17 ~ ENV1 */
        k[pt].pwo = 0x80000000u + (uint32_t)p[P_PW] * 15218388u;
        lfo_ph[pt] += LFOINC[p[P_LRATE] & 127u];
        t = (lfo_ph[pt] & 0x80000000u) ? ~lfo_ph[pt] : lfo_ph[pt];
        k[pt].lfo = (int32_t)(t >> 15) - 32768; /* triangle, -32768..32767 */
        {                                       /* 1.6: the mod wheel: vibrato up to +-1 semitone (a curve: fine at the
                                                   bottom); the loop's notes with the wheel as it was recorded */
            int32_t w = pt < 2u ? (vib_off ? 0 : modw) : lp_modw[((pt - 2u) >> 1) & 7u];
            uint32_t tw = (mw_ph & 0x80000000u) ? ~mw_ph : mw_ph;   /* (a triangle) */
            k[pt].vib = (((int32_t)(tw >> 15) - 32768) * (w * w * 2 / 127)) >> 15;
        }   /* (1.6: the wheels
                                                                                    move what the keys play, not the loop) */
        k[pt].q = 32768 - (int32_t)p[P_RES] * 254;   /* damping, Q14: 2.0 .. 0.03 */
        {                                       /* BANK C */
            const uint8_t *x = PX[pt];
            static const int32_t UW[4] = {128, 92, 76, 66};   /* each unison copy's level */
            k[pt].wave2 = x[X_W2] == 0u || x[X_W2] > 5u ? k[pt].wave : x[X_W2] - 1u;
            k[pt].tune2 = ((int32_t)(x[X_TUNE2] > 48u ? 24u : x[X_TUNE2]) - 24) << 8;
            k[pt].nu = 1u + (x[X_UNI] & 3u);
            k[pt].w1 = UW[k[pt].nu - 1u];
            k[pt].udet = (int32_t)x[X_UDET];   /* Q8 semitones: 127 = half a semitone each side */
            k[pt].kt = ((int32_t)x[X_KTRK] - 64) * 2;   /* Q7: -1 .. +1 */
            k[pt].ftype = x[X_FTYPE] % 4u;
            k[pt].drv = (int32_t)x[X_FDRV];
            k[pt].dinv = 0;
        }
        {                                       /* 1.2: OSC3, OSC1's level, the modulation */
            const uint8_t *g = PG[pt];
            k[pt].w1 = k[pt].w1 * (int32_t)g[M_O1L] / 127;
            k[pt].wave3 = g[M_W3] == 0u || g[M_W3] > 5u ? k[pt].wave : g[M_W3] - 1u;
            k[pt].tune3 = ((int32_t)(g[M_T3] > 48u ? 24u : g[M_T3]) - 24) << 8;
            k[pt].w3 = g[M_L3];
            k[pt].lo3 = g[M_O3M] & 1u;          /* LO: free at 0.05 .. 20 Hz (OSC3 TUNE), not on the keys */
            k[pt].inc3lo = LFOINC[((uint32_t)(g[M_T3] > 48u ? 48u : g[M_T3]) * 127u / 48u) & 127u] / BLK;
            k[pt].mmix = g[M_MMIX]; k[pt].mpitch = g[M_MPITCH];
            k[pt].kres = (int32_t)p[P_RES] * 142;   /* the ladder's feedback, Q12: 0 .. 4.4 (it sings near 4) */
        }
    }

#ifndef DINGHY_HOST
    uint32_t tv = fm1_ticks(), vprev = NV;
#define VCOST_MARK(vv) do { uint32_t tn = fm1_ticks(); if (vprev < NV) { uint32_t c = tn - tv; vcost[vprev] = (uint16_t)(c > 65535u ? 65535u : c); \
        if (voice[vprev].ast || voice[vprev].aenv || mv[vprev].on || sv[vprev].on) { uint32_t pp = voice[vprev].part % NPART; \
            uint32_t dk = pcost[pp] - (pcost[pp] >> 10); pcost[pp] = (uint16_t)(c > dk ? (c > 65535u ? 65535u : c) : dk); } } \
        tv = tn; vprev = (vv); } while (0)
#else
#define VCOST_MARK(vv) do { } while (0)
#endif
    for (v = 0; v < NV; v++) {
        voice_t *vo = &voice[v];
        uint32_t inc1, inc2, inc3, inc4, ph1, ph2, ph3, ph4, f, part = vo->part % NPART, gl = PGL[part], incu[3] = {0, 0, 0}, phu[3];
        VCOST_MARK(v);                          /* (1.6: what the last voice took, for voice_budget) */
        int32_t e0, e1, fg, fd, amp0, damp;
        int32_t modv, bend = part < 2u ? bend_q8 : lp_bendq[((part - 2u) >> 1) & 7u], *out = part < 2u ? kout : lout;   /* (1.6: the looper's notes: no
                                                                                    bend, their own effects) */
        const uint8_t *p = PP[part];
        int32_t pitch, cut, amp, lp, bp;
        if (!p || !PX[part] || !PG[part] || !PF[part] || !PM[part]) continue;
        if (vo->trig != vo->trig_seen && !vo->fade && (vo->ast || vo->aenv >> 12 || (vo->eng == ENG_MODEL && mv[v].on) ||
                                                       (vo->eng == ENG_SAMPLE && sv[v].on)))
            vo->fade = 1;                       /* (1.6: still sounding: out first, over this block) */
        else if (vo->trig != vo->trig_seen && (PENG[part] == ENG_MODEL ? mstarts < 1u : starts < 4u)) {   /* (1.6: a model
                                                   note, four others start a block at most: a big chord's onset, spread
                                                   over a few ms, was one late buffer, a crack) */
            int fresh = vo->fade == 1;
            if (PENG[part] == ENG_MODEL) mstarts++; else starts++;
            vo->trig_seen = vo->trig;
            vo->fade = 0;
            if (fresh) { vo->ast = 0; vo->aenv = 0; vo->fenv = 0; vo->envp = 0; vo->lp = vo->bp = 0; vo->lad[0] = vo->lad[1] = vo->lad[2] = vo->lad[3] = 0; }
            if (!vo->ast && !vo->aenv) vo->cur = vo->pitch;   /* from silence: no glide in */
            vo->ast = 1; vo->fst = 1;
            vo->eng = PENG[part];
            if (vo->eng == ENG_MODEL) mv_start(v, PM[part], vo->pitch, vo->vel);
            else if (vo->eng == ENG_FM) fm_start(v, PF[part], vo->pitch, vo->vel);
            else if (vo->eng == ENG_SAMPLE) { if (PS[part]) sp_start(v, PS[part], vo->pitch, vo->vel); }
            else if (!vo->aenv) { vo->phu[0] = vo->ph1 + 0x55555555u; vo->phu[1] = vo->ph1 + 0xAAAAAAAAu; vo->phu[2] = vo->ph1 + 0x2AAAAAAAu; }
        }
        if (!gl) vo->cur = vo->pitch;
        else vo->cur += (int32_t)(((int64_t)(vo->pitch - vo->cur) * gl) >> 16);
        vo->aenv = env_step(vo->aenv, &vo->ast, vo->gate, ENVC[p[P_AA] & 127u], ENVC[p[P_AD] & 127u], k[part].sus_a,
                            ENVC[p[P_AR] & 127u]);
        vo->fenv = env_step(vo->fenv, &vo->fst, vo->gate, ENVC[p[P_FA] & 127u], ENVC[p[P_FD] & 127u], k[part].sus_f,
                            ENVC[p[P_AR] & 127u]);
        if (!vo->ast && !vo->aenv && !(vo->eng == ENG_MODEL && mv[v].type == T_PIANO && mv[v].on) &&
            !(vo->eng == ENG_SAMPLE && sv[v].on && sv[v].oneshot)) { vo->lp = vo->bp = 0; vo->envp = 0; if (vo->eng == ENG_SAMPLE) sv[v].on = 0;
                                                                    if (vo->eng == ENG_MODEL) mv[v].on = 0;   /* (2.0.1: its envelope
                                                   has ended: the model voice is free too; it was left "on", counted as
                                                   sounding by the voices' budget, the guard and STATUS) */
                                                                    if (vo->fade == 2u) vo->fade = 0; continue; }
        e0 = vo->envp; e1 = vo->aenv >> 9; vo->envp = e1;   /* (1.6: the envelope ramped over the block) */
        fg = 32767; fd = vo->fade ? -(32767 / (int32_t)BLK) : 0;   /* (1.6: a voice going: faded out over the block) */

        if (vo->eng == ENG_SAMPLE) {            /* 1.5: the sampler, mono into both sides */
            int32_t mono[BLK];
            for (i = 0; i < BLK; i++) mono[i] = 0;
            sp_live = part < 2u;                /* (1.6: the DJ wheels scratch what the keys play, not the loop) */
            sp_env0 = e0;
            if (PS[part]) sp_block(v, PS[part], vo->cur + bend + k[part].vib, e1, mono, BLK);
            if (!sv[v].on) { vo->ast = 0; vo->aenv = 0; }   /* (the sample ended: the voice is free) */
            for (i = 0; i < BLK; i++) { int32_t y = (int32_t)(((int64_t)mono[i] * fg) >> 15); fg += fd; out[2u * i] += y; out[2u * i + 1u] += y; }
            voice_faded(vo, v);
            continue;
        }

        if (vo->eng == ENG_FM) {                /* the FM engine: mono into both sides */
            int32_t mono[BLK];
            for (i = 0; i < BLK; i++) mono[i] = 0;
            fm_block(v, PF[part], p, vo->cur + bend + k[part].vib, vo->gate, mono, BLK);
            for (i = 0; i < BLK; i++) { int32_t y = (int32_t)(((int64_t)mono[i] * fg) >> 15); fg += fd; out[2u * i] += y; out[2u * i + 1u] += y; }
            voice_faded(vo, v);
            continue;
        }
        if (vo->eng == ENG_MODEL) {                          /* the modeling engine: mono into both sides */
            int32_t mono[BLK];
            for (i = 0; i < BLK; i++) mono[i] = 0;
            mv_gate = vo->gate; mv_rel = p[P_AR]; mv_env0 = e0;
            mv_block(v, PM[part], vo->cur + bend + k[part].vib, e1, mono, BLK);
            if (fd) for (i = 0; i < BLK; i++) { mono[i] = (int32_t)(((int64_t)mono[i] * fg) >> 15); fg += fd; }
            voice_faded(vo, v);
            if (mv[v].type == T_PIANO) {        /* the piano: placed by pitch (the player's seat: bass left), and into
                                                   the soundboard */
                int32_t pan = ((vo->pitch >> 8) - 64) * 3, gl = 256 - pan, gr = 256 + pan;
                if (gl < 128) gl = 128; else if (gl > 384) gl = 384;
                gr = 512 - gl;
                for (i = 0; i < BLK; i++) {
                    out[2u * i] += (mono[i] * gl) >> 8; out[2u * i + 1u] += (mono[i] * gr) >> 8;
                    pbus[i] += mono[i];
                }
                pbus_on = 1;
                continue;
            }
            for (i = 0; i < BLK; i++) { out[2u * i] += mono[i]; out[2u * i + 1u] += mono[i]; }
            continue;
        }

        pitch = vo->cur + bend + k[part].vib;
        {                                       /* 1.2: OSC3, and the modulation: LFO -> OSC3 -> NOISE (MOD MIX) */
            int32_t o3 = osc(k[part].wave3, vo->ph4, 1u << 20, k[part].pwo), mm = k[part].mmix, src;
            inc4 = k[part].lo3 ? k[part].inc3lo : inc_pitch(pitch + k[part].tune3 - (p[P_DET] >> 1));
            if (mm < 64) src = (k[part].lfo * (64 - mm) + o3 * mm) >> 6;
            else { nz_seed = nz_seed * 1664525u + 1013904223u; src = (o3 * (127 - mm) + ((int32_t)nz_seed >> 16) * (mm - 64)) / 63; }
            modv = src;
            pitch += ((src * k[part].mpitch) >> 15) * 24;   /* MOD>PITCH: up to an octave either way */
        }
        {                                       /* unison: copies of oscillator 1 spread around the pitch */
            static const int8_t US[4][4] = {{0, 0, 0, 0}, {-2, 2, 0, 0}, {0, -4, 4, 0}, {-4, -1, 1, 4}};   /* x udet / 4 */
            const int8_t *u = US[k[part].nu - 1u];
            uint32_t j;
            inc1 = inc_pitch(pitch + (u[0] * k[part].udet) / 4);
            for (j = 1; j < k[part].nu; j++) incu[j - 1u] = inc_pitch(pitch + (u[j] * k[part].udet) / 4);
        }
        inc2 = inc_pitch(pitch + p[P_DET] + k[part].tune2);
        inc3 = inc_pitch(pitch) >> 1;
        cut = (16 << 8) + (int32_t)p[P_CUT] * 218 + (((vo->fenv >> 12) * (int32_t)p[P_FENV] * 145) >> 12)
              + (((vo->cur - (60 << 8)) * k[part].kt) >> 7) + ((modv * (int32_t)p[P_LCUT]) >> 15) * 72;   /* MOD>FILTER */
        if (cut < 0) cut = 0;
        if (cut > (128 << 8) - 1) cut = (128 << 8) - 1;
        f = FCOEF[cut >> 8] + (((uint32_t)(FCOEF[(cut >> 8) + 1] - FCOEF[cut >> 8]) * (uint32_t)(cut & 255)) >> 8);
        amp = (e1 * (int32_t)vo->vel) >> 7;     /* Q15 */
        amp0 = (e0 * (int32_t)vo->vel) >> 7;    /* (1.6: from the last block's, sample by sample) */
        damp = (amp - amp0) / (int32_t)BLK;
        if (fd) { amp0 = (int32_t)(((int64_t)amp0 * fg) >> 15); damp = -amp0 / (int32_t)BLK; }   /* (going: down to 0) */
        amp = amp0;

        ph1 = vo->ph1; ph2 = vo->ph2; ph3 = vo->ph3; ph4 = vo->ph4; lp = vo->lp; bp = vo->bp;
        phu[0] = vo->phu[0]; phu[1] = vo->phu[1]; phu[2] = vo->phu[2];
        {                                       /* 1.6: the block's constants in locals (the compiler kept reloading
                                                   them from k[] every sample: out may alias it) */
        const uint32_t wv = k[part].wave, wv2 = k[part].wave2, wv3 = k[part].wave3, pwo = k[part].pwo, nu = k[part].nu, ft = k[part].ftype;
        const int32_t w1 = k[part].w1, w2 = k[part].w2, w3 = k[part].w3, ws = k[part].ws, wn = k[part].wn, drv = k[part].drv, q = k[part].q, kres = k[part].kres;
        const int one = f < 9000u;              /* (1.6: a low cutoff: one filter step a frame, with twice the coefficient;
                                                   the oversampled pair only where the filter needs it) */
        const int32_t f2 = (int32_t)f << 1;
        uint32_t nzs = nz_seed;
        for (i = 0; i < BLK; i++) {
            int32_t m, hp, s;
            uint32_t j;
            amp += damp;
            ph1 += inc1; ph2 += inc2; ph3 += inc3; ph4 += inc4;
            m = osc(wv, ph1, inc1, pwo) * w1;
            if (w2) m += osc(wv2, ph2, inc2, pwo) * w2;
            for (j = 1; j < nu; j++) { phu[j - 1u] += incu[j - 1u]; m += osc(wv, phu[j - 1u], incu[j - 1u], pwo) * w1; }
            if (w3) m += osc(wv3, ph4, inc4, pwo) * w3;   /* OSC3 */
            if (ws) m += ((saw_blep(ph3, inc3) - saw_blep(ph3 + 0x80000000u, inc3)) >> 1) * ws;
            if (wn) { nzs = nzs * 1664525u + 1013904223u; m += ((int32_t)nzs >> 16) * wn; }
            m >>= 10;                           /* about +-14000 */
            if (drv) {                          /* F.DRIVE: into the filter harder, a soft clip at +-14000 */
                int32_t u = (m * (16 + drv / 4)) >> 4;   /* x1 .. x3 */
                u = u > 21000 ? 21000 : u < -21000 ? -21000 : u;
                u = (u * 25) >> 4;              /* -> Q15 of 1.5 x 14000 (21000 x 1.5604 = 32768) */
                m = ((3 * u - (((u * u) >> 15) * u >> 15)) >> 1) * 14000 >> 15;
            }
            if (ft == 3u) {          /* 1.2: the Moog ladder: four one-pole stages, the output fed back
                                                   against the input (EMPHASIS), soft-clipped like the transistors;
                                                   twice per frame. The pass band droops as the emphasis rises, as on
                                                   the Minimoog; the output is lifted back a little for it */
                int32_t g = (int32_t)f > 26000 ? 26000 : (int32_t)f, *ld = vo->lad, r, u;
                int32_t l0 = ld[0], l1 = ld[1], l2 = ld[2], l3 = ld[3], kr = kres;
                for (r = 0; r < 2; r++) {
                    u = m - ((kr * l3) >> 12);
                    if (u > 8192 || u < -8192) {    /* (the clip only where it bends: x - 4/27 x^3, 16384 at 1.5 x) */
                        u = u > 24576 ? 24576 : u < -24576 ? -24576 : u;
                        u -= ((((u * u) >> 14) * u >> 14) * 4855) >> 15;
                    }
                    l0 += (g * (u - l0)) >> 15;
                    l1 += (g * (l0 - l1)) >> 15;
                    l2 += (g * (l1 - l2)) >> 15;
                    l3 += (g * (l2 - l3)) >> 15;
                }
                ld[0] = l0; ld[1] = l1; ld[2] = l2; ld[3] = l3;
                s = ld[3] + ((ld[3] * kres) >> 14);
                if (s > 60000) s = 60000; else if (s < -60000) s = -60000;
                s = (s * amp) >> 15;
                out[2u * i] += s;
                out[2u * i + 1u] += s;
                continue;
            }
            /* Chamberlin state variable: twice per frame, or (a low cutoff) once */
            if (one) {
                lp += (f2 * bp) >> 15;
                hp = m - lp - ((q * bp) >> 14);
                if (hp > 60000) hp = 60000; else if (hp < -60000) hp = -60000;
                bp += (f2 * hp) >> 15;
                if (bp > 60000) bp = 60000; else if (bp < -60000) bp = -60000;
            } else {
                lp += ((int32_t)f * bp) >> 15;
                hp = m - lp - ((q * bp) >> 14);
                if (hp > 60000) hp = 60000; else if (hp < -60000) hp = -60000;
                bp += ((int32_t)f * hp) >> 15;
                if (bp > 60000) bp = 60000; else if (bp < -60000) bp = -60000;
                lp += ((int32_t)f * bp) >> 15;
                hp = m - lp - ((q * bp) >> 14);
                if (hp > 60000) hp = 60000; else if (hp < -60000) hp = -60000;
                bp += ((int32_t)f * hp) >> 15;
                if (bp > 60000) bp = 60000; else if (bp < -60000) bp = -60000;
            }
            if (lp > 60000) lp = 60000; else if (lp < -60000) lp = -60000;
            s = ((ft == 0u ? lp : ft == 1u ? bp : hp) * amp) >> 15;
            out[2u * i] += s;
            out[2u * i + 1u] += s;
        }
        nz_seed = nzs;
        }
        vo->ph1 = ph1; vo->ph2 = ph2; vo->ph3 = ph3; vo->ph4 = ph4; vo->lp = lp; vo->bp = bp;
        vo->phu[0] = phu[0]; vo->phu[1] = phu[1]; vo->phu[2] = phu[2];
        voice_faded(vo, v);
    }
    VCOST_MARK(NV);
#undef VCOST_MARK
    soundboard(kout);
}

/* ---- 0.8: the piano's soundboard, plate and rim, shared by its voices. The strings drive the bridge; the board
 * answers with its strong low modes and a short, dense wooden ring (a diffusion of allpasses into a damped loop:
 * 80 ms; with the sustain pedal down the undamped strings ring along with it, so the loop holds ~1 s); the iron
 * plate adds a faint metallic ring; the board radiates the lowest notes weakly (a high-pass), left and right a
 * little apart */
#ifdef DINGHY_HOST
#define POOL_SB
#else
#define POOL_SB __attribute__((section(".pool")))
#endif
#define SB1 113u
#define SB2 337u
#define SB3 761u
#define SB4 1201u
static int16_t sb1[SB1] POOL_SB, sb2[SB2] POOL_SB, sb3[SB3] POOL_SB, sb4[SB4] POOL_SB;
static uint16_t sbi1, sbi2, sbi3, sbi4;
static int32_t sb_mode[3][2], sb_plate[2][2], sb_lp, sb_idle, sb_dcl, sb_dcr;
static void soundboard(int32_t *out)
{
    static const int32_t SBMF[3] = {1846, 4245, 9590}, SBMQ[3] = {5461, 4096, 6553};   /* 105, 240, 545 Hz; Q 6, 8, 5 */
    static const int32_t SBPF[2] = {19650, 41820}, SBPQ[2] = {546, 546};               /* the plate: 1.1, 2.4 kHz */
    uint32_t i, k;
    int32_t fb = pedal ? 31800 : 26000;         /* the board's loop: ~80 ms, ~1 s with the pedal */
    if (!pbus_on) { if (++sb_idle > 2000u) return; } else sb_idle = 0;   /* (asleep after ~45 s of no piano) */
    for (i = 0; i < BLK; i++) {
        int32_t x = pbus[i] >> 1, y = 0, a, d, wl, wr;
        pbus[i] = 0;
        for (k = 0; k < 3u; k++) {              /* the board's low modes (Chamberlin band-passes) */
            sb_mode[k][0] += (SBMF[k] * sb_mode[k][1]) >> 15;
            sb_mode[k][1] += (SBMF[k] * (x - sb_mode[k][0] - ((SBMQ[k] * sb_mode[k][1]) >> 15))) >> 15;
            y += sb_mode[k][1] >> 1;
        }
        for (k = 0; k < 2u; k++) {              /* the plate */
            sb_plate[k][0] += (SBPF[k] * sb_plate[k][1]) >> 15;
            sb_plate[k][1] += (SBPF[k] * (x - sb_plate[k][0] - ((SBPQ[k] * sb_plate[k][1]) >> 15))) >> 15;
            y += sb_plate[k][1] >> 4;
        }
        /* the wood: three allpasses (g 0.6) into a damped loop */
        a = x;
        d = sb1[sbi1]; sb1[sbi1] = msat16(a + ((d * 19661 + 16384) >> 15)); a = d - ((a * 19661 + 16384) >> 15); if (++sbi1 >= SB1) sbi1 = 0;
        d = sb2[sbi2]; sb2[sbi2] = msat16(a + ((d * 19661 + 16384) >> 15)); a = d - ((a * 19661 + 16384) >> 15); if (++sbi2 >= SB2) sbi2 = 0;
        wl = a;
        d = sb3[sbi3]; sb3[sbi3] = msat16(a + ((d * 19661 + 16384) >> 15)); a = d - ((a * 19661 + 16384) >> 15); if (++sbi3 >= SB3) sbi3 = 0;
        d = sb4[sbi4];
        sb_lp += ((d - sb_lp) * 12000 + 16384) >> 15;   /* (wood: the highs die first) */
        sb4[sbi4] = msat16(a + ((sb_lp * fb + 16384) >> 15));
        if (++sbi4 >= SB4) sbi4 = 0;
        wr = a + d;
        wl = y + ((wl + d) >> 2); wr = y + (wr >> 2);
        sb_dcl += wl - sb_dcl / 128; sb_dcr += wr - sb_dcr / 128;   /* the radiation: little below ~55 Hz (and no DC) */
        out[2u * i] += wl - sb_dcl / 128;
        out[2u * i + 1u] += wr - sb_dcr / 128;
    }
    pbus_on = 0;
}

/* ================================================================ the metronome (audio interrupt) */
static volatile uint32_t met_run, met_inc;      /* met_inc: cycles per frame, Q40 */
static volatile uint32_t met_restart, met_resync;
static volatile uint8_t met_n[NLAYER], met_vol[NLAYER], met_ref;
static volatile uint32_t met_tinc[NLAYER];      /* the layer's pitch */
static volatile uint32_t met_hits[NLAYER], met_frac;   /* to the main loop: a hit count per layer, where the cycle is */
static volatile uint8_t met_idx[NLAYER];
static uint64_t met_ph;
static uint32_t met_last[NLAYER];
static struct { uint32_t ph, inc; int32_t amp; uint8_t sh; } click[NLAYER];
static int32_t tick_amp, tick_prev;
static uint8_t tick_sh;
static volatile uint8_t met_drums;              /* 1.7, main: the metronome on the drums (FADER BANK on METRO) */
static volatile uint32_t met_dhits;

static void met_render(int32_t *out, uint32_t n)
{
    uint32_t i, l, run = met_run;
    int32_t hit_at[NLAYER];
    uint32_t hit_c[NLAYER];
    if (met_restart) {
        met_restart = 0;
        met_ph = 0;
        for (l = 0; l < NLAYER; l++) met_last[l] = 0xFFFFFFFFu;
    }
    if (met_resync) {                           /* N changed while running: no double hit */
        met_resync = 0;
        for (l = 0; l < NLAYER; l++) met_last[l] = (uint32_t)(((met_ph >> 20) * met_n[l]) >> 20);
    }
    /* 0.6: where the hits fall is worked out once a buffer (64-bit maths), not every sample */
    for (l = 0; l < NLAYER; l++) {
        uint32_t nn = met_n[l];
        hit_at[l] = -1;
        if (!run || !nn) continue;
        if ((uint32_t)((((met_ph + (uint64_t)met_inc * n) >> 20) * nn) >> 20) == met_last[l]) continue;
        for (i = 0; i < n; i++) {               /* (a hit in this buffer: find the sample) */
            uint32_t c = (uint32_t)((((met_ph + (uint64_t)met_inc * i) >> 20) * nn) >> 20);
            if (c != met_last[l]) { hit_at[l] = (int32_t)i; hit_c[l] = c; break; }
        }
    }
    if (!run && tick_amp <= 0 && click[0].amp <= 0 && click[1].amp <= 0 && click[2].amp <= 0 && click[3].amp <= 0) {
        met_frac = (uint32_t)(met_ph >> 8);
        return;                                 /* silent and stopped: nothing to do */
    }
    for (i = 0; i < n; i++) {
        int32_t s = 0;
        for (l = 0; l < NLAYER; l++) {
            if (hit_at[l] == (int32_t)i) {
                uint32_t nn = met_n[l], c = hit_c[l], idx = c % nn, acc = idx == 0u;
                met_last[l] = c;
                if (met_drums) {                /* 1.7: the drum kit plays it: each layer its drum, the first beat its
                                                   accent; started at this sample in the next buffer (a steady delay of
                                                   one buffer, no jitter) */
                    static const uint8_t MD[NLAYER][2] = {{0, 8}, {1, 3}, {2, 9}, {7, 12}};   /* accent / beat: KICK CH, SNARE RIM, CLAP OH, COW CLAVE */
                    uint32_t d = MD[l][acc ? 0 : 1], vel = ((acc ? 120u : 85u) * met_vol[l]) >> 7;
                    if (vel) { drum_dp[d] = 0; drum_start(d, vel); dv[d].wait = i; met_dhits++; }
                } else {
                    click[l].ph = 0;
                    click[l].inc = met_tinc[l];
                    click[l].amp = ((acc ? 11000 : 7000) * (int32_t)met_vol[l] >> 7) << 9;   /* Q24 */
                    click[l].sh = acc ? 12 : 11;   /* decay: 93 / 46 ms */
                    if (l == met_ref) { tick_amp = ((acc ? 6000 : 3500) * (int32_t)met_vol[l] >> 7) << 9; tick_sh = acc ? 8 : 7; }
                }
                met_idx[l] = (uint8_t)idx;
                met_hits[l]++;
            }
            if (click[l].amp <= 0) continue;
            click[l].ph += click[l].inc;
            s += (sine(click[l].ph) * (click[l].amp >> 9)) >> 15;
            click[l].amp -= (click[l].amp >> click[l].sh) + 1;
        }
        if (tick_amp > 0) {                     /* a high noise tick: white noise, differenced */
            int32_t nz;
            nz_seed = nz_seed * 1664525u + 1013904223u;
            nz = (int32_t)nz_seed >> 17;
            s += (((nz - tick_prev) >> 1) * (tick_amp >> 9)) >> 15;
            tick_prev = nz;
            tick_amp -= (tick_amp >> tick_sh) + 1;
        }
        out[2u * i] += s;
        out[2u * i + 1u] += s;
    }
    if (run) met_ph += (uint64_t)met_inc * n;
    met_frac = (uint32_t)(met_ph >> 8);
}

static volatile uint32_t lp_clock;

/* ================================================================ effects on the synth (audio interrupt) */
#ifdef DINGHY_HOST
#define POOL
#else
#define POOL __attribute__((section(".pool")))
#endif
/* the chain: DRIVE -> WAH -> PHASER (mono) -> CHORUS -> DELAY -> REVERB (stereo). The synth is mono until the chorus.
 * 2.1: the effects themselves are ob_fx.h, the ours-blanc effects every ours-blanc app shares (moved there as they
 * were: the same sound bit for bit, tests/fx_golden.c). Here: what feeds them (the keys, the loop, the drone). */
#define OBFX_FCOEF FCOEF
#define OBFX_LFOINC LFOINC
#define OBFX_FIXED_RATE                           /* 44.1 kHz: no rate scaling, no 64-bit division */
#define OBFX_LFO_DIV BLK
#define OBFX_POOL POOL                            /* the room's lines in the pool RAM (as ever) */
#define OBFX_LINES_VAR fxlines
#include "ob_fx.h"
typedef char obfx_knobs_check[((int)NFX == (int)OBFX_NFX && (int)F_RMIX == (int)OBFX_RMIX && (int)NSH == (int)OBFX_NSH && (int)NEQ == (int)OBFX_NEQ && (int)NDL == (int)OBFX_NDL && BLK == 32u) ? 1 : -1];
static obfx_room_t fxroom;                       /* CHORUS, DELAY, REVERB: the room's state (its lines: fxlines, POOL) */
static volatile uint8_t fx_run;                  /* main: 1 = process (set after the buffers are cleared) */
static volatile const uint8_t *FXP = FX_DEF;     /* main points it at the edit buffer's */
static volatile const uint8_t *FXL = FX_DEF;     /* 1.6: the loop's (lp_fx) */
static volatile const uint8_t *SHP = SH_DEF, *SHL = SH_DEF;   /* 1.6: SHIMMER's knobs: the keys', the loop's */
static volatile uint8_t fxk_on, fxl_on, fx_pin;  /* 1.6: main: the keys' effects on, the loop's on, there is a loop */
static volatile int32_t wah_pedal, lp_wah = 64;  /* main: the mod wheel, 0..127, for WAH PEDAL (1.6: the loop's: as it was) */
static volatile uint32_t fx_bpm = 96;            /* main: the metronome's BPM, for a synced delay */
/* 1.6: DRIVE, WAH and PHASER for the keys (0) and for the loop (1), each its own state; 1.9: the EQ's too */
static obfx_ins_t ins[2];
static obfx_eq_t eqs[2];
static volatile const uint8_t *EQP = EQ_DEF, *EQL = EQ_DEF;
static volatile const uint8_t *DLP = DL_DEF, *DLL = DL_DEF;   /* 2.0: DELAY+: the keys', the loop's (the room: as f) */
#define soft_clip obfx_soft_clip                 /* (the drone's drive) */

#define ROOM_N 11u
#define DUCK_K 2048u                             /* (samples: a multiple of BLK; the gain's step a sample: 32768 / DUCK_K) */
static volatile uint32_t fx_tail;
static uint8_t room_cur[ROOM_N];
static uint32_t room_duck, room_clr, room_sw;
static void fx_clear(void)                       /* main, while fx_run is 0 */
{
    obfx_room_clear(&fxroom, &fxlines, 44100u);
    memset(ins, 0, sizeof ins);
    memset(eqs, 0, sizeof eqs);
    fx_tail = 0; room_duck = room_clr = room_sw = 0;   /* (2.1: nothing ringing, no dip) */
}
static uint32_t delay_frames(uint32_t v) { return obfx_delay_frames(&fxroom, v, fx_bpm); }   /* (the page's ms) */

#include "ob_drone.h"                           /* 1.8: the drone's sound */

/* the keys (out) and, 1.6, the loop (lout, NULL: none) each through their own DRIVE / WAH / PHASER, then into the
 * CHORUS, DELAY and REVERB by their own amounts; the room (rates, times, the reverb's kind and size) is the loop's
 * while there is one with its effects on. Everything is summed into out. */
/* 2.1: the tails. The delay and the reverb keep running while they ring out (fx_tail, in blocks), with nothing
 * more sent in, whatever the next sound sends: a sound without them (or with its effects off) no longer froze the
 * tail in their buffers, to be heard again in bits later (a crackle on a sound change). And when the room changes
 * (another sound: its reverb's kind and size, its delay time ...) while a tail rings, the wet sound dips over
 * ~46 ms, the room changes at the bottom, and comes back over ~46 ms: no jump in the combs' and the delay's reads */
static void room_switch(void)                    /* 2.1: at the bottom of the dip: the reverb's buffers emptied (a longer
                                                    room would read what a shorter one left behind); the delay's over
                                                    the next 16 blocks (room_clr), still silent */
{
    uint32_t i;
    memset(fxlines.pdbuf, 0, sizeof fxlines.pdbuf); memset(fxlines.shbuf, 0, sizeof fxlines.shbuf);
    memset(fxlines.comb, 0, sizeof fxlines.comb); memset(fxlines.ap, 0, sizeof fxlines.ap); memset(fxlines.sp, 0, sizeof fxlines.sp);
    fxroom.sh_out = fxroom.sh_lp = fxroom.sh_dc = 0;
    for (i = 0; i < 4u; i++) fxroom.comb_lp[i] = 0;
    fxroom.rv_hp = fxroom.rv_dcl = fxroom.rv_dcr = 0;
    room_clr = 16u;
}
static void fx_process(int32_t *out, const int32_t *lout, uint32_t n)
{
    const volatile uint8_t *f0 = fx_pin && fxl_on ? FXL : FXP;   /* the room */
    const volatile uint8_t *sh0 = fx_pin && fxl_on ? SHL : SHP;
    const volatile uint8_t *dl0 = fx_pin && fxl_on ? DLL : DLP;   /* 2.0: DELAY+ (the room's) */
    uint8_t f[NFX], sh[NSH], dl[NDL];
    obfx_insk_t kk[2];
    obfx_roomk_t rk;
    uint32_t i, run;
    int32_t drl = (int32_t)dr_live(), dcm = drl ? dr_cm : 0, ddm = drl ? dr_dm : 0, drm = drl ? dr_rm : 0, dg;
    {                                           /* 2.1: the room in use (room_cur: changed at the bottom of a dip) */
        uint8_t rn[ROOM_N];
        rn[0] = f0[F_RTYPE]; rn[1] = f0[F_CRATE]; rn[2] = f0[F_DTIME]; rn[3] = f0[F_DFB]; rn[4] = f0[F_RSIZE];
        rn[5] = f0[F_RTONE]; rn[6] = f0[F_RPRE]; rn[7] = dl0[DL_TYPE]; rn[8] = dl0[DL_TONE]; rn[9] = sh0[S_AMT]; rn[10] = sh0[S_INT];
        if (!fx_tail && !room_duck) memcpy(room_cur, rn, ROOM_N);   /* (nothing ringing: at once) */
        else if (!room_duck && memcmp(room_cur, rn, ROOM_N)) room_duck = 2u * DUCK_K;
        if (room_duck == DUCK_K && !room_sw) { memcpy(room_cur, rn, ROOM_N); room_switch(); room_sw = 1; }
        if (room_clr) {                         /* (the delay: a sixteenth of it a block) */
            uint32_t c = 16u - room_clr, ch = OBFX_DBUF / 16u;
            memset(fxlines.dbl + c * ch, 0, ch * 2u); memset(fxlines.dbr + c * ch, 0, ch * 2u);
            if (c == 15u) { fxroom.d_pl = fxroom.d_pr = fxroom.d_cl = fxroom.d_cr = fxroom.d_in = 0; fxroom.dlp_l = fxroom.dlp_r = 0; }
            room_clr--;
        }
        for (i = 0; i < NFX; i++) f[i] = f0[i];
        f[F_RTYPE] = room_cur[0]; f[F_CRATE] = room_cur[1]; f[F_DTIME] = room_cur[2]; f[F_DFB] = room_cur[3];
        f[F_RSIZE] = room_cur[4]; f[F_RTONE] = room_cur[5]; f[F_RPRE] = room_cur[6];
        dl[DL_TYPE] = room_cur[7]; dl[DL_TONE] = room_cur[8]; sh[S_AMT] = room_cur[9]; sh[S_INT] = room_cur[10];
        dg = room_duck > DUCK_K ? (int32_t)(room_duck - DUCK_K) * 16 : room_duck ? (int32_t)(DUCK_K - room_duck) * 16 : 32768;
    }
    obfx_ins_consts(&kk[0], FXP, fxk_on, wah_pedal, 44100u);
    obfx_ins_consts(&kk[1], FXL, lout && fx_pin && fxl_on, lp_wah, 44100u);
    if (kk[0].on) obfx_eq_consts(&kk[0], EQP, 44100u);   /* 1.9: the EQ, with the effects */
    if (kk[1].on) obfx_eq_consts(&kk[1], EQL, 44100u);
    {   /* what the chorus' and delay's own output sends on: the keys' amounts, or the loop's when the keys' are off */
        const obfx_insk_t *o = kk[0].on ? &kk[0] : &kk[1];
        obfx_room_consts(&fxroom, &rk, f, sh, dl, fx_bpm, o->dmix, o->rmix);
    }
    if (kk[0].dmix || kk[0].rmix || kk[1].dmix || kk[1].rmix || ddm || drm) fx_tail = 44100u * 8u / BLK;   /* 2.1 */
    else if (fx_tail) fx_tail--;
    run = (kk[0].cmix || kk[1].cmix || dcm || fx_tail ? OBFX_RUN_CHORUS : 0u)   /* (2.1: the tails: on empty, ringing out) */
        | (kk[0].dmix || kk[1].dmix || ddm || fx_tail ? OBFX_RUN_DELAY : 0u)
        | (kk[0].rmix || kk[1].rmix || drm || fx_tail ? OBFX_RUN_REVERB : 0u);
    for (i = 0; i < n; i++) {
        int32_t kl = out[2u * i], kr = out[2u * i + 1u], ll = lout ? lout[2u * i] : 0, lr = lout ? lout[2u * i + 1u] : 0;
        int32_t km, lm, ol, or_, cin, din, rin;
        /* ---- DRIVE, WAH, PHASER: each its own (mono when any is on: else the stereo stays) */
        km = (kl + kr) >> 1;
        if (kk[0].any) { km = obfx_ins_step(&ins[0], &kk[0], km); kl = kr = km; }
        lm = (ll + lr) >> 1;
        if (kk[1].any) { lm = obfx_ins_step(&ins[1], &kk[1], lm); ll = lr = lm; }
        /* 1.9: the EQ, after them (it shapes what the drive made too), before the chorus, delay and reverb */
        if (kk[0].eq) { kl = obfx_eq_step(&eqs[0], &kk[0], kl, 0); kr = obfx_eq_step(&eqs[0], &kk[0], kr, 1); km = (kl + kr) >> 1; }
        if (kk[1].eq) { ll = obfx_eq_step(&eqs[1], &kk[1], ll, 0); lr = obfx_eq_step(&eqs[1], &kk[1], lr, 1); lm = (ll + lr) >> 1; }
        ol = kl + ll; or_ = kr + lr;
        /* (32-bit: the levels are under ~40000 here, after bus_level; the mixes Q15 >> 4) */
        cin = ((km >> 1) * (kk[0].cmix >> 4) + (lm >> 1) * (kk[1].cmix >> 4)) >> 10;
        din = ((km >> 1) * (kk[0].dmix >> 4) + (lm >> 1) * (kk[1].dmix >> 4)) >> 10;
        rin = (((kl + kr) >> 2) * (kk[0].rmix >> 4) + ((ll + lr) >> 2) * (kk[1].rmix >> 4)) >> 9;
        if (drl) {                              /* 1.8: the drone: dry, and into the room by its own sends */
            int32_t dl_, dr_, dm;
            drone_tick(&dl_, &dr_);
            dm = (dl_ + dr_) >> 1;
            ol += dl_; or_ += dr_;
            cin += ((dm >> 1) * (dr_cm >> 4)) >> 10;
            din += ((dm >> 1) * (dr_dm >> 4)) >> 10;
            rin += (((dl_ + dr_) >> 2) * (dr_rm >> 4)) >> 9;
        }
        if (room_duck) {                        /* 2.1: the dip: the wet sound alone, down to the bottom and back */
            int32_t wl = 0, wr = 0;
            obfx_room_tick(&fxroom, &rk, cin, din, rin, run, &wl, &wr);
            ol += (wl * (dg >> 3)) >> 12; or_ += (wr * (dg >> 3)) >> 12;
            if (!room_clr) {
                if (room_duck > DUCK_K) dg -= 16; else dg += 16;
                if (dg < 0) dg = 0;
                if (dg > 32768) dg = 32768;
            }
        } else obfx_room_tick(&fxroom, &rk, cin, din, rin, run, &ol, &or_);
        out[2u * i] = ol;
        out[2u * i + 1u] = or_;
    }
    if (room_duck && !room_clr) { room_duck = room_duck > n ? room_duck - n : 0; if (room_duck < DUCK_K) room_sw = 0; }
}

static uint32_t voices_shed;                     /* (the CPU guard's count) */
static volatile int32_t out_pk;                  /* 2.0.1: the loudest sample out since STATUS asked (what is heard at rest) */
static volatile uint32_t cpu_pct;             /* the audio interrupt's share of its time, smoothed (device only) */
static volatile uint32_t cpu_max, cpu_last, cpu_syn_max, cpu_fx_max;             /* 1.6: the highest share of one buffer since the last SysEx STATUS */
/* 1.6: the synth's level before the effects: when many voices pile up (a loop of several layers, a big chord) the
 * mix comes down smoothly (a compressor: down over ~1.5 ms, back up over ~0.3 s, the gain ramped sample by sample),
 * so the effects never clip inside and the limiter after them hardly works (its quick gain steps were heard as a
 * crackle on a dense loop) */
#define BUS_T 16000                              /* the peak the mix is kept under */
static int32_t bus_g = 32767, bus_pk;
static void bus_level(int32_t *k, int32_t *l)
{
    int32_t pk = 0, g0 = bus_g, g1, d;
    uint32_t i;
    for (i = 0; i < 2u * BLK; i++) {
        int32_t x = k[i] + (l ? l[i] : 0);
        x = x < 0 ? -x : x;
        if (x > pk) pk = x;
    }
    bus_pk = pk > bus_pk ? pk : bus_pk - (bus_pk >> 6);   /* (the level: held, falling over ~45 ms) */
    g1 = bus_pk > BUS_T ? (int32_t)(((uint32_t)BUS_T << 15) / (uint32_t)bus_pk) : 32767;
    if (g1 < g0) g1 = g0 + ((g1 - g0) * 3 >> 2);   /* down: most of the way in a block */
    else g1 = g0 + ((g1 - g0) >> 8);            /* up: slowly */
    bus_g = g1;
    if (g0 == 32767 && g1 == 32767) return;
    d = (g1 - g0) / (int32_t)BLK;
    for (i = 0; i < BLK; i++, g0 += d) {       /* (32-bit: the gain Q10, the mix under +-2M) */
        int32_t g = g0 >> 5;
        k[2u * i] = (k[2u * i] * g) >> 10; k[2u * i + 1u] = (k[2u * i + 1u] * g) >> 10;
        if (l) { l[2u * i] = (l[2u * i] * g) >> 10; l[2u * i + 1u] = (l[2u * i + 1u] * g) >> 10; }
    }
}
#ifndef DINGHY_HOST
static void audio_shed(void)                     /* 1.6 (the audio interrupt): the quietest released voice, else the
                                                    oldest held one, fades out (one a block at most) */
{
    uint32_t v, pick = NV, held = NV, oldest = 0xFFFFFFFFu;
    int32_t best = 0x7FFFFFFF;
    for (v = 0; v < NV; v++) {
        voice_t *vo = &voice[v];
        int32_t lv;
        if (vo->fade) continue;
        if (!vo->ast && !vo->aenv && !(vo->eng == ENG_MODEL && mv[v].on)) continue;
        if (vo->gate) { if (vo->age < oldest) { oldest = vo->age; held = v; } continue; }
        lv = vo->eng == ENG_MODEL && mv[v].on ? mv[v].lvl : vo->aenv >> 9;
        if (lv < best) { best = lv; pick = v; }
    }
    if (pick >= NV) pick = held;
    if (pick < NV) { voice[pick].fade = 2; voices_shed++; }
}
#endif
static int32_t lim_g = 32767, lim_min = 32767;   /* the synth's limiter: its gain now; the lowest since asked (tests) */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t b, i;
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_ticks();
#endif
    static int32_t lout[2u * BLK];              /* 1.6: the loop's voices, apart for their own effects (a block at a time: RAM) */
    int lp_on = fx_pin;
#ifndef DINGHY_HOST
    uint32_t t_syn = 0, t_fx = 0, ta;
#endif
    for (b = 0; b + BLK <= n; b += BLK) {
        if (lp_on) memset(lout, 0, sizeof lout);
#ifndef DINGHY_HOST
        ta = fm1_ticks();
#endif
        synth_block(out + 2u * b, lp_on ? lout : out + 2u * b);
#ifndef DINGHY_HOST
        t_syn += fm1_ticks() - ta; ta = fm1_ticks();
#endif
        bus_level(out + 2u * b, lp_on ? lout : 0);
        drone_ctl();                            /* 1.8: the drone (in the effects, or dry here) */
        if (fx_run) fx_process(out + 2u * b, lp_on ? lout : 0, BLK);   /* the synth only: the metronome stays dry */
        else {
            if (lp_on) for (i = 0; i < 2u * BLK; i++) out[2u * b + i] += lout[i];
            if (dr_live()) for (i = 0; i < BLK; i++) {
                int32_t dl, dr_;
                drone_tick(&dl, &dr_);
                out[2u * (b + i)] += dl; out[2u * (b + i) + 1u] += dr_;
            }
        }
#ifndef DINGHY_HOST
        t_fx += fm1_ticks() - ta;
        {                                       /* 1.6: behind schedule in this buffer (the voices, the effects so far
                                                   over 78 % of the time the blocks done should take): a voice fades out
                                                   now, so the buffer ends in time (a late buffer is a crack) */
            uint32_t done = fm1_ticks() - t0, sched = (b + BLK) * 22675u / 1000u * FM1_TICKS_PER_US * 78u / 100u;
            if (done > sched) audio_shed();
        }
#endif
    }
#ifndef DINGHY_HOST
    {                                           /* (1.6: where the time goes, for STATUS: the worst buffer's synth and FX) */
        uint32_t ps = t_syn / FM1_TICKS_PER_US * 100u / (n * 22675u / 1000u), pf = t_fx / FM1_TICKS_PER_US * 100u / (n * 22675u / 1000u);
        if (ps > cpu_syn_max) cpu_syn_max = ps;
        if (pf > cpu_fx_max) cpu_fx_max = pf;
    }
#endif
    {                                           /* 1.1: a limiter on the synth (the metronome after it). Many voices at once (an FM chord's
                                                   attacks all in phase) went over and clipped; now the level comes
                                                   down for the peak (in 32 frames) and back up over ~90 ms */
        uint32_t bb;
        for (bb = 0; bb + 32u <= n; bb += 32u) {
            int32_t pk = 0, need = 32767, g0 = lim_g, g1;
            for (i = 2u * bb; i < 2u * (bb + 32u); i++) { int32_t a = out[i] < 0 ? -out[i] : out[i]; if (a > pk) pk = a; }
            if (pk > 21000) need = (int32_t)(((uint32_t)21000 << 15) / (uint32_t)pk);
            if (need < g0) g1 = need;           /* down: at once (the ramp starts from where it was) */
            else g1 = g0 + ((32767 - g0) >> 7); /* up: slowly */
            lim_g = g1;
            if (g1 < lim_min) lim_min = g1;
            if (g0 == 32767 && g1 == 32767) continue;
            for (i = 0; i < 32u; i++) {
                int32_t g = i < 4u ? g0 + (((g1 - g0) * (int32_t)i) >> 2) : g1;   /* (a 4-sample ramp) */
                if (need < g0 && g < need) g = need;
                out[2u * (bb + i)] = (int32_t)(((int64_t)out[2u * (bb + i)] * (i < 4u && need < g0 ? need : g)) >> 15);
                out[2u * (bb + i) + 1u] = (int32_t)(((int64_t)out[2u * (bb + i) + 1u] * (i < 4u && need < g0 ? need : g)) >> 15);
            }
        }
    }
    drum_render(out, n);                         /* 1.3: the drums, dry, after the synth's limiter */
    sr_tap(out, n);                              /* 1.5: resampling (the synth, the drums; not the metronome) */
    met_render(out, n);
    lp_clock += n;                               /* the looper's clock: frames since power-on */
#ifndef DINGHY_HOST
    {
        uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US, pct = us * 100u / (n * 22675u / 1000u);   /* n frames: n x 22.675 us */
        cpu_pct += ((int32_t)pct * 16 - (int32_t)cpu_pct) / 16;   /* x16 */
        cpu_last = pct;
        if (pct > cpu_max) cpu_max = pct;       /* (1.6: the worst buffer since STATUS asked) */
    }
#endif
    for (i = 0; i < 2u * n; i++) {              /* a soft knee above -2.5 dB */
        int32_t x = out[i], a = x < 0 ? -x : x;
        if (a > out_pk) out_pk = a;
        if (a > 24576) {
            a = 24576 + ((a - 24576) >> 2);
            if (a > 32767) a = 32767;
            out[i] = x < 0 ? -a : a;
        }
    }
}

/* ================================================================ notes (main loop) */
static uint32_t ages;
/* part A is the edit buffer; part B is preset ed_cp, layered with it or below the split note. A mono part has a
 * voice of its own (A: voice 0, B: voice 1; a looper's part: a voice it takes at its first note) and its own list of
 * held notes, oldest first.
 * 1.4: a sound the looper remembers (each recorded note points at one): both parts and how they combine, the drums */
typedef struct { patch_t pt; uint8_t mp[NMP], fm[NFM], ax[NAX], mg[NMG], sp[NSP], eng, glide, vmode, prio; } snd_t;
typedef struct { snd_t s[2]; uint8_t c, cs, cl, dkit; uint8_t dp[16][5]; } lp_snd_t;
static lp_snd_t lp_snd[LP_NSND];
static uint16_t lp_snd_refs[LP_NSND];           /* the events that point at it (0: free) */
#define NHELD 16u
static uint8_t held[NPART][NHELD], nheld[NPART], mono_v[NPART] = {0, 1};
static uint32_t pmode(uint32_t pt)
{
    if (pt >= 2u) return lp_snd[(pt - 2u) / 2u].s[pt & 1u].vmode % 3u;
    return (pt ? set.vmode[set.ed_cp % NPATCH] : set.ed_v) % 3u;
}
static uint32_t pprio(uint32_t pt)
{
    if (pt >= 2u) return lp_snd[(pt - 2u) / 2u].s[pt & 1u].prio % 3u;
    return (pt ? set.prio[set.ed_cp % NPATCH] : set.ed_p) % 3u;
}
static int32_t mono_pick(uint32_t pt)
{
    uint32_t i, pr = pprio(pt);
    int32_t n = -1;
    for (i = 0; i < nheld[pt]; i++)
        if (n < 0 || pr == 0u || (pr == 1u && held[pt][i] < n) || (pr == 2u && held[pt][i] > n)) n = held[pt][i];
    return n;
}
static void mono_sound(uint32_t pt, int32_t n, uint32_t vel, int retrig)
{
    voice_t *vo = &voice[mono_v[pt] % NV];
    vo->note = (uint8_t)n;
    vo->age = ++ages;
    vo->pitch = n << 8;
    vo->part = (uint8_t)pt;
    if (vel) vo->vel = (uint8_t)vel;
    if (retrig) vo->trig++;
    vo->gate = 1;
}
static uint8_t sus_note[128];                    /* 0.8: notes let go while the sustain pedal is down */
static void all_off(void)                       /* the keys' notes off (1.4: not the looper's) */
{
    uint32_t v;
    memset(sus_note, 0, sizeof sus_note);
    for (v = 0; v < NV; v++) if (voice[v].part < 2u) voice[v].gate = 0;
    nheld[0] = nheld[1] = 0;
}
static uint32_t reserved(void)                  /* the voices the mono parts keep for themselves */
{
    uint32_t r = (pmode(0) ? 1u : 0u) | (set.ed_c && pmode(1) ? 2u : 0u), pt;
    for (pt = 2; pt < NPART; pt++)
        if (nheld[pt] && voice[mono_v[pt] % NV].part == pt) r |= 1u << (mono_v[pt] % NV);
    return r;
}
static uint32_t free_voice(uint32_t res)        /* a free voice (the quietest), else the oldest; NV: none */
{
    uint32_t v, pick = NV, best = 0xFFFFFFFFu;
    for (v = 0; v < NV; v++) {
        uint32_t score;
        if (res >> v & 1u) continue;
        score = voice[v].gate ? 0x80000000u + voice[v].age : (uint32_t)voice[v].aenv >> 1;
        if (!voice[v].gate && voice[v].eng == ENG_MODEL && mv[v].on && score < ((uint32_t)mv[v].lvl << 12))
            score = (uint32_t)mv[v].lvl << 12;  /* (1.6: a model voice ringing on its own, the piano's: not "free") */
        if (score < best) { best = score; pick = v; }
    }
    return pick;
}
/* 1.6: a budget for the audio's time, by what each voice costs (measured on the SMK-37 with tools/smk_bench: an
 * analog voice ~4.5 % of the audio interrupt, a piano ~3.5 % while the hammer strikes, an E.PIANO 2.6 %, ...). A
 * new note that would take the voices over it first fades out the quietest released one, else the oldest held one,
 * so two heavy parts layered never make the audio late (it was heard as a crackle) */
static uint32_t voice_cost(uint32_t eng, uint32_t pt, uint32_t v)
{
    if (eng == ENG_ANALOG) {
        const uint8_t *x = PX[pt % NPART];
        return 34u + (x ? (uint32_t)(x[X_UNI] & 3u) * 9u : 0u);
    }
    if (eng == ENG_FM) return 20u;
    if (eng == ENG_SAMPLE) return 10u;
    {
        uint32_t t = v < NV && mv[v].on ? mv[v].type : (PM[pt % NPART] ? ITYPE[PM[pt % NPART][MP_INSTR] % NINSTR] : T_PLUCK);
        return t == T_PIANO ? (v < NV && mv[v].on && !mv[v].hon ? 18u : 60u) : t == T_EP ? 26u : t == T_MODAL ? 20u : t == T_PLUCK ? 15u :
               t == T_REED ? 28u : t == T_VOX ? 22u : 18u;   /* (1.7: up to four reeds; 2.1: the voice) */
    }
}
#define VOICE_BUDGET 700u                        /* (of 1000: the audio interrupt's time for the voices; the effects,
                                                    the drums and the rest take the remainder) */
#define VC_T 17u                                 /* (a thousandth of a block of 32 frames, 725 us, in timer ticks: 17.4) */
static uint32_t voice_budget(uint32_t pt, uint32_t res)   /* -> what the new voice is expected to take */
{
    for (;;) {
        uint32_t v, sum = 0, pick = NV, held_pick = NV, oldest = 0xFFFFFFFFu;
        int32_t best = 0x7FFFFFFF;
        for (v = 0; v < NV; v++) {
            const voice_t *vo = &voice[v];
            int32_t lv;
            if (vo->fade == 2u) continue;
            if (!vo->gate && !vo->ast && !vo->aenv && !(vo->eng == ENG_MODEL && mv[v].on)) continue;
#ifndef DINGHY_HOST
            sum += vcost[v] ? vcost[v] : voice_cost(vo->eng, vo->part, v) * VC_T;
#else
            sum += voice_cost(vo->eng, vo->part, v) * VC_T;
#endif
            if (res >> v & 1u) continue;
            if (vo->gate) { if (vo->age < oldest) { oldest = vo->age; held_pick = v; } continue; }
            lv = vo->eng == ENG_MODEL && mv[v].on ? mv[v].lvl : vo->aenv >> 9;
            if (lv < best) { best = lv; pick = v; }
        }
        {
            uint32_t want = voice_cost(PENG[pt % NPART], pt, NV) * VC_T;
#ifndef DINGHY_HOST
            if (pcost[pt % NPART]) want = pcost[pt % NPART];   /* (what a voice of this part took lately) */
#endif
            sum += dr_cost() * VC_T;           /* (1.8: the drone's share) */
            if (sum + want <= VOICE_BUDGET * VC_T) return want;
            if (pick >= NV) pick = held_pick;
            if (pick >= NV) return want;
        }
        voice[pick].fade = 2;                   /* (out over a block; it no longer counts) */
        voices_shed++;
    }
}
static void part_play(uint32_t pt, uint32_t note, uint32_t vel)
{
    uint32_t v, pick, res = reserved(), m = pmode(pt);
    if (m) {
        int32_t was = nheld[pt] ? mono_pick(pt) : -1, now;
        if (pt >= 2u && (was < 0 || voice[mono_v[pt] % NV].part != pt)) {   /* a looper's mono part: a voice of its own
                                                                                   while it is held */
            {
                uint32_t want = voice_budget(pt, res);
                if ((pick = free_voice(res)) >= NV) return;
                vcost[pick] = (uint16_t)(want > 65535u ? 65535u : want);   /* (counted at once: a chord's next notes see it) */
            }
            mono_v[pt] = (uint8_t)pick;
            voice[pick].part = (uint8_t)pt;
            voice[pick].gate = 0; voice[pick].note = 255u;
            was = -1;
        }
        for (v = 0; v < nheld[pt]; v++) if (held[pt][v] == note) break;   /* (the same note twice: once) */
        if (v == nheld[pt]) {
            if (nheld[pt] == NHELD) { for (v = 1; v < NHELD; v++) held[pt][v - 1u] = held[pt][v]; nheld[pt]--; }
            held[pt][nheld[pt]++] = (uint8_t)note;
        }
        now = mono_pick(pt);
        if (was < 0) mono_sound(pt, now, vel, 1);           /* from silence: always a new attack */
        else if (now != was) mono_sound(pt, now, m == 1u ? vel : 0u, m == 1u);   /* MONO restarts, LEGATO slides */
        return;
    }
    {
        uint32_t want = voice_budget(pt, res);
        if ((pick = free_voice(res)) >= NV) return;
        vcost[pick] = (uint16_t)(want > 65535u ? 65535u : want);   /* (counted at once: a chord's next notes see it) */
    }
    voice[pick].note = (uint8_t)note;
    voice[pick].age = ++ages;
    voice[pick].pitch = (int32_t)note << 8;
    voice[pick].vel = (uint8_t)vel;
    voice[pick].part = (uint8_t)pt;
    voice[pick].trig++;
    voice[pick].gate = 1;
}
static void part_stop(uint32_t pt, uint32_t note)
{
    uint32_t v, pick = NV, best = 0xFFFFFFFFu;
    if (pmode(pt)) {
        int32_t was = nheld[pt] ? mono_pick(pt) : -1, now;
        for (v = 0; v < nheld[pt]; v++)
            if (held[pt][v] == note) { for (; v + 1u < nheld[pt]; v++) held[pt][v] = held[pt][v + 1u]; nheld[pt]--; break; }
        if (!nheld[pt]) { if (voice[mono_v[pt] % NV].part == pt) voice[mono_v[pt] % NV].gate = 0; return; }
        now = mono_pick(pt);
        if (now != was && voice[mono_v[pt] % NV].part == pt) mono_sound(pt, now, 0, 0);   /* back to a note still held: no
                                                                                                new attack */
        return;
    }
    for (v = 0; v < NV; v++)
        if (voice[v].gate && voice[v].part == pt && voice[v].note == note && voice[v].age < best) { best = voice[v].age; pick = v; }
    if (pick < NV) voice[pick].gate = 0;
}
static uint32_t blevel(uint32_t vel) { uint32_t x = vel * set.ed_cl / 100u; return x < 1u ? 1u : x > 127u ? 127u : x; }
static void stop_now(uint32_t note);
static void lp_live(uint32_t note, uint32_t vel);
static void play(uint32_t note, uint32_t vel)
{
    if (note > 127u || !vel) return;
    if (sus_note[note]) { sus_note[note] = 0; stop_now(note); lp_live(note, 0); }   /* (held by the pedal, struck again) */
    switch (set.ed_c % 3u) {
    case 1: part_play(0, note, vel); part_play(1, note, blevel(vel)); break;   /* LAYER */
    case 2:                                     /* SPLIT: part B below the split note */
        if (note < set.ed_cs) part_play(1, note, blevel(vel)); else part_play(0, note, vel);
        break;
    default: part_play(0, note, vel);
    }
}
static void stop_now(uint32_t note)
{
    part_stop(0, note);
    if (set.ed_c) part_stop(1, note);
}
static void stop(uint32_t note)
{
    if (note > 127u) return;
    if (pedal) { sus_note[note] = 1; return; }  /* the sustain pedal: the note goes on */
    stop_now(note);
}
static void pedal_set(int down)                 /* MIDI CC64 */
{
    uint32_t n;
    pedal = (uint8_t)(down != 0);
    if (!pedal)
        for (n = 0; n < 128u; n++) if (sus_note[n]) { sus_note[n] = 0; stop_now(n); lp_live(n, 0); }   /* (1.4: the
                                                                                    looper takes the note off here) */
}
static int sounding(uint32_t note)
{
    uint32_t v;
    for (v = 0; v < NV; v++)
        if (voice[v].gate && voice[v].note == note) return 1;
    return 0;
}
static uint32_t glide_of(uint32_t g) { return g ? ENVC[(g * 3u) / 4u + 16u] : 0u; }   /* about 10 ms .. 1.4 s */
static void voice_apply(void)                   /* both parts to the interrupt (cheap: every pass) */
{
    uint32_t b = set.ed_cp % NPATCH;
    PP[0] = set.ed.p; PM[0] = set.ed_mp; PENG[0] = set.ed_e % NENG; PGL[0] = glide_of(set.ed_g);
    PP[1] = set.pt[b].p; PM[1] = set.mp[b]; PENG[1] = set.eng[b] % NENG; PGL[1] = glide_of(set.glide[b]);
    PF[0] = set.ed_fm; PF[1] = set.fm[b];
    PX[0] = set.ed_ax; PX[1] = set.ax[b];
    PG[0] = set.ed_mg; PG[1] = set.mg[b];
    PS[0] = set.ed_sp; PS[1] = set.sp[b];
}
/* ---- 1.4: the looper's sounds. snd_take: what the keys play now; snd_parts: a remembered sound to its two parts */
static void snd_take(lp_snd_t *d)
{
    uint32_t b = set.ed_cp % NPATCH;
    memset(d, 0, sizeof *d);
    d->s[0].pt = set.ed; memcpy(d->s[0].mp, set.ed_mp, NMP); memcpy(d->s[0].fm, set.ed_fm, NFM);
    memcpy(d->s[0].ax, set.ed_ax, NAX); memcpy(d->s[0].mg, set.ed_mg, NMG); memcpy(d->s[0].sp, set.ed_sp, NSP);
    d->s[0].eng = set.ed_e % NENG; d->s[0].glide = set.ed_g; d->s[0].vmode = set.ed_v % 3u; d->s[0].prio = set.ed_p % 3u;
    d->c = set.ed_c % 3u;
    if (d->c) {                                 /* (part B only when it plays: an unused one never tells two apart) */
        d->s[1].pt = set.pt[b]; memcpy(d->s[1].mp, set.mp[b], NMP); memcpy(d->s[1].fm, set.fm[b], NFM);
        memcpy(d->s[1].ax, set.ax[b], NAX); memcpy(d->s[1].mg, set.mg[b], NMG); memcpy(d->s[1].sp, set.sp[b], NSP);
        d->s[1].eng = set.eng[b] % NENG; d->s[1].glide = set.glide[b]; d->s[1].vmode = set.vmode[b] % 3u;
        d->s[1].prio = set.prio[b] % 3u;
        d->cs = set.ed_cs; d->cl = set.ed_cl;
    }
    d->dkit = set.dkit; memcpy(d->dp, set.dp, sizeof d->dp);
}
static void snd_parts(uint32_t i)
{
    uint32_t j;
    for (j = 0; j < 2u; j++) {
        uint32_t pt = 2u + 2u * i + j;
        const snd_t *x = &lp_snd[i].s[j];
        PP[pt] = x->pt.p; PM[pt] = x->mp; PF[pt] = x->fm; PX[pt] = x->ax; PG[pt] = x->mg; PS[pt] = x->sp;
        PENG[pt] = x->eng % NENG; PGL[pt] = glide_of(x->glide);
    }
}
static int snd_sounding(uint32_t i)             /* a voice of its parts still rings (a release, a string) */
{
    uint32_t v;
    for (v = 0; v < NV; v++)
        if ((voice[v].part - 2u) / 2u == i && voice[v].part >= 2u && (voice[v].gate || voice[v].ast || voice[v].aenv)) return 1;
    return 0;
}
static void snd_play(uint32_t i, uint32_t note, uint32_t vel)   /* a remembered sound: as play() for the keys */
{
    const lp_snd_t *d = &lp_snd[i];
    uint32_t a = 2u + 2u * i, bv = vel * d->cl / 100u;
    if (note > 127u || !vel) return;
    bv = bv < 1u ? 1u : bv > 127u ? 127u : bv;
    switch (d->c % 3u) {
    case 1: part_play(a, note, vel); part_play(a + 1u, note, bv); break;
    case 2: if (note < d->cs) part_play(a + 1u, note, bv); else part_play(a, note, vel); break;
    default: part_play(a, note, vel);
    }
}
static void snd_stop(uint32_t i, uint32_t note)
{
    uint32_t a = 2u + 2u * i;
    if (note > 127u) return;
    part_stop(a, note);
    if (lp_snd[i].c % 3u) part_stop(a + 1u, note);
}
static int quiet(void)
{
    uint32_t v;
    for (v = 0; v < NV; v++)
        if (voice[v].gate || voice[v].ast) return 0;
    return !met_run;
}

/* ================================================================ presets: the model engine's defaults */
static void instr_apply(uint8_t *mp, uint8_t *p, uint32_t in)   /* an instrument's knobs and faders as it ships */
{
    uint32_t i;
    in %= NINSTR;
    mp[MP_INSTR] = (uint8_t)in;
    for (i = 1; i < NMP; i++) mp[i] = IDEF[in][i - 1u];
    for (i = 0; i < 4u; i++) p[P_AA + i] = IDEF[in][NMP - 1u + i];
}
/* the factory USER presets 9-16: instrument, combination, part B, split note / B level */
static const uint8_t FACT_M[8][4] = {{I_GUITAR, 0, 2, 100}, {I_EPIANO, 0, 2, 100}, {I_PIANO, 0, 2, 100},
                                     {I_MARIMBA, 0, 2, 100}, {I_FLUTE, 0, 2, 100}, {I_VIOLIN, 0, 2, 100},
                                     {I_PIANO, 1, 2, 70}, {I_EPIANO, 2, 0, 60}};
/* BASS after the note "分厚いベース" (pain_modulation): saw + a sine at the same pitch + the sub, LP12 at 1.1 kHz,
 * resonance about half, the filter envelope 5 ms / 304 ms / 0, key tracking -20 % (the low notes brighter), the amp
 * 5 ms / full sustain / 31 ms, mono with glide, four unison voices a little apart, a warm saturation */
static const uint8_t FACT_AX0[NAX] = {4, 24, 3, 38, 51, 0, 45};
/* 1.2, Minimoog-style: LEAD three saws (OSC3 an octave down), the ladder well into its emphasis, a third of the
 * key tracking, a little overload; BRASS a slow contour opening the ladder, OSC3 a pulse */
static const uint8_t FACT_AX1[NAX] = {1, 24, 0, 40, 85, 3, 30}, FACT_MG1[NMG] = {120, 1, 12, 96, 0, 0, 0};
static const uint8_t FACT_AX3[NAX] = {1, 24, 0, 40, 96, 3, 22}, FACT_MG3[NMG] = {120, 2, 24, 64, 0, 0, 0};
static void fx_set(uint8_t *fx, const uint8_t *kv, uint32_t n)   /* pairs: param, value */
{
    uint32_t i;
    memcpy(fx, FX_DEF, NFX);
    fx[F_CHO] = 0; fx[F_DMIX] = 0; fx[F_RMIX] = 0;
    for (i = 0; i + 1u < n; i += 2u) fx[kv[i]] = kv[i + 1u];
}
static void fx_factory(uint32_t i, uint8_t *fx, uint8_t *on)   /* each factory sound's effects */
{
    static const uint8_t K[NPATCH][13] = {
        {F_DRV, 1, F_GAIN, 35, F_TONE, 70, 0xFF},                                   /* BASS: warm saturation */
        {F_DTIME, 3, F_DFB, 45, F_DMIX, 35, F_RTYPE, 2, F_RMIX, 30, 0xFF},          /* LEAD: dotted 1/8 delay, plate */
        {F_CHO, 60, F_CRATE, 25, F_RTYPE, 1, F_RSIZE, 90, F_RMIX, 60, 0xFF},       /* PAD: chorus, long hall */
        {F_RTYPE, 0, F_RSIZE, 60, F_RMIX, 35, 0xFF},                                /* BRASS: room */
        {F_DTIME, 2, F_DFB, 40, F_DMIX, 30, F_RTYPE, 2, F_RMIX, 35, 0xFF},          /* PLUCK: 1/8 delay, plate */
        {F_DRV, 2, F_GAIN, 30, F_TONE, 60, 0xFF},                                   /* WOBBLE: distortion */
        {F_RTYPE, 1, F_RMIX, 50, 0xFF},                                             /* FLUTE: hall */
        {F_CHO, 50, F_RTYPE, 1, F_RSIZE, 85, F_RMIX, 55, 0xFF},                     /* STRINGS: chorus, hall */
        {F_RTYPE, 0, F_RMIX, 30, 0xFF},                                             /* GUITAR: room */
        {F_PH, 50, F_PRATE, 30, F_RTYPE, 0, F_RMIX, 30, 0xFF},                      /* E.PIANO: phaser, room */
        {F_RTYPE, 1, F_RMIX, 40, 0xFF},                                             /* PIANO: hall */
        {F_RTYPE, 0, F_RMIX, 35, 0xFF},                                             /* MARIMBA: room */
        {F_RTYPE, 1, F_RMIX, 50, 0xFF},                                             /* FLUTE: hall */
        {F_RTYPE, 1, F_RSIZE, 80, F_RMIX, 50, 0xFF},                                /* VIOLIN: hall */
        {F_CHO, 40, F_RTYPE, 1, F_RMIX, 45, 0xFF},                                  /* PIANO + PAD */
        {F_CHO, 40, F_RTYPE, 0, F_RMIX, 30, 0xFF}};                                 /* E.PIANO / BASS */
    uint32_t n = 0;
    while (K[i % NPATCH][n] != 0xFFu) n += 2u;
    fx_set(fx, K[i % NPATCH], n);
    *on = 1;
}
static void factory_slot(uint32_t i)            /* preset i back to how it ships */
{
    set.pt[i] = i < 8u ? FACTORY[i] : INIT;
    voice_default(i);
    set.eng[i] = 0; set.cmode[i] = 0; set.cpart[i] = 2; set.csplit[i] = 60; set.clevel[i] = 100;
    instr_apply(set.mp[i], set.pt[i].p, I_GUITAR);
    set.pt[i] = i < 8u ? FACTORY[i] : INIT;     /* (the analog presets keep their own faders) */
    if (i >= 8u) {
        const uint8_t *f = FACT_M[i - 8u];
        set.eng[i] = 1;
        instr_apply(set.mp[i], set.pt[i].p, f[0]);
        set.cmode[i] = f[1]; set.cpart[i] = f[2];
        if (f[1] == 2u) set.csplit[i] = f[3]; else set.clevel[i] = f[3];
    }
    memcpy(set.ax[i], i == 0u ? FACT_AX0 : i == 1u ? FACT_AX1 : i == 3u ? FACT_AX3 : AX_DEF, NAX);
    memcpy(set.mg[i], i == 1u ? FACT_MG1 : i == 3u ? FACT_MG3 : MG_DEF, NMG);
    memcpy(set.psh[i], SH_DEF, NSH);            /* (1.6) */
    fx_factory(i, set.pfx[i], &set.pfxon[i]);
    fm_apply(set.fm[i], 0, 0);                  /* (the FM knobs: the first voice, until ENGINE is set to FM) */
}
static void mg_defaults(int moved_banks)         /* 1.2's fields on an older save: the presets keep their sound */
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) memcpy(set.mg[i], MG_DEF, NMG);
    for (i = 1; i < 4u; i += 2u) {              /* LEAD and BRASS as they shipped (and not saved over): the new ones */
        const patch_t *o = i == 1u ? &OLD_LEAD : &OLD_BRASS;
        if (!memcmp(&set.pt[i], o, sizeof *o) && !set.eng[i] && !set.cmode[i]) factory_slot(i);
    }
    memcpy(set.ed_mg, set.mg[set.cur % NPATCH], NMG);
    if (!set.ed_dirty) recall(set.cur % NPATCH);
    if (moved_banks && set.bank >= BK_D) set.bank++;   /* (BANK D came in before VOICE) */
}
static void fm_check(uint8_t *fm)               /* (a save's FM knobs, in range) */
{
    uint32_t i;
    fm[FM_VOICE] %= NFMV; fm[FM_ALGO] %= NALGO;
    fm[FM_R1] %= NFMR; fm[FM_R2] %= NFMR; fm[FM_R3] %= NFMR; fm[FM_R4] %= NFMR;
    for (i = 0; i < NFM; i++) if (fm[i] > 127u) fm[i] = 64;
}
static void fm_defaults(void)                   /* 1.0's fields on an older save */
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) fm_apply(set.fm[i], 0, 0);
    memcpy(set.ed_fm, set.fm[set.cur % NPATCH], NFM);
}
static void model_defaults(void)                /* 0.5's fields, on a save from before it: USER presets still as they
                                                   shipped become the new instrument presets; the others keep their sound */
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) {
        int untouched = i >= 8u && !memcmp(&set.pt[i], &INIT, sizeof INIT) && !set.vmode[i] && !set.glide[i];
        uint8_t keep[NP];
        memcpy(keep, set.pt[i].p, NP);
        if (untouched) { factory_slot(i); continue; }
        set.eng[i] = 0; set.cmode[i] = 0; set.cpart[i] = 2; set.csplit[i] = 60; set.clevel[i] = 100;
        instr_apply(set.mp[i], set.pt[i].p, I_GUITAR);
        memcpy(set.pt[i].p, keep, NP);
    }
    set.ed_e = set.eng[set.cur % NPATCH]; memcpy(set.ed_mp, set.mp[set.cur % NPATCH], NMP);
    set.ed_c = 0; set.ed_cp = 2; set.ed_cs = 60; set.ed_cl = 100;
    set.view = 0;
}
static void v6_defaults(uint32_t old_bank)      /* 0.6's fields on an older save: the presets keep their sound */
{
    uint32_t i, k;
    uint8_t fx[NFX];
    for (i = 0; i < 7u; i++) if (set.fx[i] > 127u) set.fx[i] = FX_OLD_DEF[i];
    memcpy(fx, FX_DEF, NFX);                    /* the old effects (one set for all) -> every preset's */
    fx[F_CHO] = set.fx[0]; fx[F_CRATE] = set.fx[1]; fx[F_DTIME] = (uint8_t)(6u + set.fx[2] * 121u / 127u);
    fx[F_DFB] = set.fx[3]; fx[F_DMIX] = set.fx[4]; fx[F_RSIZE] = set.fx[5]; fx[F_RMIX] = set.fx[6];
    fx[F_RTYPE] = 1; fx[F_RPRE] = 0;
    for (i = 0; i < NPATCH; i++) {
        memcpy(set.ax[i], AX_DEF, NAX);
        memcpy(set.pfx[i], fx, NFX);
        set.pfxon[i] = set.fx_on & 1u;
    }
    if (!memcmp(&set.pt[0], &OLD_BASS, sizeof OLD_BASS) && !set.eng[0] && !set.cmode[0])
        factory_slot(0);                        /* BASS as it shipped: the new BASS */
    k = set.cur % NPATCH;
    memcpy(set.ed_ax, set.ax[k], NAX); memcpy(set.ed_fx, set.pfx[k], NFX); set.ed_fxon = set.pfxon[k];
    if (k == 0u && !set.ed_dirty) recall(0);
    set.bank = (uint8_t)(old_bank == 2u ? BK_VOICE - 1u : old_bank == 3u ? BK_FX1 - 1u : old_bank);   /* (1.1's numbers:
                                                                      mg_defaults moves them on) */
    set.master = 90;
}
static const char *slot_name(uint32_t i)        /* a preset's name: its instrument, else the factory name */
{
    i %= NPATCH;
    if (set.eng[i] == ENG_FM) return FMVNAME[set.fm[i][FM_VOICE] % NFMV];
    if (set.eng[i]) return INAME[set.mp[i][MP_INSTR] % NINSTR];
    return SLOTN[i];
}
static const char *ed_name(void)
{
    if (set.ed_e == ENG_FM) return FMVNAME[set.ed_fm[FM_VOICE] % NFMV];
    if (set.ed_e == ENG_SAMPLE) return set.ed_sp[SP_SMP] < sbank.n ? sbank.e[set.ed_sp[SP_SMP]].name : "NO SAMPLE";
    if (set.ed_e) return INAME[set.ed_mp[MP_INSTR] % NINSTR];
    return SLOTN[set.cur % NPATCH];
}

/* ================================================================ metronome settings -> the interrupt */
static const uint8_t PRESETS[8][NLAYER] = {{2, 3, 0, 0}, {4, 3, 0, 0}, {4, 5, 0, 0}, {4, 3, 5, 0},
                                            {2, 3, 5, 0}, {4, 7, 0, 0}, {3, 4, 5, 0}, {1, 3, 4, 5}};
static const char *const F0NAME[5] = {"C3", "E3", "G3", "A3", "C4"};
static const uint8_t NRGB[13][3] = {{0, 0, 0}, {0x5B, 0x86, 0xE0}, {0x9A, 0xA3, 0xB3}, {0xF2, 0xC2, 0x30},
    {0xF0, 0x50, 0x3F}, {0x3D, 0xBB, 0x80}, {0x98, 0x77, 0xD8}, {0xF5, 0x8C, 0x3A}, {0x2D, 0xB7, 0xBF},
    {0xE6, 0x5B, 0x9F}, {0x94, 0xB8, 0x3A}, {0xC9, 0x82, 0x57}, {0x73, 0x81, 0xF0}};   /* the web app's colours */
#define NCOL(n) RGB(NRGB[n][0], NRGB[n][1], NRGB[n][2])

static uint32_t ref_n(void) { return set.n[set.ref] ? set.n[set.ref] : (set.n[0] ? set.n[0] : 1u); }

static uint32_t layer_inc(uint32_t n)           /* base x N, or the nearest equal-tempered note */
{
    uint32_t t = F0INC[set.f0 % 5u] * n, best = 0, bd = 0xFFFFFFFFu;
    int32_t m;
    if (!set.snap) return t;
    for (m = 0; m <= 131; m++) {
        uint32_t x = inc_note(m), d = x > t ? x - t : t - x;
        if (d < bd) { bd = d; best = x; }
    }
    return best;
}

static void met_apply(void)                     /* the settings to the interrupt */
{
    uint32_t l;
    if (set.n[set.ref] == 0) set.ref = 0;
    met_drums = set.msnd;
    met_inc = (uint32_t)set.bpm * 415537u / ref_n();   /* 2^40 / (60 * 44100) = 415537.3 */
    for (l = 0; l < NLAYER; l++) {
        met_tinc[l] = set.n[l] ? layer_inc(set.n[l]) : 0u;
        met_vol[l] = set.vol[l];
    }
    met_ref = set.ref;
    for (l = 0; l < NLAYER; l++) met_n[l] = set.n[l];
    met_resync = 1;
}

/* ================================================================ the screen */
#define C_BG RGB(16, 18, 22)
#define C_INK RGB(236, 238, 242)
#define C_DIMT RGB(110, 114, 124)
#define C_ACC RGB(180, 140, 255)
#define C_TRACK RGB(48, 50, 58)
static char *cat(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *catn(char *p, int32_t v)
{
    char b[12];
    uint32_t n = 0, u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    if (v < 0) *p++ = '-';
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t x, y;
    if (r < 0) return;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r) cv_pset(cx + x, cy + y, c);
}

#include "ob_wire.h"

/* ================================================================ the looper (main loop) */
#define LP_MAX 2048u
enum { LP_EMPTY, LP_ARMED, LP_REC, LP_PLAY, LP_ODUB, LP_STOP };
typedef struct { uint32_t t; uint8_t note, vel, pass; uint8_t layer : 5, snd : 3; } lp_ev_t;   /* 1.4 snd: the sound it plays
                                                                                      with; 1.5: 8 bytes (RAM) */
typedef char lp_ev_check[sizeof(lp_ev_t) == 8u && LP_NSND <= 8u ? 1 : -1];   /* pass: the loop pass it was played in */   /* vel 0 = note off */
static lp_ev_t lp_ev[LP_MAX];
static uint32_t lp_n, lp_len, lp_start, lp_pos, lp_bar;
static uint8_t lp_state, lp_layer, lp_full, lp_pass;
static uint8_t lp_rec_on[128], lp_play_on[LP_NSND][128];   /* notes this take turned on (not yet off); notes the
                                                               looper sounds, per sound */
static uint8_t lp_rec_snd[128], lp_snd_last, lp_snd_full;   /* the sound each held note was taken with */
#define LP_BEND 250u
#define LP_MOD 251u
static uint8_t lp_rec_bv = 127, lp_rec_mv;
static uint32_t lp_wheel_ms;
static void lp_wheels_reset(void) { uint32_t i; for (i = 0; i < 8u; i++) { lp_bendq[i] = 0; lp_modw[i] = 0; } }

/* 1.6: the loop keeps the effects it was recorded with (a copy of the preset's when the first take began): its notes go
 * through their own DRIVE / WAH / PHASER and into the CHORUS, DELAY and REVERB by their own amounts, so another preset
 * for the next layer never changes how the loop sounds (fx_process). The room (the chorus' rate, the delay's time and
 * feedback, the reverb's type, size, tone, pre-delay) is one: the loop's, and the FX knobs for it turn it for both. */
static uint8_t lp_fx[NFX] = {0}, lp_fxon, lp_sh[NSH] = {60, 0}, lp_eq[NEQ] = {64, 64, 64, 64}, lp_dl[NDL] = {0, 55};
static int lp_fx_pinned(void);

static uint32_t met_bar(void)                   /* one metronome cycle, in frames (reference N beats at the BPM) */
{
    return 2646000u * ref_n() / (set.bpm ? set.bpm : 96u);   /* 60 s x 44100 */
}
static void lp_insert(uint32_t t, uint32_t note, uint32_t vel, uint32_t snd)
{
    uint32_t i;
    if (lp_n >= LP_MAX) { lp_full = 1; return; }
    for (i = lp_n; i > 0 && lp_ev[i - 1u].t > t; i--) lp_ev[i] = lp_ev[i - 1u];   /* kept sorted by time */
    lp_ev[i].t = t; lp_ev[i].note = (uint8_t)note; lp_ev[i].vel = (uint8_t)vel; lp_ev[i].layer = lp_layer; lp_ev[i].pass = lp_pass;
    lp_ev[i].snd = (uint8_t)(snd % LP_NSND);
    lp_snd_refs[snd % LP_NSND]++;
    lp_n++;
}
static uint32_t lp_snd_get(void)                /* 1.4: the sound the keys play now, as one the looper remembers */
{
    static lp_snd_t now;
    uint32_t i, pick = LP_NSND;
    snd_take(&now);
    for (i = 0; i < LP_NSND; i++)               /* the same as one already taken */
        if (lp_snd_refs[i] && !memcmp(&lp_snd[i], &now, sizeof now)) return lp_snd_last = (uint8_t)i;
    for (i = 0; i < LP_NSND; i++)               /* a free one (better: one that no longer rings) */
        if (!lp_snd_refs[i] && (pick == LP_NSND || !snd_sounding(i))) { pick = i; if (!snd_sounding(i)) break; }
    if (pick == LP_NSND) { lp_snd_full = 1; return lp_snd_last; }   /* (all LP_NSND in use: the last one's) */
    lp_snd[pick] = now;
    snd_parts(pick);
    return lp_snd_last = (uint8_t)pick;
}
static void lp_silence(void)                    /* the notes the looper sounds: off */
{
    uint32_t n, i;
    lp_wheels_reset();
    for (i = 0; i < LP_NSND; i++)
        for (n = 0; n < 128u; n++)
            while (lp_play_on[i][n]) { snd_stop(i, n); lp_play_on[i][n]--; }
}
static void lp_close_take(uint32_t t)           /* notes still held when a take ends: off at its end */
{
    uint32_t n;
    if (lp_rec_bv != 127u) { lp_insert(t, LP_BEND, 127u, lp_snd_get()); lp_rec_bv = 127; }   /* 1.6: a bend back at the end */
    for (n = 0; n < 128u; n++)
        while (lp_rec_on[n]) { lp_insert(t, n, 0, lp_rec_snd[n]); lp_rec_on[n]--; }
}
static int recording(void) { return lp_state == LP_REC || lp_state == LP_ODUB; }
static uint32_t lp_now(void)                    /* the position in the loop (or in the first take) */
{
    uint32_t d = lp_clock - lp_start;
    return lp_state == LP_REC || !lp_len ? d : d % lp_len;
}
static void lp_live(uint32_t note, uint32_t vel)   /* a key played: into the take, when one is recording */
{
    uint32_t t;
    if (!recording() || note > 127u + NDRUM) return;
    t = lp_now();
    if (note > 127u) { if (vel) lp_insert(t, note, vel, lp_snd_get()); return; }   /* (1.3: a drum, 128 + its number: no
                                                                                    note off) */
    if (vel) { lp_rec_snd[note] = (uint8_t)lp_snd_get(); lp_insert(t, note, vel, lp_rec_snd[note]); lp_rec_on[note]++; }
    else if (lp_rec_on[note]) { lp_insert(t, note, 0, lp_rec_snd[note]); lp_rec_on[note]--; }
}
/* 1.6: the wheels into the take: the pitch bend (event 250, 0..254 = -2 .. +2 semitones) and the mod wheel (251,
 * 0..127), with the sound the keys play, at most every 8 ms; replayed on that sound's notes */
static void lp_wheels(void)                      /* main loop: while a take records */
{
    int32_t bv = bend_q8 / 4 + 127;
    uint32_t mv = (uint32_t)modw, t;
    if (!recording() || fm1_ms - lp_wheel_ms < 8u) return;
    bv = bv < 0 ? 0 : bv > 254 ? 254 : bv;
    if ((uint32_t)bv == lp_rec_bv && mv == lp_rec_mv) return;
    lp_wheel_ms = fm1_ms;
    t = lp_now();
    if ((uint32_t)bv != lp_rec_bv) { lp_rec_bv = (uint8_t)bv; lp_insert(t, LP_BEND, (uint32_t)bv, lp_snd_get()); }
    if (mv != lp_rec_mv) { lp_rec_mv = (uint8_t)mv; lp_insert(t, LP_MOD, mv, lp_snd_get()); }
}
static void drum_hit(uint32_t d, uint32_t vel, const uint8_t *dp, uint32_t kit);
static void lp_fire(uint32_t from, uint32_t to)  /* play the events in [from, to) of this layer set */
{
    uint32_t i;
    for (i = 0; i < lp_n; i++) {
        lp_ev_t *e = &lp_ev[i];
        if (e->t < from) continue;
        if (e->t >= to) break;
        if (lp_state == LP_ODUB && e->layer == lp_layer && e->pass == lp_pass) continue;   /* (played live this pass) */
        if (e->note == LP_BEND) { lp_bendq[e->snd & 7u] = ((int32_t)e->vel - 127) * 4; continue; }   /* 1.6: the wheels */
        if (e->note == LP_MOD) { lp_modw[e->snd & 7u] = e->vel; lp_wah = e->vel; continue; }
        if (e->note > 127u) {                   /* a drum: with the kit it was played on */
            if (e->vel) drum_hit(e->note - 128u, e->vel, &lp_snd[e->snd % LP_NSND].dp[0][0], lp_snd[e->snd % LP_NSND].dkit);
            continue;
        }
        if (e->vel) { snd_play(e->snd % LP_NSND, e->note, e->vel); lp_play_on[e->snd % LP_NSND][e->note]++; }
        else if (lp_play_on[e->snd % LP_NSND][e->note]) { snd_stop(e->snd % LP_NSND, e->note); lp_play_on[e->snd % LP_NSND][e->note]--; }
    }
}
static void lp_clear(void)
{
    lp_silence();
    memset(lp_rec_on, 0, sizeof lp_rec_on);
    memset(lp_snd_refs, 0, sizeof lp_snd_refs);
    lp_n = lp_len = 0; lp_layer = 0; lp_full = 0; lp_snd_full = 0; lp_state = LP_EMPTY;
}
static int lp_fx_pinned(void) { return lp_state != LP_EMPTY && lp_state != LP_ARMED; }
static void lp_begin_take(void)                 /* the first take starts now */
{
    lp_silence();
    memset(lp_snd_refs, 0, sizeof lp_snd_refs);
    lp_start = lp_clock; lp_layer = 0; lp_n = 0; lp_full = 0; lp_snd_full = 0;
    memset(lp_rec_on, 0, sizeof lp_rec_on);
    memcpy(lp_fx, set.ed_fx, NFX); lp_fxon = set.ed_fxon; lp_wah = modw; memcpy(lp_eq, set.ed_eq, NEQ); memcpy(lp_dl, set.ed_dl, NDL);   /* (1.6: the loop's effects) */
    memcpy(lp_sh, set.ed_sh, NSH);
    lp_rec_bv = 127; lp_rec_mv = 0; lp_wheel_ms = fm1_ms - 8u;   /* (1.6: the wheels as they are now go in first) */
    lp_state = LP_REC;
}
static void lp_rec_button(void)                 /* SEQ REC */
{
    switch (lp_state) {
    case LP_EMPTY:
        if (met_run) lp_state = LP_ARMED;       /* waits for the next cycle */
        else lp_begin_take();
        break;
    case LP_ARMED:
        lp_state = LP_EMPTY;
        break;
    case LP_REC: {                              /* close the loop */
        uint32_t d = lp_clock - lp_start;
        if (met_run) {
            uint32_t bar = met_bar(), bars = (d + bar / 2u) / bar;
            lp_bar = bar;
            lp_len = (bars ? bars : 1u) * bar;
        } else {
            lp_bar = 0;
            lp_len = d < 4410u ? 4410u : d;     /* (at least 0.1 s) */
        }
        lp_close_take(lp_len - 1u < d ? lp_len - 1u : d);
        lp_pos = lp_now();
        lp_state = LP_PLAY;
        break;
    }
    case LP_PLAY: case LP_STOP:
        if (lp_state == LP_STOP) { lp_start = lp_clock; lp_pos = 0; }
        if (lp_layer < 31u) lp_layer++;     /* (31 layers; more overdubs join the last) */
        memset(lp_rec_on, 0, sizeof lp_rec_on);
        lp_rec_bv = 127; lp_rec_mv = 0;         /* (1.6) */
        lp_state = LP_ODUB;
        break;
    case LP_ODUB:
        lp_close_take(lp_now());
        lp_state = LP_PLAY;
        break;
    }
}
static void lp_undo(void)                       /* the last layer off (the first take: everything) */
{
    uint32_t i, j = 0, top = 0;
    if (lp_state == LP_EMPTY || lp_state == LP_ARMED || lp_state == LP_REC) { lp_clear(); return; }
    if (lp_state == LP_ODUB) { lp_close_take(lp_now()); lp_state = LP_PLAY; }
    for (i = 0; i < lp_n; i++) if (lp_ev[i].layer > top) top = lp_ev[i].layer;
    if (!top) { lp_clear(); return; }
    lp_silence();
    for (i = 0; i < lp_n; i++) {
        if (lp_ev[i].layer != top) lp_ev[j++] = lp_ev[i];
        else if (lp_snd_refs[lp_ev[i].snd % LP_NSND]) lp_snd_refs[lp_ev[i].snd % LP_NSND]--;   /* (its sounds: free again) */
    }
    lp_n = j;
    lp_snd_full = 0;
    lp_layer = (uint8_t)(top - 1u);
}
static void lp_play_button(void)                /* SEQ: stop / play from the top */
{
    if (lp_state == LP_PLAY || lp_state == LP_ODUB) {
        if (lp_state == LP_ODUB) lp_close_take(lp_now());
        lp_silence();
        lp_state = LP_STOP;
    } else if (lp_state == LP_STOP) {
        lp_start = lp_clock; lp_pos = 0;
        lp_state = LP_PLAY;
        lp_fire(0, 1);
    } else if (lp_state == LP_REC) {
        lp_rec_button();                        /* (stopping the first take closes it, then plays) */
    } else if (lp_state == LP_ARMED) {
        lp_state = LP_EMPTY;
    }
}
static void lp_tick(int met_wrapped)            /* every main-loop pass */
{
    if (lp_state == LP_ARMED && (met_wrapped || !met_run)) { lp_begin_take(); return; }
    if (lp_state == LP_REC && lp_clock - lp_start > 0x7FFFFFFFu) lp_rec_button();
    if (lp_state != LP_PLAY && lp_state != LP_ODUB) return;
    if (met_wrapped && lp_bar && met_run) {     /* keep in step: snap the loop to the metronome's cycle */
        uint32_t pos = lp_now(), k = (pos + lp_bar / 2u) / lp_bar * lp_bar;
        lp_start += pos - (k % lp_len);         /* (unsigned: a small shift either way) */
    }
    {
        uint32_t now = lp_now();
        if (now >= lp_pos) lp_fire(lp_pos, now);
        else {                                  /* wrapped: the rest of the loop, then from the top */
            uint32_t n, i;
            lp_fire(lp_pos, lp_len);
            lp_pass++;
            for (i = 0; i < LP_NSND; i++)       /* notes left on by the previous pass: off at the top */
                for (n = 0; n < 128u; n++)
                    if (lp_play_on[i][n] > 1u) { snd_stop(i, n); lp_play_on[i][n]--; }
            lp_fire(0, now);
        }
        lp_pos = now;
    }
}
static const char *lp_name(void)
{
    static const char *const N[6] = {"", "LOOP WAIT", "LOOP REC", "LOOP PLAY", "LOOP DUB", "LOOP STOP"};
    return N[lp_state % 6u];
}
static void draw_loop(int32_t y_text, int32_t x_center, int32_t y_bar)   /* the looper's state and where it is */
{
    char s[32], *p;
    uint16_t c = lp_state == LP_REC || lp_state == LP_ODUB ? RGB(240, 80, 63)
               : lp_state == LP_PLAY ? RGB(61, 187, 128) : C_DIMT;
    if (lp_state == LP_EMPTY) return;
    p = cat(s, lp_name());
    if (lp_state != LP_ARMED && lp_state != LP_REC) { p = cat(p, " L"); p = catn(p, lp_layer + 1); }
    if (lp_full || lp_snd_full) cat(p, " FULL");
    cv_text(x_center - text_w(&FONT_S, s) / 2, y_text, &FONT_S, s, c);
    cv_rect(6, y_bar, 228, 3, C_TRACK);
    if (lp_len && lp_state != LP_REC && lp_state != LP_ARMED) {
        uint32_t pos = lp_state == LP_STOP ? 0u : lp_now(), w = lp_len > 0xFFFFFu ? pos / (lp_len / 228u + 1u) : pos * 228u / lp_len;
        cv_rect(6, y_bar, (int32_t)w, 3, c);
        if (lp_bar) {                           /* bar ticks */
            uint32_t b, nb = lp_len / lp_bar;
            for (b = 1; b < nb && nb <= 32u; b++) cv_rect(6 + (int32_t)(b * 228u / nb), y_bar - 2, 1, 7, C_INK);
        }
    } else if (lp_state == LP_REC) {
        uint32_t secs10 = (lp_clock - lp_start) / 4410u;
        p = catn(s, (int32_t)(secs10 / 10u)); p = cat(p, "."); p = catn(p, (int32_t)(secs10 % 10u)); cat(p, "s");
        cv_text(234 - text_w(&FONT_S, s), y_text, &FONT_S, s, c);
    }
}

/* the battery: mux C's raw reading (stock thresholds 530 / 560 / 602), smoothed, with a little hysteresis */
static int32_t batt_avg;                         /* raw x 16 */
static int32_t batt_lvl = -1;                    /* 0..3, -1 = not read yet */
static int on_usb(void)
{
#ifdef DINGHY_HOST
    return 0;
#else
    return usb.config == 1u && !usb.suspended;
#endif
}
static int batt_update(void)                     /* 1 when what the header shows changed */
{
    static int32_t shown = -2;
    int32_t raw = fm1_in.batt, l, cur;
    if (!raw) return 0;
    batt_avg = batt_avg ? batt_avg + ((raw << 4) - batt_avg) / 32 : raw << 4;
    raw = batt_avg >> 4;
    l = raw >= 602 ? 3 : raw >= 560 ? 2 : raw >= 530 ? 1 : 0;
    if (batt_lvl < 0 || l > batt_lvl + 0 || (l < batt_lvl && raw < (batt_lvl == 3 ? 596 : batt_lvl == 2 ? 554 : 524)))
        batt_lvl = l;
    cur = batt_lvl + (on_usb() ? 8 : 0);
    if (cur == shown) return 0;
    shown = cur;
    return 1;
}
static void draw_batt(int32_t x, int32_t y)      /* 26 x 13, top right */
{
    static const uint16_t BCOL[4] = {RGB(240, 80, 63), RGB(242, 194, 48), RGB(61, 187, 128), RGB(61, 187, 128)};
    int32_t i, n = batt_lvl < 0 ? 0 : batt_lvl + 1;
    uint16_t c = batt_lvl < 0 ? C_DIMT : BCOL[batt_lvl];
    if (batt_lvl == 0 && (fm1_ms / 500u) & 1u && !on_usb()) c = C_BG;   /* the last bar blinks */
    cv_rect(x, y, 22, 1, C_INK); cv_rect(x, y + 12, 22, 1, C_INK);
    cv_rect(x, y, 1, 13, C_INK); cv_rect(x + 21, y, 1, 13, C_INK);
    cv_rect(x + 22, y + 4, 3, 5, C_INK);
    for (i = 0; i < 4 && i < n; i++) cv_rect(x + 3 + i * 5, y + 3, 4, 7, c);
    if (on_usb()) {                              /* a bolt: on USB power (charging) */
        cv_line(x + 13, y + 1, x + 8, y + 7, C_INK); cv_line(x + 8, y + 7, x + 14, y + 6, C_INK);
        cv_line(x + 14, y + 6, x + 9, y + 12, C_INK);
    }
}

/* metronome: the dial */
#define DCX 120
#define DCY 108
static uint32_t hit_seen[NLAYER], hit_ms[NLAYER];
static uint8_t hit_idx[NLAYER];

static void vtx(uint32_t n, uint32_t k, int32_t r, int32_t *x, int32_t *y)   /* vertex k of an n-gon, top first */
{
    uint32_t a = (0xFFFFFFFFu / n) * k;
    *x = DCX + ((r * sine(a)) >> 15);
    *y = DCY - ((r * sine(a + 0x40000000u)) >> 15);
}

static void draw_msg(void);
static void draw_metro(void)
{
    uint32_t l, k, li = 0, L = 0, rn = ref_n(), frac = met_frac;
    int32_t rmax = 80, rmin = 32;
    char s[48], *p;
    cv_begin(240, 240, C_BG);
    for (l = 0; l < NLAYER; l++) if (set.n[l]) L++;
    for (k = 0; k < 58u; k += 2u) cv_pset(DCX, DCY - 86 + (int32_t)k * 3, C_TRACK);   /* the crosshair */
    for (l = 0; l < NLAYER; l++) {
        uint32_t n = set.n[l], nn = n == 1u ? 48u : n;
        int32_t r, x0, y0, x1, y1;
        uint16_t col;
        if (!n) continue;
        r = L <= 1u ? rmax : rmax - (int32_t)li * (rmax - rmin) / (int32_t)(L - 1u);
        li++;
        col = NCOL(n);
        for (k = 0; k < nn; k++) {              /* the outline (N = 1: a circle) */
            vtx(nn, k, r, &x0, &y0);
            vtx(nn, (k + 1u) % nn, r, &x1, &y1);
            cv_line(x0, y0, x1, y1, col);
            if (n == 2u) break;
        }
        for (k = 0; k < n; k++) {               /* the vertices: the first larger; the one just hit swells */
            uint32_t dt = fm1_ms - hit_ms[l];
            int lit = met_run && k == hit_idx[l] && dt < 220u;
            int32_t rad = (k == 0u ? 5 : 3) + (lit ? (int32_t)(6u * (220u - dt) / 220u) : 0);
            vtx(n, k, r, &x0, &y0);
            disc(x0, y0, rad, col);
            if (!lit) disc(x0, y0, rad - 2, C_BG);
        }
        if (met_run) {                          /* the travelling dot */
            uint32_t pos = (frac >> 16) * nn, seg = (pos >> 16) % nn, t = pos & 0xFFFFu;
            vtx(nn, seg, r, &x0, &y0);
            vtx(nn, (seg + 1u) % nn, r, &x1, &y1);
            cv_rect(x0 + (((x1 - x0) * (int32_t)(t >> 4)) >> 12) - 2,
                    y0 + (((y1 - y0) * (int32_t)(t >> 4)) >> 12) - 2, 5, 5, C_INK);
        }
    }
    if (met_run) {                              /* the reference layer's beat, in the middle */
        catn(s, (int32_t)(((frac >> 16) * rn >> 16) % rn + 1u));
        cv_text(DCX - text_w(&FONT_L, s) / 2, DCY - 16, &FONT_L, s, C_INK);
    } else {
        cv_rect(DCX - 8, DCY - 2, 17, 4, C_INK);
    }

    catn(cat(s, "BPM "), set.bpm);
    cv_text(6, 0, &FONT_L, s, C_INK);
    cv_text(204 - text_w(&FONT_S, met_run ? "PLAYING" : "STOPPED"), 8, &FONT_S, met_run ? "PLAYING" : "STOPPED",
            met_run ? C_ACC : C_DIMT);
    draw_batt(210, 10);
    for (l = 0; l < NLAYER; l++) {              /* the layers: N, * = the reference */
        p = catn(s, (int32_t)l + 1);
        p = cat(p, ":");
        if (set.n[l]) p = catn(p, set.n[l]); else p = cat(p, "--");
        if (set.ref == l) cat(p, "*");
        cv_text(6 + (int32_t)l * 59, 198, &FONT_S, s, set.n[l] ? NCOL(set.n[l]) : C_DIMT);
    }
    p = cat(s, "BASE ");
    p = cat(p, F0NAME[set.f0 % 5u]);
    cat(p, set.snap ? "  ET" : "  JI");
    cv_text(6, 220, &FONT_S, s, C_DIMT);
    if (lp_state != LP_EMPTY) draw_loop(220, 170, 191);
    else cv_text(234 - text_w(&FONT_S, "METRO"), 220, &FONT_S, "METRO", C_ACC);
    draw_msg();
    cv_blit(0, 0);
}

/* a short message on the synth page (saved, unsaved changes, pick a pad) */
static char ui_msg[32];
static uint32_t ui_msg_until;
static uint16_t ui_msg_col = RGB(180, 140, 255);
static int32_t ui_bar = -1;                      /* a level under the message (the volume), -1: none */
static void say(const char *m, uint32_t ms, uint16_t col)
{
    char *p = ui_msg;
    ui_bar = -1;
    while (*m && p < ui_msg + sizeof ui_msg - 1) *p++ = *m++;
    *p = 0;
    ui_msg_until = fm1_ms + ms;
    ui_msg_col = col;
}
static const char *eq_info(uint32_t k, char *val)   /* 1.9: the EQ's fader k: its name; its value as text */
{
    static const char *const EN[NEQ] = {"EQ LOW", "EQ MID", "EQ HIGH", "MID FREQ"};
    char *q = val;
    k %= NEQ;
    if (k == EQ_FREQ) { q = catn(q, (int32_t)eq_hz(set.ed_eq[k])); cat(q, "Hz"); }
    else {
        int32_t h = (int32_t)eq_half_db(set.ed_eq[k]) - 24;   /* half dB */
        q = cat(q, h > 0 ? "+" : h < 0 ? "-" : "");
        if (h < 0) h = -h;
        q = catn(q, h / 2); q = cat(q, h & 1 ? ".5" : ".0"); cat(q, "dB");
    }
    return EN[k];
}
static void eq_say(uint32_t k)                   /* "EQ LOW +3.0dB", "MID FREQ 820Hz" */
{
    char m[32], v[16];
    const char *n = eq_info(k, v);
    cat(cat(cat(m, n), " "), v);
    say(m, 1200u, RGB(91, 200, 245));
    ui_bar = set.ed_eq[k % NEQ];
}

/* synth: the knobs of the bank, the faders */
static void bar(int32_t x, int32_t y, int32_t w, uint32_t v, uint32_t max, uint16_t c)
{
    cv_rect(x, y, w, 4, C_TRACK);
    cv_rect(x, y, (int32_t)((uint32_t)w * v / (max ? max : 1u)), 4, c);
}
/* ---- one knob of a page: its name, its value as text, a bar (v of max) */
static const char *const NOTEN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static char *note_name(char *p, uint32_t n) { p = cat(p, NOTEN[n % 12u]); return catn(p, (int32_t)(n / 12u) - 1); }
static char *fmt_signed(char *p, int32_t v) { if (v > 0) p = cat(p, "+"); return catn(p, v); }
/* 1.2: the analog engine's four pages, laid out as the Minimoog's panel: OSCILLATORS, MIXER, FILTER, MODULATION.
 * Each knob: where its value lives (0 the patch, 1 BANK C's extras, 2 the Minimoog extras) and which */
enum { KS_P, KS_X, KS_M };
static const uint8_t AKNOB[4][7][2] = {
    {{KS_P, P_WAVE}, {KS_X, X_W2}, {KS_X, X_TUNE2}, {KS_P, P_DET}, {KS_M, M_W3}, {KS_M, M_T3}, {KS_M, M_O3M}},
    {{KS_M, M_O1L}, {KS_P, P_OSC2}, {KS_M, M_L3}, {KS_P, P_SUB}, {KS_P, P_NOISE}, {KS_P, P_PW}, {KS_X, X_FDRV}},
    {{KS_P, P_CUT}, {KS_P, P_RES}, {KS_P, P_FENV}, {KS_P, P_FA}, {KS_P, P_FD}, {KS_P, P_FS}, {KS_X, X_KTRK}},
    {{KS_X, X_FTYPE}, {KS_P, P_LRATE}, {KS_M, M_MMIX}, {KS_P, P_LCUT}, {KS_M, M_MPITCH}, {KS_X, X_UNI}, {KS_X, X_UDET}}};
static const char *const AKNAME[4][7] = {
    {"OSC1 WAVE", "OSC2 WAVE", "OSC2 TUNE", "DETUNE", "OSC3 WAVE", "OSC3 TUNE", "OSC3 MODE"},
    {"OSC1", "OSC2", "OSC3", "SUB", "NOISE", "PW", "OVERLOAD"},
    {"CUTOFF", "EMPHASIS", "CONTOUR", "F.ATTACK", "F.DECAY", "F.SUSTAIN", "KEY TRACK"},
    {"FILTER", "LFO RATE", "MOD MIX", "MOD>FILTER", "MOD>PITCH", "UNISON", "UNI DETUNE"}};
static uint8_t *aknob(uint32_t bank, uint32_t k, uint32_t *max)   /* an analog knob's value, and its range */
{
    uint32_t w = AKNOB[bank & 3u][k % 7u][0], i = AKNOB[bank & 3u][k % 7u][1];
    if (w == KS_X) { *max = XMAX[i]; return &set.ed_ax[i]; }
    if (w == KS_M) { *max = MGMAX[i]; return &set.ed_mg[i]; }
    *max = PMAX[i]; return &set.ed.p[i];
}
static const char *knob_info(uint32_t bank, uint32_t k, char *val, uint32_t *v, uint32_t *max)
{
    const char *name = "";
    *v = 0; *max = 127; val[0] = 0;
    if (bank == BK_FX4) {                       /* 2.0: DELAY+ */
        if (k >= NDL) { cat(val, ""); return "-"; }
        *v = set.ed_dl[k]; *max = DLMAX[k];
        if (k == DL_TYPE) cat(val, DLTNAME[*v & 1u]); else catn(val, (int32_t)*v);
        return k == DL_TYPE ? "DLY TYPE" : "DLY TONE";
    }
    if (bank >= BK_FX1) {                       /* the effects: 7 + 7 + 5 knobs */
        uint32_t i = (bank - BK_FX1) * 7u + k;
        if (i >= NFX && i - NFX < NSH && set.ed_fx[F_RTYPE] % 5u == 4u) {   /* 1.6: SHIMMER's own (REVERB K6, K7) */
            *v = set.ed_sh[i - NFX]; *max = SHMAX[i - NFX];
            if (i - NFX == S_INT) cat(val, SHINAME[*v % 6u]); else catn(val, (int32_t)*v);
            return i - NFX == S_INT ? "INTERVAL" : "SHIMMER";
        }
        if (i >= NFX) { cat(val, ""); return "-"; }
        *v = set.ed_fx[i]; *max = FXMAX[i];
        switch (i) {
        case F_DRV: cat(val, DRVNAME[*v % 5u]); break;
        case F_WAH: cat(val, WAHNAME[*v % 4u]); break;
        case F_RTYPE: cat(val, REVNAME[*v % 5u]); break;
        case F_DTIME:
            if (*v < 6u) cat(val, DSYNC[*v]);
            else cat(catn(val, (int32_t)(delay_frames(*v) * 10u / 441u)), "ms");
            break;
        case F_RPRE: cat(catn(val, (int32_t)(*v * 16u * 10u / 441u)), "ms"); break;
        default: catn(val, (int32_t)*v);
        }
        if (i == F_TONE && set.ed_fx[F_DRV] % 5u == 4u) return "RATE";
        if (i == F_GAIN && set.ed_fx[F_DRV] % 5u == 4u) return "CRUSH";
        if (i == F_WRATE && set.ed_fx[F_WAH] % 4u == 2u) return "WAH SENS";
        return FXNAME[i];
    }
    if (bank == BK_VOICE) {
        static const char *const VN[7] = {"ENGINE", "VOICE", "GLIDE", "PRIORITY", "COMBI", "PART B", ""};
        static const char *const CN[3] = {"OFF", "LAYER", "SPLIT"};
        name = VN[k];
        switch (k) {
        case 0: { static const char *const EN[NENG] = {"ANALOG", "MODEL", "FM", "SAMPLE"};
                  *v = set.ed_e % NENG; *max = NENG - 1u; cat(val, EN[*v]); break; }
        case 1: *v = set.ed_v % 3u; *max = 2; cat(val, VMNAME[*v]); break;
        case 2: *v = set.ed_g; catn(val, (int32_t)*v); break;
        case 3: *v = set.ed_p % 3u; *max = 2; cat(val, PRNAME[*v]); break;
        case 4: *v = set.ed_c % 3u; *max = 2; cat(val, CN[*v]); break;
        case 5: {
            char *q = catn(cat(val, "P"), (int32_t)set.ed_cp + 1);
            cat(cat(q, " "), slot_name(set.ed_cp));
            *v = set.ed_cp; *max = NPATCH - 1u;
            break;
        }
        default:
            if (set.ed_c == 2u) { name = "SPLIT AT"; *v = set.ed_cs; note_name(val, set.ed_cs); }
            else if (set.ed_c == 1u) { name = "B LEVEL"; *v = set.ed_cl; catn(val, (int32_t)*v); }
            else { name = "-"; cat(val, ""); }
        }
        return name;
    }
    if (set.ed_e == ENG_FM && bank <= BK_C) {   /* the FM engine: BANK A the voice, B and C the operators */
        uint32_t i = bank * 7u + k;
        *v = set.ed_fm[i];
        if (i == FM_VOICE) { *max = NFMV - 1u; cat(val, FMVNAME[*v % NFMV]); }
        else if (i == FM_ALGO) { *max = NALGO - 1u; catn(val, (int32_t)*v + 1); }
        else if (i == FM_R1 || i == FM_R2 || i == FM_R3 || i == FM_R4) { *max = NFMR - 1u; cat(cat(val, "x"), FMRN[*v % NFMR]); }
        else catn(val, (int32_t)*v);
        return FMPN[i];
    }
    if (set.ed_e == ENG_SAMPLE) {               /* 1.5: BANK A the sample, BANK B its options */
        uint32_t i = bank == BK_A ? k : bank == BK_B && k < 3u ? SP_REV + k : NSP;
        if (i >= NSP) { cat(val, ""); return "-"; }
        *v = set.ed_sp[i]; *max = SPMAX[i];
        switch (i) {
        case SP_SMP:
            if (*v < sbank.n) cat(cat(catn(val, (int32_t)*v + 1), " "), sbank.e[*v].name);
            else cat(catn(val, (int32_t)*v + 1), " EMPTY");
            break;
        case SP_MODE: cat(val, SMNAME[*v % NSM]); break;
        case SP_START: case SP_END: cat(catn(val, (int32_t)(*v * 100u / 127u)), "%"); break;
        case SP_TUNE: fmt_signed(val, (int32_t)*v - 24); break;
        case SP_FINE: cat(fmt_signed(val, (int32_t)*v - 50), "c"); break;
        case SP_TONE: if (*v >= 127u) cat(val, "OPEN"); else catn(val, (int32_t)*v); break;
        case SP_REV: cat(val, *v ? "ON" : "OFF"); break;
        case SP_SLICES: { static const char *const SN[4] = {"AUTO", "4", "8", "16"}; cat(val, SN[*v % 4u]); break; }
        case SP_WHEEL: cat(val, *v ? "BEND" : "DJ"); break;
        default: catn(val, (int32_t)*v);
        }
        return SPNAME[i];
    }
    if (set.ed_e != ENG_ANALOG && bank >= (set.ed_e == ENG_FM ? BK_D : BK_C)) { cat(val, ""); return "-"; }
    if (set.ed_e == ENG_ANALOG) {               /* 1.2: OSC / MIXER / FILTER / MOD */
        uint32_t w = AKNOB[bank & 3u][k][0], id = AKNOB[bank & 3u][k][1];
        *v = *aknob(bank, k, max);
        if (w == KS_P && id == P_WAVE) cat(val, WNAME[*v % NWAVE]);
        else if (w == KS_X && id == X_W2) cat(val, W2NAME[*v % 6u]);
        else if (w == KS_M && id == M_W3) cat(val, W2NAME[*v % 6u]);
        else if (w == KS_X && id == X_TUNE2) fmt_signed(val, (int32_t)*v - 24);
        else if (w == KS_M && id == M_T3) {
            if (set.ed_mg[M_O3M]) {             /* LO: a rate */
                uint32_t mhz = (uint32_t)((uint64_t)LFOINC[(*v * 127u / 48u) & 127u] * 44100u * 1000u / 32u >> 32);
                catn(val, (int32_t)(mhz / 1000u)); cat(val, "."); catn(val, (int32_t)(mhz % 1000u / 100u)); cat(val, "Hz");
            } else fmt_signed(val, (int32_t)*v - 24);
        }
        else if (w == KS_M && id == M_O3M) cat(val, *v ? "LO" : "KEY");
        else if (w == KS_X && id == X_UNI) { if (*v) catn(cat(val, "x"), (int32_t)*v + 1); else cat(val, "OFF"); }
        else if (w == KS_X && id == X_KTRK) cat(fmt_signed(val, ((int32_t)*v - 64) * 100 / 63), "%");
        else if (w == KS_X && id == X_FTYPE) cat(val, FTNAME[*v % 4u]);
        else if (w == KS_M && id == M_MMIX) {
            if (*v < 8u) cat(val, "LFO"); else if (*v < 56u) catn(cat(val, "LFO+O3 "), (int32_t)*v * 100 / 64);
            else if (*v < 72u) cat(val, "OSC3"); else if (*v < 120u) catn(cat(val, "O3+NZ "), ((int32_t)*v - 64) * 100 / 63);
            else cat(val, "NOISE");
        }
        else catn(val, (int32_t)*v);
        return AKNAME[bank & 3u][k];
    }
    if (set.ed_e == ENG_MODEL) {                /* the model engine's knobs (1.6: grouped as in Modeler, MKNOB) */
        uint32_t i = MKNOB[bank & 1u][k % 7u], type = ITYPE[set.ed_mp[MP_INSTR] % NINSTR];
        *v = set.ed_mp[i];
        if (i == MP_INSTR) { *max = NINSTR - 1u; cat(val, INAME[*v % NINSTR]); }
        else if (type == T_REED && i == MP_POS)   /* 1.7: the accordion's register, as its switches read */
            cat(val, *v < 56u ? "16'+8'" : *v <= 72u ? "8'" : "8'+4'");
        else if (type == T_REED && i == MP_DET)   /* the musette: the reeds of a note */
            cat(val, !*v ? "1 REED" : *v <= 64u ? "2 REEDS" : "3 REEDS");
        else catn(val, (int32_t)*v);
        return mp_name(i, type);
    }
    return "-";
}
static int32_t step_of(int32_t e) { return e * (e > 1 || e < -1 ? 4 : 2); }
static uint8_t clamp127(int32_t v, int32_t hi) { return (uint8_t)(v < 0 ? 0 : v > hi ? hi : v); }
static void knob_turn(uint32_t bank, uint32_t k, int32_t e)   /* a synth knob turned e detents */
{
    int32_t d1 = e > 0 ? 1 : -1;
    if (bank == BK_FX4) {                       /* 2.0: DELAY+ (the room's: the loop's too while it has one) */
        if (k >= NDL) return;
        set.ed_dl[k] = clamp127((int32_t)set.ed_dl[k] + (k == DL_TYPE ? d1 : step_of(e)), DLMAX[k]);
        if (lp_fx_pinned()) lp_dl[k] = set.ed_dl[k];
        set.ed_dirty = 1;
        return;
    }
    if (bank >= BK_FX1) {
        uint32_t i = (bank - BK_FX1) * 7u + k;
        if (i >= NFX && i - NFX < NSH && set.ed_fx[F_RTYPE] % 5u == 4u) {   /* 1.6: SHIMMER's own */
            uint32_t j = i - NFX;
            set.ed_sh[j] = clamp127((int32_t)set.ed_sh[j] + (j == S_INT ? d1 : step_of(e)), SHMAX[j]);
            if (lp_fx_pinned()) lp_sh[j] = set.ed_sh[j];   /* (the room: the loop's too) */
            set.ed_dirty = 1;
            return;
        }
        if (i >= NFX) return;
        set.ed_fx[i] = clamp127((int32_t)set.ed_fx[i] + (FXMAX[i] < 8u || (i == F_DTIME && set.ed_fx[i] < 7u) ? d1 : step_of(e)), FXMAX[i]);
        if (lp_fx_pinned() && FX_SHARED >> i & 1u) lp_fx[i] = set.ed_fx[i];   /* (1.6: the room is one: heard on the loop too) */
        set.ed_dirty = 1;
        return;
    }
    if (set.ed_e == ENG_FM && bank <= BK_C) {
        uint32_t i = bank * 7u + k;
        set.ed_dirty = 1;
        if (i == FM_VOICE) {                    /* another voice of the library: every knob and the faders */
            all_off();
            fm_apply(set.ed_fm, set.ed.p, (uint32_t)(((int32_t)set.ed_fm[FM_VOICE] + d1 + (int32_t)NFMV) % (int32_t)NFMV));
        } else if (i == FM_ALGO) set.ed_fm[i] = clamp127((int32_t)set.ed_fm[i] + d1, NALGO - 1u);
        else if (i == FM_R1 || i == FM_R2 || i == FM_R3 || i == FM_R4) set.ed_fm[i] = clamp127((int32_t)set.ed_fm[i] + d1, NFMR - 1u);
        else set.ed_fm[i] = clamp127((int32_t)set.ed_fm[i] + step_of(e), 127);
        return;
    }
    if (bank <= BK_D && set.ed_e == ENG_ANALOG) {   /* 1.2: the four analog pages */
        uint32_t max, id = AKNOB[bank][k][1];
        uint8_t *x = aknob(bank, k, &max);
        int32_t nv = (int32_t)*x + (max <= 48u ? d1 : step_of(e));
        if (AKNOB[bank][k][0] == KS_P && id == P_WAVE) nv = (((int32_t)*x + d1) % (int32_t)NWAVE + (int32_t)NWAVE) % (int32_t)NWAVE;
        *x = clamp127(nv, (int32_t)max);
        set.ed_dirty = 1;
        return;
    }
    if (bank <= BK_D && set.ed_e == ENG_SAMPLE) {   /* 1.5: the sampler's pages */
        uint32_t i = bank == BK_A ? k : bank == BK_B && k < 3u ? SP_REV + k : NSP;
        if (i >= NSP) return;
        if (i == SP_SMP) { all_off(); set.ed_sp[i] = (uint8_t)(((int32_t)set.ed_sp[i] + d1 + (int32_t)NSMPL) % (int32_t)NSMPL); }
        else if (SPMAX[i] < 8u) set.ed_sp[i] = clamp127((int32_t)set.ed_sp[i] + d1, SPMAX[i]);
        else set.ed_sp[i] = clamp127((int32_t)set.ed_sp[i] + (SPMAX[i] <= 48u ? d1 : step_of(e)), SPMAX[i]);
        if (i == SP_MODE) all_off();
        set.ed_dirty = 1;
        return;
    }
    if (bank <= BK_D && set.ed_e != ENG_ANALOG && bank >= (set.ed_e == ENG_FM ? BK_D : BK_C)) return;
    set.ed_dirty = 1;
    if (bank == BK_VOICE) {
        switch (k) {
        case 0:                                 /* ANALOG / MODEL: a clean start; the model gets its faders */
            set.ed_e = clamp127((int32_t)set.ed_e + d1, NENG - 1u);
            if (set.ed_e == ENG_MODEL) instr_apply(set.ed_mp, set.ed.p, set.ed_mp[MP_INSTR]);
            else if (set.ed_e == ENG_FM) fm_apply(set.ed_fm, set.ed.p, set.ed_fm[FM_VOICE]);
            all_off();
            break;
        case 1: set.ed_v = clamp127((int32_t)set.ed_v + d1, 2); all_off(); break;
        case 2: set.ed_g = clamp127((int32_t)set.ed_g + step_of(e), 127); break;
        case 3: set.ed_p = clamp127((int32_t)set.ed_p + d1, 2); break;
        case 4: set.ed_c = clamp127((int32_t)set.ed_c + d1, 2); all_off(); break;
        case 5: set.ed_cp = (uint8_t)(((int32_t)set.ed_cp + d1 + (int32_t)NPATCH) % (int32_t)NPATCH); all_off(); break;
        default:
            if (set.ed_c == 2u) set.ed_cs = clamp127((int32_t)set.ed_cs + d1, 127);
            else if (set.ed_c == 1u) set.ed_cl = clamp127((int32_t)set.ed_cl + step_of(e), 127);
        }
        return;
    }
    if (set.ed_e == ENG_MODEL) {
        uint32_t i = MKNOB[bank & 1u][k % 7u];
        if (i == MP_INSTR) {                    /* another instrument: its knobs and faders as it ships */
            all_off();
            instr_apply(set.ed_mp, set.ed.p, (uint32_t)(((int32_t)set.ed_mp[MP_INSTR] + d1 + NINSTR) % NINSTR));
        } else set.ed_mp[i] = clamp127((int32_t)set.ed_mp[i] + step_of(e), 127);
        return;
    }
}
static void draw_msg(void)                      /* the message box, when there is one */
{
    if (ui_msg[0] && (int32_t)(ui_msg_until - fm1_ms) > 0) {
        int32_t w = text_w(&FONT_S, ui_msg) + 24;
        cv_rect(120 - w / 2, 92, w, 34, C_BG);
        cv_rect(120 - w / 2, 92, w, 2, ui_msg_col); cv_rect(120 - w / 2, 124, w, 2, ui_msg_col);
        cv_rect(120 - w / 2, 92, 2, 34, ui_msg_col); cv_rect(120 + w / 2 - 2, 92, 2, 34, ui_msg_col);
        cv_text(120 - (w - 24) / 2, 101, &FONT_S, ui_msg, C_INK);
        if (ui_bar >= 0) {                      /* (the volume) */
            cv_rect(60, 128, 120, 16, C_BG);
            cv_rect(60, 132, 120, 6, C_TRACK);
            cv_rect(60, 132, ui_bar * 120 / 127, 6, ui_msg_col);
        }
    }
}
static void draw_head(void)                     /* P#, the name (* when changed), the page, the battery */
{
    static const char *const BANKN[NBANK] = {"BANK A", "BANK B", "BANK C", "BANK D", "VOICE", "DRV/WAH", "MOD/DLY", "REVERB", "DELAY+"};
    static const char *const ANKN[4] = {"OSC", "MIXER", "FILTER", "MOD"};   /* (the analog pages, as on the Minimoog) */
    char s[40], *p;
    int32_t x;
    catn(cat(s, "P"), (int32_t)set.cur + 1);
    x = cv_text(6, 0, &FONT_L, s, C_INK);
    p = cat(s, ed_name());
    if (set.ed_dirty) cat(p, " *");
    cv_text(x + 8, 8, &FONT_S, s, set.ed_dirty ? RGB(242, 194, 48) : C_INK);
    {
        const char *bn = set.ed_e == ENG_ANALOG && set.bank <= BK_D ? ANKN[set.bank] :
                         set.ed_e == ENG_SAMPLE && set.bank == BK_A ? "SAMPLE" : set.ed_e == ENG_SAMPLE && set.bank == BK_B ? "SMP OPT" :
                         set.ed_e == ENG_MODEL && set.bank <= BK_B ? mp_page(set.bank, ITYPE[set.ed_mp[MP_INSTR] % NINSTR]) :
                         BANKN[set.bank % NBANK];
        cv_text(204 - text_w(&FONT_S, bn), 8, &FONT_S, bn, C_ACC);
    }
    draw_batt(210, 10);
}
static void draw_status(void)                   /* FX, the looper or the metronome, the octave */
{
    char s[24], *p;
    cv_text(6, 186, &FONT_S, set.ed_fxon ? "FX ON" : "FX OFF", set.ed_fxon ? C_ACC : C_DIMT);
    if (sr_state != SR_IDLE) {                  /* 1.5: resampling */
        uint32_t ds = (sr_wp - sr_at + (sr_w - sr_r)) * 10u / SR_RATE;   /* tenths of a second */
        if (sr_state == SR_WAIT) cat(s, "SMP WAIT");
        else { p = catn(cat(s, "SMP REC "), (int32_t)(ds / 10u)); p = catn(cat(p, "."), (int32_t)(ds % 10u)); cat(p, "s"); }
        cv_text(120 - text_w(&FONT_S, s) / 2, 186, &FONT_S, s, sr_state == SR_WAIT && (fm1_ms / 300u) & 1u ? C_DIMT : RGB(240, 80, 63));
    } else if (lp_state != LP_EMPTY) draw_loop(186, 120, 204);
    else if (met_run) {
        catn(cat(s, "METRO "), set.bpm);
        cv_text(120 - text_w(&FONT_S, s) / 2, 186, &FONT_S, s, C_ACC);
    }
    p = cat(s, "OCT ");
    if (set.oct >= 0) p = cat(p, "+");
    catn(p, set.oct);
    cv_text(234 - text_w(&FONT_S, s), 186, &FONT_S, s, C_DIMT);
}

/* ---- 0.6: the amp envelope as a picture while a fader moves (the segment it sets in amber) */
static uint32_t adsr_until, adsr_k;
static char *fmt_time(char *p, uint32_t t10)    /* 0.1 ms -> "12ms" / "2.3s" */
{
    uint32_t ms = (t10 + 5u) / 10u;
    if (ms < 1000u) return cat(catn(p, (int32_t)(ms ? ms : 1u)), "ms");
    p = catn(p, (int32_t)(ms / 1000u)); p = cat(p, "."); p = catn(p, (int32_t)(ms % 1000u / 100u));
    return cat(p, "s");
}
static char *adsr_val(char *p, uint32_t k, uint32_t x)   /* attack: to the top; decay, release: to 1 % */
{
    if (k == 2u) return cat(catn(p, (int32_t)(x * 100u / 127u)), "%");
    return fmt_time(p, ETMS[x & 127u] * (k ? 4605u : 1609u) / 1000u);
}
static void draw_adsr(void)
{
    static const char *const AN[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"}, *const AS[4] = {"A", "D", "S", "R"};
    const uint8_t *p = set.ed.p + P_AA;
    int32_t x0 = 6, y0 = 34, gx = 16, gy = 66, gw = 208, gh = 86, by = gy + gh, w[4], tot, x, i, k, px, py;
    int32_t xs[70], ys[70], np = 0, seg_end[4], sl = (int32_t)p[2] * 258;   /* sustain, Q15 */
    uint16_t amber = RGB(242, 194, 48);
    char s[32], *q;
    if ((int32_t)(adsr_until - fm1_ms) <= 0) return;
    cv_rect(x0, y0, 228, 150, C_BG);
    cv_rect(x0, y0, 228, 1, C_TRACK); cv_rect(x0, y0 + 149, 228, 1, C_TRACK);
    cv_rect(x0, y0, 1, 150, C_TRACK); cv_rect(x0 + 227, y0, 1, 150, C_TRACK);
    q = cat(s, AN[adsr_k & 3u]); q = cat(q, " ");
    adsr_val(q, adsr_k & 3u, p[adsr_k & 3u]);
    cv_text(14, 40, &FONT_S, s, amber);
    cv_text(226 - text_w(&FONT_S, set.ed_e ? "ENV" : "AMP ENV"), 40, &FONT_S, set.ed_e ? "ENV" : "AMP ENV", C_DIMT);
    w[0] = 6 + (int32_t)p[0] * 44 / 127; w[1] = 6 + (int32_t)p[1] * 44 / 127; w[2] = 40; w[3] = 6 + (int32_t)p[3] * 44 / 127;
    tot = w[0] + w[1] + w[2] + w[3];
    for (k = 0; k < 4; k++) w[k] = w[k] * gw / tot;
    /* the curve: attack toward 1.25 (stopping at 1), decay and release exponential (as env_step) */
    {
        int32_t e = 0, r = 32768, xa = gx;
        for (i = 0; i <= 16; i++) {             /* attack: 1.25 (1 - 5^-u) */
            e = (int32_t)((5 * (32768 - r)) >> 2); if (e > 32768) e = 32768;
            xs[np] = xa + w[0] * i / 16; ys[np++] = e;
            r = (r * 29632) >> 15;
        }
        seg_end[0] = np; xa += w[0]; r = 32768;
        for (i = 1; i <= 16; i++) {             /* decay: s + (1 - s) e^-4.6u */
            r = (r * 24580) >> 15;
            xs[np] = xa + w[1] * i / 16; ys[np++] = sl + (((32768 - sl) * r) >> 15);
        }
        seg_end[1] = np; xa += w[1];
        xs[np] = xa + w[2]; ys[np] = ys[np - 1]; np++;
        seg_end[2] = np; xa += w[2]; r = 32768;
        for (i = 1; i <= 16; i++) {             /* release */
            r = (r * 24580) >> 15;
            xs[np] = xa + w[3] * i / 16; ys[np++] = (sl * r) >> 15;
        }
        seg_end[3] = np;
    }
    cv_rect(gx, by, gw, 1, C_TRACK);
    for (i = 0, k = 0; i + 1 < np; i++) {       /* fill under the curve, then the line */
        int32_t xa = xs[i], xb = xs[i + 1], ya = by - ys[i] * gh / 32768, yb = by - ys[i + 1] * gh / 32768;
        uint16_t c;
        while (k < 3 && i + 1 >= seg_end[k]) k++;
        c = k == (int32_t)(adsr_k & 3u) ? amber : C_ACC;
        for (x = xa; x < xb; x++) {
            int32_t y = ya + (yb - ya) * (x - xa) / (xb - xa);
            cv_rect(x, y, 1, by - y, k == (int32_t)(adsr_k & 3u) ? RGB(70, 58, 24) : RGB(44, 36, 66));
        }
        cv_line(xa, ya, xb, yb, c); cv_line(xa, ya - 1, xb, yb - 1, c);
    }
    for (k = 0; k < 3; k++) {                   /* the segment boundaries */
        px = xs[seg_end[k] - 1];
        for (py = gy; py < by; py += 4) cv_pset(px, py, C_DIMT);
    }
    {                                           /* A D S R and their values, spread over the width */
        char t[4][16];
        int32_t tw = 0, gap;
        for (k = 0; k < 4; k++) { q = cat(t[k], AS[k]); adsr_val(q, (uint32_t)k, p[k]); tw += text_w(&FONT_S, t[k]); }
        gap = (216 - tw) / 3;
        for (k = 0, x = 12; k < 4; k++) {
            cv_text(x, 160, &FONT_S, t[k], k == (int32_t)(adsr_k & 3u) ? amber : C_INK);
            x += text_w(&FONT_S, t[k]) + gap;
        }
    }
}

/* ---- 1.3: the drums' page: the pads as they lie (top row, bottom row), each lit as it is struck, the one being
 * edited outlined; its knobs below */
static int drum_anim(void)                      /* 1.6: a pad's flash still showing (the drums' page redraws only then) */
{
    uint32_t d;
    for (d = 0; d < NDRUM; d++) if (fm1_ms - drum_ms[d] < 170u) return 1;
    return lp_state == LP_PLAY || lp_state == LP_ODUB || lp_state == LP_REC;   /* (the loop's position bar) */
}
static void draw_drums(void)
{
    uint32_t d, k;
    char s[40], *p;
    const uint8_t *dp = set.dp[set.dsel % NDRUM];
    cv_begin(240, 240, C_BG);
    p = cat(s, "DRUMS  ");
    cat(p, KITNAME[set.dkit % NKIT]);
    cv_text(6, 4, &FONT_S, s, C_ACC);
    cv_text(204 - text_w(&FONT_S, DNAME[set.dsel % NDRUM]), 4, &FONT_S, DNAME[set.dsel % NDRUM], C_INK);
    draw_batt(210, 6);
    for (k = 0; k < 16u; k++) {                 /* k: the pad (0..7 the top row) */
        int32_t x = 4 + (int32_t)(k % 8u) * 29, y = 26 + (int32_t)(k / 8u) * 30;
        uint32_t dt;
        uint16_t c, cf;
        d = k < 8u ? k + 8u : k - 8u;
        dt = fm1_ms - drum_ms[d];
        c = RGB(DCOL[d][0], DCOL[d][1], DCOL[d][2]);
        cf = dt < 120u ? c : RGB(DCOL[d][0] / 5, DCOL[d][1] / 5, DCOL[d][2] / 5);
        cv_rect(x, y, 27, 26, cf);
        if (d == set.dsel) { cv_rect(x, y, 27, 2, C_INK); cv_rect(x, y + 24, 27, 2, C_INK); cv_rect(x, y, 2, 26, C_INK); cv_rect(x + 25, y, 2, 26, C_INK); }
        cv_text(x + 14 - text_w(&FONT_S, DSHORT[d]) / 2, y + 5, &FONT_S, DSHORT[d], dt < 120u ? C_BG : c);
    }
    for (k = 0; k < 7u; k++) {
        static const char *const KN[7] = {"KIT", "TUNE", "DECAY", "TONE", "LEVEL", "PAN", "DRUM VOL"};
        int32_t y = 90 + (int32_t)k * 18;
        uint32_t v = 0, max = 127;
        char val[16];
        val[0] = 0;
        switch (k) {
        case 0: cat(val, KITNAME[set.dkit % NKIT]); v = set.dkit; max = NKIT - 1u; break;
        case 1: fmt_signed(val, (int32_t)dp[0] - 24); v = dp[0]; max = 48; break;
        case 5: v = dp[4]; if (v < 60u) catn(cat(val, "L"), 64 - (int32_t)v); else if (v > 68u) catn(cat(val, "R"), (int32_t)v - 64); else cat(val, "C"); break;
        case 6: v = set.dvol; catn(val, (int32_t)v); break;
        default: v = dp[k - 1u]; catn(val, (int32_t)v);
        }
        catn(cat(s, "K"), (int32_t)k + 1);
        cv_text(6, y, &FONT_S, s, C_DIMT);
        cv_text(32, y, &FONT_S, KN[k], C_INK);
        bar(128, y + 7, 56, v, max, C_ACC);
        cv_text(234 - text_w(&FONT_S, val), y, &FONT_S, val, C_INK);
    }
    if (lp_state != LP_EMPTY) draw_loop(222, 120, 216);
    else cv_text(6, 222, &FONT_S, "FADER BANK: PRESETS", C_TRACK);
    draw_msg();
    cv_blit(0, 0);
}

/* ---- HOME: the sound as a wireframe (both parts, side by side, when layered or split) */
static uint32_t wire_key = 0xFFFFFFFFu, wa_v, wa_e;
static int32_t wr_a = 100, wr_b = 100;          /* each model's reach, to fit it to its place */
static int32_t wire_reach(uint32_t v0, uint32_t v1)
{
    int32_t r = 1;
    uint32_t i;
    for (i = v0; i < v1; i++) {
        int32_t x = wv[i][0], y = wv[i][1], z = wv[i][2], d = (x * x + y * y + z * z);
        if (d > r) r = d;
    }
    { int32_t q = 1; while (q * q < r) q++; return q; }
}
static uint16_t family_col(uint32_t eng, uint32_t instr)
{
    if (!eng) return C_ACC;
    if (eng == ENG_FM) return RGB(245, 120, 175);   /* FM: pink */
    if (eng == ENG_SAMPLE) return RGB(255, 160, 70);   /* the sampler: orange */
    switch (ITYPE[instr % NINSTR]) {
    case T_PLUCK: case T_BOW: return RGB(242, 194, 48);
    case T_PIANO: case T_EP: return RGB(236, 238, 242);
    case T_MODAL: return RGB(61, 187, 128);
    default: return RGB(45, 183, 191);
    }
}
static uint16_t bright(uint16_t c, int on)      /* a part that sounds glows: halfway to white */
{
    if (!on) return c;
    return (uint16_t)((((c >> 11) + 31u) >> 1) << 11 | ((((c >> 5) & 63u) + 63u) >> 1) << 5 | (((c & 31u) + 31u) >> 1));
}
static int part_sounds(uint32_t pt)
{
    uint32_t v;
    for (v = 0; v < NV; v++) if (voice[v].gate && voice[v].part == pt) return 1;
    return 0;
}
static void draw_sample_home(uint16_t col)
{
    static uint8_t pk[200];
    static uint32_t pk_key = 0xFFFFFFFFu;
    uint32_t ix = set.ed_sp[SP_SMP], key = ix | smp_gen << 8 | sbank.n << 24, x, v;
    char s[40], *p;
    if (ix >= sbank.n) {
        cv_text(120 - text_w(&FONT_S, "NO SAMPLE") / 2, 84, &FONT_S, "NO SAMPLE", col);
        cv_text(120 - text_w(&FONT_S, "SAVE + SEQ REC: RECORD") / 2, 110, &FONT_S, "SAVE + SEQ REC: RECORD", C_DIMT);
        cv_text(120 - text_w(&FONT_S, "OR SEND ONE FROM A PC") / 2, 130, &FONT_S, "OR SEND ONE FROM A PC", C_DIMT);
        return;
    }
    {
        const smp_ent_t *e = &sbank.e[ix];
        const uint8_t *d = smp_ptr(e->off);
        uint32_t a, b;
        if (key != pk_key) {                    /* the peaks, 200 columns (once a sample) */
            pk_key = key;
            for (x = 0; x < 200u; x++) {
                uint32_t i0 = e->len * x / 200u, i1 = e->len * (x + 1u) / 200u, m = 0, i;
                for (i = i0; i < i1; i += 2u) { int32_t q = ulaw_t[d[i]]; q = q < 0 ? -q : q; if ((uint32_t)q > m) m = (uint32_t)q; }
                pk[x] = (uint8_t)(m * 44u / 32768u);
            }
        }
        smp_range(e, set.ed_sp, &a, &b);
        for (x = 0; x < 200u; x++) {
            uint32_t i0 = e->len * x / 200u, h = pk[x] ? pk[x] : 1u;
            cv_rect(20 + (int32_t)x, 98 - (int32_t)h, 1, 2 * (int32_t)h, i0 >= a && i0 < b ? col : C_TRACK);
        }
        cv_rect(20 + (int32_t)(a * 200u / e->len), 50, 1, 96, C_INK);
        cv_rect(20 + (int32_t)((b - 1u) * 200u / e->len), 50, 1, 96, C_INK);
        if (set.ed_sp[SP_MODE] % NSM == SM_SLICE)
            for (x = 0; x < e->nslice; x++) cv_rect(20 + (int32_t)(e->slice[x] * 200u / e->len), 140, 1, 6, C_ACC);
        for (v = 0; v < NV; v++)                /* the play heads of part A */
            if (voice[v].eng == ENG_SAMPLE && voice[v].part == 0u && sv[v].on && sv[v].smp == ix) {
                uint32_t pos = sv[v].rev ? sv[v].loop_a + sv[v].span - 1u - sv[v].t : sv[v].loop_a + sv[v].t;
                cv_rect(20 + (int32_t)(pos * 200u / e->len), 48, 2, 100, C_WHITE);
            }
        p = cat(s, "SAMPLE  ");
        p = cat(p, SMNAME[set.ed_sp[SP_MODE] % NSM]);
        p = cat(p, "  ");
        p = note_name(p, e->root);
        cv_text(120 - text_w(&FONT_S, s) / 2, 164, &FONT_S, s, col);
    }
}
/* ---- 1.6: the strike pad (as the apps' modeling screen): while BANK A K2 / K3 of the model turn, where the
 * instrument is played (x: K3 PLUCK POS, HAMMER POS, MATERIAL, REED, JET, LIPS, BOW POS) and how hard (y: K2
 * HARDNESS, BREATH, BOW PRES) over a drawing of what is played: strings, tines, a bar, a bore */
static uint32_t strike_until, strike_k;
static void dash_h(int32_t x0, int32_t x1, int32_t y, uint16_t c) { int32_t x; for (x = x0; x < x1; x += 4) cv_rect(x, y, 2, 1, c); }
static void dash_v(int32_t x, int32_t y0, int32_t y1, uint16_t c) { int32_t y; for (y = y0; y < y1; y += 4) cv_rect(x, y, 1, 2, c); }
static void draw_strike(void)
{
    const int32_t x0 = 6, y0 = 34, fx = 18, fy = 58, fw = 204, fh = 96, cy = fy + fh / 2;
    uint32_t in = set.ed_mp[MP_INSTR] % NINSTR, ty = ITYPE[in], i;
    uint16_t col = family_col(ENG_MODEL, in), amber = RGB(242, 194, 48), wire = RGB(120, 124, 136);
    int32_t px = fx + (int32_t)set.ed_mp[MP_POS] * fw / 127, py = fy + fh - (int32_t)set.ed_mp[MP_EXC] * fh / 127;
    char s[32], *q;
    if ((int32_t)(strike_until - fm1_ms) <= 0) return;
    cv_rect(x0, y0, 228, 150, C_BG);
    cv_rect(x0, y0, 228, 1, C_TRACK); cv_rect(x0, y0 + 149, 228, 1, C_TRACK);
    cv_rect(x0, y0, 1, 150, C_TRACK); cv_rect(x0 + 227, y0, 1, 150, C_TRACK);
    cv_text(14, 40, &FONT_S, INAME[in], col);
    cv_text(226 - text_w(&FONT_S, mp_page(0, ty)), 40, &FONT_S, mp_page(0, ty), C_DIMT);
    switch (ty) {                               /* the instrument, drawn as a wire frame */
    case T_PLUCK: case T_PIANO: case T_BOW: {
        uint32_t n = ty == T_PIANO ? 3u : in == I_BASS ? 4u : 6u;
        for (i = 0; i < n; i++) cv_rect(fx + 2, cy - 24 + (int32_t)(i * 48u / (n - 1u)), fw - 4, i == n / 2u ? 2 : 1, wire);
        cv_rect(fx, cy - 30, 3, 60, wire); cv_rect(fx + fw - 3, cy - 30, 3, 60, wire);   /* the nut, the bridge */
        break;
    }
    case T_EP:
        for (i = 0; i < 5u; i++) cv_rect(fx + 2, cy - 26 + (int32_t)i * 13, (fw - 30) * (int32_t)(10u - i) / 10, i == 2u ? 2 : 1, wire);
        cv_rect(fx + fw - 22, cy - 32, 1, 64, wire); cv_rect(fx + fw - 6, cy - 32, 1, 64, wire);   /* the pickup */
        cv_rect(fx + fw - 22, cy - 32, 17, 1, wire); cv_rect(fx + fw - 22, cy + 31, 17, 1, wire);
        break;
    case T_MODAL:
        cv_rect(fx, cy - 16, fw, 1, wire); cv_rect(fx, cy + 16, fw, 1, wire);
        cv_rect(fx, cy - 16, 1, 33, wire); cv_rect(fx + fw - 1, cy - 16, 1, 33, wire);
        cv_rect(fx + fw * 224 / 1000, cy - 22, 1, 45, wire); cv_rect(fx + fw * 776 / 1000, cy - 22, 1, 45, wire);   /* the nodes */
        for (i = 0; i < 3u; i++) cv_rect(fx + fw / 2 - 12 + (int32_t)i * 12, cy + 22, 1, fh / 2 - 22, wire);   /* the resonator */
        break;
    case T_REED: {                              /* 1.7, the accordion: the treble keys, the bellows' folds, the bass */
        int32_t k, x1 = fx + 46, x2 = fx + fw - 40;
        cv_rect(fx, cy - 34, 40, 1, wire); cv_rect(fx, cy + 34, 40, 1, wire); cv_rect(fx, cy - 34, 1, 69, wire); cv_rect(fx + 40, cy - 34, 1, 69, wire);
        for (k = 0; k < 9; k++) cv_rect(fx + 4, cy - 30 + k * 7, 26, 1, wire);   /* the keys */
        for (k = 0; k < 8; k++) {               /* the folds, a zigzag top and bottom */
            int32_t xa = x1 + (x2 - x1) * k / 8, xb = x1 + (x2 - x1) * (k + 1) / 8, ya = k & 1 ? 26 : 32, yb = k & 1 ? 32 : 26;
            cv_line(xa, cy - ya, xb, cy - yb, wire); cv_line(xa, cy + ya, xb, cy + yb, wire);
            cv_rect(xa, cy - ya, 1, 2 * ya, (k & 1) ? RGB(70, 72, 80) : wire);
        }
        cv_rect(x2 + 4, cy - 30, 34, 1, wire); cv_rect(x2 + 4, cy + 30, 34, 1, wire); cv_rect(x2 + 38, cy - 30, 1, 61, wire);
        for (k = 0; k < 12; k++) cv_rect(x2 + 10 + (k % 3) * 9, cy - 22 + (k / 3) * 12, 3, 3, wire);   /* the bass buttons */
        break;
    }
    default: {                                  /* a bore: the mouthpiece, the holes; BRASS: the bell */
        int32_t xb = fx + fw - 40, k;
        cv_rect(fx, cy - 7, 14, 1, wire); cv_rect(fx, cy + 7, 14, 1, wire); cv_rect(fx, cy - 7, 1, 15, wire);
        cv_rect(fx + 14, cy - 11, xb - fx - 14, 1, wire); cv_rect(fx + 14, cy + 11, xb - fx - 14, 1, wire);
        for (k = 0; k < 40; k++) {
            int32_t r = ty == T_BRASS ? 11 + k * k * 22 / 1600 : 11;
            cv_pset(xb + k, cy - r, wire); cv_pset(xb + k, cy + r, wire);
        }
        if (ty != T_BRASS)
            for (k = 0; k < 6; k++) cv_rect(fx + 44 + k * (fw - 100) / 5, cy - 2, 5, 5, wire);
    }
    }
    dash_v(px, fy, fy + fh, strike_k == MP_POS ? amber : col);   /* where (x), how hard (y) */
    dash_h(fx, fx + fw, py, strike_k == MP_EXC ? amber : col);
    cv_rect(px - 4, py - 4, 9, 9, part_sounds(0) ? C_INK : col);
    cv_rect(px - 2, py - 2, 5, 5, C_BG);
    q = cat(cat(s, mp_name(MP_POS, ty)), " ");
    catn(q, (int32_t)set.ed_mp[MP_POS]);
    cv_text(12, 162, &FONT_S, s, strike_k == MP_POS ? amber : C_INK);
    q = cat(cat(s, mp_name(MP_EXC, ty)), " ");
    catn(q, (int32_t)set.ed_mp[MP_EXC]);
    cv_text(228 - text_w(&FONT_S, s), 162, &FONT_S, s, strike_k == MP_EXC ? amber : C_INK);
}

/* 2.1, VOICE: the pads sing (ob_vox.h): the top row the consonants K S T N H M Y R, the bottom row the vowels
 * A I U E O, N, the voicing mark (K -> G, S -> Z, T -> D, H -> B; twice: H -> P) and W. A consonant held and a
 * vowel struck: the syllable (a vowel alone: just the vowel); a consonant tapped waits for the next vowel (3 s). The keys sing it; with no key down the vowel pad
 * sings it on the last note played. PATCH held + a pad: a preset, as ever. The screen: the mouth and the syllable */
static uint8_t vox_note = 60, vox_padnote;      /* the last note a key played; the note a pad sings (0: none) */
static int vox_mode(void)
{
    return !set.mode && !drum_mode && set.ed_e == ENG_MODEL && set.ed_mp[MP_INSTR] % NINSTR == I_VOICE;
}
static char *vox_text(char *p, uint32_t c, uint32_t v)   /* "KA", "SHI", "TSU", "N" */
{
    static const char *const CN[NVC] = {"", "K", "S", "T", "N", "H", "M", "Y", "R", "W", "G", "Z", "D", "B", "P"};
    static const char *const VN[NVV] = {"A", "I", "U", "E", "O", "N"};
    c %= NVC; v %= NVV;
    if (v == VV_N) return cat(p, "N");
    if (c == VC_S && v == VV_I) return cat(p, "SHI");
    if (c == VC_T && v == VV_I) return cat(p, "CHI");
    if (c == VC_T && v == VV_U) return cat(p, "TSU");
    if (c == VC_H && v == VV_U) return cat(p, "FU");
    if ((c == VC_Z || c == VC_D) && v == VV_I) return cat(p, "JI");
    if (c == VC_D && v == VV_U) return cat(p, "ZU");
    if (c == VC_Y && (v == VV_I || v == VV_E)) return cat(p, VN[v]);
    if (c == VC_W && v != VV_A && v != VV_O) return cat(p, VN[v]);
    return cat(cat(p, CN[c]), VN[v]);
}
static uint8_t vox_hold, vox_used;               /* a consonant pad still down; a vowel sung on it */
static uint32_t vox_hc_ms;                       /* when the consonant was let go unused (a one-shot: tap K, tap A) */
static void vox_pad(uint32_t pad, uint32_t vel)  /* a pad event in VOICE (vel 0: let go) */
{
    uint32_t cons = pad < 8u ? VOX_TOP[pad] : pad == 8u + VOX_PAD_W ? VC_W : 0;
    if (cons) {                                  /* a consonant: held, or tapped (it waits for its vowel, 3 s) */
        if (vel) { vox_hc = (uint8_t)cons; vox_dk = 0; vox_hold = 1; vox_used = 0; }
        else if (vox_hc == cons) {
            vox_hold = 0;
            if (vox_used) { vox_hc = 0; vox_dk = 0; } else vox_hc_ms = fm1_ms;
        }
        return;
    }
    pad -= 8u;
    if (pad == VOX_PAD_DK) { if (vel && vox_dk < 2u) vox_dk++; return; }
    if (vel) {                                   /* a vowel (or N): the syllable */
        uint32_t c = vox_hc;
        if (c && !vox_hold && fm1_ms - vox_hc_ms > 3000u) c = 0;
        if (c && vox_dk) c = vox_dk >= 2u && c == VC_H ? VC_P : VOX_VOICED[c];
        vox_c = (uint8_t)c; vox_v = (uint8_t)pad; vox_trig++; vox_ms = fm1_ms;
        if (vox_hold) vox_used = 1; else { vox_hc = 0; vox_dk = 0; }   /* (a tapped consonant: used once) */
        if (!fm1_in.notes && !vox_padnote) {     /* no key down: the pad sings, on the last note played */
            vox_padnote = vox_note;
            play(vox_padnote, vel);
        }
    } else if (vox_padnote && pad == vox_v) { stop(vox_padnote); vox_padnote = 0; }
}
static void vox_pad_rgb(uint32_t k, uint32_t *r, uint32_t *g, uint32_t *b)   /* the pads' lights in VOICE */
{
    if (k < 8u) {                                /* the consonants: teal, the one held bright */
        int on = vox_hc == VOX_TOP[k];
        *r = on ? 60u : 6u; *g = on ? 220u : 30u; *b = on ? 200u : 28u;
        return;
    }
    k -= 8u;
    if (k == VOX_PAD_DK) { *r = vox_dk ? 230u : 30u; *g = vox_dk ? (vox_dk > 1u ? 90u : 190u) : 24u; *b = 0; return; }
    if (k == VOX_PAD_W) { int on = vox_hc == VC_W; *r = on ? 60u : 6u; *g = on ? 220u : 30u; *b = on ? 200u : 28u; return; }
    {                                            /* the vowels: coral, the one sung bright */
        int on = k == vox_v;
        *r = on ? 255u : 40u; *g = on ? 120u : 14u; *b = on ? 90u : 10u;
    }
}
/* the screen, after the midsagittal vocal-tract views of articulatory synthesizers: the head in profile (cyan), the
 * tongue (green, its surface and the air above it as lines up to the palate), the jaw (red), the lips (pink), the
 * soft palate (white: SHUT, or OPEN for N M), each moving from the consonant's place to the vowel's; the formants
 * above; the syllable at the lips (the last one fading); TONGUE JAW LIPS SOFT PALATE below */
static char vox_prev[8];                         /* the syllable before (fading at the lips) */
static uint8_t vox_shown_trig = 0xFF;
typedef struct { int16_t tx, ty, jaw, rnd, op, tip, vel; } vart_t;   /* front 0..256, high 0..256, open, round, the
                                                                         lips' opening, the tip up, the velum open */
static void vox_art(uint32_t c, uint32_t v, vart_t *a)
{
    static const vart_t VA[NVV] = {{120, 40, 230, 60, 220, 0, 0}, {220, 230, 60, 0, 80, 0, 0}, {50, 210, 80, 200, 60, 0, 0},
                                   {190, 150, 140, 20, 150, 0, 0}, {60, 120, 170, 220, 120, 0, 0}, {90, 170, 60, 60, 20, 0, 256}};
    *a = VA[v % NVV];
    switch (c) {
    case VC_K: case VC_G: a->tx = 40; a->ty = 256; a->jaw = 90; break;
    case VC_T: case VC_D: case VC_N: case VC_S: case VC_Z: case VC_R: a->tip = 256; a->ty = 180; a->tx = 180; a->jaw = 70;
        if (c == VC_N) a->vel = 256;
        if (c == VC_S || c == VC_Z) a->op = 40;
        break;
    case VC_M: case VC_B: case VC_P: a->op = 0; a->jaw = 50; if (c == VC_M) a->vel = 256; break;
    case VC_Y: a->tx = 220; a->ty = 240; a->jaw = 50; break;
    case VC_W: a->rnd = 256; a->op = 30; a->tx = 40; a->ty = 220; break;
    case VC_H: a->op = a->op + 40 > 256 ? 256 : a->op + 40; break;
    default: break;
    }
}
static void xhair(int32_t x, int32_t y, uint16_t c)
{
    uint32_t k;
    for (k = 0; k < 12u; k++) {
        uint32_t a0 = k * 357913941u, a1 = a0 + 357913941u;
        cv_line(x + ((sine(a0) * 5) >> 15), y + ((sine(a0 + 0x40000000u) * 5) >> 15), x + ((sine(a1) * 5) >> 15), y + ((sine(a1 + 0x40000000u) * 5) >> 15), c);
    }
    cv_line(x - 8, y, x + 8, y, c); cv_line(x, y - 8, x, y + 8, c);
}
static void draw_vox_home(uint16_t col)
{
    static const int16_t HEAD[][2] = {{42, 202}, {40, 196}, {34, 150}, {30, 110}, {36, 76}, {54, 54}, {82, 42}, {112, 42},
        {136, 50}, {152, 66}, {158, 84}, {157, 96}, {164, 106}, {172, 118}, {166, 124}, {158, 126}};   /* to the nose */
    static const int16_t CHIN[][2] = {{158, 166}, {154, 176}, {140, 182}, {124, 184}, {118, 194}, {118, 202}};
    const uint16_t CY = RGB(90, 200, 245), GR = RGB(80, 230, 120), RD = RGB(250, 90, 80), PK = RGB(240, 120, 210),
                   OR = RGB(245, 170, 90), WH = RGB(220, 222, 228);
    uint32_t c = vox_c % NVC, v = vox_v % NVV, dt = fm1_ms - vox_ms, k, nv = NV, best = 0;
    int32_t u, cx, cy, jy, lo, ux, tipx, tipy, rnd, f1, f2, f3;
    vart_t a, b;
    char s[24];
    if (vox_shown_trig != (uint8_t)vox_trig) {    /* (a new syllable: the last one fades at the lips) */
        static char cur[8];
        memcpy(vox_prev, cur, sizeof cur);
        cur[0] = 0; vox_text(cur, c, v);
        vox_shown_trig = (uint8_t)vox_trig;
    }
    /* the shape: the consonant's, then on to the vowel's over ~150 ms */
    vox_art(c, v, &a); vox_art(VC_NONE, v, &b);
    u = dt >= 160u || c == VC_NONE ? 256 : (int32_t)dt * 256 / 160;
#define VMIX(f) a.f = (int16_t)(a.f + (((b.f - a.f) * u) >> 8))
    VMIX(tx); VMIX(ty); VMIX(jaw); VMIX(rnd); VMIX(op); VMIX(tip); VMIX(vel);
#undef VMIX
    /* the formants: the newest voice singing, else the vowel's */
    f1 = VF1[v]; f2 = VF2[v]; f3 = VF3[v];
    for (k = 0; k < NV; k++)
        if (voice[k].eng == ENG_MODEL && mv[k].on && mv[k].type == T_VOX && voice[k].age >= best) { best = voice[k].age; nv = k; }
    if (nv < NV) { f1 = (int32_t)mv[nv].mdec[0]; f2 = (int32_t)mv[nv].mdec[1]; f3 = (int32_t)mv[nv].mdec[2]; }
    s[0] = 0; catn(cat(s, "F1 "), f1); cv_text(6, 30, &FONT_S, s, RGB(150, 120, 70));
    s[0] = 0; catn(cat(s, "F2 "), f2); cv_text(84, 30, &FONT_S, s, RGB(150, 120, 70));
    s[0] = 0; catn(cat(s, "F3 "), f3); cv_text(162, 30, &FONT_S, s, RGB(150, 120, 70));
    /* the head */
    for (k = 0; k + 1u < sizeof HEAD / sizeof HEAD[0]; k++) cv_line(HEAD[k][0], HEAD[k][1], HEAD[k + 1][0], HEAD[k + 1][1], CY);
    for (k = 0; k + 1u < sizeof CHIN / sizeof CHIN[0]; k++) cv_line(CHIN[k][0], CHIN[k][1], CHIN[k + 1][0], CHIN[k + 1][1], CY);
    cv_line(100, 108, 150, 106, CY); cv_line(104, 100, 148, 98, RGB(40, 90, 120));   /* the nasal cavity */
    cv_line(96, 118, 148, 114, CY);              /* the hard palate */
    cv_line(84, 120, 86, 202, CY);               /* the back of the throat */
    for (k = 0; k < 5u; k++) { cv_rect(52, 124 + (int32_t)k * 16, 14, 1, RGB(40, 90, 120)); cv_rect(52, 136 + (int32_t)k * 16, 14, 1, RGB(40, 90, 120));
                               cv_rect(52, 124 + (int32_t)k * 16, 1, 12, RGB(40, 90, 120)); cv_rect(65, 124 + (int32_t)k * 16, 1, 12, RGB(40, 90, 120)); }   /* the spine */
    /* the soft palate: up to the throat's wall (SHUT) or hanging (OPEN) */
    cv_line(96, 118, 86 + (a.vel * 4 >> 8), 120 + (a.vel * 16 >> 8), WH);
    /* the jaw (red): turns open about its hinge; the lower lip, the chin with it */
    jy = a.jaw * 22 >> 8;
    cv_line(98, 150, 150, 150 + jy, RD); cv_line(150, 150 + jy, 150, 156 + jy, RD);
    /* the lips (pink): the opening, rounded = forward and narrower */
    rnd = a.rnd * 8 >> 8;
    lo = a.op * 14 >> 8;
    ux = 158 + rnd;
    cv_line(150, 120, ux, 124, PK); cv_line(ux, 124, ux - 2, 128, PK);                       /* the upper lip */
    cv_line(150, 152 + jy, ux, 136 + lo + (jy >> 1), PK); cv_line(ux, 136 + lo + (jy >> 1), ux - 2, 130 + lo + (jy >> 1), PK);   /* the lower */
    cv_rect(148, 117, 2, 7, WH);                 /* the upper teeth */
    /* the tongue (green): from its root, its body by front / high, its tip (up to the ridge for T D N S Z R) */
    cx = 100 + a.tx * 38 / 256; cy = 152 - a.ty * 26 / 256;
    tipx = a.tip > 128 ? 144 : 140 + (a.tx > 150 ? 4 : 0); tipy = a.tip > 128 ? 118 + ((256 - a.tip) >> 4) : 146 + (jy >> 1);
    {
        int32_t px[6] = {88, cx - 18, cx - 6, cx + 8, cx + 20, tipx}, py[6] = {198, cy + 6, cy - 10, cy - 12, cy - 4, tipy};
        for (k = 0; k < 5u; k++) cv_line(px[k], py[k], px[k + 1], py[k + 1], GR);
        for (k = 1; k < 5u; k++) cv_line(cx, cy + 12, px[k], py[k], RGB(40, 120, 70));   /* (the muscle's fan) */
        for (k = 0; k < 9u; k++) {               /* the air above it, up to the palate (the tube's width) */
            int32_t x = 92 + (int32_t)k * 6, yt, yp = 118 - (x - 96) * 4 / 52, kk;
            for (kk = 0, yt = 200; kk < 5; kk++)
                if (x >= px[kk] && x <= px[kk + 1] && px[kk + 1] != px[kk]) yt = py[kk] + (py[kk + 1] - py[kk]) * (x - px[kk]) / (px[kk + 1] - px[kk]);
            if (yt > yp + 2 && yt < 200) cv_line(x, yp + 1, x, yt - 1, OR);
        }
    }
    xhair(cx, cy + 4, GR); xhair(ux - 2, 130 + (lo >> 1), PK); xhair(150, 152 + jy, RD);
    /* the syllable at the lips (the last one above it, dim) */
    if (vox_prev[0]) cv_text(186, 82, &FONT_S, vox_prev, RGB(90, 94, 104));
    s[0] = 0; vox_text(s, c, v);
    cv_text(180, 104, &FONT_L, s, part_sounds(0) ? GR : RGB(50, 140, 80));
    if (vox_hc) {                                /* a consonant held, waiting for its vowel */
        static const char *const CN[NVC] = {"", "K", "S", "T", "N", "H", "M", "Y", "R", "W", "G", "Z", "D", "B", "P"};
        uint32_t hc = vox_hc;
        if (vox_dk) hc = vox_dk >= 2u && hc == VC_H ? VC_P : VOX_VOICED[hc];
        s[0] = 0; cat(cat(s, CN[hc % NVC]), "-");
        cv_text(186, 150, &FONT_S, s, RGB(60, 220, 200));
    }
    /* the legend: TONGUE (the vowel), JAW, LIPS, SOFT PALATE */
    {
        static const char *const VL[NVV] = {"a", "i", "u", "e", "o", "N"};
        char t[8];
        cv_rect(8, 207, 3, 3, GR); cv_rect(66, 207, 3, 3, RD); cv_rect(124, 207, 3, 3, PK); cv_rect(182, 207, 3, 3, WH);
        cv_text(8, 216, &FONT_S, VL[v], GR);
        t[0] = 0; catn(cat(catn(t, a.jaw >= 256 ? 1 : 0), "."), a.jaw >= 256 ? 0 : a.jaw * 10 / 256); cv_text(66, 216, &FONT_S, t, RD);   /* (0.0 .. 1.0) */
        t[0] = 0; catn(cat(catn(t, a.op * 20 / 256 / 10), "."), a.op * 20 / 256 % 10); cv_text(124, 216, &FONT_S, t, PK);
        cv_text(182, 216, &FONT_S, a.vel > 128 ? "OPEN" : "SHUT", WH);
    }
    (void)col;
}
static void draw_home(void)
{
    uint32_t b = set.ed_cp % NPATCH;
    uint32_t ka = set.ed_e == ENG_FM ? 100u + set.ed_fm[FM_ALGO] % NALGO : set.ed_e == ENG_MODEL ? 1u + set.ed_mp[MP_INSTR] % NINSTR : 0u;
    uint32_t kb = set.eng[b] == ENG_FM ? 100u + set.fm[b][FM_ALGO] % NALGO : set.eng[b] == ENG_MODEL ? 1u + set.mp[b][MP_INSTR] % NINSTR : 0u;
    uint32_t key = ka | kb << 8 | (uint32_t)set.ed_c << 16;
    uint32_t ang = fm1_ms * 0x60000u;
    uint16_t ca = family_col(set.ed_e % NENG, set.ed_mp[MP_INSTR]), cb = family_col(set.eng[b] % NENG, set.mp[b][MP_INSTR]);
    char s[40], *p;
    if (key != wire_key) {                      /* (re)build the models */
        wire_key = key; wnv = wne = 0;
        wire_build(ka); wa_v = wnv; wa_e = wne;
        if (set.ed_c) wire_build(kb);
        wr_a = wire_reach(0, wa_v); wr_b = wire_reach(wa_v, wnv);
    }
    cv_begin(240, 240, C_BG);
    draw_head();
    if (!set.ed_c && set.ed_e == ENG_FM) {     /* FM: the algorithm, each operator glowing with its envelope */
        uint32_t k, v, best = 0, vv = NV;
        int32_t sc = 66 * 420 / wr_a, ang2 = (int32_t)(fm1_ms * 0x30000u);
        for (v = 0; v < NV; v++)               /* the newest FM voice of part A */
            if (voice[v].eng == ENG_FM && voice[v].part == 0u && (voice[v].gate || voice[v].aenv) && voice[v].age >= best) { best = voice[v].age; vv = v; }
        wire_draw(0, wa_v, 0, wfm_e[0], 120, 92, sc, (uint32_t)ang2, C_DIMT);
        for (k = 0; k < 4u; k++) {
            int32_t lv = vv < NV ? fmv[vv].amp[k] : 0;
            uint16_t c = (FMCAR[set.ed_fm[FM_ALGO] % NALGO] >> k & 1u) ? ca : RGB(150, 120, 230);
            wire_draw(0, wa_v, wfm_e[k], wfm_e[k + 1], 120, 92, sc, (uint32_t)ang2, lv > 2000 ? bright(c, 1) : lv > 200 ? c : C_TRACK);
        }
        p = cat(s, "FM  ");
        p = cat(p, FMVNAME[set.ed_fm[FM_VOICE] % NFMV]);
        p = cat(p, "  ALG ");
        catn(p, (int32_t)set.ed_fm[FM_ALGO] % NALGO + 1);
        cv_text(120 - text_w(&FONT_S, s) / 2, 164, &FONT_S, s, ca);
    } else if (!set.ed_c && set.ed_e == ENG_SAMPLE) {   /* 1.5: the sample's waveform, START / END, the slices, the heads */
        draw_sample_home(ca);
    } else if (!set.ed_c && vox_mode()) {        /* 2.1: the voice: the vocal tract (its own screen, to the bottom) */
        draw_vox_home(ca);
        if (lp_state != LP_EMPTY) draw_loop(176, 206, 196);
        draw_adsr();
        draw_strike();
        draw_msg();
        cv_blit(0, 0);
        return;
    } else if (!set.ed_c) {
        wire_draw(0, wa_v, 0, wa_e, 120, 98, 66 * 420 / wr_a, ang, bright(ca, part_sounds(0)));
        p = cat(s, set.ed_e ? "MODEL  " : "ANALOG  ");
        cat(p, set.ed_e ? INAME[set.ed_mp[MP_INSTR] % NINSTR] : WNAME[set.ed.p[P_WAVE] % NWAVE]);
        cv_text(120 - text_w(&FONT_S, s) / 2, 164, &FONT_S, s, ca);
    } else {
        /* part B on the left (it is the lower part of a split), part A on the right */
        wire_draw(wa_v, wnv, wa_e, wne, 62, 82, 46 * 420 / wr_b, ang, bright(cb, part_sounds(1)));
        wire_draw(0, wa_v, 0, wa_e, 178, 82, 46 * 420 / wr_a, ang + 0x20000000u, bright(ca, part_sounds(0)));
        cv_text(62 - text_w(&FONT_S, slot_name(b)) / 2, 132, &FONT_S, slot_name(b), cb);
        cv_text(178 - text_w(&FONT_S, ed_name()) / 2, 132, &FONT_S, ed_name(), ca);
        if (set.ed_c == 1u) {                   /* LAYER: one on top of the other */
            cv_text(120 - text_w(&FONT_L, "+") / 2, 72, &FONT_L, "+", C_INK);
            p = catn(cat(s, "LAYER  B LEVEL "), set.ed_cl);
            cv_text(120 - text_w(&FONT_S, s) / 2, 156, &FONT_S, s, C_DIMT);
        } else {                                /* SPLIT: a keyboard, the split point marked */
            int32_t lo = 48 + 12 * set.oct, x = 6 + ((int32_t)set.ed_cs - lo) * 228 / 37, kx;
            if (x < 6) x = 6;
            if (x > 234) x = 234;
            cv_rect(6, 168, x - 6, 10, cb);
            cv_rect(x, 168, 234 - x, 10, ca);
            for (kx = 0; kx <= 37; kx++) cv_rect(6 + kx * 228 / 37, 168, 1, 10, C_BG);
            cv_rect(x - 1, 164, 3, 18, C_INK);
            p = note_name(cat(s, "SPLIT "), set.ed_cs);
            (void)p;
            cv_text(x - text_w(&FONT_S, s) / 2 < 6 ? 6 : x + text_w(&FONT_S, s) / 2 > 234 ? 234 - text_w(&FONT_S, s) : x - text_w(&FONT_S, s) / 2, 150, &FONT_S, s, C_INK);
        }
    }
    draw_status();
    if (lp_state == LP_EMPTY) {
#ifndef DINGHY_HOST
        p = cat(catn(cat(s, "CPU "), (int32_t)(cpu_pct / 16u)), "%");
        cv_text(234 - text_w(&FONT_S, s), 214, &FONT_S, s, C_TRACK);
#endif
    }
    cv_text(6, 214, &FONT_S, "PATCH: KNOBS", C_TRACK);
    draw_adsr();
    draw_strike();
    draw_msg();
    cv_blit(0, 0);
}

static void draw_synth(void)
{
    static const char *const FN[4] = {"ATK", "DEC", "SUS", "REL"};
    const uint8_t *pp = set.ed.p;
    uint32_t k;
    char s[40];
    cv_begin(240, 240, C_BG);
    draw_head();
    for (k = 0; k < 7u; k++) {
        int32_t y = 36 + (int32_t)k * 21;
        uint32_t v, max;
        char val[28];
        const char *name = knob_info(set.bank % NBANK, k, val, &v, &max);
        int dim = set.bank >= BK_FX1 && !set.ed_fxon;
        catn(cat(s, "K"), (int32_t)k + 1);
        cv_text(6, y, &FONT_S, s, C_DIMT);
        cv_text(32, y, &FONT_S, name, name[0] == '-' ? C_TRACK : dim ? C_DIMT : C_INK);
        if (name[0] && name[0] != '-') {
            cv_text(234 - text_w(&FONT_S, val), y, &FONT_S, val, dim ? C_DIMT : C_INK);
            if (text_w(&FONT_S, val) < 100) bar(128, y + 7, 56 - (text_w(&FONT_S, val) > 50 ? 40 : 0), v, max, dim ? C_DIMT : C_ACC);
        }
    }
    for (k = 0; k < 4u; k++) {                  /* the faders: the amp envelope (the model's breath / bow too) */
        int32_t x = 6 + (int32_t)k * 58, h = (int32_t)pp[P_AA + k] * 28 / 127;
        cv_text(x, 210, &FONT_S, FN[k], C_DIMT);
        cv_rect(x + 40, 236 - 28, 6, 28, C_TRACK);
        cv_rect(x + 40, 236 - h, 6, h, C_INK);
    }
    draw_status();
    draw_adsr();
    draw_strike();
    draw_msg();
    cv_blit(0, 0);
}

/* ================================================================ MIDI in */
/* ---- 1.3: the drums from the main loop */
static void drum_hit(uint32_t d, uint32_t vel, const uint8_t *dp, uint32_t kit)   /* 1.4: with these knobs, this kit */
{
    d %= NDRUM;
    if (!vel) return;
    drum_dp[d] = dp; drum_kit[d] = (uint8_t)(kit % NKIT);
    drum_vel[d] = (uint8_t)(vel > 127u ? 127u : vel);
    drum_trig[d]++;
    drum_ms[d] = fm1_ms;
}
static void drum_play(uint32_t d, uint32_t vel, int live)   /* live: from a pad or MIDI (into the take, out on MIDI) */
{
    d %= NDRUM;
    if (!vel) return;
    drum_hit(d, vel, &set.dp[0][0], set.dkit);
    if (live) { lp_live(128u + d, vel); midi_send(0x99u, DGM[d], vel); set.dsel = (uint8_t)d; }
}
static void drum_defaults(void)
{
    static const uint8_t PAN[NDRUM] = {64, 64, 60, 70, 40, 56, 76, 72, 84, 84, 50, 80, 90, 74, 58, 64};
    uint32_t d;
    set.dkit = 0; set.dvol = 100; set.dsel = 0;
    for (d = 0; d < NDRUM; d++) { set.dp[d][0] = 24; set.dp[d][1] = 64; set.dp[d][2] = 64; set.dp[d][3] = 100; set.dp[d][4] = PAN[d]; }
}
#include "ob_seq.h"                             /* 1.7: the sequencers (the GLOBE screen) */
#define OB_DRONE_UI
#include "ob_drone.h"                           /* 1.8: the drone's page */
static void sp_defaults(void)                   /* 1.5: the sampler's knobs, every preset */
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) memcpy(set.sp[i], SP_DEF, NSP);
    memcpy(set.ed_sp, SP_DEF, NSP);
}
static void sh_defaults(void)                   /* 1.6: SHIMMER's knobs, every preset (as 1.5 sounded) */
{
    uint32_t i;
    for (i = 0; i < NPATCH; i++) memcpy(set.psh[i], SH_DEF, NSH);
    memcpy(set.ed_sh, SH_DEF, NSH);
}
static uint32_t idle_ok;
/* the keys: read in the main loop and (0.6) while the screen is sent too, so a busy screen never delays a note */
static uint8_t key_note[FM1_NKEY];
static uint32_t keys_prev;
static void keys_poll(void)
{
    uint32_t keys = fm1_in.notes, down = keys & ~keys_prev, up = keys_prev & ~keys, k, base = (uint32_t)(48 + 12 * set.oct);
    int32_t e;
    keys_prev = keys;
    for (k = 0; k < 27u; k++) {
        uint32_t key = SMK_KEY_F3 + k, vel = fm1_in.key_vel[key];
        if (down >> k & 1u && fm1_in.buttons >> BTN_ENV & 1u) {   /* 1.8: CHORD held: the drone's root */
            int32_t n = (int32_t)(base + key);
            while (n > DR_MAX[DR_NOTE]) n -= 12;
            while (n < DR_MIN[DR_NOTE]) n += 12;
            set.dr[DR_NOTE] = (uint8_t)n; dr_used = 1; dr_say(DR_NOTE);
            continue;
        }
        if (down >> k & 1u) {
            key_note[key] = (uint8_t)(base + key);
            vox_note = key_note[key];               /* (2.1: the note a vowel pad sings on) */
            play(key_note[key], vel);
            lp_live(key_note[key], vel);
            midi_send(0x90u, key_note[key], vel);
        }
        if (up >> k & 1u && key_note[key]) { stop(key_note[key]); if (!pedal) lp_live(key_note[key], 0); midi_send(0x80u, key_note[key], 0); key_note[key] = 0; }
    }
    while ((e = smk_extkey_take()) >= 0) {
        uint32_t key = (uint32_t)e >> 8, vel = (uint32_t)e & 0x7Fu;
        if (key >= FM1_NKEY) continue;
        if (vel && fm1_in.buttons >> BTN_ENV & 1u) {   /* 1.8: CHORD held: the drone's root */
            int32_t n = (int32_t)(base + key);
            while (n > DR_MAX[DR_NOTE]) n -= 12;
            while (n < DR_MIN[DR_NOTE]) n += 12;
            set.dr[DR_NOTE] = (uint8_t)n; dr_used = 1; dr_say(DR_NOTE);
            continue;
        }
        if (vel) {
            key_note[key] = (uint8_t)(base + key);
            play(key_note[key], vel);
            lp_live(key_note[key], vel);
            midi_send(0x90u, key_note[key], vel);
        } else if (key_note[key]) { stop(key_note[key]); if (!pedal) lp_live(key_note[key], 0); midi_send(0x80u, key_note[key], 0); key_note[key] = 0; }
    }
}
static void midi_in(void)
{
    uint8_t st, d1, d2;
    while (midi_get(&st, &d1, &d2)) {
        uint32_t ty = st & 0xF0u;
        if ((st & 0x0Fu) == 9u && (ty == 0x90u || ty == 0x80u)) {   /* channel 10: the drums (GM notes) */
            uint32_t d;
            if (ty == 0x90u && d2) for (d = 0; d < NDRUM; d++) if (DGM[d] == d1) { drum_play(d, d2, 0); break; }
            continue;
        }
        if (ty == 0x90u && d2) play(d1, d2);
        else if (ty == 0x80u || ty == 0x90u) stop(d1);
        else if (ty == 0xB0u && d1 == 1u) modw = d2;
        else if (ty == 0xB0u && d1 == 64u) pedal_set(d2 >= 64u);   /* the sustain pedal */
    }
}
static void app_idle(void)
{
    if (idle_ok) { keys_poll(); midi_in(); seq_service(); }
    if (sr_state != SR_IDLE && sr_w - sr_r >= 256u) sr_poll();   /* (1.5: resampling keeps writing while the screen goes out) */
}
/* ---- 1.5: the sampler's SysEx (tools/sampler.html): F0 7D 4F 42 ... F7 */
static void smp_reply(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    static uint8_t m[420];
    uint32_t i, k = 0;
    if (n > sizeof m - 6u) n = sizeof m - 6u;
    m[k++] = 0xF0; m[k++] = 0x7D; m[k++] = 0x4F; m[k++] = 0x42; m[k++] = (uint8_t)((cmd | 0x40u) & 0x7Fu);
    for (i = 0; i < n; i++) m[k++] = a[i] & 0x7Fu;
    m[k++] = 0xF7;
#if defined(OB_SYSEX_OUT)
    OB_SYSEX_OUT(m, k);                         /* (the apps: apple/engine/ob_apple_host.h) */
#elif defined(DINGHY_HOST)
    printf("%6u ms  SysEx out", fm1_ms);
    for (i = 0; i < k && i < 24u; i++) printf(" %02X", m[i]);
    printf("%s\n", k > 24u ? " ..." : "");
#else
    ota_wire_send(m, k);
#endif
}
/* 1.6: presets as bytes (ob_preset.h): the iOS / Mac apps and the uploader page take them from and give them to the
 * keyboard. 10 GET slot (0..15, 127: the sound being played) -> ok, the preset 7 in 8; 11 PUT slot + the preset 7 in 8
 * -> ok (the slot is saved; the sound being played changes only when slot is 127, or it is that slot, unchanged) */
#include "ob_preset.h"
static volatile uint8_t sx_changed;             /* a PUT: the main loop saves and redraws */
static void preset_sysex(const uint8_t *p, uint32_t n)
{
    static uint8_t b[OBP_MAX], r[OBP_MAX / 7u * 8u + 16u];
    uint32_t cmd = p[3], k = 0, i, m;
    int32_t slot = n > 4u ? (p[4] >= NPATCH ? -1 : (int32_t)p[4]) : -2;
    uint8_t *q = r;
    if (slot < -1) { r[0] = 1; smp_reply(cmd, r, 1); return; }
    if (cmd == 0x10u) {
        m = preset_pack(slot, 0, b, sizeof b);
        *q++ = m ? 0 : 3;
        *q++ = slot < 0 ? 127u : (uint8_t)slot;
        for (i = 0; i < m; i += 7u) {           /* 7 in 8, as the samples come in */
            uint32_t j, g = m - i < 7u ? m - i : 7u, hi = 0;
            for (j = 0; j < g; j++) hi |= (uint32_t)(b[i + j] >> 7) << j;
            *q++ = (uint8_t)hi;
            for (j = 0; j < g; j++) *q++ = b[i + j] & 0x7Fu;
        }
        smp_reply(cmd, r, (uint32_t)(q - r));
        return;
    }
    p += 5; n -= 5;                             /* PUT: the bytes after the slot */
    while (n && k < sizeof b) {
        uint32_t hi = *p++, g = n - 1u < 7u ? n - 1u : 7u;
        n--;
        for (i = 0; i < g && k < sizeof b; i++) b[k++] = (uint8_t)(p[i] | ((hi >> i) & 1u) << 7);
        p += g; n -= g;
    }
    if (slot < 0 || (slot == set.cur && !set.ed_dirty)) all_off();
    if (preset_unpack(slot, b, k, 0)) { r[0] = 2; smp_reply(cmd, r, 1); return; }
    if (slot >= 0 && slot == set.cur && !set.ed_dirty) recall((uint32_t)slot);
    sx_changed = 1;
    r[0] = 0; r[1] = slot < 0 ? 127u : (uint8_t)slot;
    smp_reply(cmd, r, 2);
}
static void app_sysex(const uint8_t *p, uint32_t n)
{
    if (n > 3u && p[3] == 0x12u) {              /* 1.6: STATUS (tools/smk_bench.py): the audio interrupt's load now and at
                                                   worst since the last ask (%), the voices sounding, shed, the limiter */
        uint8_t r[11];
        uint32_t v, nv = 0;
        for (v = 0; v < NV; v++) if (voice[v].gate || voice[v].ast || voice[v].aenv || (voice[v].eng == ENG_MODEL && mv[v].on)) nv++;
        r[0] = 0; r[1] = (uint8_t)(cpu_pct / 16u > 127u ? 127u : cpu_pct / 16u); r[2] = (uint8_t)(cpu_max > 127u ? 127u : cpu_max);
        r[3] = (uint8_t)nv; r[4] = (uint8_t)(voices_shed & 127u); r[5] = (uint8_t)(lim_min >> 8 & 127); r[6] = (uint8_t)(bus_g >> 8 & 127);
        r[7] = (uint8_t)(cpu_syn_max > 127u ? 127u : cpu_syn_max);
        r[8] = (uint8_t)(cpu_fx_max > 127u ? 127u : cpu_fx_max);
        r[9] = (uint8_t)((out_pk > 32767 ? 32767 : out_pk) >> 7 & 127); r[10] = (uint8_t)((out_pk > 32767 ? 32767 : out_pk) & 127);   /* (2.0.1: the loudest sample out, 14 bits) */
        cpu_max = 0; cpu_syn_max = 0; cpu_fx_max = 0; lim_min = 32767; out_pk = 0;
        smp_reply(0x12u, r, 11u);
        return;
    }
    if (n > 3u && (p[3] == 0x10u || p[3] == 0x11u)) { preset_sysex(p, n); return; }
    if (sr_state != SR_IDLE) { uint8_t busy = 7; smp_reply(n > 3u ? p[3] : 0u, &busy, 1); return; }   /* (resampling) */
    if (n > 3u && (p[3] == 0x03u || p[3] == 0x06u || p[3] == 0x07u)) all_off();   /* (the bank changes) */
    smp_sysex(p, n);
}
/* ---- 1.5: resampling, from the main loop */
static uint32_t sr_pending;                     /* when SAVE + SEQ REC asked for it (the erase waits for the next pass) */
static uint32_t sr_stop_req;
static void sr_service(void)
{
    if (sr_pending && fm1_ms - sr_pending > 60u) {   /* (the screen says PREPARING first) */
        int rc;
        sr_pending = 0;
        rc = sr_arm();
        if (rc == -1) say(sbank.n >= NSMPL ? "SAMPLES FULL" : "NO SPACE LEFT", 1500u, RGB(240, 80, 63));
        else if (rc) say("FLASH ERROR", 1500u, RGB(240, 80, 63));
        else say("PLAY TO RECORD", 1500u, RGB(240, 80, 63));
    }
    if (sr_state == SR_IDLE && !sr_stop_req) return;
    if (sr_poll() || sr_stop_req) {             /* full, or SAVE + SEQ REC again: the take ends */
        int ix;
        sr_stop_req = 0;
        sr_state = SR_IDLE;
        sr_poll();                              /* (what is left in the ring) */
        ix = sr_finish();
        if (ix < 0) { say("NOTHING RECORDED", 1200u, C_DIMT); return; }
        all_off();
        set.ed_e = ENG_SAMPLE;                  /* the new sample, ready on the keys */
        memcpy(set.ed_sp, SP_DEF, NSP);
        set.ed_sp[SP_SMP] = (uint8_t)ix;
        set.ed_dirty = 1;
        {
            char m[24], *p = cat(m, "SAMPLE ");
            p = catn(p, ix + 1);
            p = cat(p, " ");
            if (sbank.e[ix].flags & 1u) cat(p, "(NO PITCH)"); else note_name(p, sbank.e[ix].root);
            say(m, 1800u, RGB(255, 160, 70));
        }
    }
}

/* ================================================================ the main loop */
static uint32_t tap_t[5], tap_n;
static void tap(void)
{
    uint32_t now = fm1_ms;
    if (tap_n && now - tap_t[tap_n - 1u] > 2500u) tap_n = 0;
    if (tap_n == 5u) { uint32_t i; for (i = 0; i < 4u; i++) tap_t[i] = tap_t[i + 1u]; tap_n = 4; }
    tap_t[tap_n++] = now;
    if (tap_n >= 2u) {
        uint32_t iv = (tap_t[tap_n - 1u] - tap_t[0]) / (tap_n - 1u);
        if (iv) {
            uint32_t b = (60000u + iv / 2u) / iv;
            set.bpm = (uint16_t)(b < 20u ? 20u : b > 300u ? 300u : b);
        }
    }
}

/* ================================================================ 1.4: the start and shutdown pictures */
#include "ob_splash.h"
static uint16_t spl_pal[16];
static void spl_palette(const splash_t *sp, uint32_t lvl, uint16_t *pal)   /* the colour at coverage 0..15, lvl 0..16 */
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        pal[i] = swap16(RGB(sp->r * i * lvl / 240u, sp->g * i * lvl / 240u, sp->b * i * lvl / 240u));
}
static void splash_draw(const splash_t *sp, uint32_t lvl)   /* the picture at lvl 0..16 (0: black); rows 0..71 left */
{
    uint32_t i, x, y, di = 0, run = 0, val = 0, strip;
    spl_palette(sp, lvl, spl_pal);
    for (strip = 0; strip < 2u; strip++) {      /* (the canvas: 240 x 84 rows at a time, from row 72) */
        uint32_t ys = 72u + strip * 84u;
        lcd_sync();
        for (i = 0; i < 240u * 84u; i++) cv_px[i] = 0;
        for (y = ys; y < ys + 84u; y++) {
            uint16_t *row = cv_px + (y - ys) * 240u + sp->x;
            if (y < sp->y || y >= sp->y + sp->h) continue;
            for (x = 0; x < sp->w; x++) {
                if (!run) { uint8_t c = di < sp->n ? sp->d[di++] : 0u; run = (c >> 4) + 1u; val = c & 15u; }
                if (val) row[x] = spl_pal[val];
                run--;
            }
        }
        lcd_blit(0, ys, 240, 84, cv_px);
    }
    lcd_sync();
}
/* the word, in dots, rising: each dot lights at its time (a sweep from the left), flashes nearly white, settles to
 * cream; the word lifts 8 px off its shadow (the drawing's ink, below right) in the first 1.4 s. t: ms, glvl 0..16 */
#define SPL_BAND_Y 8u
#define SPL_BAND_H 64u
static void spl_dot(int32_t x, int32_t y, uint16_t c, uint16_t soft)   /* a 4 x 4 dot, its corners soft */
{
    int32_t i, j;
    for (j = 0; j < 4; j++)
        for (i = 0; i < 4; i++) {
            int32_t yy = y + j - (int32_t)SPL_BAND_Y, corner = (i == 0 || i == 3) && (j == 0 || j == 3);
            uint16_t *p;
            if ((uint32_t)(x + i) >= 240u || (uint32_t)yy >= SPL_BAND_H) continue;
            p = &cv_px[(uint32_t)yy * 240u + (uint32_t)(x + i)];
            if (!corner) *p = c; else if (!*p) *p = soft;
        }
}
static void spl_word(const uint8_t *dots, uint32_t n, uint32_t t, uint32_t glvl)
{
    static const uint32_t CR = 236, CG = 228, CB = 208;   /* cream; the shadow: the ink */
    uint32_t i, lift = t >= 1400u ? 8u * 256u : 8u * 256u - (8u * 256u * (1400u - t) / 1400u) * (1400u - t) / 1400u;
    int32_t up = (int32_t)(8u * 256u - lift) >> 8;   /* 8 .. 0 px still to rise (eased out) */
    lcd_sync();
    for (i = 0; i < 240u * SPL_BAND_H; i++) cv_px[i] = 0;
    for (i = 0; i < n; i++) {                   /* the shadows first: they grow as the word lifts */
        const uint8_t *d = dots + 3u * i;
        uint32_t at = d[2] * 10u, a, s;
        if (t < at) continue;
        a = t - at > 300u ? 16u : (t - at) * 16u / 300u;
        s = a * (8u - (uint32_t)up) / 8u * glvl / 16u;   /* 0..16 */
        spl_dot(d[0] + 2, d[1] + 3, swap16(RGB(89u * s / 16u, 80u * s / 16u, 68u * s / 16u)),
                swap16(RGB(45u * s / 16u, 40u * s / 16u, 34u * s / 16u)));
    }
    for (i = 0; i < n; i++) {
        const uint8_t *d = dots + 3u * i;
        uint32_t at = d[2] * 10u, dt, r, g, b;
        if (t < at) continue;
        dt = t - at;
        if (dt < 200u) {                        /* lighting: 0 -> nearly white */
            r = 250u * dt / 200u; g = 248u * dt / 200u; b = 236u * dt / 200u;
        } else if (dt < 600u) {                 /* settling: -> cream */
            uint32_t k = dt - 200u;
            r = 250u - (250u - CR) * k / 400u; g = 248u - (248u - CG) * k / 400u; b = 236u - (236u - CB) * k / 400u;
        } else { r = CR; g = CG; b = CB; }
        r = r * glvl / 16u; g = g * glvl / 16u; b = b * glvl / 16u;
        spl_dot(d[0], d[1] + up, swap16(RGB(r, g, b)), swap16(RGB(r / 2u, g / 2u, b / 2u)));
    }
    lcd_blit(0, SPL_BAND_Y, 240, SPL_BAND_H, cv_px);
    lcd_sync();
}
static void spl_anim(const spl_anim_t *an, uint32_t n, uint32_t frame)   /* the patches that move, at frame 0 ..
                                                                            SPL_NF-1 (in the picture's colours) */
{
    uint32_t j, i;
    for (j = 0; j < n; j++) {
        const spl_anim_t *a = &an[j];
        const uint8_t *d = a->d + a->off[frame % SPL_NF];
        uint32_t px = (uint32_t)a->w * a->h;
        lcd_sync();
        for (i = 0; i < px;) {
            uint8_t c = *d++;
            uint32_t run = (c >> 4) + 1u;
            uint16_t col = spl_pal[c & 15u];
            while (run-- && i < px) cv_px[i++] = col;
        }
        lcd_blit(a->x, a->y, a->w, a->h, cv_px);
    }
    lcd_sync();
}
static void splash_wait(uint32_t ms)            /* (the main loop's duties meanwhile: USB, the watchdog) */
{
#ifdef DINGHY_HOST
    if (!getenv("OB_SPLASH")) return;           /* (the test scripts' times: no pause on the host) */
#endif
    uint32_t t0 = fm1_ms;
    while (fm1_ms - t0 < ms) platform_poll();
}
/* a screen for about 5 s: the drawing fades in, the word rises in dots, the drawing moves (a loop of SPL_NF frames:
 * Hello the flowers sway; Good Bye the flowers, the curtain, the speed lines, the wheels), it all fades out */
#define SPL_FADE 8u
#define SPL_HOLD 3900u
static void splash_show(const splash_t *pic, const uint8_t *dots, uint32_t ndot, const spl_anim_t *an, uint32_t nan)
{
    uint32_t k, t0, t, f = 0, last = 0xFFFFFFFFu, word_done = 0;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    for (k = 1; k <= SPL_FADE; k++) { splash_draw(pic, k * 16u / SPL_FADE); splash_wait(25); }
    t0 = fm1_ms;
    do {
        t = fm1_ms - t0;
#ifdef DINGHY_HOST
        if (!getenv("OB_SPLASH")) t = 3000u;    /* (no pause on the host: as it ends) */
#endif
        if (!word_done) { spl_word(dots, ndot, t, 16); word_done = t > 2200u; }   /* (risen by 2.2 s: then left) */
        f = (t / SPL_FMS) % SPL_NF;
        if (f != last) { spl_anim(an, nan, f); last = f; }
        splash_wait(10);
#ifdef DINGHY_HOST
        if (!getenv("OB_SPLASH")) break;
#endif
    } while (fm1_ms - t0 < SPL_HOLD);
    for (k = SPL_FADE; k-- > 0;) {              /* (the frame it stopped on, fading) */
        splash_draw(pic, k * 16u / SPL_FADE);
        spl_anim(an, nan, f);
        spl_word(dots, ndot, 3000u, k * 16u / SPL_FADE);
        splash_wait(25);
    }
}
static void splash_start(void) { splash_show(&SPL_ON, SPL_ON_DOTS, SPL_ON_NDOT, SPL_ON_ANIM, SPL_ON_NANIM); }   /* power-on,
                                                                                                    waking: Hello */
static void all_lights_off(void)
{
    uint32_t k;
    for (k = 0; k < 18u; k++) fm1_led_key(k, 0);
    for (k = 0; k < 16u; k++) padled_set(k, 0, 0, 0);
    padled_flush();
}
static void lp_play_button(void);
/* OCT- and OCT+ held together for 1.5 s: shut down (the sounds stop, the settings are saved, the lights go out, the
 * closed cart): the power switch may go off now. Any button, key or pad wakes it up again. */
static uint8_t ob_asleep;
static void ob_sleep(void)
{
    uint32_t rel, t0;
    ob_asleep = 1;
    all_off();
    if (lp_state == LP_PLAY || lp_state == LP_ODUB) lp_play_button();   /* (the loop stops, it is kept) */
    lp_silence();
    met_run = 0;
    all_lights_off();
    splash_show(&SPL_OFF, SPL_OFF_DOTS, SPL_OFF_NDOT, SPL_OFF_ANIM, SPL_OFF_NANIM);   /* Good Bye: 5 s, then the screen dark */
    t0 = fm1_ms;
    while (!quiet() && fm1_ms - t0 < 3000u) platform_poll();   /* (the tails: a save while it sounds stalls it) */
    settings_save(&set, sizeof set);
    for (;;) {                                  /* asleep: until a button, a key or a pad */
        uint32_t b;
        platform_poll();
        b = fm1_input_edges(&rel);
        if (smk_pad_take() >= 0 || smk_extkey_take() >= 0 || (fm1_in.notes & ~keys_prev)) break;
        keys_prev = fm1_in.notes;
        if (b) break;
    }
    while (smk_pad_take() >= 0 || smk_extkey_take() >= 0) { }
    keys_prev = fm1_in.notes;                   /* (the key that woke it: not a note) */
    ob_asleep = 0;
    splash_start();
}

static void app_main(void)
{
    uint32_t k, t_change = 0, dirty = 0, redraw = 1, t_draw = 0, fx_held, fx_used = 0, t_batt = 0;
    uint32_t save_mode = 0, t_save = 0, warn_pad = NPATCH, t_warn = 0, msg_shown = 0;
    uint32_t t_seq = 0, seq_used = 1, met_frac_seen = 0, lp_state_seen = 0, t_lpdraw = 0, glo_enter = 0, glo_used = 0;
    uint8_t fader_seen[4];
    uint16_t mw_seen = fm1_in.wheel[1];
    smk_pw_t wheel = {0};

    smk_pad_events = 1;
    fm_init();
    smp_scratch = (int16_t *)(void *)cv_px;     /* 1.5: the sample bank */
    smp_init();
    if (!settings_load(&set, sizeof set) && set.ver == SET_VER) {
        /* a 2.0 save */
    } else if (!settings_load(&set, SET_V19_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.9 save: DELAY+ new (as before: PING-PONG) */
        dl_defaults();
    } else if (!settings_load(&set, SET_V18_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.8 save: the EQ new (flat) */
        eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V17_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.7 save: the drone new */
        dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V16_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.6 save: the sequencers new */
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V15_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.5 save: SHIMMER's knobs new */
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V14_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.3 / 1.4 save: the sampler's knobs new */
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V12_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.2 save: the drums new */
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V11_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 1.0 / 1.1 save: the Minimoog extras new */
        mg_defaults(1);
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V9_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 0.6 .. 0.9 save: the FM knobs new */
        fm_defaults();
        mg_defaults(1);
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V5_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 0.5 save: BANK C, the effects per preset, the volume new */
        v6_defaults(set.bank);
        fm_defaults();
        mg_defaults(1);
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V3_SIZE) && set.ver == SET_VER) {
        if (set.cur >= NPATCH) set.cur = 0;     /* a 0.3 / 0.4 save: presets kept, the instruments and parts new */
        model_defaults();
        v6_defaults(set.bank);
        fm_defaults();
        mg_defaults(1);
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else if (!settings_load(&set, SET_V1_SIZE) && set.ver == SET_VER) {
        fx_defaults();                           /* a 0.1 save: patches kept, the effects new */
        if (set.cur >= NPATCH) set.cur = 0;
        model_defaults();
        recall(set.cur);
        v6_defaults(set.bank);
        fm_defaults();
        mg_defaults(1);
        drum_defaults();
        sp_defaults();
        sh_defaults();
        seq_defaults(); dr_defaults(); eq_defaults(); dl_defaults();
    } else {
        set_defaults();
    }
    set.fx_on &= 1u;
    for (k = 0; k < NPATCH; k++) {
        uint32_t i;
        set.pfxon[k] &= 1u;
        for (i = 0; i < NFX; i++) if (set.pfx[k][i] > FXMAX[i]) set.pfx[k][i] = FX_DEF[i];
        for (i = 0; i < NAX; i++) if (set.ax[k][i] > XMAX[i]) set.ax[k][i] = AX_DEF[i];
    }
    for (k = 0; k < NFX; k++) if (set.ed_fx[k] > FXMAX[k]) set.ed_fx[k] = FX_DEF[k];
    for (k = 0; k < NAX; k++) if (set.ed_ax[k] > XMAX[k]) set.ed_ax[k] = AX_DEF[k];
    for (k = 0; k < NPATCH * NSH; k++) if (set.psh[k / NSH][k % NSH] > SHMAX[k % NSH]) set.psh[k / NSH][k % NSH] = SH_DEF[k % NSH];
    for (k = 0; k < NSH; k++) if (set.ed_sh[k] > SHMAX[k]) set.ed_sh[k] = SH_DEF[k];
    if (set.gapp > NSEQ) set.gapp = 0;
    dr_check();
    for (k = 0; k < NPATCH * NEQ; k++) if (set.peq[k / NEQ][k % NEQ] > 127u) set.peq[k / NEQ][k % NEQ] = 64;
    for (k = 0; k < NEQ; k++) if (set.ed_eq[k] > 127u) set.ed_eq[k] = 64;
    for (k = 0; k < NPATCH * NDL; k++) if (set.pdl[k / NDL][k % NDL] > DLMAX[k % NDL]) set.pdl[k / NDL][k % NDL] = DL_DEF[k % NDL];
    for (k = 0; k < NDL; k++) if (set.ed_dl[k] > DLMAX[k]) set.ed_dl[k] = DL_DEF[k];
    set.msnd &= 1u;
    for (k = 0; k < 4u; k++) if (set.sqf[k] > 127u) set.sqf[k] = SQF_DEF[k];
    for (k = 0; k < NSEQ * NSQK; k++) if (set.sq[k / NSQK][k % NSQK] > 127u) set.sq[k / NSQK][k % NSQK] = SQDEF[k / NSQK][k % NSQK];
    set.ed_fxon &= 1u;
    if (set.master > 127u) set.master = 90;
    FXP = set.ed_fx;
    if (set.ed_fxon) { fx_clear(); fx_run = 1; }
    if (set.oct < -3 || set.oct > 3) set.oct = 0;
    if (set.cur >= NPATCH) set.cur = 0;
    if (set.bpm < 20u || set.bpm > 300u) set.bpm = 96;
    if (set.f0 > 4u) set.f0 = 3;
    if (set.ref >= NLAYER) set.ref = 0;
    if (set.preset > 7u) set.preset = 0;
    for (k = 0; k < NLAYER; k++) { if (set.n[k] > 12u) set.n[k] = 0; if (set.vol[k] > 127u) set.vol[k] = 100; }
    if (!set.n[0]) set.n[0] = 4;
    set.mode &= 1u; set.snap &= 1u;
    if (set.bank >= NBANK) set.bank = 0;
    for (k = 0; k < NPATCH; k++) { set.vmode[k] %= 3u; set.prio[k] %= 3u; if (set.glide[k] > 127u) set.glide[k] = 0; }
    for (k = 0; k < NPATCH; k++) {
        uint32_t i;
        for (i = 0; i < NP; i++) if (set.pt[k].p[i] > PMAX[i]) set.pt[k].p[i] = PMAX[i];
    }
    for (k = 0; k < NP; k++) if (set.ed.p[k] > PMAX[k]) set.ed.p[k] = PMAX[k];
    set.ed_v %= 3u; set.ed_p %= 3u; if (set.ed_g > 127u) set.ed_g = 0; set.ed_dirty &= 1u;
    for (k = 0; k < NPATCH; k++) {
        uint32_t i;
        set.eng[k] %= NENG; set.cmode[k] %= 3u; set.cpart[k] %= NPATCH;
        fm_check(set.fm[k]);
        { uint32_t i; for (i = 0; i < NMG; i++) if (set.mg[k][i] > MGMAX[i]) set.mg[k][i] = MG_DEF[i]; }
        if (set.csplit[k] > 127u) set.csplit[k] = 60;
        if (set.clevel[k] > 127u) set.clevel[k] = 100;
        set.mp[k][MP_INSTR] %= NINSTR;
        for (i = 1; i < NMP; i++) if (set.mp[k][i] > 127u) set.mp[k][i] = 64;
    }
    fm_check(set.ed_fm);
    for (k = 0; k < NMG; k++) if (set.ed_mg[k] > MGMAX[k]) set.ed_mg[k] = MG_DEF[k];
    set.dkit %= NKIT; set.dsel %= NDRUM; if (set.dvol > 127u) set.dvol = 100;
    for (k = 0; k < NPATCH; k++) {              /* 1.5: the sampler's knobs, in range */
        uint32_t i;
        for (i = 0; i < NSP; i++) if (set.sp[k][i] > SPMAX[i]) set.sp[k][i] = SP_DEF[i];
    }
    for (k = 0; k < NSP; k++) if (set.ed_sp[k] > SPMAX[k]) set.ed_sp[k] = SP_DEF[k];
    for (k = 0; k < NDRUM; k++) {
        uint32_t i;
        if (set.dp[k][0] > 48u) set.dp[k][0] = 24;
        for (i = 1; i < 5u; i++) if (set.dp[k][i] > 127u) set.dp[k][i] = 64;
    }
    set.ed_e %= NENG; set.ed_c %= 3u; set.ed_cp %= NPATCH; set.ed_mp[MP_INSTR] %= NINSTR;
    if (set.ed_cs > 127u) set.ed_cs = 60;
    if (set.ed_cl > 127u) set.ed_cl = 100;
    for (k = 1; k < NMP; k++) if (set.ed_mp[k] > 127u) set.ed_mp[k] = 64;
    set.view &= 1u;
    voice_apply();
    P = set.ed.p;
    met_apply();
    for (k = 0; k < 4u; k++) fader_seen[k] = fm1_in.fader[k];
    smk_master = (int32_t)set.master * 1023 / 127;

    splash_start();                             /* 1.4: the cart opens */
    lcd_fill(0, 0, 240, 240, C_BG);

    for (;;) {
        uint32_t rel, b, changed = 0;
        int32_t e;
        uint8_t *pp = set.ed.p;
        platform_poll();
        voice_apply();

        /* ---- the keys play the synth, in both modes */
        keys_poll();
        seq_service();                          /* 1.7: the sequencer (it runs on whichever screen) */
        {
            int32_t bq = smk_pw_bend(&wheel, fm1_in.wheel[0], fm1_ms) >> 4;   /* 1/4096 semitone -> Q8 */
            int32_t d = (int32_t)fm1_in.wheel[1] - (int32_t)mw_seen;
            static uint8_t scr_was;
            uint32_t dj = set.ed_e == ENG_SAMPLE && set.ed_sp[SP_WHEEL] == 0u && !set.mode, on;
            if (d > 4 || d < -4) {              /* the mod wheel: vibrato depth. 1.6: self-calibrating (the readings
                                                   differ between units, and the old fixed rest of 620 left it at 0 on
                                                   some): the lowest and highest readings seen are its bottom and top,
                                                   a span of at least 300 counts until it has gone further */
                static int32_t mw_lo = -1, mw_hi;
                int32_t r = fm1_in.wheel[1], span, w;
                if (mw_lo < 0) { mw_lo = mw_hi = (int32_t)mw_seen; }
                if (r < mw_lo) mw_lo = r;
                if (r > mw_hi) mw_hi = r;
                span = mw_hi - mw_lo < 300 ? 300 : mw_hi - mw_lo;
                w = (mw_hi - r - 8) * 127 / (span - 16);   /* (a little dead at both ends; 1.6: the reading falls as the
                                                                  wheel goes up: the top is the lowest reading) */
                mw_seen = fm1_in.wheel[1];
                w = w < 0 ? 0 : w > 127 ? 127 : w;
                if (w != modw) { modw = w; midi_send(0xB0u, 1u, (uint32_t)w); }   /* (and out: CC 1) */
            }
            /* 1.5, the sampler's DJ wheels: the pitch wheel scratches (its travel, +-2 semitones of bend, is +-6144
             * samples: about a quarter of a second of the record), the mod wheel past half reverses */
            on = dj && (bq > 16 || bq < -16);
            if (on && !scr_was) smp_scr_gen++;
            smp_scr_disp = bq * 12;
            smp_scr_on = (uint8_t)on; scr_was = (uint8_t)on;
            smp_rev_fx = (uint8_t)(dj && modw >= 64);
            bend_q8 = dj ? 0 : bq;
        }

        /* ---- buttons */
        b = fm1_input_edges(&rel);
        fx_held = fm1_in.buttons >> BTN_FX & 1u;
        if (b & (1u << BTN_FX)) fx_used = 0;    /* a tap of FX (no pad meanwhile) turns the effects on / off */
        if (rel & (1u << BTN_FX) && !fx_used) {   /* (the preset's effects: on / off; on the GLOBE screen too) */
            set.ed_fxon ^= 1u; set.ed_dirty = 1;
            say(set.ed_fxon ? "FX ON" : "FX OFF", 700u, C_ACC);
            changed = 1;
        }
        {                                       /* GLOBE: the GLOBE screen and back (1.7: on letting go, unless K1 turned
                                                   while it was held: that picks METRO or a sequencer) */
            if (b & (1u << BTN_GLO)) { glo_enter = !set.mode; glo_used = 0; if (!set.mode) { set.mode = 1; changed = 1; } save_mode = 0; }
            if (rel & (1u << BTN_GLO) && !glo_enter && !glo_used) { set.mode = 0; changed = 1; }
        }
        if (b & (1u << BTN_ENV)) { dr_t_down = fm1_ms; dr_used = 0; changed = 1; }   /* 1.8: CHORD: the drone */
        if (rel & (1u << BTN_ENV)) { if (!dr_used && !dr_latch) dr_toggle(); changed = 1; }
        if (fm1_in.buttons >> BTN_ENV & 1u && !dr_used && fm1_ms - dr_t_down > 250u && fm1_ms - dr_t_down < 300u) changed = 1;
        if (b & (1u << BTN_HOME)) {             /* PATCH: HOME <-> the knob list; 1.7.1: on the GLOBE screen, straight */
            if (set.mode) { set.mode = 0; set.view = 0; } else set.view ^= 1u;   /* back to the sound (its HOME) */
            changed = 1;
        }
        if (b & (1u << BTN_FADER_BANK) && set.mode && !set.gapp) {   /* 1.7: METRO: the clicks <-> the drums */
            set.msnd ^= 1u;
            say(set.msnd ? "METRO: DRUMS" : "METRO: CLICK", 900u, C_ACC);
            changed = 1;
        }
        if (b & (1u << BTN_FADER_BANK) && !set.mode) {   /* 1.3: the pads: presets <-> drums */
            drum_mode ^= 1u;
            say(drum_mode ? "PADS: DRUMS" : "PADS: PRESETS", 900u, C_ACC);
            changed = 1;
        }
        if (b & (1u << BTN_KNOB_BANK | 1u << BTN_LEFT | 1u << BTN_RIGHT) && !set.mode && !drum_mode) {   /* the knob pages */
            static const char *const BN[NBANK] = {"BANK A", "BANK B", "BANK C", "BANK D", "VOICE", "FX DRIVE/WAH", "FX MOD/DELAY", "FX REVERB", "FX DELAY+"};
            static const char *const AN[4] = {"OSCILLATORS", "MIXER", "FILTER", "MODULATION"};
            set.bank = (uint8_t)((set.bank + (b & (1u << BTN_LEFT) ? NBANK - 1u : 1u)) % NBANK);
            if (!set.view) say(set.ed_e == ENG_ANALOG && set.bank <= BK_D ? AN[set.bank] :
                               set.ed_e == ENG_MODEL && set.bank <= BK_B ? mp_page(set.bank, ITYPE[set.ed_mp[MP_INSTR] % NINSTR]) : BN[set.bank], 900u, C_ACC);
            changed = 1;
        }
        if (b & (1u << BTN_REC) && fm1_in.buttons >> BTN_SAVE & 1u && !set.mode) {   /* 1.5: SAVE + SEQ REC: resample */
            b &= ~(1u << BTN_REC);
            save_mode = 0;
            if (sr_state != SR_IDLE) sr_stop_req = 1;
            else if (!sr_pending) { sr_pending = fm1_ms | 1u; say("SAMPLER: PREPARING", 2500u, RGB(240, 80, 63)); }
            redraw = 1;
        }
        if (b & (1u << BTN_SAVE) && !set.mode) {  /* BT: save the sound to a pad (again: cancel) */
            save_mode = !save_mode;
            t_save = fm1_ms;
            if (save_mode) say("SAVE: TAP A PAD", 8000u, RGB(242, 194, 48));
            else say("CANCELLED", 900u, C_DIMT);
            redraw = 1;
        }
        if (save_mode && fm1_ms - t_save > 8000u) { save_mode = 0; redraw = 1; }
        if (b & (1u << BTN_SEQ)) { t_seq = fm1_ms; seq_used = 0; }
        if (b & (1u << BTN_REC)) {              /* SEQ REC: record / close / overdub; with SEQ held: undo */
            if (fm1_in.buttons >> BTN_SEQ & 1u) { lp_undo(); seq_used = 1; say("UNDO", 900u, C_ACC); }
            else lp_rec_button();
            redraw = 1;
        }
        if (fm1_in.buttons >> BTN_SEQ & 1u && !seq_used && fm1_ms - t_seq > 1500u) {
            lp_clear(); seq_used = 1; say("LOOP CLEARED", 1200u, C_ACC); redraw = 1;
        }
        if (rel & (1u << BTN_SEQ) && !seq_used) { lp_play_button(); redraw = 1; }
        if (b & (1u << BTN_PLAY)) {             /* SEQ PLAY: what the GLOBE screen holds (1.7: the metronome or a sequencer) */
            if (set.gapp) { seq_set_run(!seq_run); say(seq_run ? "SEQ PLAY" : "SEQ STOP", 600u, SQCOL[(set.gapp - 1u) % NSEQ]); }
            else if (met_run) met_run = 0; else { met_restart = 1; met_run = 1; }
            redraw = 1;
        }
        {                                       /* 1.4: OCT- and OCT+ held 1.5 s: shut down (the octave as before) */
            static int8_t oct_was;
            static uint32_t t_off;
            uint32_t both = (fm1_in.buttons >> BTN_OCT_DOWN & 1u) && (fm1_in.buttons >> BTN_OCT_UP & 1u);
            if (b & (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP) && !both) oct_was = set.oct;
            if (b & (1u << BTN_OCT_DOWN) && set.oct > -3) { set.oct--; changed = 1; }
            if (b & (1u << BTN_OCT_UP) && set.oct < 3) { set.oct++; changed = 1; }
            if (both && b & (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)) set.oct = oct_was;
            if (!both) t_off = 0;
            else if (!t_off) t_off = fm1_ms | 1u;
            else if (fm1_ms - t_off > 1500u) {
                t_off = 0;
                ob_sleep();
                lcd_fill(0, 0, 240, 240, C_BG);
                redraw = 1;
                dirty = 0;
                continue;
            }
        }

        /* ---- encoders: K1..K7 the page, K8 the volume (both modes); faders */
        for (k = 0; k < 8u; k++) {
            if ((e = fm1_enc_take(k)) == 0) continue;
            if (dr_page()) {                    /* 1.8: the drone's K1..K8 */
                dr_turn(k, e); dr_used = 1;
                if (!dr_latch) dr_say(k);
            } else if (dr_on && (k == 5u || k == 6u)) {   /* 2.1: while the drone sounds: K6 its NOTE, K7 its FILTER */
                uint32_t w = k == 5u ? DR_NOTE : DR_FILTER;
                dr_turn(w, e); dr_say(w);
            } else if (k == 0u && fm1_in.buttons >> BTN_GLO & 1u) {   /* 1.7: GLOBE + K1: METRO, SEQ 1 .. 10 */
                int32_t a = (int32_t)set.gapp + e;
                char m[32];
                a = a < 0 ? 0 : a > (int32_t)NSEQ ? (int32_t)NSEQ : a;
                if ((uint32_t)a != set.gapp) {
                    int was = seq_run;
                    if (set.gapp) seq_set_run(0);
                    else if (met_run && a) met_run = 0;
                    set.gapp = (uint8_t)a;
                    if (set.gapp && was) seq_set_run(1);
                }
                if (set.gapp) cat(catn(cat(cat(m, SEQNAME[(set.gapp - 1u) % NSEQ]), "  "), (int32_t)set.gapp), "/10");
                else cat(m, "METRONOME");
                say(m, 1200u, set.gapp ? SQCOL[(set.gapp - 1u) % NSEQ] : C_ACC);
                glo_used = 1; set.mode = 1;
            } else if (k == 7u) {               /* K8: the master volume, shown with a bar */
                char m[24];
                set.master = clamp127((int32_t)set.master + step_of(e), 127);
                catn(cat(m, "VOLUME "), (int32_t)set.master);
                say(m, 1200u, C_ACC);
                ui_bar = set.master;
            } else if (drum_mode && !set.mode) {   /* 1.3: the drums' knobs: the kit, the pad last struck, the volume */
                uint8_t *dp = set.dp[set.dsel % NDRUM];
                int32_t d1 = e > 0 ? 1 : -1;
                switch (k) {
                case 0: set.dkit = clamp127((int32_t)set.dkit + d1, NKIT - 1u); break;
                case 1: dp[0] = clamp127((int32_t)dp[0] + d1, 48); break;
                case 6: set.dvol = clamp127((int32_t)set.dvol + step_of(e), 127); break;
                default: dp[k - 1u] = clamp127((int32_t)dp[k - 1u] + step_of(e), 127);
                }
            } else if (!set.mode) {             /* the synth: the page's knob; on HOME, its value pops up */
                knob_turn(set.bank % NBANK, k, e);
                if (set.ed_e == ENG_MODEL && set.bank == BK_A && (MKNOB[0][k % 7u] == MP_POS || MKNOB[0][k % 7u] == MP_EXC)) {
                    strike_k = MKNOB[0][k % 7u]; strike_until = fm1_ms + 1500u; adsr_until = fm1_ms;   /* 1.6: the strike pad */
                    ui_msg[0] = 0;
                } else if (!set.view) {
                    char m[40], val[28], *q;
                    uint32_t v, max;
                    const char *name = knob_info(set.bank % NBANK, k, val, &v, &max);
                    q = cat(cat(m, name), " ");
                    cat(q, val);
                    say(m, 1200u, C_ACC);
                }
                voice_apply();
            } else if (set.gapp) {              /* 1.7: a sequencer's K1..K7 */
                char m[40], val[28], *q;
                const char *name;
                seq_knob(k, e);
                name = seq_knob_info(k, val);
                q = cat(cat(m, name), " ");
                cat(q, val);
                say(m, 1200u, SQCOL[(set.gapp - 1u) % NSEQ]);
            } else if (k == 0u) {
                int32_t v = (int32_t)set.bpm + e * (e > 1 || e < -1 ? 4 : 1);
                set.bpm = (uint16_t)(v < 20 ? 20 : v > 300 ? 300 : v);
            } else if (k <= 4u) {
                uint32_t l = k - 1u;
                int32_t v = (int32_t)set.n[l] + (e > 0 ? 1 : -1), lo = l ? 0 : 1;
                set.n[l] = (uint8_t)(v < lo ? lo : v > 12 ? 12 : v);
            } else if (k == 5u) {
                int32_t v = (int32_t)set.f0 + (e > 0 ? 1 : -1);
                set.f0 = (uint8_t)(v < 0 ? 0 : v > 4 ? 4 : v);
            } else {
                set.snap = e > 0;
            }
            changed = 1;
        }
        for (k = 0; k < 4u; k++) {              /* a fader counts once it moves (no jump on a patch change) */
            if (fm1_in.fader[k] == fader_seen[k]) continue;
            fader_seen[k] = fm1_in.fader[k];
            if (fx_held && !dr_page()) {        /* 1.9: FX held: the faders are the EQ (LOW MID HIGH MID FREQ) */
                set.ed_eq[k] = fm1_in.fader[k] > 127u ? 127u : fm1_in.fader[k];
                set.ed_dirty = 1; fx_used = 1;
                eq_say(k);
            }
            else if (dr_page()) {                    /* 1.8: the drone's sends, its drive */
                dr_turn(8u + k, fm1_in.fader[k] > 127u ? 127 : (int32_t)fm1_in.fader[k]); dr_used = 1;
                if (!dr_latch) dr_say(8u + k);
            }
            else if (!set.mode) {
                pp[P_AA + k] = fm1_in.fader[k] > 127u ? 127u : fm1_in.fader[k]; set.ed_dirty = 1;
                adsr_k = k; adsr_until = fm1_ms + 1500u;   /* the envelope as a picture, for a moment */
                strike_until = fm1_ms;
            }
            else if (set.gapp) {                /* 1.7: LEVEL LENGTH RANGE DRUMS */
                static const char *const FN[4] = {"LEVEL", "LENGTH", "RANGE", "DRUMS"};
                char m[32], *q;
                set.sqf[k] = fm1_in.fader[k] > 127u ? 127u : fm1_in.fader[k];
                q = cat(cat(m, FN[k]), " ");
                if (k == 2u) cat(catn(q, 1 + set.sqf[k] * 3 / 127), " OCT");
                else if (k == 3u) cat(q, set.sqf[k] > 84u ? "DRUMS" : set.sqf[k] > 42u ? "SYNTH+DRUMS" : "SYNTH");
                else catn(q, set.sqf[k]);
                say(m, 900u, SQCOL[(set.gapp - 1u) % NSEQ]);
            }
            else set.vol[k] = fm1_in.fader[k] > 127u ? 127u : fm1_in.fader[k];
            changed = 1;
        }

        /* ---- pads */
        while ((e = smk_pad_take()) >= 0) {
            uint32_t pad = ((uint32_t)e >> 8) & 15u, vel = (uint32_t)e & 0x7Fu;
            if (vox_mode() && !save_mode && !(fm1_in.buttons >> BTN_HOME & 1u) && !fx_held) {   /* 2.1: VOICE */
                vox_pad(pad, vel);
                changed = 1;
                continue;
            }
            if (!vel) continue;
            if (drum_mode && !set.mode) {       /* 1.3: the drums: bottom row KICK .. COWBELL, top row the hats .. ZAP */
                drum_play(pad < 8u ? pad + 8u : pad - 8u, vel, 1);
                changed = 1;
                continue;
            }
            if (set.mode && set.gapp) {         /* 1.7: a sequencer: the bottom row touches its field, the top row acts */
                if (pad == 4u || pad == 5u) {   /* (the previous / next sequencer) */
                    int was = seq_run;
                    seq_set_run(0);
                    set.gapp = (uint8_t)(pad == 4u ? (set.gapp > 1u ? set.gapp - 1u : NSEQ) : (set.gapp < NSEQ ? set.gapp + 1u : 1u));
                    if (was) seq_set_run(1);
                    say(SEQNAME[(set.gapp - 1u) % NSEQ], 900u, SQCOL[(set.gapp - 1u) % NSEQ]);
                } else seq_pad(pad, vel);
                changed = 1;
                continue;
            }
            if (!set.mode) {                    /* patches: bottom row 1-8, top row 9-16 */
                uint32_t pt = pad < 8u ? pad + 8u : pad - 8u;
                char m[24], *q;
                if (save_mode) {                /* save the edit buffer here */
                    store_preset(pt);
                    save_mode = 0;
                    q = catn(cat(m, "SAVED TO P"), (int32_t)pt + 1);
                    cat(cat(q, " "), slot_name(pt));
                    say(m, 1500u, RGB(61, 187, 128));
                } else if (fx_held) {           /* FX + pad: the factory sound back to that preset */
                    factory_slot(pt);
                    fx_used = 1;
                    if (pt == set.cur) { all_off(); recall(pt); }
                    q = catn(cat(m, "P"), (int32_t)pt + 1);
                    cat(q, " FACTORY SOUND");
                    say(m, 1500u, C_ACC);
                } else if (set.ed_dirty && !(warn_pad == pt && fm1_ms - t_warn < 3000u)) {
                    warn_pad = pt;              /* unsaved changes: tap again to recall, or BT to save first */
                    t_warn = fm1_ms;
                    say("UNSAVED: TAP AGAIN / BT", 3000u, RGB(240, 80, 63));
                } else {
                    if (pt != set.cur) all_off();  /* (the same pad: back to the saved sound, notes kept) */
                    recall(pt);
                    if (warn_pad != NPATCH) ui_msg[0] = 0;   /* (the warning answered: gone) */
                    warn_pad = NPATCH;
                }
                P = set.ed.p;
                voice_apply();
            } else if (pad < 4u) {
                if (set.n[pad]) set.ref = (uint8_t)pad;
            } else if (pad < 8u) {
                tap();
            } else {
                uint32_t l, pr = pad - 8u;
                for (l = 0; l < NLAYER; l++) set.n[l] = PRESETS[pr][l];
                set.ref = 0;
                set.preset = (uint8_t)pr;
            }
            changed = 1;
        }

        if (sx_changed) { sx_changed = 0; changed = 1; }   /* 1.6: a preset came in over SysEx */
        if (changed) {
            met_apply();
            dirty = 1;
            t_change = fm1_ms;
            redraw = 1;
        }

        midi_in();

        /* ---- the looper: the metronome's cycle wrapping is its bar line */
        {
            uint32_t f = met_frac;
            int wrapped = met_run && f < met_frac_seen;
            met_frac_seen = f;
            lp_wheels();                        /* (1.6: the wheels into a take) */
            lp_tick(wrapped);
            sr_service();                       /* 1.5: resampling */
            if (sr_state != SR_IDLE && fm1_ms - t_lpdraw >= 200u) { t_lpdraw = fm1_ms; redraw = 1; }
            if (lp_state != lp_state_seen) { lp_state_seen = lp_state; redraw = 1; }
            if (lp_state != LP_EMPTY && !set.mode && fm1_ms - t_lpdraw >= 100u) { t_lpdraw = fm1_ms; redraw = 1; }
        }

        /* ---- what the metronome hit: flashes */
        for (k = 0; k < NLAYER; k++) {
            uint32_t h = met_hits[k];
            if (h != hit_seen[k]) { hit_seen[k] = h; hit_ms[k] = fm1_ms; hit_idx[k] = met_idx[k]; }
        }

        /* ---- LEDs */
        for (k = 0; k < 18u; k++) fm1_led_key(k, fm1_in.buttons >> k & 1u);
        fm1_led_key(BTN_PLAY, set.gapp ? seq_run && !seq_frozen : met_run ? ((fm1_ms - hit_ms[set.ref] < 120u) || (fm1_in.buttons >> BTN_PLAY & 1u)) : 0);
        fm1_led_key(BTN_GLO, set.mode);
        fm1_led_key(BTN_KNOB_BANK, !set.mode && set.bank);
        fm1_led_key(BTN_FADER_BANK, set.mode ? !set.gapp && set.msnd : drum_mode);
        fm1_led_key(BTN_FX, fx_held ? (fm1_ms / 200u) & 1u : set.ed_fxon);   /* the preset's effects on / off (1.9:
                                                     blinking while held: the faders are the EQ) */
        fm1_led_key(BTN_ENV, dr_on);                 /* 1.8: CHORD: the drone on */
        fm1_led_key(BTN_HOME, !set.mode && !set.view);
        fm1_led_key(BTN_REC, lp_state == LP_REC || lp_state == LP_ODUB ? 1 : lp_state == LP_ARMED ? (fm1_ms / 150u) & 1u : 0);
        fm1_led_key(BTN_SEQ, lp_state == LP_PLAY || lp_state == LP_ODUB);
        fm1_led_key(BTN_SAVE, save_mode ? (fm1_ms / 250u) & 1u : set.ed_dirty && !set.mode);
        for (k = 0; k < 16u; k++) {
            uint32_t r = 4, g = 4, bl = 6;
            if (!set.mode) {
                uint32_t pt = k < 8u ? k + 8u : k - 8u;
                if (save_mode) {                /* save: every pad a target, blinking amber */
                    uint32_t on = (fm1_ms / 250u) & 1u;
                    r = on ? 200u : 40u; g = on ? 140u : 28u; bl = 0;
                    if (pt == set.cur) { r = 150; g = 110; bl = 255; }
                } else if (pt == set.cur) { r = 150; g = 110; bl = 255; }
                else if (pt < 8u) { r = 18; g = 12; bl = 30; }
                else { r = 10; g = 10; bl = 14; }
            } else if (k < 4u) {
                uint32_t n = set.n[k], lit = met_run && fm1_ms - hit_ms[k] < 90u;
                if (n) {
                    uint32_t sh = lit ? 0u : set.ref == k ? 2u : 4u;
                    r = NRGB[n][0] >> sh; g = NRGB[n][1] >> sh; bl = NRGB[n][2] >> sh;
                }
            } else if (k < 8u) {
                uint32_t lit = met_run && fm1_ms - hit_ms[set.ref] < 90u;
                r = g = bl = lit ? 200u : 14u;
            } else {
                uint32_t n0 = PRESETS[k - 8u][0], sh = (k - 8u == set.preset) ? 1u : 4u;
                r = NRGB[n0][0] >> sh; g = NRGB[n0][1] >> sh; bl = NRGB[n0][2] >> sh;
            }
            if (drum_mode && !set.mode) {       /* the drums: each pad its colour, bright as it is struck */
                uint32_t d = k < 8u ? k + 8u : k - 8u, dt = fm1_ms - drum_ms[d], sh = dt < 90u ? 0u : d == set.dsel ? 2u : 4u;
                r = DCOL[d][0] >> sh; g = DCOL[d][1] >> sh; bl = DCOL[d][2] >> sh;
            }
            if (set.mode && set.gapp) seq_pad_rgb(k, &r, &g, &bl);   /* 1.7 */
            if (vox_mode() && !save_mode && !(fm1_in.buttons >> BTN_HOME & 1u)) vox_pad_rgb(k, &r, &g, &bl);   /* 2.1 */
            padled_set(k, r, g, bl);
        }
        padled_flush();

        /* ---- a message: redraw when it goes away */
        if (ui_msg[0]) {
            int on = (int32_t)(ui_msg_until - fm1_ms) > 0;
            if ((uint32_t)on != msg_shown) { msg_shown = (uint32_t)on; redraw = 1; }
            if (!on) ui_msg[0] = 0;
        }

        {                                       /* 1.6: the strike pad: redraw while it shows (a note lights it), and as it goes */
            static uint32_t strike_shown;
            uint32_t on = (int32_t)(strike_until - fm1_ms) > 0;
            if (on != strike_shown || (on && set.view && fm1_ms - t_draw >= 40u)) { strike_shown = on; redraw = 1; }
        }
        {                                       /* the envelope picture: redraw when it goes away */
            static uint32_t adsr_shown;
            uint32_t on = (int32_t)(adsr_until - fm1_ms) > 0;
            if (on != adsr_shown) { adsr_shown = on; redraw = 1; }
        }
        /* ---- the effects follow the edit buffer (1.6: while there is a loop, the loop's); the volume; what the FX
         * need from the main loop */
        FXP = set.ed_fx; FXL = lp_fx; EQP = set.ed_eq; EQL = lp_eq; DLP = set.ed_dl; DLL = lp_dl; SHP = set.ed_sh; SHL = lp_sh; fxk_on = set.ed_fxon; fxl_on = lp_fxon; fx_pin = (uint8_t)lp_fx_pinned();
        if ((fxk_on || (fx_pin && fxl_on) || dr_sends()) && !fx_run) { fx_clear(); fx_run = 1; }   /* (1.8: or the drone's sends) */
        else if (!(fxk_on || (fx_pin && fxl_on) || dr_sends() || fx_tail) && fx_run) fx_run = 0;   /* (2.1: once the tails
                                                     have rung out) */
        wah_pedal = modw;
        vib_off = (set.ed_fxon && set.ed_fx[F_WAH] % 4u == 3u) || (set.ed_e == ENG_SAMPLE && set.ed_sp[SP_WHEEL] == 0u);
        fx_bpm = set.bpm;
        smk_master = (int32_t)set.master * 1023 / 127;
        DP = &set.dp[0][0]; dkit_now = set.dkit; dvol_now = set.dvol;

        /* ---- 0.9, 16 voices: a guard on the audio's time. Over 80 % (1.6: the last buffer's, not the average,
         * every 5 ms) the quietest released voice (a tail, an undamped string) fades out; 1.6: over 92 % with
         * none released, the oldest held one too (two parts at once, a layer of heavy voices: the audio ran
         * late and crackled). A voice going fades over a block */
        {
            static uint32_t t_guard;
            uint32_t load = cpu_last > cpu_pct / 16u ? cpu_last : cpu_pct / 16u;
            if (load > 80u && fm1_ms - t_guard >= 5u) {
                uint32_t v, pick = NV, held_pick = NV, nv = 0, oldest = 0xFFFFFFFFu;
                int32_t best = 0x7FFFFFFF;
                t_guard = fm1_ms;
                for (v = 0; v < NV; v++) {
                    int32_t lv;
                    if (voice[v].fade) continue;
                    if (!voice[v].gate && !voice[v].ast && !voice[v].aenv && !(voice[v].eng == ENG_MODEL && mv[v].on)) continue;
                    nv++;
                    if (voice[v].gate) { if (voice[v].age < oldest) { oldest = voice[v].age; held_pick = v; } continue; }
                    lv = voice[v].eng == ENG_MODEL && mv[v].on ? mv[v].lvl : voice[v].aenv >> 9;
                    if (lv < best) { best = lv; pick = v; }
                }
                if (pick >= NV && load > 92u && nv > 4u) pick = held_pick;
                if (pick < NV) { voice[pick].fade = 2; voices_shed++; }
            }
        }

        /* ---- the battery: read every 200 ms, the header redrawn when it changes (and to blink when low) */
        if (fm1_ms - t_batt >= 200u) {
            t_batt = fm1_ms;
            if (batt_update() || (batt_lvl == 0 && !on_usb())) redraw = 1;
        }

        /* ---- the screen: on a change, and at ~30 fps while the metronome runs on its page */
        if (redraw || (dr_page() && dr_live() && fm1_ms - t_draw >= 60u) || (set.mode && (set.gapp ? seq_run : met_run) && fm1_ms - t_draw >= 40u) || (!set.mode && (drum_mode ? drum_anim() : !set.view) && fm1_ms - t_draw >= 40u)) {
            idle_ok = 1;
            if (dr_page()) draw_drone();        /* 1.8 */
            else if (set.mode) { if (set.gapp) draw_seq(); else draw_metro(); } else if (drum_mode) draw_drums(); else if (set.view) draw_synth(); else draw_home();
            idle_ok = 0;
            redraw = 0;
            t_draw = fm1_ms;
        }

        if (dirty && quiet() && fm1_ms - t_change > 2000u) {   /* an erase stalls the sound: save when silent */
            settings_save(&set, sizeof set);
            dirty = 0;
        }
    }
}

#ifdef DINGHY_HOST
static int host_probe(const char *name, const int *a, int n, int *got)
{
    uint32_t a0 = n > 0 ? (uint32_t)a[0] : 0u;
    if (!strcmp(name, "oct")) *got = set.oct;
    else if (!strcmp(name, "sounding")) *got = sounding(a0);
    else if (!strcmp(name, "mode")) *got = set.mode;
    else if (!strcmp(name, "bpm")) *got = set.bpm;
    else if (!strcmp(name, "run")) *got = (int)met_run;
    else if (!strcmp(name, "patch")) *got = set.cur;
    else if (!strcmp(name, "layer")) *got = set.n[a0 & 3u];
    else if (!strcmp(name, "hits")) *got = (int)met_hits[a0 & 3u];
    else if (!strcmp(name, "param")) *got = set.ed.p[a0 % NP];
    else if (!strcmp(name, "slot")) *got = set.pt[a0 % NPATCH].p[n > 1 ? (uint32_t)a[1] % NP : 0u];
    else if (!strcmp(name, "dirty")) *got = set.ed_dirty;
    else if (!strcmp(name, "lp")) *got = lp_state;
    else if (!strcmp(name, "eng")) *got = set.ed_e;
    else if (!strcmp(name, "mvon")) { uint32_t v, c = 0; for (v = 0; v < NV; v++) c += mv[v].on ? 1u : 0u; *got = (int)c; }   /* 2.0.1 */
    else if (!strcmp(name, "slot_eng")) *got = set.eng[a0 % NPATCH];
    else if (!strcmp(name, "mp")) *got = set.ed_mp[a0 % NMP];   /* 1.6: the model's values, as stored (MP_*) */
    else if (!strcmp(name, "instr")) *got = set.ed_mp[MP_INSTR];
    else if (!strcmp(name, "combi")) *got = set.ed_c;
    else if (!strcmp(name, "parts")) { uint32_t v, c = 0; for (v = 0; v < NV; v++) c |= voice[v].gate ? 1u << (voice[v].part < 2u ? voice[v].part : 2u) : 0u; *got = (int)c; }   /* (4: the looper's) */
    else if (!strcmp(name, "asleep")) *got = ob_asleep;
    else if (!strcmp(name, "smp_n")) *got = (int)sbank.n;   /* 1.5: the sampler */
    else if (!strcmp(name, "smp_root")) *got = a0 < sbank.n ? sbank.e[a0].root : -1;
    else if (!strcmp(name, "smp_cents")) *got = a0 < sbank.n ? (int)sbank.e[a0].cents - 50 : -999;
    else if (!strcmp(name, "smp_slices")) *got = a0 < sbank.n ? sbank.e[a0].nslice : -1;
    else if (!strcmp(name, "smp_len_ms")) *got = a0 < sbank.n ? (int)(sbank.e[a0].len * 1000u / sbank.e[a0].rate) : -1;
    else if (!strcmp(name, "sr")) *got = sr_state;
    else if (!strcmp(name, "mode_sp")) *got = set.ed_sp[SP_MODE];
    else if (!strcmp(name, "smp_on")) { uint32_t v, c = 0; for (v = 0; v < NV; v++) c += sv[v].on ? 1u : 0u; *got = (int)c; }
    else if (!strcmp(name, "lp_sounds")) { uint32_t i, c = 0; for (i = 0; i < LP_NSND; i++) c += lp_snd_refs[i] ? 1u : 0u; *got = (int)c; }
    else if (!strcmp(name, "note_eng")) {       /* 1.4: the engine a sounding note plays on (-1: none) */
        uint32_t v; *got = -1;
        for (v = 0; v < NV; v++) if (voice[v].gate && voice[v].note == (uint32_t)a0) *got = voice[v].eng;
    }
    else if (!strcmp(name, "lp_n")) *got = (int)lp_n;
    else if (!strcmp(name, "lp_layer")) *got = lp_layer;
    else if (!strcmp(name, "lp_len_ms")) *got = (int)(lp_len / 441u * 10u);
    else if (!strcmp(name, "fx")) *got = set.ed_fxon;
    else if (!strcmp(name, "fxled")) *got = (int)(host_leds >> BTN_FX & 1u);
    else if (!strcmp(name, "eq")) *got = set.ed_eq[a0 % NEQ];   /* 1.9 */
    else if (!strcmp(name, "dl")) *got = set.ed_dl[a0 % NDL];   /* 2.0 */
    else if (!strcmp(name, "vox")) *got = (int)(vox_c * 10u + vox_v);   /* 2.1: the syllable (consonant x 10 + vowel) */
    else if (!strcmp(name, "voxtrig")) *got = (int)vox_trig;
    else if (!strcmp(name, "dr_on")) *got = dr_on;   /* 1.8: the drone */
    else if (!strcmp(name, "dr_amp")) *got = dr_amp == 32767 ? 2 : dr_amp > 0;   /* 2 up, 1 fading, 0 silent */
    else if (!strcmp(name, "dr_led")) *got = (int)(host_leds >> BTN_ENV & 1u);
    else if (!strcmp(name, "dr")) *got = set.dr[a0 % NDR];
    else if (!strcmp(name, "dr_page")) *got = dr_page();
    else if (!strcmp(name, "fxp")) *got = set.ed_fx[a0 % NFX];
    else if (!strcmp(name, "ax")) *got = set.ed_ax[a0 % NAX];
    else if (!strcmp(name, "master")) *got = set.master;
    else if (!strcmp(name, "dmode")) *got = drum_mode;
    else if (!strcmp(name, "gapp")) *got = set.gapp;   /* 1.7: the GLOBE screen: 0 METRO, 1..10 a sequencer */
    else if (!strcmp(name, "mode")) *got = set.mode;
    else if (!strcmp(name, "seqrun")) *got = seq_run;
    else if (!strcmp(name, "seqany")) { *got = seq_notes > 0u; seq_notes = 0; }   /* a sequencer played since the last ask */
    else if (!strcmp(name, "seqclr")) { *got = 0; seq_notes = 0; }
    else if (!strcmp(name, "lsn")) *got = set.gapp == 3u ? (int)seq_mem.ls.n * 1000 + (int)(seq_mem.ls.t_wilt != 0) * 100 + (int)(seq_mem.ls.t_bloom != 0) * 10 : -1;
    else if (!strcmp(name, "msnd")) *got = set.msnd;
    else if (!strcmp(name, "mdany")) { *got = met_dhits > 0u; met_dhits = 0; }   /* the metronome played the drums since */
    else if (!strcmp(name, "mdclr")) { *got = 0; met_dhits = 0; }
    else if (!strcmp(name, "dhits")) *got = (int)drum_trig[a0 % NDRUM];
    else if (!strcmp(name, "dsel")) *got = set.dsel;
    else if (!strcmp(name, "dkit")) *got = set.dkit;
    else if (!strcmp(name, "fxrun")) *got = fx_run;
    else if (!strcmp(name, "limmin")) { *got = lim_min; lim_min = 32767; }
    else if (!strcmp(name, "busg")) *got = bus_g;
    else if (!strcmp(name, "modw")) *got = modw;
    else if (!strcmp(name, "shim")) *got = set.ed_sh[a0 % NSH];   /* 1.6: SHIMMER's knobs (the edit buffer) */
    else if (!strcmp(name, "pshim")) *got = set.psh[(a0 / NSH) % NPATCH][a0 % NSH];
    else if (!strcmp(name, "bend")) *got = (bend_q8 > 0) - (bend_q8 < 0);   /* (its sign) */
    else if (!strcmp(name, "lpbend")) *got = (lp_bendq[a0 & 7] > 0) - (lp_bendq[a0 & 7] < 0);   /* 1.6: the loop's bend for its sound a0 (its sign) */
    else if (!strcmp(name, "lpmod")) *got = lp_modw[a0 & 7];   /* 1.6: the limiter's lowest gain since the last ask */
    else if (!strcmp(name, "fxloop")) *got = fx_pin ? (fxl_on ? FXL[a0 % NFX] : -1) : -2;   /* 1.6: the loop's effects (-2: no loop, -1: off) */
    else if (!strcmp(name, "bank")) *got = set.bank;
    else if (!strcmp(name, "batt")) *got = batt_lvl;
    else if (!strcmp(name, "vmode")) *got = set.ed_v;
    else if (!strcmp(name, "mono_note")) *got = voice[0].gate ? voice[0].note : -1;
    else if (!strcmp(name, "voices")) { uint32_t v, c = 0; for (v = 0; v < NV; v++) c += voice[v].gate ? 1u : 0u; *got = (int)c; }
    else return -1;
    return 0;
}
#endif
