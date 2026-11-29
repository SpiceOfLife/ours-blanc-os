/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 as a library for the iOS / Mac apps and plug-ins (ob_engine.h): the SMK-37 Pro firmware's app
 * (firmware/src/app.c) unchanged, on ob_apple_host.h in place of the SMK's hardware (as r36s/ob37_libretro.c does
 * for the R36S). Built with -I firmware/src -I firmware/hal -I firmware/gen -I apple/engine. */
#define BOARD_SMK37 1
#ifndef DINGHY_HOST
#define DINGHY_HOST 1
#endif
#define DINGHY_HOST_FILE "ob_apple_host.h"
#include "app.c"
#include "ob_engine.h"

static pthread_t obe_thread;
static int obe_running;

static void *obe_app(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&ob_big);
    app_main();                                  /* (never returns: the engine lives as long as the process) */
    pthread_mutex_unlock(&ob_big);
    return NULL;
}
int obe_start(const char *data_dir, int splash)
{
    char p[1200];
    if (obe_running) return 0;
    clock_gettime(CLOCK_MONOTONIC, &ob_t0);
    snprintf(ob_dir, sizeof ob_dir, "%s", data_dir && *data_dir ? data_dir : ".");
    mkdir(ob_dir, 0755);
    snprintf(p, sizeof p, "%s/samples.bin", ob_dir);
    setenv("DINGHY_SMP_IN", p, 1);               /* the sampler's bank (ob_sampler.h's host side) */
    setenv("DINGHY_SMP_OUT", p, 1);
    if (splash) setenv("OB_SPLASH", "1", 1); else unsetenv("OB_SPLASH");
    ob_store_load();
    if (pthread_create(&obe_thread, NULL, obe_app, NULL)) return -1;
    obe_running = 1;
    return 0;
}
int obe_ready(void) { return ob_ready; }
void obe_save(void)
{
    if (!ob_ready) return;
    pthread_mutex_lock(&ob_big);
    settings_save(&set, sizeof set);
    pthread_mutex_unlock(&ob_big);
    ob_store_flush();
}

/* ---------------------------------------------------------------- the sound */
static float obe_fifo[2][2048];
static uint32_t obe_fr, obe_fw;
void obe_render(float *left, float *right, int frames)
{
    int i;
    if (!ob_ready || frames <= 0) {
        for (i = 0; i < frames; i++) left[i] = right[i] = 0.0f;
        return;
    }
    if (obe_fw - obe_fr < (uint32_t)frames) {
        pthread_mutex_lock(&ob_big);
        fm1_ms = ob_now_ms();
        while (obe_fw - obe_fr < (uint32_t)frames) {   /* the device's audio interrupt: 256 frames at a time */
            static int32_t blk[2u * HALF_FRAMES];
            int32_t k10 = smk_master < 0 ? 0 : smk_master > 1023 ? 1023 : smk_master, q12 = (k10 * k10) >> 8;
            uint32_t j;
            memset(blk, 0, sizeof blk);
            app_audio(blk, HALF_FRAMES);
            for (j = 0; j < HALF_FRAMES; j++) {  /* the MASTER curve, as platform.c's ISR */
                int32_t l = (blk[2u * j] * q12) >> 12, r = (blk[2u * j + 1u] * q12) >> 12;
                l = l > 32767 ? 32767 : l < -32767 ? -32767 : l;
                r = r > 32767 ? 32767 : r < -32767 ? -32767 : r;
                obe_fifo[0][obe_fw % 2048u] = (float)l * (1.0f / 32768.0f);
                obe_fifo[1][obe_fw % 2048u] = (float)r * (1.0f / 32768.0f);
                obe_fw++;
            }
        }
        pthread_mutex_unlock(&ob_big);
    }
    for (i = 0; i < frames; i++, obe_fr++) {
        left[i] = obe_fifo[0][obe_fr % 2048u];
        right[i] = obe_fifo[1][obe_fr % 2048u];
    }
}

