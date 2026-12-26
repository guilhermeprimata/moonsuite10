#ifndef MHS_ENGINE_H
#define MHS_ENGINE_H

#include "mhs/types.h"
#include "mhs/spsc.h"
#include "mhs/voices.h"
#include "mhs/fx.h"
#include "mhs/seq.h"
#include "mhs/gen.h"

#define MHS_MAX_BLOCK_FRAMES 256u

typedef enum {
    MHS_CMD_NONE = 0,
    MHS_CMD_PLAY_TOGGLE,
    MHS_CMD_NOTE_ON,
    MHS_CMD_NOTE_OFF,
    MHS_CMD_PANIC,
    MHS_CMD_MIDI_BYTE,
    MHS_CMD_CHOP_KEYS
} mhs_cmd_type_t;

typedef struct {
    mhs_project_t     project;
    mhs_harmony_ctx_t harmony;
    mhs_drums_t       drums;
    mhs_bass_t        bass;
    mhs_mid_t         mid;
    mhs_hi_t          hi;
    mhs_mixer_fx_t    mixer;
    mhs_seq_t         seq;
    mhs_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MHS_NUM_TRACKS][MHS_MAX_BLOCK_FRAMES];
    float buf_r[MHS_NUM_TRACKS][MHS_MAX_BLOCK_FRAMES];
} mhs_engine_t;

void   mhs_project_init_default(mhs_project_t *proj);
void   mhs_engine_init(mhs_engine_t *eng, uint32_t sample_rate);
void   mhs_engine_sync_params(mhs_engine_t *eng);
void   mhs_engine_process(mhs_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mhs_engine_post_play_toggle(mhs_engine_t *eng);
bool   mhs_engine_post_note(mhs_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mhs_engine_post_midi_byte(mhs_engine_t *eng, uint8_t byte);
bool   mhs_engine_post_panic(mhs_engine_t *eng);
bool   mhs_engine_post_chop_keys(mhs_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mhs_engine_pop_midi_tx(mhs_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MHS_ENGINE_H */
