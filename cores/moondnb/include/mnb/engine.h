#ifndef MNB_ENGINE_H
#define MNB_ENGINE_H

#include "mnb/types.h"
#include "mnb/spsc.h"
#include "mnb/voices.h"
#include "mnb/fx.h"
#include "mnb/seq.h"
#include "mnb/gen.h"

#define MNB_MAX_BLOCK_FRAMES 256u

typedef enum {
    MNB_CMD_NONE = 0,
    MNB_CMD_PLAY_TOGGLE,
    MNB_CMD_NOTE_ON,
    MNB_CMD_NOTE_OFF,
    MNB_CMD_PANIC,
    MNB_CMD_MIDI_BYTE,
    MNB_CMD_CHOP_KEYS
} mnb_cmd_type_t;

typedef struct {
    mnb_project_t     project;
    mnb_harmony_ctx_t harmony;
    mnb_drums_t       drums;
    mnb_bass_t        bass;
    mnb_mid_t         mid;
    mnb_hi_t          hi;
    mnb_mixer_fx_t    mixer;
    mnb_seq_t         seq;
    mnb_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MNB_NUM_TRACKS][MNB_MAX_BLOCK_FRAMES];
    float buf_r[MNB_NUM_TRACKS][MNB_MAX_BLOCK_FRAMES];
} mnb_engine_t;

void   mnb_project_init_default(mnb_project_t *proj);
void   mnb_engine_init(mnb_engine_t *eng, uint32_t sample_rate);
void   mnb_engine_sync_params(mnb_engine_t *eng);
void   mnb_engine_process(mnb_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mnb_engine_post_play_toggle(mnb_engine_t *eng);
bool   mnb_engine_post_note(mnb_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mnb_engine_post_midi_byte(mnb_engine_t *eng, uint8_t byte);
bool   mnb_engine_post_panic(mnb_engine_t *eng);
bool   mnb_engine_post_chop_keys(mnb_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mnb_engine_pop_midi_tx(mnb_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MNB_ENGINE_H */
