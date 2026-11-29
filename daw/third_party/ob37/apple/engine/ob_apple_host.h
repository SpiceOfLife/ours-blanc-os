/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 in the iOS / Mac apps and plug-ins: the SMK-37 Pro, as far as firmware/src/app.c can tell, in real
 * time. platform.c includes this file instead of the hardware (DINGHY_HOST, DINGHY_HOST_FILE), where tests/host.c
 * goes for the PC tests and r36s/r36s_host.h for the R36S; it is r36s_host.h's design:
 *
 *   time       fm1_ms is the real clock
 *   the ISR    the host's audio thread (ob_engine.c: obe_render). One lock, ob_big, is held by the app's main loop
 *              except inside platform_poll, so the sound renders only where tests/host.c renders it too: between two
 *              passes of the main loop. app.c does not have to know about threads
 *   storage    the settings, blobs and slots are files in the app's folder, written outside the lock; the sampler's
 *              bank is samples.bin there (ob_sampler.h's host side, DINGHY_SMP_IN / _OUT)
 *   MIDI       what the host gives (a DAW, a controller, the on-screen keys): notes, CC, pitch bend (the pitch wheel)
 *   SysEx out  the sampler's and presets' answers (OB_SYSEX_OUT) go to whoever asked (ob_engine.c)
 *   the panel  the app's knobs, faders, pads, buttons and keys set fm1_in, the encoders, the pads (under the lock) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>

#ifndef APP_NAME
#define APP_NAME "DINGHY"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u

static volatile uint32_t fm1_ms;
static pthread_mutex_t ob_big = PTHREAD_MUTEX_INITIALIZER;   /* the main loop holds it, except in platform_poll */
static volatile int ob_ready;                    /* the app has set itself up (its first poll) */

/* ---------------------------------------------------------------- the SMK-37's controls (hal/smk_input.h's API) */
#define FM1_NKEY 37u
#define SMK_KEY_F3 5u
#define HOST_NENC 8
static struct {
    uint32_t notes, buttons, frames, adc_ok, adc_miss;
    uint64_t keys;
    uint8_t key_vel[FM1_NKEY], fader[4];
    uint16_t wheel[2], batt, pad_raw[16], pad_base[16];
} fm1_in = {.wheel = {535, 620}, .batt = 640};   /* (the wheels at rest; USB power) */
static uint8_t smk_store_cleared, smk_trim_ok;
static uint32_t smk_jedec;
static uint8_t smk_pad_events;
static int32_t host_q[2][64];                   /* 0: pad events, 1: outer keys (key << 8 | velocity, 0 = release) */
static uint32_t host_qw[2], host_qr[2];
static void host_qput(int i, int32_t v) { if (host_qw[i] - host_qr[i] < 64u) host_q[i][host_qw[i]++ % 64u] = v; }
static int32_t host_qtake(int i) { return host_qr[i] == host_qw[i] ? -1 : host_q[i][host_qr[i]++ % 64u]; }
static int32_t smk_pad_take(void) { return host_qtake(0); }
static int32_t smk_extkey_take(void) { return host_qtake(1); }
static uint32_t padled_rgb[16];                 /* as lcd.c: g << 16 | r << 8 | b */
static void padled_set(uint32_t pad, uint8_t r, uint8_t g, uint8_t b) { if (pad < 16u) padled_rgb[pad] = (uint32_t)g << 16 | (uint32_t)r << 8 | b; }
static void padled_flush(void) {}
static uint32_t host_edges, host_rel;           /* button presses and releases since the main loop last asked */
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    *released = host_rel;
    host_rel = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }
static int32_t host_enc[HOST_NENC];
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static uint64_t host_leds, host_glow;           /* bit id: LED id lit (the panel draws them) */
static void fm1_irq_off(void) {}                 /* (the audio runs only between the main loop's passes: ob_big) */
static void fm1_irq_on(void) {}
static void fm1_led_key(uint32_t id, int on) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); }
static void fm1_led_key_glow(uint32_t id, int on) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); }
static int16_t ob_fader_want[4] = {-1, -1, -1, -1};
static uint8_t ob_fader_step[4];

/* ---------------------------------------------------------------- the screen: 240 x 240 RGB565, as the ST7789 gets it */
static uint16_t fb[240 * 240];
static volatile uint32_t ob_fb_gen;              /* changes with the picture */
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
    ob_fb_gen++;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
    ob_fb_gen++;
}
#ifndef CV_MAX
#define CV_MAX (240u * 64u)
#endif
#include "gfx.c"

