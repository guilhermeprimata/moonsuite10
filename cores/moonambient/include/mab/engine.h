#ifndef MAB_ENGINE_H
#define MAB_ENGINE_H

#include "mab/types.h"
#include "mab/spsc.h"
#include "mab/voices.h"
#include "mab/fx.h"
#include "mab/seq.h"
#include "mab/gen.h"

#define MAB_MAX_BLOCK_FRAMES 256u

typedef enum {
    MAB_CMD_NONE = 0,
    MAB_CMD_PLAY_TOGGLE,
    MAB_CMD_NOTE_ON,
    MAB_CMD_NOTE_OFF,
    MAB_CMD_PANIC,
    MAB_CMD_MIDI_BYTE,
    MAB_CMD_CHOP_KEYS
} mab_cmd_type_t;

typedef struct {
    mab_project_t     project;
    mab_harmony_ctx_t harmony;
    mab_drums_t       drums;
    mab_bass_t        bass;
    mab_mid_t         mid;
    mab_hi_t          hi;
    mab_mixer_fx_t    mixer;
    mab_seq_t         seq;
    mab_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MAB_NUM_TRACKS][MAB_MAX_BLOCK_FRAMES];
    float buf_r[MAB_NUM_TRACKS][MAB_MAX_BLOCK_FRAMES];
} mab_engine_t;

void   mab_project_init_default(mab_project_t *proj);
void   mab_engine_init(mab_engine_t *eng, uint32_t sample_rate);
void   mab_engine_sync_params(mab_engine_t *eng);
void   mab_engine_process(mab_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mab_engine_post_play_toggle(mab_engine_t *eng);
bool   mab_engine_post_note(mab_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mab_engine_post_midi_byte(mab_engine_t *eng, uint8_t byte);
bool   mab_engine_post_panic(mab_engine_t *eng);
bool   mab_engine_post_chop_keys(mab_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mab_engine_pop_midi_tx(mab_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MAB_ENGINE_H */
