/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 1.6: one preset as bytes, the same on the keyboard and in the iOS / Mac apps (apple/): a .obpreset
 * file is exactly this, and the keyboard sends and takes it over SysEx (app_sysex: 10 GET, 11 PUT).
 *
 *   "OBP1" 1 (the format), then fields: id, length, bytes. A field the reader does not know is skipped; a field it
 *   knows but shorter than its own (an older writer) fills what it has, the rest stays; longer: the rest is dropped.
 *   Every value is put back in range afterwards (preset_fix), so a file from anywhere is safe to load.
 *
 *    1 PATCH   the analog voice (NP)            2 VOICE  POLY/MONO/LEGATO, GLIDE, PRIORITY
 *    3 ENGINE  ANALOG MODEL FM SAMPLE           4 MODEL  the modeling engine's knobs (NMP)
 *    5 FM      (NFM)                            6 MOOG   the 1.2 extras (NMG)
 *    7 SAMPLE  the sampler's knobs (NSP)        8 COMBI  OFF/LAYER/SPLIT, PART B, SPLIT AT, B LEVEL
 *    9 BANK C  (NAX)                           10 FX     (NFX)    11 FX ON
 *   12 SHIMMER (1.6) AMOUNT, INTERVAL       13 EQ (1.9) LOW MID HIGH MID FREQ
 *   14 DELAY+ (2.0) DLY TYPE, DLY TONE
 *   32 NAME    the file's name for it (the apps; the keyboard names a preset by its instrument)
 *   33 SAMPLE NAME  the sample a SAMPLE preset plays: the reader picks its own sample of that name, if it has one
 *
 * Needs app.c's set, recall / store_preset and the knobs' ranges (included after ob_sampler.h). */
#define OBP_MAX 256u
enum { PF_PATCH = 1, PF_VOICE, PF_ENG, PF_MODEL, PF_FM, PF_MOOG, PF_SMP, PF_COMBI, PF_AX, PF_FX, PF_FXON, PF_SHIM, PF_EQ, PF_DLY,
       PF_NAME = 32, PF_SNAME };