/* ---------------------------------------------------------------- storage: files, store.h's sizes */
static uint8_t store_sliced;
#include "store.h"
static char ob_dir[1024];                       /* the app's folder (obe_start) */
static uint8_t host_set[SECTOR_MAX + 4], host_blob[NBLOB][SECTOR_MAX + 4], host_slot[NSLOT][SLOT_MAX + 4];
static uint8_t host_blobs[NBLOB][NBLOB * 0x1000u + 4];
static uint8_t *const OB_AREA[1u + 3u * NBLOB] = {
    host_set,
    host_blob[0], host_blob[1], host_blob[2], host_blob[3], host_blob[4], host_blob[5], host_blob[6], host_blob[7],
    host_slot[0], host_slot[1], host_slot[2], host_slot[3], host_slot[4], host_slot[5], host_slot[6], host_slot[7],
    host_blobs[0], host_blobs[1], host_blobs[2], host_blobs[3], host_blobs[4], host_blobs[5], host_blobs[6], host_blobs[7]};
_Static_assert(NBLOB == 8u && NSLOT == 8u, "apple: the area table assumes 8 blobs and 8 slots");
static uint32_t ob_area_size(uint32_t a)
{
    return a == 0u ? sizeof host_set : a <= NBLOB ? sizeof host_blob[0] : a <= 2u * NBLOB ? sizeof host_slot[0] : sizeof host_blobs[0];
}
static void ob_area_name(uint32_t a, char *p, size_t n)
{
    if (a == 0u) snprintf(p, n, "%s/settings.bin", ob_dir);
    else if (a <= NBLOB) snprintf(p, n, "%s/blob%u.bin", ob_dir, a - 1u);
    else if (a <= 2u * NBLOB) snprintf(p, n, "%s/slot%u.bin", ob_dir, a - 1u - NBLOB);
    else snprintf(p, n, "%s/blobs%u.bin", ob_dir, a - 1u - 2u * NBLOB);
}
static volatile uint32_t ob_dirty;               /* bit a: area a waits to be written */
static void ob_store_load(void)
{
    uint32_t a;
    char p[1200];
    for (a = 0; a < 1u + 3u * NBLOB; a++) {
        FILE *f;
        ob_area_name(a, p, sizeof p);
        if ((f = fopen(p, "rb"))) {
            size_t n = fread(OB_AREA[a], 1, ob_area_size(a), f);
            if (n != ob_area_size(a)) memset(OB_AREA[a], 0, ob_area_size(a));
            fclose(f);
        }
    }
}
static uint8_t ob_wbuf[NBLOB * 0x1000u + 4];
static void ob_store_flush(void)                /* the app's thread, outside the lock */
{
    uint32_t a;
    char p[1200], t[1210];
    for (a = 0; a < 1u + 3u * NBLOB; a++) {
        FILE *f;
        uint32_t n = ob_area_size(a);
        if (!(ob_dirty >> a & 1u)) continue;
        pthread_mutex_lock(&ob_big);
        memcpy(ob_wbuf, OB_AREA[a], n);
        ob_dirty &= ~(1u << a);
        pthread_mutex_unlock(&ob_big);
        ob_area_name(a, p, sizeof p);
        snprintf(t, sizeof t, "%s.tmp", p);
        if ((f = fopen(t, "wb"))) {
            int ok = fwrite(ob_wbuf, 1, n, f) == n;
            ok &= fflush(f) == 0;
            fclose(f);
            if (ok) rename(t, p);
        }
    }
}
static int host_load(uint8_t *a, uint32_t max, void *p, uint32_t n)   /* a[0] used, a[1..3] the length */
{
    if (!a[0] || n > max || (uint32_t)(a[1] | a[2] << 8 | a[3] << 16) != n) return -1;
    memcpy(p, a + 4, n);
    return 0;
}
static int host_save(uint8_t *a, uint32_t max, const void *p, uint32_t n)
{
    uint32_t k;
    if (n > max) return -1;
    a[0] = 1; a[1] = (uint8_t)n; a[2] = (uint8_t)(n >> 8); a[3] = (uint8_t)(n >> 16);
    memcpy(a + 4, p, n);
    for (k = 0; k < 1u + 3u * NBLOB; k++) if (OB_AREA[k] == a) ob_dirty |= 1u << k;
    return 0;
}
static int settings_load(void *p, uint32_t n) { return host_load(host_set, SECTOR_MAX, p, n); }
static int settings_save(const void *p, uint32_t n) { return host_save(host_set, SECTOR_MAX, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? host_load(host_blob[i], SECTOR_MAX, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? host_save(host_blob[i], SECTOR_MAX, p, n) : -1; }
static int slot_load(uint32_t i, void *p, uint32_t n) { return i < NSLOT ? host_load(host_slot[i], SLOT_MAX, p, n) : -1; }
static int slot_save(uint32_t i, const void *p, uint32_t n) { return i < NSLOT ? host_save(host_slot[i], SLOT_MAX, p, n) : -1; }
static int blobs_load(uint32_t i, uint32_t k, void *p, uint32_t max, uint32_t *n)
{
    uint8_t *a;
    uint32_t len;
    if (!k || i >= NBLOB || k > NBLOB - i || !host_blobs[i][0]) return -1;
    a = host_blobs[i];
    len = (uint32_t)(a[1] | a[2] << 8 | a[3] << 16);
    if (host_load(a, max < k * 0x1000u - 12u ? max : k * 0x1000u - 12u, p, len)) return -1;
    *n = len;
    return 0;
}
static int blobs_save(uint32_t i, uint32_t k, const void *p, uint32_t n) { return k && i < NBLOB && k <= NBLOB - i ? host_save(host_blobs[i], k * 0x1000u - 12u, p, n) : -1; }

/* ---------------------------------------------------------------- MIDI: in from the host, out to it */
static uint8_t mq[256][4];                      /* status, data 1, data 2, source (1 USB) */
static uint32_t mq_w, mq_r;
static void ob_mq_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (mq_w - mq_r >= 256u) return;
    mq[mq_w % 256u][0] = st; mq[mq_w % 256u][1] = d1; mq[mq_w % 256u][2] = d2; mq[mq_w % 256u][3] = 1;
    mq_w++;
}
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 256u][0]; *d1 = mq[mq_r % 256u][1]; *d2 = mq[mq_r % 256u][2];
    mq_r++;
    return 1;
}
static void (*ob_midi_out)(const uint8_t *m, int n, void *ctx);
static void *ob_midi_out_ctx;
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint8_t m[3] = {(uint8_t)st, (uint8_t)d1, (uint8_t)d2};
    if (ob_midi_out) ob_midi_out(m, (st & 0xF0u) == 0xC0u || (st & 0xF0u) == 0xD0u ? 2 : 3, ob_midi_out_ctx);
}
/* the SysEx answers (app.c smp_reply): to the one asking (ob_engine.c), else out with the MIDI */
static uint8_t ob_sx_ans[512];
static volatile uint32_t ob_sx_ans_n;
static int ob_sx_capture;
static void ob_sysex_out(const uint8_t *m, uint32_t n)
{
    if (ob_sx_capture) { if (n > sizeof ob_sx_ans) n = sizeof ob_sx_ans; memcpy(ob_sx_ans, m, n); ob_sx_ans_n = n; return; }
    if (ob_midi_out) ob_midi_out(m, (int)n, ob_midi_out_ctx);
}
#define OB_SYSEX_OUT(m, n) ob_sysex_out((m), (n))

