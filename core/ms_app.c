#include "ms/ms_app.h"
#include "ms_hal.h"
#include <string.h>

typedef struct {
    uint16_t bar;
    uint8_t  step;
    uint8_t  playing;
    uint8_t  auto_mode;
    uint8_t  bpm;
    uint8_t  swing;
    uint8_t  chaos;
    uint8_t  style;
    uint8_t  mutes[4];
    uint8_t  vols[4];
    uint8_t  presets[4];
    uint8_t  fx[8]; /* 0:flt_mix, 1:flt_cut, 2:sat_mix, 3:sat_drv, 4:dly_mix, 5:dly_fb, 6:rev_mix, 7:rev_dec */
    uint8_t  fx_mask;
    uint8_t  master_pk_pct;
} ms_log_snap_t;

#define FILL_LOG_SNAP(E) do { \
    uint32_t ts = (E).seq.total_steps; \
    out->bar = (uint16_t)((ts >> 4) & 0xFFFFu); \
    out->step = (uint8_t)(ts & 15u); \
    out->playing = (E).seq.playing ? 1u : 0u; \
    out->auto_mode = (E).project.auto_mode ? 1u : 0u; \
    out->bpm = (uint8_t)((E).project.bpm > 255u ? 255u : (E).project.bpm); \
    out->swing = (E).project.swing; \
    out->chaos = (E).project.chaos; \
    out->style = (E).project.style; \
    for (uint8_t t = 0u; t < 4u; ++t) { \
        out->mutes[t] = (E).project.tracks[t].mute; \
        out->vols[t] = (E).project.tracks[t].volume; \
        out->presets[t] = (E).project.tracks[t].preset; \
    } \
    out->fx[0] = (E).project.fx.flt_mix; out->fx[1] = (E).project.fx.flt_cutoff; \
    out->fx[2] = (E).project.fx.sat_mix; out->fx[3] = (E).project.fx.sat_drive; \
    out->fx[4] = (E).project.fx.dly_mix; out->fx[5] = (E).project.fx.dly_fb; \
    out->fx[6] = (E).project.fx.rev_mix; out->fx[7] = (E).project.fx.rev_decay; \
    out->fx_mask = (uint8_t)(((E).project.fx.flt_mix > 0u ? 1u : 0u) | \
                             ((E).project.fx.sat_mix > 0u ? 2u : 0u) | \
                             ((E).project.fx.dly_mix > 0u ? 4u : 0u) | \
                             ((E).project.fx.rev_mix > 0u ? 8u : 0u)); \
    float mp = (E).mixer.master_peak * 100.0f; \
    out->master_pk_pct = (uint8_t)(mp < 0.0f ? 0u : (mp > 100.0f ? 100u : (uint32_t)mp)); \
} while (0)

static bool extract_log_snap(const ms_app_t *app, ms_log_snap_t *out)
{
    if (!app || !out || app->mode != MS_MODE_APP) return false;
    memset(out, 0, sizeof(*out));
    switch (app->active_slot) {
    case MS_SLOT_TECHNO:  FILL_LOG_SNAP(app->eng.techno);  return true;
    case MS_SLOT_HOUSE:   FILL_LOG_SNAP(app->eng.house);   return true;
    case MS_SLOT_DNB:     FILL_LOG_SNAP(app->eng.dnb);     return true;
    case MS_SLOT_AMBIENT: FILL_LOG_SNAP(app->eng.ambient); return true;
    case MS_SLOT_ACID:    FILL_LOG_SNAP(app->eng.acid);    return true;
    case MS_SLOT_HOP:     FILL_LOG_SNAP(app->eng.hop);     return true;
    case MS_SLOT_TRAP:    FILL_LOG_SNAP(app->eng.trap);    return true;
    case MS_SLOT_DUB:     FILL_LOG_SNAP(app->eng.dub);     return true;
    case MS_SLOT_WAVE:    FILL_LOG_SNAP(app->eng.wave);    return true;
    case MS_SLOT_CHIP:    FILL_LOG_SNAP(app->eng.chip);    return true;
    default: return false;
    }
}

static uint8_t snap_flags(const ms_log_snap_t *s)
{
    return (uint8_t)((s->auto_mode ? 1u : 0u) | (s->playing ? 2u : 0u) | ((s->fx_mask & 0x0Fu) << 2));
}

static uint8_t abs_diff_u8(uint8_t a, uint8_t b)
{
    return (a >= b) ? (uint8_t)(a - b) : (uint8_t)(b - a);
}

static void mixlog_record_health(ms_app_t *app, const ms_log_snap_t *s)
{
    ms_hal_perf_t pf;
    ms_hal_get_perf(&pf);
    uint32_t drops = pf.midi_tx_drops + pf.midi_rx_drops;
    if (drops > 255u) drops = 255u;
    uint8_t skb = (uint8_t)((pf.sram_used_kb > 255u) ? (pf.sram_used_kb >> 1) : pf.sram_used_kb);
    /* flags bit6 marks sram_kb>>1 scaling (>255 KB) */
    uint8_t fl = (uint8_t)(snap_flags(s) | (pf.sram_used_kb > 255u ? 0x40u : 0u));
    ms_mixlog_push(&app->mixlog, (uint8_t)app->active_slot, s->bar, s->step,
                   MS_LOG_SYS_HEALTH, skb, (uint8_t)drops, s->master_pk_pct, fl);
}

