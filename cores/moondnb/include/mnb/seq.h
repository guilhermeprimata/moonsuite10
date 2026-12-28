#ifndef MNB_SEQ_H
#define MNB_SEQ_H

#include "mnb/types.h"
#include "mnb/voices.h"
#include "mnb/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MNB_NUM_TRACKS];
    uint8_t  gate_rem[MNB_NUM_TRACKS];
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

    mnb_autojam_t autojam;
    float         sr;
} mnb_seq_t;

void mnb_seq_init(mnb_seq_t *seq, float sr);
void mnb_seq_sync_tempo(mnb_seq_t *seq, const mnb_project_t *proj);
void mnb_seq_start(mnb_seq_t *seq, const mnb_project_t *proj);
void mnb_seq_stop(mnb_seq_t *seq, mnb_bass_t *bass, mnb_mid_t *mid, mnb_hi_t *hi);

/* Advance sequencer by 1 sample (returns true if a step fired on any track) */
void mnb_seq_advance_pending(mnb_seq_t *seq,
                               const mnb_project_t *proj,
                               mnb_drums_t *drums,
                               uint32_t samples);

void mnb_seq_tick_sample(mnb_seq_t *seq,
                         mnb_project_t *proj,
                         mnb_drums_t *drums,
                         mnb_bass_t *bass,
                         mnb_mid_t *mid,
                         mnb_hi_t *hi,
                         uint32_t *rng);

#endif /* MNB_SEQ_H */
