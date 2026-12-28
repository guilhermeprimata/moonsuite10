#ifndef MDB_SEQ_H
#define MDB_SEQ_H

#include "mdb/types.h"
#include "mdb/voices.h"
#include "mdb/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MDB_NUM_TRACKS];
    uint8_t  gate_rem[MDB_NUM_TRACKS];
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

    mdb_autojam_t autojam;
    float           sr;
} mdb_seq_t;

void mdb_seq_init(mdb_seq_t *seq, float sr);
void mdb_seq_sync_tempo(mdb_seq_t *seq, const mdb_project_t *proj);
void mdb_seq_start(mdb_seq_t *seq, const mdb_project_t *proj);
void mdb_seq_stop(mdb_seq_t *seq, mdb_bass_t *bass, mdb_mid_t *mid, mdb_hi_t *hi);

void mdb_seq_advance_pending(mdb_seq_t *seq,
                               const mdb_project_t *proj,
                               mdb_drums_t *drums,
                               uint32_t samples);

void mdb_seq_tick_sample(mdb_seq_t *seq,
                         mdb_project_t *proj,
                         mdb_drums_t *drums,
                         mdb_bass_t *bass,
                         mdb_mid_t *mid,
                         mdb_hi_t *hi,
                         uint32_t *rng);

#endif /* MDB_SEQ_H */