static void mixlog_poll_state(ms_app_t *app)
{
    ms_log_snap_t s;
    if (!extract_log_snap(app, &s)) return;
    ms_mixlog_t *lg = &app->mixlog;
    uint8_t slot = (uint8_t)app->active_slot;
    uint8_t fl = snap_flags(&s);

    if (!lg->snap_valid || lg->last_slot != slot) {
        lg->snap_valid = true;
        lg->last_slot = slot;
        lg->last_playing = s.playing;
        lg->last_auto = s.auto_mode;
        lg->last_bpm = s.bpm;
        lg->last_swing = s.swing;
        lg->last_chaos = s.chaos;
        memcpy(lg->last_mutes, s.mutes, 4u);
        memcpy(lg->last_vols, s.vols, 4u);
        memcpy(lg->last_presets, s.presets, 4u);
        memcpy(lg->last_fx, s.fx, 8u);
        lg->last_perf_bar = s.bar;
        lg->last_health_bar = s.bar;
        ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_SLOT_ENTER, s.bpm, s.style, s.chaos, fl);
        mixlog_record_health(app, &s);
        return;
    }

    if (s.playing != lg->last_playing) {
        lg->last_playing = s.playing;
        ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_PLAY_TOGGLE, s.playing, s.bpm, s.style, fl);
    }
    if (s.auto_mode != lg->last_auto) {
        lg->last_auto = s.auto_mode;
        ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_AUTOMIX, s.auto_mode, s.chaos, s.bpm, fl);
    }
    if (s.bpm != lg->last_bpm || s.swing != lg->last_swing || abs_diff_u8(s.chaos, lg->last_chaos) >= 6u) {
        lg->last_bpm = s.bpm; lg->last_swing = s.swing; lg->last_chaos = s.chaos;
        ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_BPM_SWING, s.bpm, s.swing, s.chaos, fl);
    }
    for (uint8_t t = 0u; t < 4u; ++t) {
        if (s.mutes[t] != lg->last_mutes[t]) {
            lg->last_mutes[t] = s.mutes[t];
            ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_MUTE_TOGGLE, t, s.mutes[t], s.vols[t], fl);
        }
        if (abs_diff_u8(s.vols[t], lg->last_vols[t]) >= 4u) {
            uint8_t oldv = lg->last_vols[t];
            lg->last_vols[t] = s.vols[t];
            ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_VOL_CHANGE, t, oldv, s.vols[t], fl);
        }
        if (s.presets[t] != lg->last_presets[t]) {
            lg->last_presets[t] = s.presets[t];
            ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_VARIATION, t, 2u, s.presets[t], fl);
        }
    }
    for (uint8_t f = 0u; f < 8u; ++f) {
        if (abs_diff_u8(s.fx[f], lg->last_fx[f]) >= 4u) {
            uint8_t oldf = lg->last_fx[f];
            lg->last_fx[f] = s.fx[f];
            ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_FX_CHANGE, f, oldf, s.fx[f], fl);
        }
    }

    /* Periodic Hardware Telemetry every 4 bars while playing (CPU%, Peak%, XRUN delta!) */
    if (s.playing && (uint32_t)s.bar >= lg->last_perf_bar + 4u) {
        lg->last_perf_bar = s.bar;
        ms_hal_perf_t pf;
        ms_hal_get_perf(&pf);
        uint32_t dx = (pf.audio_xruns >= lg->last_xruns) ? (pf.audio_xruns - lg->last_xruns) : 0u;
        lg->last_xruns = pf.audio_xruns;
        if (dx > 255u) dx = 255u;
        ms_mixlog_push(lg, slot, s.bar, s.step, MS_LOG_PERF_SNAP, pf.cpu_cur_pct, pf.cpu_peak_pct, (uint8_t)dx, fl);
    }
    if (s.playing && (uint32_t)s.bar >= lg->last_health_bar + 16u) {
        lg->last_health_bar = s.bar;
        mixlog_record_health(app, &s);
    }
}

#if defined(__GNUC__) || defined(__clang__)
#define MS_BARRIER() __asm__ volatile("" ::: "memory")
#else
#define MS_BARRIER() do {} while (0)
#endif

typedef struct {
    uint32_t base;
    uint32_t slot_size;
} ms_part_t;

static const ms_part_t k_parts[MS_SLOT_COUNT] = {
    { MS_FL_TECHNO_BASE, MS_FL_TECHNO_SLOT },
    { MS_FL_HOUSE_BASE, MS_FL_HOUSE_SLOT },
    { MS_FL_DNB_BASE, MS_FL_DNB_SLOT },
    { MS_FL_AMBIENT_BASE, MS_FL_AMBIENT_SLOT },
    { MS_FL_ACID_BASE, MS_FL_ACID_SLOT },
    { MS_FL_HOP_BASE, MS_FL_HOP_SLOT },
    { MS_FL_TRAP_BASE, MS_FL_TRAP_SLOT },
    { MS_FL_DUB_BASE, MS_FL_DUB_SLOT },
    { MS_FL_WAVE_BASE, MS_FL_WAVE_SLOT },
    { MS_FL_CHIP_BASE, MS_FL_CHIP_SLOT }
};

static bool part_read(ms_slot_id_t s, uint32_t slot, uint32_t off, void *dst, size_t len)
{
    if (slot >= 2u || !dst || off + len > k_parts[s].slot_size) return false;
    return ms_hal_flash_read(k_parts[s].base + slot * k_parts[s].slot_size + off, dst, len);
}

static bool part_erase(ms_slot_id_t s, uint32_t slot)
{
    if (slot >= 2u) return false;
    uint32_t addr = k_parts[s].base + slot * k_parts[s].slot_size;
    for (uint32_t off = 0u; off < k_parts[s].slot_size; off += 4096u) {
        if (!ms_hal_flash_erase4k(addr + off)) return false;
    }
    return true;
}

static bool part_write(ms_slot_id_t s, uint32_t slot, uint32_t off, const void *src, size_t len)
{
    if (slot >= 2u || !src || off + len > k_parts[s].slot_size) return false;
    return ms_hal_flash_write(k_parts[s].base + slot * k_parts[s].slot_size + off, src, len);
}

#define DEFINE_SLOT_IO(NAME, SLOT_ENUM) \
    static bool NAME##_read(uint32_t slot, uint32_t off, void *dst, size_t len) \
        { return part_read((SLOT_ENUM), slot, off, dst, len); } \
    static bool NAME##_erase(uint32_t slot) \
        { return part_erase((SLOT_ENUM), slot); } \
    static bool NAME##_write(uint32_t slot, uint32_t off, const void *src, size_t len) \
        { return part_write((SLOT_ENUM), slot, off, src, len); }

DEFINE_SLOT_IO(io_techno, MS_SLOT_TECHNO)
DEFINE_SLOT_IO(io_house, MS_SLOT_HOUSE)
DEFINE_SLOT_IO(io_dnb, MS_SLOT_DNB)
DEFINE_SLOT_IO(io_ambient, MS_SLOT_AMBIENT)
DEFINE_SLOT_IO(io_acid, MS_SLOT_ACID)
DEFINE_SLOT_IO(io_hop, MS_SLOT_HOP)
DEFINE_SLOT_IO(io_trap, MS_SLOT_TRAP)
DEFINE_SLOT_IO(io_dub, MS_SLOT_DUB)
DEFINE_SLOT_IO(io_wave, MS_SLOT_WAVE)
DEFINE_SLOT_IO(io_chip, MS_SLOT_CHIP)

static uint32_t meta_crc(const ms_meta_t *m)
{
    return mtn_crc32(m, offsetof(ms_meta_t, crc32));
}

bool ms_app_meta_load(ms_meta_t *out_meta)
{
    if (!out_meta) return false;
    ms_meta_t m;
    if (!ms_hal_flash_read(MS_FL_META_BASE, &m, sizeof(m))) return false;
    if (m.magic != MS_META_MAGIC || m.version != MS_META_VERSION) return false;
    if (m.last_instrument >= MS_SLOT_COUNT) return false;
    if (m.crc32 != meta_crc(&m)) return false;
    *out_meta = m;
    return true;
}

bool ms_app_meta_save(const ms_meta_t *meta)
{
    if (!meta) return false;
    ms_meta_t m = *meta;
    m.magic = MS_META_MAGIC;
    m.version = MS_META_VERSION;
    if (m.last_instrument >= MS_SLOT_COUNT) m.last_instrument = 0u;
    m.crc32 = meta_crc(&m);
    if (!ms_hal_flash_erase4k(MS_FL_META_BASE)) return false;
    return ms_hal_flash_write(MS_FL_META_BASE, &m, sizeof(m));
}

