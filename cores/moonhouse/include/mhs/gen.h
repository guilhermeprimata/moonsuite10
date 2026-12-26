#ifndef MHS_GEN_H
#define MHS_GEN_H

#include "mhs/types.h"

/* Analyze current playing/recorded notes across Bass, Mid, Hi -> infer key, scale & bar chords */
void mhs_analyze_harmony(const mhs_project_t *proj, mhs_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Hip-Hop composition governed by CAOS (0..100) */
void mhs_gen_full_beat(mhs_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mhs_gen_vary_track_pattern(mhs_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mhs_gen_mutate_track_params(mhs_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mhs_gen_new_track_preset(mhs_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mhs_gen_clear_track(mhs_project_t *proj, uint8_t track_id);

/* Auto-Mix DJ arranger (called at bar boundaries when GLO Auto Mode is ON; starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=GRV, 1=BLD, 2=DRP, 3=HOK, 4=SWP, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MHS_NUM_TRACKS];
    uint8_t  saved_volumes[MHS_NUM_TRACKS];
    uint8_t  target_volumes[MHS_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mhs_autojam_t;

const char *mhs_autojam_phase_short(uint8_t phase);

void mhs_autojam_init(mhs_autojam_t *aj);
void mhs_autojam_set_active(mhs_autojam_t *aj, mhs_project_t *proj, bool on);
void mhs_autojam_on_bar(mhs_autojam_t *aj, mhs_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mhs_note_name_pc(uint8_t pc);
const char *mhs_scale_short(uint8_t scale);
const char *mhs_style_name(uint8_t style);
bool        mhs_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mhs_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MHS_GEN_H */