/* ---------------------------------------------------------------- the main loop's duties */
static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static int host_probe(const char *name, const int *a, int n, int *got);
static struct timespec ob_t0;
static uint32_t ob_now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)((t.tv_sec - ob_t0.tv_sec) * 1000 + (t.tv_nsec - ob_t0.tv_nsec) / 1000000);
}
static void platform_poll(void)
{
    uint32_t k;
    struct timespec nap = {0, 1000000};          /* 1 ms: the audio thread renders meanwhile */
    ob_ready = 1;
    pthread_mutex_unlock(&ob_big);
    if (ob_dirty) ob_store_flush();
    nanosleep(&nap, NULL);
    pthread_mutex_lock(&ob_big);
    fm1_ms = ob_now_ms();
    fm1_in.frames++;
    for (k = 0; k < 4u; k++) {                   /* a fader the panel moved: the app sees a change, then the value */
        int32_t w = ob_fader_want[k];
        if (w < 0) continue;
        if (fm1_in.fader[k] == (uint8_t)w && !ob_fader_step[k]) {
            fm1_in.fader[k] = (uint8_t)(w ? w - 1 : 1);
            ob_fader_step[k] = 1;
            continue;
        }
        fm1_in.fader[k] = (uint8_t)w;
        ob_fader_want[k] = -1;
        ob_fader_step[k] = 0;
    }
}
