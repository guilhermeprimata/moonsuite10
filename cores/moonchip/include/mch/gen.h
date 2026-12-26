#ifndef MCH_GEN_H
#define MCH_GEN_H

#include "mch/types.h"

/* Analyze current playing/recorded notes across Bass, Mid, Hi -> infer key, scale & bar chords */
void mch_analyze_harmony(const mch_project_t *proj, mch_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Hip-Hop composition governed by CAOS (0..100) */
void mch_gen_full_beat(mch_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mch_gen_vary_track_pattern(mch_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mch_gen_mutate_track_params(mch_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mch_gen_new_track_preset(mch_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mch_gen_clear_track(mch_project_t *proj, uint8_t track_id);

/* Auto-Mix DJ arranger (called at bar boundaries when GLO Auto Mode is ON; starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=GRV, 1=BLD, 2=DRP, 3=HOK, 4=SWP, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MCH_NUM_TRACKS];
    uint8_t  saved_volumes[MCH_NUM_TRACKS];
    uint8_t  target_volumes[MCH_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mch_autojam_t;

const char *mch_autojam_phase_short(uint8_t phase);

void mch_autojam_init(mch_autojam_t *aj);
void mch_autojam_set_active(mch_autojam_t *aj, mch_project_t *proj, bool on);
void mch_autojam_on_bar(mch_autojam_t *aj, mch_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mch_note_name_pc(uint8_t pc);
const char *mch_scale_short(uint8_t scale);
const char *mch_style_name(uint8_t style);
bool        mch_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mch_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MCH_GEN_H */