/* ---------------------------------------------------------------- MIDI */
void obe_set_midi_out(void (*cb)(const uint8_t *m, int n, void *ctx), void *ctx)
{
    pthread_mutex_lock(&ob_big);
    ob_midi_out = cb; ob_midi_out_ctx = ctx;
    pthread_mutex_unlock(&ob_big);
}
static void obe_pitch(int32_t off)
{
    int32_t w = 535 + off;
    fm1_in.wheel[0] = (uint16_t)(w < 1 ? 1 : w > 1023 ? 1023 : w);
}
void obe_midi(const uint8_t *m, int n)
{
    uint32_t ty;
    if (n <= 0) return;
    pthread_mutex_lock(&ob_big);
    if (m[0] == 0xF0u) {                         /* SysEx: the sampler's and presets' (F0 7D 4F 42 ...) */
        if (n >= 6 && m[n - 1] == 0xF7u && m[1] == 0x7Du && m[2] == 0x4Fu && m[3] == 0x42u && ob_ready)
            app_sysex(m + 1, (uint32_t)n - 2u);
    } else if (n >= 2) {
        ty = m[0] & 0xF0u;
        if (ty == 0xE0u && n >= 3) obe_pitch(((int32_t)(m[1] | m[2] << 7) - 8192) * 200 / 8192);   /* +-2 semitones */
        else if (ty == 0x80u || ty == 0x90u || ty == 0xB0u || ty == 0xA0u || ty == 0xC0u || ty == 0xD0u)
            ob_mq_put(m[0], m[1], n >= 3 ? m[2] : 0);
    }
    pthread_mutex_unlock(&ob_big);
}

/* ---------------------------------------------------------------- the panel */
void obe_key(int key, int velocity)
{
    uint32_t k = (uint32_t)key, v = velocity < 0 ? 0u : velocity > 127 ? 127u : (uint32_t)velocity;
    if (k >= FM1_NKEY) return;
    pthread_mutex_lock(&ob_big);
    if (k >= SMK_KEY_F3 && k < SMK_KEY_F3 + 27u) {   /* the keys the matrix reads; the outer ones come as events */
        if (v) { fm1_in.key_vel[k] = (uint8_t)v; fm1_in.notes |= 1u << (k - SMK_KEY_F3); }
        else fm1_in.notes &= ~(1u << (k - SMK_KEY_F3));
    } else {
        if (v) fm1_in.key_vel[k] = (uint8_t)v;
        host_qput(1, (int32_t)(k << 8 | v));
    }
    pthread_mutex_unlock(&ob_big);
}
void obe_button(int id, int down)
{
    if (id < 0 || id > 17) return;
    pthread_mutex_lock(&ob_big);
    if (down) { host_edges |= 1u << id; fm1_in.buttons |= 1u << id; }
    else { host_rel |= 1u << id; fm1_in.buttons &= ~(1u << id); }
    pthread_mutex_unlock(&ob_big);
}
void obe_turn(int knob, int detents)
{
    if (knob < 0 || knob >= HOST_NENC || !detents) return;
    pthread_mutex_lock(&ob_big);
    host_enc[knob] += detents;
    pthread_mutex_unlock(&ob_big);
}
void obe_fader(int fader, int value)
{
    if (fader < 0 || fader > 3) return;
    pthread_mutex_lock(&ob_big);
    ob_fader_want[fader] = (int16_t)(value < 0 ? 0 : value > 127 ? 127 : value);
    ob_fader_step[fader] = 0;
    pthread_mutex_unlock(&ob_big);
}
void obe_pad(int preset_pad, int velocity)
{
    uint32_t p = (uint32_t)preset_pad, hw;
    if (p > 15u) return;
    hw = p < 8u ? p + 8u : p - 8u;               /* P1..P8 are the bottom row, the hardware's pads 8..15 */
    pthread_mutex_lock(&ob_big);
    host_qput(0, (int32_t)(hw << 8 | (uint32_t)(velocity < 0 ? 0 : velocity > 127 ? 127 : velocity)));
    pthread_mutex_unlock(&ob_big);
}
void obe_wheel(int wheel, float value)
{
    pthread_mutex_lock(&ob_big);
    if (wheel == 0) obe_pitch((int32_t)(value * 200.0f));
    else {
        float v = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
        fm1_in.wheel[1] = (uint16_t)(620 + (int32_t)(v * 400.0f));
    }
    pthread_mutex_unlock(&ob_big);
}

