#ifndef MDB_ENGINE_H
#define MDB_ENGINE_H

#include "mdb/types.h"
#include "mdb/spsc.h"
#include "mdb/voices.h"
#include "mdb/fx.h"
#include "mdb/seq.h"
#include "mdb/gen.h"

#define MDB_MAX_BLOCK_FRAMES 256u

typedef enum {
    MDB_CMD_NONE = 0,
    MDB_CMD_PLAY_TOGGLE,
    MDB_CMD_NOTE_ON,
    MDB_CMD_NOTE_OFF,
    MDB_CMD_PANIC,
    MDB_CMD_MIDI_BYTE,
    MDB_CMD_CHOP_KEYS
} mdb_cmd_type_t;

typedef struct {
    mdb_project_t     project;
    mdb_harmony_ctx_t harmony;
    mdb_drums_t       drums;
    mdb_bass_t        bass;
    mdb_mid_t         mid;
    mdb_hi_t          hi;
    mdb_mixer_fx_t    mixer;
    mdb_seq_t         seq;
    mdb_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MDB_NUM_TRACKS][MDB_MAX_BLOCK_FRAMES];
    float buf_r[MDB_NUM_TRACKS][MDB_MAX_BLOCK_FRAMES];
} mdb_engine_t;

void   mdb_project_init_default(mdb_project_t *proj);
void   mdb_engine_init(mdb_engine_t *eng, uint32_t sample_rate);
void   mdb_engine_sync_params(mdb_engine_t *eng);
void   mdb_engine_process(mdb_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mdb_engine_post_play_toggle(mdb_engine_t *eng);
bool   mdb_engine_post_note(mdb_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mdb_engine_post_midi_byte(mdb_engine_t *eng, uint8_t byte);
bool   mdb_engine_post_panic(mdb_engine_t *eng);
bool   mdb_engine_post_chop_keys(mdb_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mdb_engine_pop_midi_tx(mdb_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MDB_ENGINE_H */