static uint32_t active_dirty_token(const ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: return app->eng.techno.dirty_gen;
    case MS_SLOT_HOUSE: return app->eng.house.dirty_gen;
    case MS_SLOT_DNB: return app->eng.dnb.dirty_gen;
    case MS_SLOT_AMBIENT: return app->eng.ambient.dirty_gen;
    case MS_SLOT_ACID: return app->eng.acid.dirty_gen;
    case MS_SLOT_HOP: return app->eng.hop.dirty_gen;
    case MS_SLOT_TRAP: return app->eng.trap.dirty_gen;
    case MS_SLOT_DUB: return app->eng.dub.dirty_gen;
    case MS_SLOT_WAVE: return app->eng.wave.dirty_gen;
    case MS_SLOT_CHIP: return app->eng.chip.dirty_gen;
    default: return 0u;
    }
}

static bool active_is_playing(const ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: return app->eng.techno.seq.playing;
    case MS_SLOT_HOUSE: return app->eng.house.seq.playing;
    case MS_SLOT_DNB: return app->eng.dnb.seq.playing;
    case MS_SLOT_AMBIENT: return app->eng.ambient.seq.playing;
    case MS_SLOT_ACID: return app->eng.acid.seq.playing;
    case MS_SLOT_HOP: return app->eng.hop.seq.playing;
    case MS_SLOT_TRAP: return app->eng.trap.seq.playing;
    case MS_SLOT_DUB: return app->eng.dub.seq.playing;
    case MS_SLOT_WAVE: return app->eng.wave.seq.playing;
    case MS_SLOT_CHIP: return app->eng.chip.seq.playing;
    default: return false;
    }
}

static bool active_manual_save_req(ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: return app->ui.techno.manual_save_req;
    case MS_SLOT_HOUSE: return app->ui.house.manual_save_req;
    case MS_SLOT_DNB: return app->ui.dnb.manual_save_req;
    case MS_SLOT_AMBIENT: return app->ui.ambient.manual_save_req;
    case MS_SLOT_ACID: return app->ui.acid.manual_save_req;
    case MS_SLOT_HOP: return app->ui.hop.manual_save_req;
    case MS_SLOT_TRAP: return app->ui.trap.manual_save_req;
    case MS_SLOT_DUB: return app->ui.dub.manual_save_req;
    case MS_SLOT_WAVE: return app->ui.wave.manual_save_req;
    case MS_SLOT_CHIP: return app->ui.chip.manual_save_req;
    default: return false;
    }
}

static void clear_manual_save_req(ms_app_t *app)
{
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: app->ui.techno.manual_save_req = false; app->ui.techno.needs_full_redraw = true; break;
    case MS_SLOT_HOUSE: app->ui.house.manual_save_req = false; app->ui.house.needs_full_redraw = true; break;
    case MS_SLOT_DNB: app->ui.dnb.manual_save_req = false; app->ui.dnb.needs_full_redraw = true; break;
    case MS_SLOT_AMBIENT: app->ui.ambient.manual_save_req = false; app->ui.ambient.needs_full_redraw = true; break;
    case MS_SLOT_ACID: app->ui.acid.manual_save_req = false; app->ui.acid.needs_full_redraw = true; break;
    case MS_SLOT_HOP: app->ui.hop.manual_save_req = false; app->ui.hop.needs_full_redraw = true; break;
    case MS_SLOT_TRAP: app->ui.trap.manual_save_req = false; app->ui.trap.needs_full_redraw = true; break;
    case MS_SLOT_DUB: app->ui.dub.manual_save_req = false; app->ui.dub.needs_full_redraw = true; break;
    case MS_SLOT_WAVE: app->ui.wave.manual_save_req = false; app->ui.wave.needs_full_redraw = true; break;
    case MS_SLOT_CHIP: app->ui.chip.manual_save_req = false; app->ui.chip.needs_full_redraw = true; break;
    default: break;
    }
}

