#ifndef MS_APP_H
#define MS_APP_H

#include "mtn/engine.h"
#include "mtn/ui.h"
#include "mtn/storage.h"
#include "mhs/engine.h"
#include "mhs/ui.h"
#include "mhs/storage.h"
#include "mnb/engine.h"
#include "mnb/ui.h"
#include "mnb/storage.h"
#include "mab/engine.h"
#include "mab/ui.h"
#include "mab/storage.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"
#include "mhp/engine.h"
#include "mhp/ui.h"
#include "mhp/storage.h"
#include "mtr/engine.h"
#include "mtr/ui.h"
#include "mtr/storage.h"
#include "mdb/engine.h"
#include "mdb/ui.h"
#include "mdb/storage.h"
#include "mwv/engine.h"
#include "mwv/ui.h"
#include "mwv/storage.h"
#include "mch/engine.h"
#include "mch/ui.h"
#include "mch/storage.h"
#include "ms/ms_mixlog.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MS_PRODUCT_ID "FM-1_744"

/* Isolated FL_DATA Partition Table (0x097000 .. 0x0E0000 = 292 KiB) */
#define MS_FL_TECHNO_BASE  0x097000u
#define MS_FL_TECHNO_SLOT  (8u * 1024u)
#define MS_FL_HOUSE_BASE  0x09B000u
#define MS_FL_HOUSE_SLOT  (8u * 1024u)
#define MS_FL_DNB_BASE  0x09F000u
#define MS_FL_DNB_SLOT  (8u * 1024u)
#define MS_FL_AMBIENT_BASE  0x0A3000u
#define MS_FL_AMBIENT_SLOT  (8u * 1024u)
#define MS_FL_ACID_BASE  0x0A7000u
#define MS_FL_ACID_SLOT  (8u * 1024u)
#define MS_FL_HOP_BASE  0x0AB000u
#define MS_FL_HOP_SLOT  (8u * 1024u)
#define MS_FL_TRAP_BASE  0x0AF000u
#define MS_FL_TRAP_SLOT  (8u * 1024u)
#define MS_FL_DUB_BASE  0x0B3000u
#define MS_FL_DUB_SLOT  (8u * 1024u)
#define MS_FL_WAVE_BASE  0x0B7000u
#define MS_FL_WAVE_SLOT  (8u * 1024u)
#define MS_FL_CHIP_BASE  0x0BB000u
#define MS_FL_CHIP_SLOT  (8u * 1024u)
#define MS_FL_META_BASE 0x0DF000u
#define MS_FL_META_SIZE (4u * 1024u)

#define MS_META_MAGIC   0x3031534Du   /* 'MS10' */
#define MS_META_VERSION 1u

typedef enum {
    MS_SLOT_TECHNO = 0,
    MS_SLOT_HOUSE = 1,
    MS_SLOT_DNB = 2,
    MS_SLOT_AMBIENT = 3,
    MS_SLOT_ACID = 4,
    MS_SLOT_HOP = 5,
    MS_SLOT_TRAP = 6,
    MS_SLOT_DUB = 7,
    MS_SLOT_WAVE = 8,
    MS_SLOT_CHIP = 9,
    MS_SLOT_COUNT = 10
} ms_slot_id_t;

typedef enum {
    MS_MODE_LAUNCHER = 0,
    MS_MODE_APP      = 1
} ms_mode_t;

typedef union {
    mtn_engine_t techno;
    mhs_engine_t house;
    mnb_engine_t dnb;
    mab_engine_t ambient;
    mna_engine_t acid;
    mhp_engine_t hop;
    mtr_engine_t trap;
    mdb_engine_t dub;
    mwv_engine_t wave;
    mch_engine_t chip;
} ms_engine_union_t;

typedef union {
    mtn_ui_t techno;
    mhs_ui_t house;
    mnb_ui_t dnb;
    mab_ui_t ambient;
    mna_ui_t acid;
    mhp_ui_t hop;
    mtr_ui_t trap;
    mdb_ui_t dub;
    mwv_ui_t wave;
    mch_ui_t chip;
} ms_ui_union_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t  last_instrument;
    uint8_t  boot_to_launcher;
    uint32_t seq_gen;
    uint32_t crc32;
} ms_meta_t;

typedef struct {
    bool     active;
    uint8_t  selected;
    uint32_t anim_ms;
    uint16_t anim_frame;
    bool     needs_redraw;
    bool     dirty;
    uint16_t *fb;
} ms_launcher_t;

typedef struct {
    ms_engine_union_t eng;
    ms_ui_union_t     ui;
    ms_launcher_t     launcher;

    ms_mode_t         mode;
    ms_slot_id_t      active_slot;
    uint32_t          sample_rate;

    uint32_t          saved_gen;
    uint32_t          last_edit_us;

    bool              btn_home_down;
    bool              btn_glo_down;
    uint32_t          combo_hold_ms;
    bool              combo_fired;

    ms_meta_t         meta;
    bool              meta_valid;
    ms_mixlog_t       mixlog;
    uint32_t          held_keys_mask;
    uint16_t         *fb;
} ms_app_t;

void ms_app_init(ms_app_t *app, uint16_t *fb, uint32_t sample_rate);
void ms_app_audio_process(ms_app_t *app, float *out_lr, uint32_t frames);
void ms_app_service(ms_app_t *app, uint32_t dt_ms, uint32_t now_us);
void ms_app_on_button(ms_app_t *app, uint16_t btn_id, bool pressed);
void ms_app_on_key(ms_app_t *app, uint16_t key_id, bool pressed);
void ms_app_on_encoder(ms_app_t *app, uint16_t enc_id, int16_t delta);
void ms_app_on_midi_byte(ms_app_t *app, uint8_t byte);
void ms_app_on_midi_panic(ms_app_t *app);
size_t ms_app_pop_midi_tx(ms_app_t *app, uint8_t *buf, size_t cap);
void ms_app_update_leds(const ms_app_t *app);
bool ms_app_render(ms_app_t *app, uint16_t *dx0, uint16_t *dy0, uint16_t *dw, uint16_t *dh);
bool ms_app_is_screensaver(const ms_app_t *app);

void ms_app_enter_launcher(ms_app_t *app);
void ms_app_launch_slot(ms_app_t *app, ms_slot_id_t slot);
bool ms_app_save_active(ms_app_t *app);
bool ms_app_meta_load(ms_meta_t *out_meta);
bool ms_app_meta_save(const ms_meta_t *meta);

void ms_launcher_init(ms_launcher_t *l, uint16_t *fb, uint8_t initial_sel);
void ms_launcher_service(ms_launcher_t *l, uint32_t dt_ms);
void ms_launcher_render(ms_launcher_t *l, const ms_meta_t *meta);

#ifdef __cplusplus
}
#endif

#endif /* MS_APP_H */
