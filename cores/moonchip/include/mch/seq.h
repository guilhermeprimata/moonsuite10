#ifndef MCH_SEQ_H
#define MCH_SEQ_H

#include "mch/types.h"
#include "mch/voices.h"
#include "mch/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MCH_NUM_TRACKS];
    uint8_t  gate_rem[MCH_NUM_TRACKS];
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

    mch_autojam_t autojam;
    float           sr;
} mch_seq_t;

void mch_seq_init(mch_seq_t *seq, float sr);
void mch_seq_sync_tempo(mch_seq_t *seq, const mch_project_t *proj);
void mch_seq_start(mch_seq_t *seq, const mch_project_t *proj);
void mch_seq_stop(mch_seq_t *seq, mch_bass_t *bass, mch_mid_t *mid, mch_hi_t *hi);

void mch_seq_advance_pending(mch_seq_t *seq,
                               const mch_project_t *proj,
                               mch_drums_t *drums,
                               uint32_t samples);

void mch_seq_tick_sample(mch_seq_t *seq,
                         mch_project_t *proj,
                         mch_drums_t *drums,
                         mch_bass_t *bass,
                         mch_mid_t *mid,
                         mch_hi_t *hi,
                         uint32_t *rng);

#endif /* MCH_SEQ_H */
