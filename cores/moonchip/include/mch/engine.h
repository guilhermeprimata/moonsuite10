#ifndef MCH_ENGINE_H
#define MCH_ENGINE_H

#include "mch/types.h"
#include "mch/spsc.h"
#include "mch/voices.h"
#include "mch/fx.h"
#include "mch/seq.h"
#include "mch/gen.h"

#define MCH_MAX_BLOCK_FRAMES 256u

typedef enum {
    MCH_CMD_NONE = 0,
    MCH_CMD_PLAY_TOGGLE,
    MCH_CMD_NOTE_ON,
    MCH_CMD_NOTE_OFF,
    MCH_CMD_PANIC,
    MCH_CMD_MIDI_BYTE,
    MCH_CMD_CHOP_KEYS
} mch_cmd_type_t;

typedef struct {
    mch_project_t     project;
    mch_harmony_ctx_t harmony;
    mch_drums_t       drums;
    mch_bass_t        bass;
    mch_mid_t         mid;
    mch_hi_t          hi;
    mch_mixer_fx_t    mixer;
    mch_seq_t         seq;
    mch_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MCH_NUM_TRACKS][MCH_MAX_BLOCK_FRAMES];
    float buf_r[MCH_NUM_TRACKS][MCH_MAX_BLOCK_FRAMES];
} mch_engine_t;

void   mch_project_init_default(mch_project_t *proj);
void   mch_engine_init(mch_engine_t *eng, uint32_t sample_rate);
void   mch_engine_sync_params(mch_engine_t *eng);
void   mch_engine_process(mch_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mch_engine_post_play_toggle(mch_engine_t *eng);
bool   mch_engine_post_note(mch_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mch_engine_post_midi_byte(mch_engine_t *eng, uint8_t byte);
bool   mch_engine_post_panic(mch_engine_t *eng);
bool   mch_engine_post_chop_keys(mch_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mch_engine_pop_midi_tx(mch_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MCH_ENGINE_H */
