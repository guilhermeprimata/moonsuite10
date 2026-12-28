#ifndef MHS_SEQ_H
#define MHS_SEQ_H

#include "mhs/types.h"
#include "mhs/voices.h"
#include "mhs/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MHS_NUM_TRACKS];
    uint8_t  gate_rem[MHS_NUM_TRACKS];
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

    mhs_autojam_t autojam;
    float         sr;
} mhs_seq_t;

void mhs_seq_init(mhs_seq_t *seq, float sr);
void mhs_seq_sync_tempo(mhs_seq_t *seq, const mhs_project_t *proj);
void mhs_seq_start(mhs_seq_t *seq, const mhs_project_t *proj);
void mhs_seq_stop(mhs_seq_t *seq, mhs_bass_t *bass, mhs_mid_t *mid, mhs_hi_t *hi);

/* Advance sequencer by 1 sample (returns true if a step fired on any track) */
void mhs_seq_advance_pending(mhs_seq_t *seq,
                               const mhs_project_t *proj,
                               mhs_drums_t *drums,
                               uint32_t samples);

void mhs_seq_tick_sample(mhs_seq_t *seq,
                         mhs_project_t *proj,
                         mhs_drums_t *drums,
                         mhs_bass_t *bass,
                         mhs_mid_t *mid,
                         mhs_hi_t *hi,
                         uint32_t *rng);

#endif /* MHS_SEQ_H */