typedef struct {                                /* where one preset's fields live: a slot, or the edit buffer */
    uint8_t *pt, *v, *g, *pr, *e, *mp, *fm, *mg, *sp, *c, *cp, *cs, *cl, *ax, *fx, *fxon, *sh, *eq, *dl;
} pref_t;
static void pref_of(int32_t slot, pref_t *r)
{
    if (slot < 0) {
        r->pt = set.ed.p; r->v = &set.ed_v; r->g = &set.ed_g; r->pr = &set.ed_p; r->e = &set.ed_e; r->mp = set.ed_mp;
        r->fm = set.ed_fm; r->mg = set.ed_mg; r->sp = set.ed_sp; r->c = &set.ed_c; r->cp = &set.ed_cp; r->cs = &set.ed_cs;
        r->cl = &set.ed_cl; r->ax = set.ed_ax; r->fx = set.ed_fx; r->fxon = &set.ed_fxon; r->sh = set.ed_sh; r->eq = set.ed_eq; r->dl = set.ed_dl;
    } else {
        uint32_t i = (uint32_t)slot % NPATCH;
        r->pt = set.pt[i].p; r->v = &set.vmode[i]; r->g = &set.glide[i]; r->pr = &set.prio[i]; r->e = &set.eng[i];
        r->mp = set.mp[i]; r->fm = set.fm[i]; r->mg = set.mg[i]; r->sp = set.sp[i]; r->c = &set.cmode[i];
        r->cp = &set.cpart[i]; r->cs = &set.csplit[i]; r->cl = &set.clevel[i]; r->ax = set.ax[i]; r->fx = set.pfx[i];
        r->fxon = &set.pfxon[i]; r->sh = set.psh[i]; r->eq = set.peq[i]; r->dl = set.pdl[i];
    }
}
static void preset_fix(const pref_t *r)          /* every value in range (as app_main does for a loaded save) */
{
    uint32_t i;
    for (i = 0; i < NP; i++) if (r->pt[i] > PMAX[i]) r->pt[i] = PMAX[i];
    *r->v %= 3u; if (*r->g > 127u) *r->g = 0; *r->pr %= 3u;
    *r->e %= NENG;
    r->mp[MP_INSTR] %= NINSTR;
    for (i = 1; i < NMP; i++) if (r->mp[i] > 127u) r->mp[i] = 64;
    fm_check(r->fm);
    for (i = 0; i < NMG; i++) if (r->mg[i] > MGMAX[i]) r->mg[i] = MG_DEF[i];
    for (i = 0; i < NSP; i++) if (r->sp[i] > SPMAX[i]) r->sp[i] = SP_DEF[i];
    *r->c %= 3u; *r->cp %= NPATCH; if (*r->cs > 127u) *r->cs = 60; if (*r->cl > 127u) *r->cl = 100;
    for (i = 0; i < NAX; i++) if (r->ax[i] > XMAX[i]) r->ax[i] = AX_DEF[i];
    for (i = 0; i < NFX; i++) if (r->fx[i] > FXMAX[i]) r->fx[i] = FX_DEF[i];
    *r->fxon &= 1u;
    for (i = 0; i < NSH; i++) if (r->sh[i] > SHMAX[i]) r->sh[i] = SH_DEF[i];
    for (i = 0; i < NEQ; i++) if (r->eq[i] > 127u) r->eq[i] = EQ_DEF[i];
    for (i = 0; i < NDL; i++) if (r->dl[i] > DLMAX[i]) r->dl[i] = DL_DEF[i];
}
static uint32_t pf_len(const char *p, uint32_t max) { uint32_t n = 0; while (n < max && p[n]) n++; return n; }   /* (freestanding: no libc) */
static int pf_same(const char *a, const char *b, uint32_t max)
{
    uint32_t i;
    for (i = 0; i < max; i++) { if (a[i] != b[i]) return 0; if (!a[i]) return 1; }
    return 1;
}
static uint8_t *pf_put(uint8_t *q, const uint8_t *end, uint32_t id, const void *p, uint32_t n)
{
    if (!q || q + 2u + n > end) return 0;
    *q++ = (uint8_t)id; *q++ = (uint8_t)n;
    memcpy(q, p, n);
    return q + n;
}
/* slot 0..15, or < 0: the edit buffer -> b; its length, 0 if it does not fit */
static uint32_t preset_pack(int32_t slot, const char *name, uint8_t *b, uint32_t max)
{
    pref_t r;
    uint8_t vo[3], co[4], *q = b + 5;
    const uint8_t *end = b + max;
    if (max < 5u) return 0;
    pref_of(slot, &r);
    memcpy(b, "OBP1", 4); b[4] = 1;
    vo[0] = *r.v; vo[1] = *r.g; vo[2] = *r.pr;
    co[0] = *r.c; co[1] = *r.cp; co[2] = *r.cs; co[3] = *r.cl;
    q = pf_put(q, end, PF_PATCH, r.pt, NP);
    q = pf_put(q, end, PF_VOICE, vo, 3);
    q = pf_put(q, end, PF_ENG, r.e, 1);
    q = pf_put(q, end, PF_MODEL, r.mp, NMP);
    q = pf_put(q, end, PF_FM, r.fm, NFM);
    q = pf_put(q, end, PF_MOOG, r.mg, NMG);
    q = pf_put(q, end, PF_SMP, r.sp, NSP);
    q = pf_put(q, end, PF_COMBI, co, 4);
    q = pf_put(q, end, PF_AX, r.ax, NAX);
    q = pf_put(q, end, PF_FX, r.fx, NFX);
    q = pf_put(q, end, PF_FXON, r.fxon, 1);
    q = pf_put(q, end, PF_SHIM, r.sh, NSH);
    q = pf_put(q, end, PF_EQ, r.eq, NEQ);
    q = pf_put(q, end, PF_DLY, r.dl, NDL);
    if (name && *name) q = pf_put(q, end, PF_NAME, name, pf_len(name, 24u));
    if (*r.e % NENG == ENG_SAMPLE && r.sp[SP_SMP] < sbank.n) {
        const char *sn = sbank.e[r.sp[SP_SMP]].name;
        q = pf_put(q, end, PF_SNAME, sn, pf_len(sn, 11u));
    }
    return q ? (uint32_t)(q - b) : 0u;
}
/* b -> slot 0..15, or < 0: the edit buffer. 0, or < 0 for not a preset. name (25 bytes) gets PF_NAME if given. */
static int preset_unpack(int32_t slot, const uint8_t *b, uint32_t n, char *name)
{
    pref_t r;
    uint32_t i = 5;
    char sname[12] = {0};
    if (n < 5u || memcmp(b, "OBP1", 4) || b[4] != 1u) return -1;
    pref_of(slot, &r);
    memcpy(r.sh, SH_DEF, NSH);
    memcpy(r.eq, EQ_DEF, NEQ);
    memcpy(r.dl, DL_DEF, NDL);                  /* (2.0: before DELAY+: PING-PONG) */                  /* (1.9: a file from before the EQ: flat) */                  /* (1.6: a file from before SHIMMER's knobs: as 1.5 sounded) */
    if (name) name[0] = 0;
    while (i + 2u <= n) {
        uint32_t id = b[i], k = b[i + 1u];
        const uint8_t *d = b + i + 2u;
        if (i + 2u + k > n) return -2;
#define PF_CP(dst, cap) memcpy((dst), d, k < (cap) ? k : (cap))
        switch (id) {
        case PF_PATCH: PF_CP(r.pt, NP); break;
        case PF_VOICE: if (k > 0u) *r.v = d[0]; if (k > 1u) *r.g = d[1]; if (k > 2u) *r.pr = d[2]; break;
        case PF_ENG: if (k) *r.e = d[0]; break;
        case PF_MODEL: PF_CP(r.mp, NMP); break;
        case PF_FM: PF_CP(r.fm, NFM); break;
        case PF_MOOG: PF_CP(r.mg, NMG); break;
        case PF_SMP: PF_CP(r.sp, NSP); break;
        case PF_COMBI: if (k > 0u) *r.c = d[0]; if (k > 1u) *r.cp = d[1]; if (k > 2u) *r.cs = d[2]; if (k > 3u) *r.cl = d[3]; break;
        case PF_AX: PF_CP(r.ax, NAX); break;
        case PF_FX: PF_CP(r.fx, NFX); break;
        case PF_FXON: if (k) *r.fxon = d[0]; break;
        case PF_SHIM: PF_CP(r.sh, NSH); break;
        case PF_EQ: PF_CP(r.eq, NEQ); break;
        case PF_DLY: PF_CP(r.dl, NDL); break;
        case PF_NAME: if (name) { uint32_t j, m = k < 24u ? k : 24u; for (j = 0; j < m; j++) name[j] = (char)(d[j] >= 32u && d[j] < 127u ? d[j] : '_'); name[m] = 0; } break;
        case PF_SNAME: { uint32_t j, m = k < 11u ? k : 11u; for (j = 0; j < m; j++) sname[j] = (char)d[j]; sname[m] = 0; } break;
        default: break;                          /* (a newer writer's field) */
        }
#undef PF_CP
        i += 2u + k;
    }
    if (sname[0])                                /* the same sample here, by its name */
        for (i = 0; i < sbank.n; i++)
            if (pf_same(sbank.e[i].name, sname, 11u)) { r.sp[SP_SMP] = (uint8_t)i; break; }
    preset_fix(&r);
    if (slot < 0) set.ed_dirty = 1;
    return 0;
}
