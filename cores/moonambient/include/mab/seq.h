#ifndef MAB_SEQ_H
#define MAB_SEQ_H

#include "mab/types.h"
#include "mab/voices.h"
#include "mab/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MAB_NUM_TRACKS];
    uint8_t  gate_rem[MAB_NUM_TRACKS];
    uint32_t total_steps;

    /* MIDI Clock 24 PPQN sync */
    uint32_t midi_clk_accum;
    uint8_t  midi_tx_buf[32];
    uint8_t  midi_tx_r, midi_tx_w;

    /* Sample-accurate microtiming & sub-step ratchet roll queue */
    uint32_t pend_drum_rem;
    uint32_t pend_roll_gap;
    uint8_t  pend_drum_mask;
    uint8_t  pend_drum_vel;
    uint8_t  pend_drum_acc;
    uint8_t  pend_roll_cnt;

    mab_autojam_t autojam;
    float           sr;
} mab_seq_t;

void mab_seq_init(mab_seq_t *seq, float sr);
void mab_seq_sync_tempo(mab_seq_t *seq, const mab_project_t *proj);
void mab_seq_start(mab_seq_t *seq, const mab_project_t *proj);
void mab_seq_stop(mab_seq_t *seq, mab_bass_t *bass, mab_mid_t *mid, mab_hi_t *hi);

void mab_seq_advance_pending(mab_seq_t *seq,
                               const mab_project_t *proj,
                               mab_drums_t *drums,
                               uint32_t samples);

void mab_seq_tick_sample(mab_seq_t *seq,
                         mab_project_t *proj,
                         mab_drums_t *drums,
                         mab_bass_t *bass,
                         mab_mid_t *mid,
                         mab_hi_t *hi,
                         uint32_t *rng);

#endif /* MAB_SEQ_H */