/* ---------------------------------------------------------------- what the panel shows */
uint32_t obe_screen(uint32_t *argb)
{
    uint32_t i, g;
    pthread_mutex_lock(&ob_big);
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t c = fb[i], r = (c >> 11) * 255u / 31u, gg = (c >> 5 & 63u) * 255u / 63u, b = (c & 31u) * 255u / 31u;
        argb[i] = 0xFF000000u | r << 16 | gg << 8 | b;
    }
    g = ob_fb_gen;
    pthread_mutex_unlock(&ob_big);
    return g;
}
void obe_lights(uint32_t *buttons, uint32_t pad_rgb[16])
{
    uint32_t i;
    pthread_mutex_lock(&ob_big);
    if (buttons) *buttons = (uint32_t)(host_leds & 0x3FFFFu);
    if (pad_rgb)
        for (i = 0; i < 16u; i++) {
            uint32_t c = padled_rgb[i < 8u ? i + 8u : i - 8u];
            pad_rgb[i] = (c >> 8 & 255u) << 16 | (c >> 16 & 255u) << 8 | (c & 255u);
        }
    pthread_mutex_unlock(&ob_big);
}
static void obe_ctl(uint32_t i, char *name, char *val, uint32_t *v, uint32_t *max)   /* as ob37_libretro.c rx_ctl */
{
    static const char *const FN[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
    name[0] = val[0] = 0; *v = 0; *max = 127;
    if (!dr_page() && dr_on && (i == 5u || i == 6u)) {   /* 2.1: while the drone sounds: K6 its NOTE, K7 its FILTER */
        char t[28];
        t[0] = 0;
        snprintf(name, 16, "DR %s", dr_knob_info(i == 5u ? DR_NOTE : DR_FILTER, t, v, max));
        snprintf(val, 16, "%s", t);
        return;
    }
    if (dr_page()) {                            /* 1.8: the drone's K1..K8, its faders */
        char t[28];
        t[0] = 0;
        snprintf(name, 16, "%s", dr_knob_info(i, t, v, max));
        snprintf(val, 16, "%s", t);
        if (i >= 8u && ob_fader_want[i - 8u] >= 0) *v = (uint32_t)ob_fader_want[i - 8u];
        return;
    }
    if (i >= 8u && fm1_in.buttons >> BTN_FX & 1u) {   /* 1.9: FX held: the faders are the EQ */
        char t[16];
        snprintf(name, 16, "%s", eq_info(i - 8u, t));
        snprintf(val, 16, "%s", t);
        *v = set.ed_eq[i - 8u];
        if (ob_fader_want[i - 8u] >= 0) *v = (uint32_t)ob_fader_want[i - 8u];
        return;
    }
    if (i == 7u) { strcpy(name, "VOLUME"); *v = set.master; snprintf(val, 16, "%u", set.master); return; }
    if (i >= 8u) {
        uint32_t k = i - 8u;
        if (set.mode && set.gapp) {             /* 1.7: a sequencer's faders */
            static const char *const SN[4] = {"LEVEL", "LENGTH", "RANGE", "DRUMS"};
            strcpy(name, SN[k]); *v = set.sqf[k];
            if (ob_fader_want[k] >= 0) *v = (uint32_t)ob_fader_want[k];
            if (k == 2u) snprintf(val, 16, "%u OCT", 1u + *v * 3u / 127u);
            else if (k == 3u) strcpy(val, *v > 84u ? "DRUMS" : *v > 42u ? "BOTH" : "SYNTH");
            else snprintf(val, 16, "%u", *v);
            return;
        }
        if (set.mode) { snprintf(name, 16, "VOL L%u", k + 1u); *v = set.vol[k]; }
        else { strcpy(name, FN[k]); *v = set.ed.p[P_AA + k]; }
        if (ob_fader_want[k] >= 0) *v = (uint32_t)ob_fader_want[k];
        snprintf(val, 16, "%u", *v);
        return;
    }
    if (set.mode && set.gapp) {                 /* 1.7: a sequencer's K1..K7 */
        uint32_t s = (set.gapp - 1u) % NSEQ, lo = 0, hi = 127;
        char t[28];
        snprintf(name, 16, "%s", seq_knob_info(i, t));
        snprintf(val, 16, "%s", t);
        if (i >= 1u && i <= 4u) { lo = SQMIN[s][i - 1u]; hi = SQMAXV[s][i - 1u]; }
        if (i == SQ_KEY) hi = 11u;
        if (i == SQ_SCALE) hi = 7u;
        *v = set.sq[s][i] - lo; *max = hi - lo;
        return;
    }
    if (set.mode) {
        switch (i) {
        case 0: strcpy(name, "BPM"); *v = set.bpm; *max = 300; snprintf(val, 16, "%u", set.bpm); break;
        case 5: strcpy(name, "BASE"); *v = set.f0; *max = 4; strcpy(val, F0NAME[set.f0 % 5u]); break;
        case 6: strcpy(name, "TUNING"); *v = set.snap; *max = 1; strcpy(val, set.snap ? "ET" : "JI"); break;
        default:
            snprintf(name, 16, "LAYER %u", i);
            *v = set.n[i - 1u]; *max = 12;
            if (set.n[i - 1u]) snprintf(val, 16, "%u", set.n[i - 1u]); else strcpy(val, "OFF");
        }
        return;
    }
    if (drum_mode) {
        static const char *const KN[7] = {"KIT", "TUNE", "DECAY", "TONE", "LEVEL", "PAN", "DRUM VOL"};
        const uint8_t *dp = set.dp[set.dsel % NDRUM];
        strcpy(name, KN[i]);
        switch (i) {
        case 0: *v = set.dkit; *max = NKIT - 1u; strcpy(val, KITNAME[set.dkit % NKIT]); break;
        case 1: *v = dp[0]; *max = 48; snprintf(val, 16, "%+d", (int)dp[0] - 24); break;
        case 5: *v = dp[4]; if (dp[4] < 60u) snprintf(val, 16, "L%d", 64 - (int)dp[4]); else if (dp[4] > 68u) snprintf(val, 16, "R%d", (int)dp[4] - 64); else strcpy(val, "C"); break;
        case 6: *v = set.dvol; snprintf(val, 16, "%u", set.dvol); break;
        default: *v = dp[i - 1u]; snprintf(val, 16, "%u", dp[i - 1u]);
        }
        return;
    }
    {
        char tmp[48];
        const char *n = knob_info(set.bank % NBANK, i, tmp, v, max);
        snprintf(name, 16, "%s", n && *n ? n : "-");
        snprintf(val, 16, "%s", tmp);
    }
}
void obe_knob(int knob, char name[16], char value[16], int *v, int *max)
{
    uint32_t vv = 0, mm = 127;
    if (knob < 0 || knob > 11) { name[0] = value[0] = 0; *v = 0; *max = 127; return; }
    pthread_mutex_lock(&ob_big);
    obe_ctl((uint32_t)knob, name, value, &vv, &mm);
    pthread_mutex_unlock(&ob_big);
    *v = (int)vv; *max = (int)mm;
}
const char *obe_page(void)
{
    static const char *const BN[NBANK] = {"BANK A", "BANK B", "BANK C", "BANK D", "VOICE", "DRIVE/WAH", "MOD/DELAY", "REVERB", "DELAY+"};
    static const char *const AN[4] = {"OSC", "MIXER", "FILTER", "MOD"};
    if (dr_page()) return "DRONE";
    if (set.mode) return set.gapp ? SEQNAME[(set.gapp - 1u) % NSEQ] : "METRONOME";
    if (drum_mode) return "DRUMS";
    if (set.ed_e == ENG_MODEL && set.bank <= BK_B) return mp_page(set.bank, ITYPE[set.ed_mp[MP_INSTR] % NINSTR]);
    return set.ed_e == ENG_ANALOG && set.bank <= BK_D ? AN[set.bank] : BN[set.bank % NBANK];
}

/* ---------------------------------------------------------------- the modeling screen (1.6) */
int obe_engine(void) { return (int)set.ed_e; }
int obe_model_view(void) { return !set.mode && !drum_mode && set.ed_e == ENG_MODEL && set.bank <= BK_B; }
int obe_model_type(void) { return (int)ITYPE[set.ed_mp[MP_INSTR] % NINSTR]; }
int obe_model_get(int i)
{
    int v;
    if (i < 0 || i >= NMP) return 0;
    pthread_mutex_lock(&ob_big);
    v = set.ed_mp[i];
    pthread_mutex_unlock(&ob_big);
    return v;
}
void obe_model_set(int i, int v)
{
    if (i < 0 || i >= NMP) return;
    pthread_mutex_lock(&ob_big);
    if (set.ed_e == ENG_MODEL) {
        if (i == MP_INSTR) {
            v = (v % NINSTR + NINSTR) % NINSTR;
            if (v != set.ed_mp[MP_INSTR]) { all_off(); instr_apply(set.ed_mp, set.ed.p, (uint32_t)v); }
        } else set.ed_mp[i] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
        set.ed_dirty = 1;
        sx_changed = 1;
    }
    pthread_mutex_unlock(&ob_big);
}
void obe_model_label(int i, char name[16], char value[16])
{
    uint32_t b, k, vv = 0, mm = 127;
    char tmp[48];
    name[0] = value[0] = 0;
    if (i < 0 || i >= NMP) return;
    pthread_mutex_lock(&ob_big);
    for (b = 0; b < 2u; b++)
        for (k = 0; k < 7u; k++)
            if (MKNOB[b][k] == (uint8_t)i) {
                const char *n = set.ed_e == ENG_MODEL ? knob_info(b, k, tmp, &vv, &mm) : 0;
                if (n) { snprintf(name, 16, "%s", n); snprintf(value, 16, "%s", tmp); }
                else snprintf(name, 16, "%s", mp_name((uint32_t)i, ITYPE[set.ed_mp[MP_INSTR] % NINSTR]));
            }
    pthread_mutex_unlock(&ob_big);
}
const char *obe_model_instrument(int n) { return n >= 0 && n < NINSTR ? INAME[n] : ""; }
int obe_octave(void) { return set.oct; }

/* ---------------------------------------------------------------- presets */
int obe_preset_current(void) { return set.ed_dirty ? -1 : (int)set.cur; }
int obe_preset_get(int slot, const char *name, uint8_t *bytes, int max)
{
    uint32_t n;
    if (slot > 15 || max <= 0) return 0;
    pthread_mutex_lock(&ob_big);
    n = preset_pack(slot < 0 ? -1 : slot, name, bytes, (uint32_t)max);
    pthread_mutex_unlock(&ob_big);
    return (int)n;
}
int obe_preset_put(int slot, const uint8_t *bytes, int n, char name[25])
{
    int rc;
    if (slot > 15 || n <= 0) return -1;
    if (slot < 0) slot = -1;
    pthread_mutex_lock(&ob_big);
    if (slot < 0 || (slot == set.cur && !set.ed_dirty)) all_off();
    rc = preset_unpack(slot, bytes, (uint32_t)n, name);
    if (!rc && slot >= 0 && slot == set.cur && !set.ed_dirty) recall((uint32_t)slot);
    if (!rc) sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
    return rc;
}
void obe_preset_store(int slot)
{
    if (slot < 0 || slot > 15) return;
    pthread_mutex_lock(&ob_big);
    store_preset((uint32_t)slot);
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
void obe_preset_recall(int slot)
{
    if (slot < 0 || slot > 15) return;
    pthread_mutex_lock(&ob_big);
    all_off();
    recall((uint32_t)slot);
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
const char *obe_preset_name(int slot)
{
    const char *n;
    pthread_mutex_lock(&ob_big);
    n = slot_name((uint32_t)(slot < 0 ? set.cur : slot) % NPATCH);
    pthread_mutex_unlock(&ob_big);
    return n;
}

/* ---------------------------------------------------------------- the sampler: the uploader's frames, here */
static int obe_sx(const uint8_t *f, uint32_t n, uint8_t *ans, uint32_t *an)   /* under the lock: one frame, its answer */
{
    ob_sx_capture = 1; ob_sx_ans_n = 0;
    app_sysex(f, n);
    ob_sx_capture = 0;
    if (ob_sx_ans_n < 7u) return -1;             /* F0 7D 4F 42 cmd status .. F7 */
    *an = ob_sx_ans_n - 6u;
    memcpy(ans, ob_sx_ans + 5, *an);
    return ans[0];
}
static uint8_t *obe_w7(uint8_t *p, uint32_t v, uint32_t k) { uint32_t i; for (i = 0; i < k; i++) *p++ = (uint8_t)(v >> (7u * i) & 0x7Fu); return p; }
int obe_sample_add(const float *mono, int frames, int rate, const char *name, char *info, int info_len)
{
    static uint8_t data[SMP_HI - SMP_LO], fr[600];
    uint8_t ans[400], *q;
    uint32_t an, n = 0, i, a = 0, b, o, crc;
    float pk = 0.0f, g;
    int rc;
    double step, pos;
    if (info && info_len) info[0] = 0;
    if (!mono || frames < 64 || rate < 8000) { if (info) snprintf(info, (size_t)info_len, "too short"); return -1; }
    /* to 22050 Hz (linear: the keyboard's mu-law is coarser), the silence at the ends trimmed, normalised */
    step = (double)rate / 22050.0;
    for (i = 0; i < (uint32_t)frames; i++) { float v = mono[i] < 0 ? -mono[i] : mono[i]; if (v > pk) pk = v; }
    if (pk <= 0.0f) { if (info) snprintf(info, (size_t)info_len, "silent"); return -1; }
    b = (uint32_t)frames;
    while (a < b && (mono[a] < 0 ? -mono[a] : mono[a]) < pk * 0.02f) a++;
    while (b > a && (mono[b - 1u] < 0 ? -mono[b - 1u] : mono[b - 1u]) < pk * 0.02f) b--;
    a = a > 32u ? a - 32u : 0u;
    g = 0.95f / pk;
    pthread_mutex_lock(&ob_big);
    {
        uint32_t room = smp_free();
        for (pos = a; pos < b - 1u && n < room && n < sizeof data; pos += step) {
            uint32_t k = (uint32_t)pos;
            float f = (float)(pos - k), v = (mono[k] + (mono[k + 1u] - mono[k]) * f) * g;
            data[n++] = ulaw_enc((int32_t)(v * 32767.0f));
        }
    }
    if (n < 64u) { pthread_mutex_unlock(&ob_big); if (info) snprintf(info, (size_t)info_len, "no room in the bank"); return -1; }
    all_off();
    q = fr; *q++ = 0x7D; *q++ = 0x4F; *q++ = 0x42; *q++ = 0x03;   /* BEGIN len rate name */
    q = obe_w7(q, n, 3); q = obe_w7(q, 22050u, 3);
    for (i = 0; i < 12u; i++) *q++ = (uint8_t)(name && i < 11u && name[i] ? name[i] & 0x7F : 0);
    rc = obe_sx(fr, (uint32_t)(q - fr), ans, &an);
    for (o = 0; !rc && o < n; o += 448u) {        /* DATA off + 7 in 8 */
        uint32_t m = n - o < 448u ? n - o : 448u, j;
        q = fr; *q++ = 0x7D; *q++ = 0x4F; *q++ = 0x42; *q++ = 0x04;
        q = obe_w7(q, o, 3);
        for (i = 0; i < m; i += 7u) {
            uint32_t gq = m - i < 7u ? m - i : 7u, hi = 0;
            for (j = 0; j < gq; j++) hi |= (uint32_t)(data[o + i + j] >> 7) << j;
            *q++ = (uint8_t)hi;
            for (j = 0; j < gq; j++) *q++ = data[o + i + j] & 0x7Fu;
        }
        rc = obe_sx(fr, (uint32_t)(q - fr), ans, &an);
    }
    if (!rc) {
        crc = smp_crc(data, n, 0);
        q = fr; *q++ = 0x7D; *q++ = 0x4F; *q++ = 0x42; *q++ = 0x05;
        q = obe_w7(q, crc, 5);
        rc = obe_sx(fr, (uint32_t)(q - fr), ans, &an);
    }
    pthread_mutex_unlock(&ob_big);
    if (rc) { if (info) snprintf(info, (size_t)info_len, "the keyboard's bank refused it (%d)", rc); return -1; }
    if (info) {
        static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        int root = ans[2], cents = (int)ans[3] - 50;
        snprintf(info, (size_t)info_len, "#%d  %s%d %+dc  %d slices  %.2f s", ans[1] + 1, NN[root % 12], root / 12 - 1, cents, ans[4], (double)n / 22050.0);
    }
    return ans[1];
}
int obe_sample_count(void) { return (int)sbank.n; }
int obe_sample_name(int i, char name[12])
{
    name[0] = 0;
    if (i < 0 || (uint32_t)i >= sbank.n) return -1;
    memcpy(name, sbank.e[i].name, 11); name[11] = 0;
    return 0;
}
int obe_sample_delete_last(void)
{
    uint8_t f[4] = {0x7D, 0x4F, 0x42, 0x06}, ans[400];
    uint32_t an;
    int rc;
    pthread_mutex_lock(&ob_big);
    all_off();
    rc = obe_sx(f, 4, ans, &an);
    pthread_mutex_unlock(&ob_big);
    return rc;
}

/* ---------------------------------------------------------------- a plug-in's state: "OBS1", the sound being played,
 * then the 16 presets, each as its length (2 bytes) and its .obpreset bytes */
int obe_state_get(uint8_t *bytes, int max)
{
    uint32_t at = 4, s;
    int slot;
    if (max < 4) return 0;
    memcpy(bytes, "OBS1", 4);
    pthread_mutex_lock(&ob_big);
    for (slot = -1; slot < 16; slot++) {
        uint32_t n;
        if (at + 2u + OBP_MAX > (uint32_t)max) { pthread_mutex_unlock(&ob_big); return 0; }
        n = preset_pack(slot, 0, bytes + at + 2u, OBP_MAX);
        bytes[at] = (uint8_t)n; bytes[at + 1u] = (uint8_t)(n >> 8);
        at += 2u + n;
    }
    s = at;
    pthread_mutex_unlock(&ob_big);
    return (int)s;
}
int obe_state_put(const uint8_t *bytes, int n)
{
    uint32_t at = 4;
    int slot, cur;
    if (n < 4 || memcmp(bytes, "OBS1", 4)) return -1;
    pthread_mutex_lock(&ob_big);
    all_off();
    for (slot = -1; slot < 16 && at + 2u <= (uint32_t)n; slot++) {
        uint32_t k = bytes[at] | (uint32_t)bytes[at + 1u] << 8;
        if (at + 2u + k > (uint32_t)n) break;
        if (k) preset_unpack(slot, bytes + at + 2u, k, 0);
        at += 2u + k;
    }
    cur = set.ed_dirty;
    (void)cur;
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
    return 0;
}

int obe_probe(const char *name, int a0, int *got)
{
    int rc;
    pthread_mutex_lock(&ob_big);
    rc = host_probe(name, &a0, 1, got);
    pthread_mutex_unlock(&ob_big);
    return rc;
}

/* ---------------------------------------------------------------- 1.7: the GLOBE screen (METRO, the sequencers) */
int obe_gapp(void) { return (int)set.gapp; }
int obe_globe_shown(void) { return (int)set.mode; }
const char *obe_gapp_name(int a) { return a <= 0 ? "METRONOME" : a <= (int)NSEQ ? SEQNAME[a - 1] : ""; }
int obe_gapp_running(void) { return set.gapp ? (int)seq_run : (int)met_run; }
void obe_set_gapp(int a)
{
    pthread_mutex_lock(&ob_big);
    if (a < 0) a = 0;
    if (a > (int)NSEQ) a = (int)NSEQ;
    if ((uint32_t)a != set.gapp) {
        int was = set.gapp ? seq_run : (int)met_run;
        if (set.gapp) seq_set_run(0); else met_run = 0;
        set.gapp = (uint8_t)a;
        if (was) { if (set.gapp) seq_set_run(1); else { met_restart = 1; met_run = 1; } }
    }
    set.mode = 1;
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
void obe_show_globe(int on)
{
    pthread_mutex_lock(&ob_big);
    set.mode = (uint8_t)(on != 0);
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
void obe_gapp_play(int on)
{
    pthread_mutex_lock(&ob_big);
    if (set.gapp) seq_set_run(on);
    else if (on) { met_restart = 1; met_run = 1; } else met_run = 0;
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
void obe_touch(int x, int y)
{
    pthread_mutex_lock(&ob_big);
    if (set.mode && set.gapp && y >= SQ_FY && y < SQ_FY + SQ_FH) seq_touch(x, y - SQ_FY);
    pthread_mutex_unlock(&ob_big);
}
void obe_breath(int level)
{
    seq_ext_breath = level < 0 ? -1 : level > 127 ? 127 : level;
    seq_ext_t = fm1_ms;
}

/* ---------------------------------------------------------------- 1.8: the drone */
int obe_drone_on(void) { return (int)dr_on; }
void obe_drone_set(int on)
{
    pthread_mutex_lock(&ob_big);
    dr_on = (uint8_t)(on != 0);
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}
int obe_drone_shown(void) { return (int)dr_latch; }
void obe_show_drone(int on)
{
    pthread_mutex_lock(&ob_big);
    dr_latch = (uint8_t)(on != 0);
    sx_changed = 1;
    pthread_mutex_unlock(&ob_big);
}

/* ---------------------------------------------------------------- 2.1: VOICE: what the pads are */
const char *obe_pad_label(int i)                 /* P1..P16 (i 0..15); NULL: the pads as ever */
{
    static const char *const BOT[8] = {"A", "I", "U", "E", "O", "N", "\xe3\x82\x9b", "W"}, *const TOP[8] = {"K", "S", "T", "N", "H", "M", "Y", "R"};
    if (i < 0 || i > 15 || !vox_mode()) return NULL;
    return i < 8 ? BOT[i] : TOP[i - 8];
}