bool ms_app_save_active(ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return false;
    bool ok = false;
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: {
        mtn_storage_io_t io = { io_techno_read, io_techno_erase, io_techno_write, 2u };
        mtn_storage_result_t r = mtn_storage_save_ex(&io, &app->eng.techno.project);
        ok = (r == MTN_STORE_OK || r == MTN_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_HOUSE: {
        mhs_storage_io_t io = { io_house_read, io_house_erase, io_house_write, 2u };
        mhs_storage_result_t r = mhs_storage_save_ex(&io, &app->eng.house.project);
        ok = (r == MHS_STORE_OK || r == MHS_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_DNB: {
        mnb_storage_io_t io = { io_dnb_read, io_dnb_erase, io_dnb_write, 2u };
        mnb_storage_result_t r = mnb_storage_save_ex(&io, &app->eng.dnb.project);
        ok = (r == MNB_STORE_OK || r == MNB_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_AMBIENT: {
        mab_storage_io_t io = { io_ambient_read, io_ambient_erase, io_ambient_write, 2u };
        mab_storage_result_t r = mab_storage_save_ex(&io, &app->eng.ambient.project);
        ok = (r == MAB_STORE_OK || r == MAB_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_ACID: {
        mna_storage_io_t io = { io_acid_read, io_acid_erase, io_acid_write, 2u };
        mna_storage_result_t r = mna_storage_save_ex(&io, &app->eng.acid.project);
        ok = (r == MNA_STORE_OK || r == MNA_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_HOP: {
        mhp_storage_io_t io = { io_hop_read, io_hop_erase, io_hop_write, 2u };
        mhp_storage_result_t r = mhp_storage_save_ex(&io, &app->eng.hop.project);
        ok = (r == MHP_STORE_OK || r == MHP_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_TRAP: {
        mtr_storage_io_t io = { io_trap_read, io_trap_erase, io_trap_write, 2u };
        mtr_storage_result_t r = mtr_storage_save_ex(&io, &app->eng.trap.project);
        ok = (r == MTR_STORE_OK || r == MTR_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_DUB: {
        mdb_storage_io_t io = { io_dub_read, io_dub_erase, io_dub_write, 2u };
        mdb_storage_result_t r = mdb_storage_save_ex(&io, &app->eng.dub.project);
        ok = (r == MDB_STORE_OK || r == MDB_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_WAVE: {
        mwv_storage_io_t io = { io_wave_read, io_wave_erase, io_wave_write, 2u };
        mwv_storage_result_t r = mwv_storage_save_ex(&io, &app->eng.wave.project);
        ok = (r == MWV_STORE_OK || r == MWV_STORE_ERR_FOREIGN);
        break;
    }
    case MS_SLOT_CHIP: {
        mch_storage_io_t io = { io_chip_read, io_chip_erase, io_chip_write, 2u };
        mch_storage_result_t r = mch_storage_save_ex(&io, &app->eng.chip.project);
        ok = (r == MCH_STORE_OK || r == MCH_STORE_ERR_FOREIGN);
        break;
    }
    default: break;
    }
    clear_manual_save_req(app);
    if (ok) app->saved_gen = active_dirty_token(app);
    return ok;
}

void ms_app_enter_launcher(ms_app_t *app)
{
    if (!app) return;
    ms_hal_audio_set_muted(true);
    MS_BARRIER();
    if (app->mode == MS_MODE_APP && active_dirty_token(app) != app->saved_gen) {
        (void)ms_app_save_active(app);
    }
    (void)ms_mixlog_flush(&app->mixlog);
    app->mixlog.snap_valid = false;
    app->held_keys_mask = 0u;
    app->mode = MS_MODE_LAUNCHER;
    app->btn_home_down = false;
    app->btn_glo_down = false;
    app->combo_hold_ms = 0u;
    ms_launcher_init(&app->launcher, app->fb, (uint8_t)app->active_slot);
}

void ms_app_launch_slot(ms_app_t *app, ms_slot_id_t slot)
{
    if (!app || slot >= MS_SLOT_COUNT) return;
    ms_hal_audio_set_muted(true);
    MS_BARRIER();
    if (app->mode == MS_MODE_APP && active_dirty_token(app) != app->saved_gen) {
        (void)ms_app_save_active(app);
    }
    app->active_slot = slot;
    if (!app->meta_valid || app->meta.last_instrument != (uint8_t)slot) {
        app->meta.last_instrument = (uint8_t)slot;
        app->meta.boot_to_launcher = 1u;
        app->meta.seq_gen++;
        app->meta_valid = ms_app_meta_save(&app->meta);
    }
    memset(&app->eng, 0, sizeof(app->eng));
    memset(&app->ui, 0, sizeof(app->ui));

    switch (slot) {
    case MS_SLOT_TECHNO: {
        mtn_engine_init(&app->eng.techno, app->sample_rate);
        mtn_storage_io_t io = { io_techno_read, io_techno_erase, io_techno_write, 2u };
        if (mtn_storage_load(&io, &app->eng.techno.project, NULL)) {
            mtn_analyze_harmony(&app->eng.techno.project, &app->eng.techno.harmony);
            mtn_engine_sync_params(&app->eng.techno);
        }
        mtn_ui_init(&app->ui.techno, app->fb);
        app->ui.techno.page = MTN_PAGE_MIXER;
        app->ui.techno.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_HOUSE: {
        mhs_engine_init(&app->eng.house, app->sample_rate);
        mhs_storage_io_t io = { io_house_read, io_house_erase, io_house_write, 2u };
        if (mhs_storage_load(&io, &app->eng.house.project, NULL)) {
            mhs_analyze_harmony(&app->eng.house.project, &app->eng.house.harmony);
            mhs_engine_sync_params(&app->eng.house);
        }
        mhs_ui_init(&app->ui.house, app->fb);
        app->ui.house.page = MHS_PAGE_MIXER;
        app->ui.house.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_DNB: {
        mnb_engine_init(&app->eng.dnb, app->sample_rate);
        mnb_storage_io_t io = { io_dnb_read, io_dnb_erase, io_dnb_write, 2u };
        if (mnb_storage_load(&io, &app->eng.dnb.project, NULL)) {
            mnb_analyze_harmony(&app->eng.dnb.project, &app->eng.dnb.harmony);
            mnb_engine_sync_params(&app->eng.dnb);
        }
        mnb_ui_init(&app->ui.dnb, app->fb);
        app->ui.dnb.page = MNB_PAGE_MIXER;
        app->ui.dnb.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_AMBIENT: {
        mab_engine_init(&app->eng.ambient, app->sample_rate);
        mab_storage_io_t io = { io_ambient_read, io_ambient_erase, io_ambient_write, 2u };
        if (mab_storage_load(&io, &app->eng.ambient.project, NULL)) {
            mab_analyze_harmony(&app->eng.ambient.project, &app->eng.ambient.harmony);
            mab_engine_sync_params(&app->eng.ambient);
        }
        mab_ui_init(&app->ui.ambient, app->fb);
        app->ui.ambient.page = MAB_PAGE_MIXER;
        app->ui.ambient.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_ACID: {
        mna_engine_init(&app->eng.acid, app->sample_rate);
        mna_storage_io_t io = { io_acid_read, io_acid_erase, io_acid_write, 2u };
        if (mna_storage_load(&io, &app->eng.acid.project, NULL)) {
            mna_analyze_harmony(&app->eng.acid.project, &app->eng.acid.harmony);
            mna_engine_sync_params(&app->eng.acid);
        }
        mna_ui_init(&app->ui.acid, app->fb);
        mna_ui_set_page(&app->ui.acid, MNA_PAGE_MIXER);
        break;
    }
    case MS_SLOT_HOP: {
        mhp_engine_init(&app->eng.hop, app->sample_rate);
        mhp_storage_io_t io = { io_hop_read, io_hop_erase, io_hop_write, 2u };
        if (mhp_storage_load(&io, &app->eng.hop.project, NULL)) {
            mhp_analyze_harmony(&app->eng.hop.project, &app->eng.hop.harmony);
            mhp_engine_sync_params(&app->eng.hop);
        }
        mhp_ui_init(&app->ui.hop, app->fb);
        app->ui.hop.page = MHP_PAGE_MIXER;
        app->ui.hop.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_TRAP: {
        mtr_engine_init(&app->eng.trap, app->sample_rate);
        mtr_storage_io_t io = { io_trap_read, io_trap_erase, io_trap_write, 2u };
        if (mtr_storage_load(&io, &app->eng.trap.project, NULL)) {
            mtr_analyze_harmony(&app->eng.trap.project, &app->eng.trap.harmony);
            mtr_engine_sync_params(&app->eng.trap);
        }
        mtr_ui_init(&app->ui.trap, app->fb);
        app->ui.trap.page = MTR_PAGE_MIXER;
        app->ui.trap.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_DUB: {
        mdb_engine_init(&app->eng.dub, app->sample_rate);
        mdb_storage_io_t io = { io_dub_read, io_dub_erase, io_dub_write, 2u };
        if (mdb_storage_load(&io, &app->eng.dub.project, NULL)) {
            mdb_analyze_harmony(&app->eng.dub.project, &app->eng.dub.harmony);
            mdb_engine_sync_params(&app->eng.dub);
        }
        mdb_ui_init(&app->ui.dub, app->fb);
        app->ui.dub.page = MDB_PAGE_MIXER;
        app->ui.dub.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_WAVE: {
        mwv_engine_init(&app->eng.wave, app->sample_rate);
        mwv_storage_io_t io = { io_wave_read, io_wave_erase, io_wave_write, 2u };
        if (mwv_storage_load(&io, &app->eng.wave.project, NULL)) {
            mwv_analyze_harmony(&app->eng.wave.project, &app->eng.wave.harmony);
            mwv_engine_sync_params(&app->eng.wave);
        }
        mwv_ui_init(&app->ui.wave, app->fb);
        app->ui.wave.page = MWV_PAGE_MIXER;
        app->ui.wave.needs_full_redraw = true;
        break;
    }
    case MS_SLOT_CHIP: {
        mch_engine_init(&app->eng.chip, app->sample_rate);
        mch_storage_io_t io = { io_chip_read, io_chip_erase, io_chip_write, 2u };
        if (mch_storage_load(&io, &app->eng.chip.project, NULL)) {
            mch_analyze_harmony(&app->eng.chip.project, &app->eng.chip.harmony);
            mch_engine_sync_params(&app->eng.chip);
        }
        mch_ui_init(&app->ui.chip, app->fb);
        app->ui.chip.page = MCH_PAGE_MIXER;
        app->ui.chip.needs_full_redraw = true;
        break;
    }
    default: break;
    }

    app->saved_gen = active_dirty_token(app);
    app->last_edit_us = ms_hal_time_us();
    app->btn_home_down = false;
    app->btn_glo_down = false;
    app->combo_hold_ms = 0u;
    app->combo_fired = false;
    app->launcher.active = false;
    app->mode = MS_MODE_APP;
    app->mixlog.snap_valid = false;
    app->held_keys_mask = 0u;
    mixlog_poll_state(app);
    MS_BARRIER();
    ms_hal_audio_set_muted(false);
}

void ms_app_init(ms_app_t *app, uint16_t *fb, uint32_t sample_rate)
{
    memset(app, 0, sizeof(*app));
    app->fb = fb;
    app->sample_rate = sample_rate;
    app->active_slot = (ms_slot_id_t)0;
    if (ms_app_meta_load(&app->meta)) {
        app->meta_valid = true;
        app->active_slot = (ms_slot_id_t)app->meta.last_instrument;
    } else {
        app->meta.magic = MS_META_MAGIC;
        app->meta.version = MS_META_VERSION;
        app->meta.last_instrument = 0u;
        app->meta.boot_to_launcher = 1u;
        app->meta.seq_gen = 1u;
        app->meta_valid = false;
    }
    ms_mixlog_init(&app->mixlog);
    ms_app_enter_launcher(app);
}

void ms_app_audio_process(ms_app_t *app, float *out_lr, uint32_t frames)
{
    if (!app || app->mode != MS_MODE_APP) {
        memset(out_lr, 0, (size_t)frames * 2u * sizeof(float));
        return;
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: mtn_engine_process(&app->eng.techno, out_lr, frames); break;
    case MS_SLOT_HOUSE: mhs_engine_process(&app->eng.house, out_lr, frames); break;
    case MS_SLOT_DNB: mnb_engine_process(&app->eng.dnb, out_lr, frames); break;
    case MS_SLOT_AMBIENT: mab_engine_process(&app->eng.ambient, out_lr, frames); break;
    case MS_SLOT_ACID: mna_engine_process(&app->eng.acid, out_lr, frames); break;
    case MS_SLOT_HOP: mhp_engine_process(&app->eng.hop, out_lr, frames); break;
    case MS_SLOT_TRAP: mtr_engine_process(&app->eng.trap, out_lr, frames); break;
    case MS_SLOT_DUB: mdb_engine_process(&app->eng.dub, out_lr, frames); break;
    case MS_SLOT_WAVE: mwv_engine_process(&app->eng.wave, out_lr, frames); break;
    case MS_SLOT_CHIP: mch_engine_process(&app->eng.chip, out_lr, frames); break;
    default: memset(out_lr, 0, (size_t)frames * 2u * sizeof(float)); break;
    }
}

void ms_app_service(ms_app_t *app, uint32_t dt_ms, uint32_t now_us)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        ms_launcher_service(&app->launcher, dt_ms);
        return;
    }
    if (app->btn_home_down && app->btn_glo_down && !app->combo_fired) {
        app->combo_hold_ms += dt_ms;
        if (app->combo_hold_ms >= 500u) {
            app->combo_fired = true;
            ms_app_enter_launcher(app);
            return;
        }
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: mtn_ui_service(&app->ui.techno, &app->eng.techno, dt_ms); break;
    case MS_SLOT_HOUSE: mhs_ui_service(&app->ui.house, &app->eng.house, dt_ms); break;
    case MS_SLOT_DNB: mnb_ui_service(&app->ui.dnb, &app->eng.dnb, dt_ms); break;
    case MS_SLOT_AMBIENT: mab_ui_service(&app->ui.ambient, &app->eng.ambient, dt_ms); break;
    case MS_SLOT_ACID: mna_ui_service(&app->ui.acid, &app->eng.acid, dt_ms); break;
    case MS_SLOT_HOP: mhp_ui_service(&app->ui.hop, &app->eng.hop, dt_ms); break;
    case MS_SLOT_TRAP: mtr_ui_service(&app->ui.trap, &app->eng.trap, dt_ms); break;
    case MS_SLOT_DUB: mdb_ui_service(&app->ui.dub, &app->eng.dub, dt_ms); break;
    case MS_SLOT_WAVE: mwv_ui_service(&app->ui.wave, &app->eng.wave, dt_ms); break;
    case MS_SLOT_CHIP: mch_ui_service(&app->ui.chip, &app->eng.chip, dt_ms); break;
    default: break;
    }
    uint32_t cur_gen = active_dirty_token(app);
    mixlog_poll_state(app);
    if (cur_gen != app->saved_gen && app->last_edit_us == 0u) app->last_edit_us = now_us;
    if (active_manual_save_req(app) ||
        (!active_is_playing(app) && cur_gen != app->saved_gen && (now_us - app->last_edit_us >= 2000000u))) {
        (void)ms_app_save_active(app);
        app->last_edit_us = now_us;
    }
    /* Safe background flush of Mix Log to Flash only when playback is paused (>1s idle)! */
    if (!active_is_playing(app) && app->mixlog.dirty &&
        ((now_us / 1000u) - app->mixlog.last_evt_ms >= 1000u)) {
        (void)ms_mixlog_flush(&app->mixlog);
    }
}

void ms_app_on_button(ms_app_t *app, uint16_t btn_id, bool pressed)
{
    if (!app) return;
    if (btn_id == 8u) {
        app->btn_home_down = pressed;
        if (!pressed) { app->combo_hold_ms = 0u; app->combo_fired = false; }
    } else if (btn_id == 7u) {
        app->btn_glo_down = pressed;
        if (!pressed) { app->combo_hold_ms = 0u; app->combo_fired = false; }
    }
    if (app->btn_home_down && app->btn_glo_down && pressed) {
        app->combo_hold_ms = 0u;
        app->combo_fired = false;
    }
    if (app->mode == MS_MODE_LAUNCHER) {
        if (!pressed) return;
        if (btn_id == 12u || btn_id == 8u || btn_id == 1u || btn_id == 13u) {
            ms_app_launch_slot(app, (ms_slot_id_t)app->launcher.selected);
            return;
        }
        if (btn_id >= 3u && btn_id <= 6u) {
            uint8_t idx = (uint8_t)(btn_id - 3u);
            if (idx < MS_SLOT_COUNT) {
                if (app->launcher.selected == idx) ms_app_launch_slot(app, (ms_slot_id_t)idx);
                else { app->launcher.selected = idx; app->launcher.needs_redraw = true; }
            }
        }
        return;
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: mtn_ui_on_button(&app->ui.techno, &app->eng.techno, btn_id, pressed); break;
    case MS_SLOT_HOUSE: mhs_ui_on_button(&app->ui.house, &app->eng.house, btn_id, pressed); break;
    case MS_SLOT_DNB: mnb_ui_on_button(&app->ui.dnb, &app->eng.dnb, btn_id, pressed); break;
    case MS_SLOT_AMBIENT: mab_ui_on_button(&app->ui.ambient, &app->eng.ambient, btn_id, pressed); break;
    case MS_SLOT_ACID: mna_ui_on_button(&app->ui.acid, &app->eng.acid, btn_id, pressed); break;
    case MS_SLOT_HOP: mhp_ui_on_button(&app->ui.hop, &app->eng.hop, btn_id, pressed); break;
    case MS_SLOT_TRAP: mtr_ui_on_button(&app->ui.trap, &app->eng.trap, btn_id, pressed); break;
    case MS_SLOT_DUB: mdb_ui_on_button(&app->ui.dub, &app->eng.dub, btn_id, pressed); break;
    case MS_SLOT_WAVE: mwv_ui_on_button(&app->ui.wave, &app->eng.wave, btn_id, pressed); break;
    case MS_SLOT_CHIP: mch_ui_on_button(&app->ui.chip, &app->eng.chip, btn_id, pressed); break;
    default: break;
    }
    /* Track SEL/ENV/LFO/EDIT pattern variation taps & GLO full-track regen in Mix Log */
    if (!pressed && btn_id >= 3u && btn_id <= 6u) {
        ms_log_snap_t s;
        if (extract_log_snap(app, &s)) {
            uint8_t t = (uint8_t)(btn_id - 3u);
            ms_mixlog_push(&app->mixlog, (uint8_t)app->active_slot, s.bar, s.step,
                           MS_LOG_VARIATION, t, 1u, s.presets[t], snap_flags(&s));
        }
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_key(ms_app_t *app, uint16_t key_id, bool pressed)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        if (pressed && key_id < MS_SLOT_COUNT) ms_app_launch_slot(app, (ms_slot_id_t)key_id);
        return;
    }
    if (key_id < 27u) {
        if (pressed) app->held_keys_mask |= (1u << key_id);
        else         app->held_keys_mask &= ~(1u << key_id);
        uint8_t cnt = 0u;
        for (uint8_t k = 0u; k < 27u; ++k) if (app->held_keys_mask & (1u << k)) cnt++;
        ms_log_snap_t s;
        if (extract_log_snap(app, &s)) {
            ms_mixlog_push(&app->mixlog, (uint8_t)app->active_slot, s.bar, s.step,
                           MS_LOG_CHOP_KEY, (uint8_t)key_id, pressed ? 1u : 0u, cnt, snap_flags(&s));
        }
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: mtn_ui_on_key(&app->ui.techno, &app->eng.techno, key_id, pressed); break;
    case MS_SLOT_HOUSE: mhs_ui_on_key(&app->ui.house, &app->eng.house, key_id, pressed); break;
    case MS_SLOT_DNB: mnb_ui_on_key(&app->ui.dnb, &app->eng.dnb, key_id, pressed); break;
    case MS_SLOT_AMBIENT: mab_ui_on_key(&app->ui.ambient, &app->eng.ambient, key_id, pressed); break;
    case MS_SLOT_ACID: mna_ui_on_key(&app->ui.acid, &app->eng.acid, key_id, pressed); break;
    case MS_SLOT_HOP: mhp_ui_on_key(&app->ui.hop, &app->eng.hop, key_id, pressed); break;
    case MS_SLOT_TRAP: mtr_ui_on_key(&app->ui.trap, &app->eng.trap, key_id, pressed); break;
    case MS_SLOT_DUB: mdb_ui_on_key(&app->ui.dub, &app->eng.dub, key_id, pressed); break;
    case MS_SLOT_WAVE: mwv_ui_on_key(&app->ui.wave, &app->eng.wave, key_id, pressed); break;
    case MS_SLOT_CHIP: mch_ui_on_key(&app->ui.chip, &app->eng.chip, key_id, pressed); break;
    default: break;
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_encoder(ms_app_t *app, uint16_t enc_id, int16_t delta)
{
    if (!app || delta == 0) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        int32_t s = (int32_t)app->launcher.selected + ((delta > 0) ? 1 : -1);
        while (s < 0) s += (int32_t)MS_SLOT_COUNT;
        app->launcher.selected = (uint8_t)(s % (int32_t)MS_SLOT_COUNT);
        app->launcher.needs_redraw = true;
        return;
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: mtn_ui_on_encoder(&app->ui.techno, &app->eng.techno, enc_id, delta); break;
    case MS_SLOT_HOUSE: mhs_ui_on_encoder(&app->ui.house, &app->eng.house, enc_id, delta); break;
    case MS_SLOT_DNB: mnb_ui_on_encoder(&app->ui.dnb, &app->eng.dnb, enc_id, delta); break;
    case MS_SLOT_AMBIENT: mab_ui_on_encoder(&app->ui.ambient, &app->eng.ambient, enc_id, delta); break;
    case MS_SLOT_ACID: mna_ui_on_encoder(&app->ui.acid, &app->eng.acid, enc_id, delta); break;
    case MS_SLOT_HOP: mhp_ui_on_encoder(&app->ui.hop, &app->eng.hop, enc_id, delta); break;
    case MS_SLOT_TRAP: mtr_ui_on_encoder(&app->ui.trap, &app->eng.trap, enc_id, delta); break;
    case MS_SLOT_DUB: mdb_ui_on_encoder(&app->ui.dub, &app->eng.dub, enc_id, delta); break;
    case MS_SLOT_WAVE: mwv_ui_on_encoder(&app->ui.wave, &app->eng.wave, enc_id, delta); break;
    case MS_SLOT_CHIP: mch_ui_on_encoder(&app->ui.chip, &app->eng.chip, enc_id, delta); break;
    default: break;
    }
    app->last_edit_us = ms_hal_time_us();
}

void ms_app_on_midi_byte(ms_app_t *app, uint8_t byte)
{
    if (!app) return;
    if (ms_mixlog_on_midi_byte(&app->mixlog, byte)) return;
    if (app->mode != MS_MODE_APP) return;
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: (void)mtn_engine_post_midi_byte(&app->eng.techno, byte); break;
    case MS_SLOT_HOUSE: (void)mhs_engine_post_midi_byte(&app->eng.house, byte); break;
    case MS_SLOT_DNB: (void)mnb_engine_post_midi_byte(&app->eng.dnb, byte); break;
    case MS_SLOT_AMBIENT: (void)mab_engine_post_midi_byte(&app->eng.ambient, byte); break;
    case MS_SLOT_ACID: (void)mna_engine_post_midi_byte(&app->eng.acid, byte); break;
    case MS_SLOT_HOP: (void)mhp_engine_post_midi_byte(&app->eng.hop, byte); break;
    case MS_SLOT_TRAP: (void)mtr_engine_post_midi_byte(&app->eng.trap, byte); break;
    case MS_SLOT_DUB: (void)mdb_engine_post_midi_byte(&app->eng.dub, byte); break;
    case MS_SLOT_WAVE: (void)mwv_engine_post_midi_byte(&app->eng.wave, byte); break;
    case MS_SLOT_CHIP: (void)mch_engine_post_midi_byte(&app->eng.chip, byte); break;
    default: break;
    }
}

void ms_app_on_midi_panic(ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return;
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: (void)mtn_engine_post_panic(&app->eng.techno); break;
    case MS_SLOT_HOUSE: (void)mhs_engine_post_panic(&app->eng.house); break;
    case MS_SLOT_DNB: (void)mnb_engine_post_panic(&app->eng.dnb); break;
    case MS_SLOT_AMBIENT: (void)mab_engine_post_panic(&app->eng.ambient); break;
    case MS_SLOT_ACID: (void)mna_engine_post_midi_panic(&app->eng.acid); break;
    case MS_SLOT_HOP: (void)mhp_engine_post_panic(&app->eng.hop); break;
    case MS_SLOT_TRAP: (void)mtr_engine_post_panic(&app->eng.trap); break;
    case MS_SLOT_DUB: (void)mdb_engine_post_panic(&app->eng.dub); break;
    case MS_SLOT_WAVE: (void)mwv_engine_post_panic(&app->eng.wave); break;
    case MS_SLOT_CHIP: (void)mch_engine_post_panic(&app->eng.chip); break;
    default: break;
    }
}

size_t ms_app_pop_midi_tx(ms_app_t *app, uint8_t *buf, size_t cap)
{
    if (!app || app->mode != MS_MODE_APP) return 0u;
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: return mtn_engine_pop_midi_tx(&app->eng.techno, buf, cap);
    case MS_SLOT_HOUSE: return mhs_engine_pop_midi_tx(&app->eng.house, buf, cap);
    case MS_SLOT_DNB: return mnb_engine_pop_midi_tx(&app->eng.dnb, buf, cap);
    case MS_SLOT_AMBIENT: return mab_engine_pop_midi_tx(&app->eng.ambient, buf, cap);
    case MS_SLOT_ACID: return mna_engine_pop_midi_tx(&app->eng.acid, buf, cap);
    case MS_SLOT_HOP: return mhp_engine_pop_midi_tx(&app->eng.hop, buf, cap);
    case MS_SLOT_TRAP: return mtr_engine_pop_midi_tx(&app->eng.trap, buf, cap);
    case MS_SLOT_DUB: return mdb_engine_pop_midi_tx(&app->eng.dub, buf, cap);
    case MS_SLOT_WAVE: return mwv_engine_pop_midi_tx(&app->eng.wave, buf, cap);
    case MS_SLOT_CHIP: return mch_engine_pop_midi_tx(&app->eng.chip, buf, cap);
    default: return 0u;
    }
}

void ms_app_update_leds(const ms_app_t *app)
{
    if (!app) return;
    if (app->mode == MS_MODE_LAUNCHER) {
        for (uint16_t b = 0u; b < 14u; ++b) {
            uint8_t lvl = (b == 12u || b == 8u) ? 3u : 1u;
            ms_hal_led_set_level(b, lvl);
        }
        for (uint16_t k = 0u; k < 27u; ++k) {
            uint8_t lvl = (k < MS_SLOT_COUNT) ? ((k == app->launcher.selected) ? 3u : 1u) : 0u;
            ms_hal_led_set_level((uint16_t)(14u + k), lvl);
        }
        return;
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mtn_ui_btn_led(&app->ui.techno, &app->eng.techno, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mtn_ui_key_led(&app->ui.techno, &app->eng.techno, k));
        break;
    case MS_SLOT_HOUSE:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mhs_ui_btn_led(&app->ui.house, &app->eng.house, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mhs_ui_key_led(&app->ui.house, &app->eng.house, k));
        break;
    case MS_SLOT_DNB:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mnb_ui_btn_led(&app->ui.dnb, &app->eng.dnb, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mnb_ui_key_led(&app->ui.dnb, &app->eng.dnb, k));
        break;
    case MS_SLOT_AMBIENT:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mab_ui_btn_led(&app->ui.ambient, &app->eng.ambient, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mab_ui_key_led(&app->ui.ambient, &app->eng.ambient, k));
        break;
    case MS_SLOT_ACID:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mna_ui_btn_led(&app->ui.acid, &app->eng.acid, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mna_ui_key_led(&app->ui.acid, &app->eng.acid, k));
        break;
    case MS_SLOT_HOP:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mhp_ui_btn_led(&app->ui.hop, &app->eng.hop, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mhp_ui_key_led(&app->ui.hop, &app->eng.hop, k));
        break;
    case MS_SLOT_TRAP:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mtr_ui_btn_led(&app->ui.trap, &app->eng.trap, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mtr_ui_key_led(&app->ui.trap, &app->eng.trap, k));
        break;
    case MS_SLOT_DUB:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mdb_ui_btn_led(&app->ui.dub, &app->eng.dub, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mdb_ui_key_led(&app->ui.dub, &app->eng.dub, k));
        break;
    case MS_SLOT_WAVE:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mwv_ui_btn_led(&app->ui.wave, &app->eng.wave, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mwv_ui_key_led(&app->ui.wave, &app->eng.wave, k));
        break;
    case MS_SLOT_CHIP:
        for (uint16_t b = 0u; b < 14u; ++b) ms_hal_led_set_level(b, mch_ui_btn_led(&app->ui.chip, &app->eng.chip, b));
        for (uint16_t k = 0u; k < 27u; ++k) ms_hal_led_set_level((uint16_t)(14u + k), mch_ui_key_led(&app->ui.chip, &app->eng.chip, k));
        break;
    default: break;
    }
}

bool ms_app_render(ms_app_t *app, uint16_t *dx0, uint16_t *dy0, uint16_t *dw, uint16_t *dh)
{
    if (!app) return false;
    if (app->mode == MS_MODE_LAUNCHER) {
        ms_launcher_render(&app->launcher, &app->meta);
        if (!app->launcher.dirty) return false;
        *dx0 = 0u; *dy0 = 0u; *dw = MS_DISP_W; *dh = MS_DISP_H;
        app->launcher.dirty = false;
        return true;
    }
    switch (app->active_slot) {
    case MS_SLOT_TECHNO:
        mtn_ui_render(&app->ui.techno, &app->eng.techno);
        if (!app->ui.techno.gfx.dirty) return false;
        *dx0 = app->ui.techno.gfx.dx0; *dy0 = app->ui.techno.gfx.dy0;
        *dw = (uint16_t)(app->ui.techno.gfx.dx1 - app->ui.techno.gfx.dx0);
        *dh = (uint16_t)(app->ui.techno.gfx.dy1 - app->ui.techno.gfx.dy0);
        mtn_gfx_clear_dirty(&app->ui.techno.gfx);
        return true;
    case MS_SLOT_HOUSE:
        mhs_ui_render(&app->ui.house, &app->eng.house);
        if (!app->ui.house.gfx.dirty) return false;
        *dx0 = app->ui.house.gfx.dx0; *dy0 = app->ui.house.gfx.dy0;
        *dw = (uint16_t)(app->ui.house.gfx.dx1 - app->ui.house.gfx.dx0);
        *dh = (uint16_t)(app->ui.house.gfx.dy1 - app->ui.house.gfx.dy0);
        mhs_gfx_clear_dirty(&app->ui.house.gfx);
        return true;
    case MS_SLOT_DNB:
        mnb_ui_render(&app->ui.dnb, &app->eng.dnb);
        if (!app->ui.dnb.gfx.dirty) return false;
        *dx0 = app->ui.dnb.gfx.dx0; *dy0 = app->ui.dnb.gfx.dy0;
        *dw = (uint16_t)(app->ui.dnb.gfx.dx1 - app->ui.dnb.gfx.dx0);
        *dh = (uint16_t)(app->ui.dnb.gfx.dy1 - app->ui.dnb.gfx.dy0);
        mnb_gfx_clear_dirty(&app->ui.dnb.gfx);
        return true;
    case MS_SLOT_AMBIENT:
        mab_ui_render(&app->ui.ambient, &app->eng.ambient);
        if (!app->ui.ambient.gfx.dirty) return false;
        *dx0 = app->ui.ambient.gfx.dx0; *dy0 = app->ui.ambient.gfx.dy0;
        *dw = (uint16_t)(app->ui.ambient.gfx.dx1 - app->ui.ambient.gfx.dx0);
        *dh = (uint16_t)(app->ui.ambient.gfx.dy1 - app->ui.ambient.gfx.dy0);
        mab_gfx_clear_dirty(&app->ui.ambient.gfx);
        return true;
    case MS_SLOT_ACID:
        mna_ui_render(&app->ui.acid, &app->eng.acid);
        if (!app->ui.acid.gfx.dirty) return false;
        *dx0 = app->ui.acid.gfx.dx0; *dy0 = app->ui.acid.gfx.dy0;
        *dw = (uint16_t)(app->ui.acid.gfx.dx1 - app->ui.acid.gfx.dx0);
        *dh = (uint16_t)(app->ui.acid.gfx.dy1 - app->ui.acid.gfx.dy0);
        mna_gfx_clear_dirty(&app->ui.acid.gfx);
        return true;
    case MS_SLOT_HOP:
        mhp_ui_render(&app->ui.hop, &app->eng.hop);
        if (!app->ui.hop.gfx.dirty) return false;
        *dx0 = app->ui.hop.gfx.dx0; *dy0 = app->ui.hop.gfx.dy0;
        *dw = (uint16_t)(app->ui.hop.gfx.dx1 - app->ui.hop.gfx.dx0);
        *dh = (uint16_t)(app->ui.hop.gfx.dy1 - app->ui.hop.gfx.dy0);
        mhp_gfx_clear_dirty(&app->ui.hop.gfx);
        return true;
    case MS_SLOT_TRAP:
        mtr_ui_render(&app->ui.trap, &app->eng.trap);
        if (!app->ui.trap.gfx.dirty) return false;
        *dx0 = app->ui.trap.gfx.dx0; *dy0 = app->ui.trap.gfx.dy0;
        *dw = (uint16_t)(app->ui.trap.gfx.dx1 - app->ui.trap.gfx.dx0);
        *dh = (uint16_t)(app->ui.trap.gfx.dy1 - app->ui.trap.gfx.dy0);
        mtr_gfx_clear_dirty(&app->ui.trap.gfx);
        return true;
    case MS_SLOT_DUB:
        mdb_ui_render(&app->ui.dub, &app->eng.dub);
        if (!app->ui.dub.gfx.dirty) return false;
        *dx0 = app->ui.dub.gfx.dx0; *dy0 = app->ui.dub.gfx.dy0;
        *dw = (uint16_t)(app->ui.dub.gfx.dx1 - app->ui.dub.gfx.dx0);
        *dh = (uint16_t)(app->ui.dub.gfx.dy1 - app->ui.dub.gfx.dy0);
        mdb_gfx_clear_dirty(&app->ui.dub.gfx);
        return true;
    case MS_SLOT_WAVE:
        mwv_ui_render(&app->ui.wave, &app->eng.wave);
        if (!app->ui.wave.gfx.dirty) return false;
        *dx0 = app->ui.wave.gfx.dx0; *dy0 = app->ui.wave.gfx.dy0;
        *dw = (uint16_t)(app->ui.wave.gfx.dx1 - app->ui.wave.gfx.dx0);
        *dh = (uint16_t)(app->ui.wave.gfx.dy1 - app->ui.wave.gfx.dy0);
        mwv_gfx_clear_dirty(&app->ui.wave.gfx);
        return true;
    case MS_SLOT_CHIP:
        mch_ui_render(&app->ui.chip, &app->eng.chip);
        if (!app->ui.chip.gfx.dirty) return false;
        *dx0 = app->ui.chip.gfx.dx0; *dy0 = app->ui.chip.gfx.dy0;
        *dw = (uint16_t)(app->ui.chip.gfx.dx1 - app->ui.chip.gfx.dx0);
        *dh = (uint16_t)(app->ui.chip.gfx.dy1 - app->ui.chip.gfx.dy0);
        mch_gfx_clear_dirty(&app->ui.chip.gfx);
        return true;
    default: return false;
    }
}

bool ms_app_is_screensaver(const ms_app_t *app)
{
    if (!app || app->mode != MS_MODE_APP) return false;
    switch (app->active_slot) {
    case MS_SLOT_TECHNO: return app->ui.techno.page == MTN_PAGE_SCREENSAVER;
    case MS_SLOT_HOUSE: return app->ui.house.page == MHS_PAGE_SCREENSAVER;
    case MS_SLOT_DNB: return app->ui.dnb.page == MNB_PAGE_SCREENSAVER;
    case MS_SLOT_AMBIENT: return app->ui.ambient.page == MAB_PAGE_SCREENSAVER;
    case MS_SLOT_ACID: return app->ui.acid.page == MNA_PAGE_SCREENSAVER;
    case MS_SLOT_HOP: return app->ui.hop.page == MHP_PAGE_SCREENSAVER;
    case MS_SLOT_TRAP: return app->ui.trap.page == MTR_PAGE_SCREENSAVER;
    case MS_SLOT_DUB: return app->ui.dub.page == MDB_PAGE_SCREENSAVER;
    case MS_SLOT_WAVE: return app->ui.wave.page == MWV_PAGE_SCREENSAVER;
    case MS_SLOT_CHIP: return app->ui.chip.page == MCH_PAGE_SCREENSAVER;
    default: return false;
    }
}
