/* SPDX-License-Identifier: GPL-3.0-only */
/* OURS-BLANC 37 as a library: the SMK-37 Pro firmware's app (firmware/src/app.c), unchanged, for the iOS / Mac apps
 * and plug-ins (apple/app). One engine per process: the firmware keeps its state in globals.
 *
 * Threads: obe_render from the audio thread; everything else from any other thread (each call takes the engine's
 * lock for a moment). The engine runs its own thread for the firmware's main loop (the screen, the knobs, saving). */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define OBE_RATE 44100                          /* the engine's own sample rate (the host resamples) */
#define OBE_PRESET_MAX 256                      /* the bytes of one preset (.obpreset) at most */

enum {                                          /* the SMK-37's buttons (firmware/src/platform.c) */
    OBE_KNOB_BANK = 0, OBE_FADER_BANK = 1, OBE_LEFT = 2, OBE_RIGHT = 3, OBE_OCT_DOWN = 4, OBE_OCT_UP = 5,
    OBE_ARP = 6, OBE_LFO = 7, OBE_SEL = 8, OBE_ENV = 9, OBE_GLOBE = 10, OBE_SAVE = 11, OBE_PATCH = 12, OBE_PARA = 13,
    OBE_FX = 14, OBE_SEQ = 15, OBE_PLAY = 16, OBE_REC = 17
};

int  obe_start(const char *data_dir, int splash); /* 0: running (also when already running); data_dir: settings, samples */
int  obe_ready(void);
void obe_save(void);                            /* everything to data_dir now (the app goes to the background, quits) */

void obe_render(float *left, float *right, int frames);   /* the audio thread: frames at OBE_RATE */

void obe_midi(const uint8_t *m, int n);         /* from a DAW or a controller: notes, CC, pitch bend; SysEx (F0..F7) */
void obe_set_midi_out(void (*cb)(const uint8_t *m, int n, void *ctx), void *ctx);   /* the app's notes, SysEx answers */

/* the panel */
void obe_key(int key, int velocity);            /* the 37 keys: 0 = C3 (at OCT 0) .. 36 = C6; velocity 0: let go */
void obe_button(int id, int down);              /* OBE_* */
void obe_turn(int knob, int detents);           /* K1..K8 = 0..7, + clockwise */
void obe_fader(int fader, int value);           /* F1..F4 = 0..3, 0..127 */
void obe_pad(int preset_pad, int velocity);     /* P1..P16 = 0..15 (as the presets are numbered), 0: let go */
void obe_wheel(int wheel, float value);         /* 0 pitch -1..1, 1 modulation 0..1 */

/* what the panel shows */
uint32_t obe_screen(uint32_t *argb);            /* 240 x 240, 0xAARRGGBB; returns a number that changes with it */
void obe_lights(uint32_t *buttons, uint32_t pad_rgb[16]);   /* button LEDs (bit = OBE_*), pads P1..P16 as 0xRRGGBB */
void obe_knob(int knob, char name[16], char value[16], int *v, int *max);   /* K1..K8, F1..F4 (8..11) on the page in use */
const char *obe_page(void);
int  obe_octave(void);

/* the modeling screen (ENGINE = MODEL): the model's 14 values by their stored index (ob_model.h MP_*: 0 instrument
 * 0..14, 1 tone, 2 decay, 3 position, 4 excitation, 5 body, 6 noise, 7 detune, 8 stretch, 9 vib rate, 10 vib depth,
 * 11 tremolo, 12 velocity sense, 13 level), named as the keyboard names them for the instrument in use */
int  obe_engine(void);                           /* 0 analog, 1 model, 2 FM, 3 sample */
int  obe_model_view(void);                       /* 1: the knobs are on the model's pages now (BANK A / B) */
int  obe_model_type(void);                       /* 0 pluck 1 piano 2 e.piano 3 modal 4 clarinet 5 flute 6 brass 7 bow */
int  obe_model_get(int i);
void obe_model_set(int i, int v);                /* 0 (instrument): its knobs as it ships */
void obe_model_label(int i, char name[16], char value[16]);
const char *obe_model_instrument(int n);         /* 0..14 */

/* 1.7: the GLOBE screen: 0 the metronome, 1..10 a sequencer (ob_seq.h). obe_touch: a touch on the screen (0..239),
 * the sequencer's field; obe_breath: the microphone's level (0..127) for BREATH & HEART */
int  obe_gapp(void);
int  obe_globe_shown(void);
const char *obe_gapp_name(int a);
int  obe_gapp_running(void);
void obe_set_gapp(int a);                        /* (and shows the GLOBE screen) */
void obe_show_globe(int on);
void obe_gapp_play(int on);
/* 1.8: the drone (apart from the keys, the loop, the sequencers): on / off; its page (the knobs and faders its) */
int  obe_drone_on(void);
void obe_drone_set(int on);
int  obe_drone_shown(void);
void obe_show_drone(int on);
/* 2.1: in VOICE the pads pick the syllable: their letter (P1..P16 as i 0..15), or NULL */
const char *obe_pad_label(int i);
void obe_touch(int x, int y);
void obe_breath(int level);

/* presets: the same bytes as a .obpreset file and the keyboard's SysEx (firmware/src/ob_preset.h) */
int  obe_preset_current(void);                  /* the pad the sound came from (0..15); -1: changed since */
int  obe_preset_get(int slot, const char *name, uint8_t *bytes, int max);   /* slot 0..15, -1 the sound being played */
int  obe_preset_put(int slot, const uint8_t *bytes, int n, char name[25]);  /* 0, or < 0: not a preset */
void obe_preset_store(int slot);                /* the sound being played -> slot (as BT + a pad) */
void obe_preset_recall(int slot);               /* slot -> the sound being played (as a pad) */
const char *obe_preset_name(int slot);          /* the keyboard's name for it (its instrument) */

/* the sampler: a sound into the bank (as tools/sampler.html sends it); info: "C4 +2c, 4 slices" or the error */
int  obe_sample_add(const float *mono, int frames, int rate, const char *name, char *info, int info_len);
int  obe_sample_count(void);
int  obe_sample_name(int i, char name[12]);
int  obe_sample_delete_last(void);

/* a plug-in's state: the 16 presets and the sound being played */
int  obe_state_get(uint8_t *bytes, int max);
int  obe_state_put(const uint8_t *bytes, int n);

int  obe_probe(const char *name, int a0, int *got);   /* app.c's test probes (tests) */

#ifdef __cplusplus
}
#endif
