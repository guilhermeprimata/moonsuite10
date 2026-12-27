#ifndef MS_MIXLOG_H
#define MS_MIXLOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Dedicated persistent NOR Flash ring partition (32 KiB = 8 x 4 KiB sectors)
 * Safely sits inside free FL_DATA [0x0BF000 .. 0x0DF000) without touching any project! */
#define MS_MIXLOG_FL_BASE     0x0D7000u
#define MS_MIXLOG_SECTORS     8u
#define MS_MIXLOG_SECTOR_SZ   4096u
#define MS_MIXLOG_PAGE_MAGIC  0x31474C4Du /* 'MLG1' */
#define MS_MIXLOG_EVT_PER_SEC 508u        /* (4096 - 16) / 8 = 510 -> 508 aligned */

/* Logged event types */
typedef enum {
    MS_LOG_NONE         = 0x00,
    MS_LOG_SLOT_ENTER   = 0x01, /* a=bpm_clamped, b=style, c=0 */
    MS_LOG_MUTE_TOGGLE  = 0x02, /* a=track(0..3), b=mute(0/1), c=vol */
    MS_LOG_VOL_CHANGE   = 0x03, /* a=track(0..3), b=old_vol, c=new_vol */
    MS_LOG_FX_CHANGE    = 0x04, /* a=fx_id, b=old_val, c=new_val */
    MS_LOG_CHOP_KEY     = 0x05, /* a=key_id(0..26), b=pressed(0/1), c=held_cnt */
    MS_LOG_VARIATION    = 0x06, /* a=track(0..3), b=kind(1=pat,2=preset,3=full), c=preset */
    MS_LOG_AUTOMIX      = 0x07, /* a=on(0/1), b=chaos, c=bpm_clamped */
    MS_LOG_PLAY_TOGGLE  = 0x08, /* a=playing(0/1), b=bpm_clamped, c=style */
    MS_LOG_PERF_SNAP    = 0x09, /* a=cpu_cur, b=cpu_peak, c=xruns_clamped */
    MS_LOG_SYS_HEALTH   = 0x0A, /* a=sram_kb_lo, b=midi_drops_clamped, c=master_pk_pct */
    MS_LOG_BPM_SWING    = 0x0B  /* a=bpm_clamped, b=swing, c=chaos */
} ms_log_type_t;

/* Compact 8-byte binary event record (zero heap, fixed layout) */
typedef struct {
    uint16_t bar;       /* Musical bar counter (0..65535) */
    uint8_t  slot_step; /* [7:4]=slot_id (0..9), [3:0]=step_in_bar (0..15) */
    uint8_t  type;      /* ms_log_type_t */
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    uint8_t  flags;     /* bit0=auto_mode, bit1=playing, bits[7:2]=fx_active_mask or extra */
} ms_mixlog_evt_t;

typedef struct {
    uint32_t        magic;
    uint32_t        seq;
    uint16_t        count;
    uint16_t        reserved;
    uint32_t        crc32;
    ms_mixlog_evt_t evts[MS_MIXLOG_EVT_PER_SEC];
} ms_mixlog_page_t;

typedef struct {
    /* Current RAM staging page */
    ms_mixlog_page_t ram_page;
    uint32_t         next_seq;
    uint8_t          write_sector; /* 0..7 circular Flash sector index */
    bool             dirty;
    uint32_t         last_evt_ms;

    /* Snapshot state for automatic change detection (no invasion of engine internals!) */
    uint8_t          last_slot;
    uint8_t          last_playing;
    uint8_t          last_auto;
    uint8_t          last_bpm;
    uint8_t          last_swing;
    uint8_t          last_chaos;
    uint8_t          last_mutes[4];
    uint8_t          last_vols[4];
    uint8_t          last_presets[4];
    uint8_t          last_fx[8];
    uint32_t         last_perf_bar;
    uint32_t         last_health_bar;
    uint32_t         last_xruns;
    bool             snap_valid;

    /* USB MIDI SysEx command parser & non-blocking TX streamer */
    uint8_t          rx_buf[16];
    uint8_t          rx_len;
    bool             rx_in_syx;

    bool             tx_active;
    uint8_t          tx_stage;    /* 0=header, 1=flash_sectors, 2=ram_page, 3=end */
    uint8_t          tx_sec_idx;
    uint16_t         tx_evt_idx;
    uint16_t         tx_total_evts;
    uint16_t         tx_sent_evts;
    uint8_t          tx_pkt_seq;
    ms_mixlog_page_t tx_read_page;
} ms_mixlog_t;

void     ms_mixlog_init(ms_mixlog_t *log);
void     ms_mixlog_push(ms_mixlog_t *log, uint8_t slot, uint16_t bar, uint8_t step,
                        ms_log_type_t type, uint8_t a, uint8_t b, uint8_t c, uint8_t flags);
bool     ms_mixlog_flush(ms_mixlog_t *log);
bool     ms_mixlog_clear(ms_mixlog_t *log);
uint16_t ms_mixlog_total_events(const ms_mixlog_t *log);

/* USB MIDI SysEx host commands:
 *   F0 7D 4D 4C 52 01 F7  -> Start full log dump (MLR)
 *   F0 7D 4D 4C 43 01 F7  -> Clear all Flash+RAM log sectors (MLC)
 *   F0 7D 4D 4C 50 01 F7  -> Live telemetry ping header (MLP)
 * Returns true if byte was consumed by mixlog SysEx handler. */
bool     ms_mixlog_on_midi_byte(ms_mixlog_t *log, uint8_t byte);
void     ms_mixlog_service_tx(ms_mixlog_t *log);

#ifdef __cplusplus
}
#endif

#endif /* MS_MIXLOG_H */
