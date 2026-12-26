#ifndef MCH_VOICES_H
#define MCH_VOICES_H

#include "mch/dsp.h"
#include "mch/types.h"

/* ---------------- Track 1: Parametric 6-Piece Hip-Hop Drum Kit ---------------- */
typedef struct {
    /* Kick (bridged-T / acoustic punch hybrid) */
    uint8_t kick_active;
    float   kick_phase;
    float   kick_amp;
    float   kick_amp_mul;
    float   kick_pitch_env;
    float   kick_pitch_mul;
    float   kick_click_env;
    float   kick_base_hz;
    float   kick_vel;

    /* Snare (dual-mode body + Sallen-Key HPF noise + brush option) */
    uint8_t snare_active;
    float   snare_p1, snare_p2;
    float   snare_body_env, snare_body_mul;
    float   snare_noise_env, snare_noise_mul;
    float   snare_vel;
    mch_svf_t snare_filt;

    /* Clap (4-burst 1kHz BPF comparator + room tail) */
    uint8_t clap_active;
    uint32_t clap_age;
    float   clap_tail_env, clap_tail_mul;
    float   clap_vel;
    mch_svf_t clap_filt;

    /* Closed & Open Hi-Hats (6 inharmonic Schmitt-trigger oscs + choke) */
    uint8_t ch_active;
    uint8_t oh_active;
    float   hat_ph[6];
    float   ch_env, ch_mul, ch_vel;
    float   oh_env, oh_mul, oh_vel;
    float   oh_choke_mul;
    mch_svf_t hat_bp;
    mch_onepole_t hat_hp;

    /* Rimshot / Cowbell / Shaker Perc */
    uint8_t rim_active;
    float   rim_p1, rim_p2;
    float   rim_env, rim_mul, rim_vel;
    mch_svf_t rim_filt;

    /* Shared kit DSP state (12-bit SP-style decimator + grit + noise) */
    uint32_t rng;
    float    hold_l;
    uint8_t  hold_cnt;
    mch_onepole_t grit_lp;
    float    kick_env_out; /* Exposed for Kick -> Bass soft sidechain! */
    float    sr;
} mch_drums_t;

void mch_drums_init(mch_drums_t *d, float sr);
void mch_drums_trigger(mch_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mch_track_cfg_t *cfg);
void mch_drums_process(mch_drums_t *d, const mch_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 2: Mono/Legato Hip-Hop Bass (20..250 Hz) ---------------- */
typedef struct {
    uint8_t       active;
    uint8_t       gate;
    uint8_t       cur_note;
    float         cur_hz;
    float         target_hz;
    float         glide_coeff;
    float         ph1, ph2, ph_sub, lfo_ph;
    float         pitch_env;
    float         pitch_mul;
    float         fm_ph, fm_env, fm_mul, fb_prev; /* DX7 Solid/Lately Bass FM op */
    float         vel;
    mch_adsr_t    amp_env;
    mch_adsr_t    flt_env;
    mch_svf_t     flt;
    mch_onepole_t sub_dc;
    mch_onepole_t sat_hp; /* Post-distortion 100 Hz HPF for small-speaker translation! */
    float         sr;
} mch_bass_t;

void mch_bass_init(mch_bass_t *b, float sr);
void mch_bass_note_on(mch_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mch_track_cfg_t *cfg);
void mch_bass_note_off(mch_bass_t *b);
void mch_bass_process(mch_bass_t *b, const mch_track_cfg_t *cfg, float *out_mono, uint32_t frames);

/* ---------------- Track 3: 3-Voice Harmonic Mid Synth (250..2500 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      hz;
    float      vel;
    float      ph1, ph2, ph3, mod_ph;
    float      tine_env;
    float      fb_prev; /* DX7 operator self-feedback */
    mch_adsr_t amp_env;
    mch_adsr_t flt_env;
    mch_svf_t  flt;
} mch_mid_voice_t;

typedef struct {
    mch_mid_voice_t v[MCH_MID_POLY];
    uint32_t        age_ctr;
    float           lfo_ph;
    mch_onepole_t   hpf_l, hpf_r; /* Auto HPF >= 140 Hz (LIL spectral clean) */
    float           sr;
} mch_mid_t;

void mch_mid_init(mch_mid_t *m, float sr);
void mch_mid_note_on(mch_mid_t *m, uint8_t root_note, uint8_t vel, mch_chord_voicing_t voicing, const mch_track_cfg_t *cfg);
void mch_mid_all_notes_off(mch_mid_t *m);
void mch_mid_process(mch_mid_t *m, const mch_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 4: 2-Voice High Lead / Pad / Bell (2..14 kHz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      vel;
    float      ph1, ph2, mod_ph;
    float      hi_fb_prev, hi_tine_env, op3_ph; /* DX7 2-pair FM & self-feedback */
    mch_adsr_t amp_env;
    mch_adsr_t flt_env;
    mch_svf_t  flt;
} mch_hi_voice_t;

typedef struct {
    mch_hi_voice_t v[MCH_HI_POLY];
    uint32_t       age_ctr;
    uint32_t       rng;
    float          vib_ph;
    mch_onepole_t  hpf_l, hpf_r; /* Auto HPF >= 260 Hz (keeps Bass/Mid clean) */
    float          sr;
} mch_hi_t;

void mch_hi_init(mch_hi_t *h, float sr);
void mch_hi_note_on(mch_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mch_track_cfg_t *cfg);
void mch_hi_all_notes_off(mch_hi_t *h);
void mch_hi_process(mch_hi_t *h, const mch_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* Preset name helpers (100% original trademark-free labels) */
const char *mch_track_name(uint8_t track_id);
const char *mch_track_short(uint8_t track_id);
const char *mch_preset_name(uint8_t track_id, uint8_t preset_idx);
const char *mch_param_label(uint8_t track_id, uint8_t param_idx);
void        mch_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4]);

#endif /* MCH_VOICES_H */
