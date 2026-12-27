#undef NDEBUG
#include "ms/ms_app.h"
#include "ms_hal.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SIM_FL_BASE 0x097000u
#define SIM_FL_SIZE (0x0E0000u - 0x097000u)

static uint8_t  g_sim_flash[SIM_FL_SIZE];
static uint16_t g_sim_fb[MS_DISP_W * MS_DISP_H];
static bool     g_sim_muted = false;
static uint32_t g_sim_us = 1000000u;

/* Captured USB MIDI SysEx packets for end-to-end mixlog extraction verification! */
static uint8_t  g_syx_pkts[64][64];
static size_t   g_syx_lens[64];
static uint32_t g_syx_count = 0u;

bool ms_hal_audio_start(ms_audio_cb_t cb, uint32_t sr, uint32_t bs, void *u) { (void)cb; (void)sr; (void)bs; (void)u; return true; }
void ms_hal_audio_stop(void) {}
void ms_hal_audio_set_muted(bool muted) { g_sim_muted = muted; }
uint32_t ms_hal_audio_sample_rate(void) { return 44118u; }
bool ms_hal_input_poll(ms_input_event_t *out_evt) { (void)out_evt; return false; }
void ms_hal_led_set_level(uint16_t led_id, uint8_t level) { (void)led_id; (void)level; }
uint16_t *ms_hal_display_framebuffer(void) { return g_sim_fb; }
void ms_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h) { (void)x; (void)y; (void)w; (void)h; }
bool ms_hal_midi_send(ms_midi_port_t port, const uint8_t *data, size_t len)
{
    (void)port;
    if (data && len >= 2u && data[0] == 0xF0u && data[len - 1u] == 0xF7u && g_syx_count < 64u && len <= 64u) {
        memcpy(g_syx_pkts[g_syx_count], data, len);
        g_syx_lens[g_syx_count] = len;
        g_syx_count++;
    }
    return true;
}
size_t ms_hal_midi_recv(ms_midi_port_t port, uint8_t *buf, size_t max_len) { (void)port; (void)buf; (void)max_len; return 0u; }
uint32_t ms_hal_time_us(void) { return g_sim_us; }
uint8_t ms_hal_cpu_load_pct(void) { return 28u; }
void ms_hal_get_perf(ms_hal_perf_t *out_perf)
{
    if (!out_perf) return;
    out_perf->cpu_cur_pct   = 28u;
    out_perf->cpu_peak_pct  = 41u;
    out_perf->sram_used_kb  = 372u;
    out_perf->audio_xruns   = 0u;
    out_perf->audio_blocks  = 1000u;
    out_perf->midi_tx_drops = 0u;
    out_perf->midi_rx_drops = 0u;
}
bool ms_hal_midi_consume_panic(void) { return false; }

bool ms_hal_flash_read(uint32_t addr, void *dst, size_t len)
{
    if (addr < SIM_FL_BASE || addr + len > SIM_FL_BASE + SIM_FL_SIZE) return false;
    memcpy(dst, &g_sim_flash[addr - SIM_FL_BASE], len);
    return true;
}
bool ms_hal_flash_erase4k(uint32_t addr)
{
    if ((addr & 0xFFFu) || addr < SIM_FL_BASE || addr + 4096u > SIM_FL_BASE + SIM_FL_SIZE) return false;
    memset(&g_sim_flash[addr - SIM_FL_BASE], 0xFF, 4096u);
    return true;
}
bool ms_hal_flash_write(uint32_t addr, const void *src, size_t len)
{
    if (addr < SIM_FL_BASE || addr + len > SIM_FL_BASE + SIM_FL_SIZE) return false;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0u; i < len; ++i) g_sim_flash[addr - SIM_FL_BASE + i] &= s[i];
    return true;
}

static ms_app_t g_app;

int main(void)
{
    memset(g_sim_flash, 0xFF, sizeof(g_sim_flash));
    printf("sizeof(ms_engine_union_t) = %zu B\n", sizeof(ms_engine_union_t));
    printf("sizeof(ms_ui_union_t)     = %zu B\n", sizeof(ms_ui_union_t));
    printf("sizeof(ms_mixlog_t)       = %zu B\n", sizeof(ms_mixlog_t));
    assert(sizeof(ms_engine_union_t) <= 185000u);
    assert(sizeof(ms_ui_union_t) <= 1024u);

    ms_app_init(&g_app, g_sim_fb, 44118u);
    assert(g_app.mode == MS_MODE_LAUNCHER);

    uint16_t dx0, dy0, dw, dh;
    assert(ms_app_render(&g_app, &dx0, &dy0, &dw, &dh));
    assert(dw == 240u && dh == 240u);

    float audio[512];
    for (int sl = 0; sl < MS_SLOT_COUNT; ++sl) {
        ms_app_launch_slot(&g_app, (ms_slot_id_t)sl);
        assert(g_app.mode == MS_MODE_APP);
        assert(!g_sim_muted);
        assert(ms_app_save_active(&g_app));

        /* Start playback, trigger CHOP key + variation + volume change -> all logged! */
        ms_app_on_button(&g_app, 1u, true);
        ms_app_on_button(&g_app, 1u, false);
        ms_app_on_key(&g_app, 0u, true);
        ms_app_on_key(&g_app, 0u, false);
        ms_app_on_encoder(&g_app, 0u, -3);
        ms_app_audio_process(&g_app, audio, 256u);
        for (int i = 0; i < 512; ++i) assert(isfinite(audio[i]));
        ms_app_update_leds(&g_app);
        ms_app_service(&g_app, 20u, g_sim_us);
        (void)ms_app_render(&g_app, &dx0, &dy0, &dw, &dh);

        /* HOME+GLO 500ms flushes MixLog safely to Flash and returns to Launcher */
        ms_app_on_button(&g_app, 8u, true);
        ms_app_on_button(&g_app, 7u, true);
        ms_app_service(&g_app, 520u, g_sim_us + 520000u);
        assert(g_app.mode == MS_MODE_LAUNCHER);
    }

    uint16_t logged = ms_mixlog_total_events(&g_app.mixlog);
    printf("Logged mix & telemetry events across all 10 engines = %u\n", logged);
    assert(logged >= 40u);

    /* Simulate full reboot -> Flash log MUST survive! */
    ms_app_init(&g_app, g_sim_fb, 44118u);
    assert(ms_mixlog_total_events(&g_app.mixlog) == logged);

    /* Test USB MIDI SysEx Live Dump (MLR: F0 7D 'M' 'L' 'R' 01 F7) */
    g_syx_count = 0u;
    const uint8_t cmd_read[7] = { 0xF0u, 0x7Du, 'M', 'L', 'R', 1u, 0xF7u };
    for (size_t i = 0u; i < sizeof(cmd_read); ++i) ms_app_on_midi_byte(&g_app, cmd_read[i]);
    for (int step = 0; step < 64 && g_app.mixlog.tx_active; ++step) {
        ms_mixlog_service_tx(&g_app.mixlog);
    }
    assert(!g_app.mixlog.tx_active);
    assert(g_syx_count >= 3u);
    assert(g_syx_pkts[0][4] == 'H');                  /* Header packet */
    assert(g_syx_pkts[g_syx_count - 1u][4] == 'E');   /* End marker */
    printf("USB MIDI SysEx Dump OK: %u packets sent, 0 errors!\n", g_syx_count);

    /* Test USB MIDI SysEx Clear (MLC: F0 7D 'M' 'L' 'C' 01 F7) */
    g_syx_count = 0u;
    const uint8_t cmd_clear[7] = { 0xF0u, 0x7Du, 'M', 'L', 'C', 1u, 0xF7u };
    for (size_t i = 0u; i < sizeof(cmd_clear); ++i) ms_app_on_midi_byte(&g_app, cmd_clear[i]);
    assert(g_syx_count == 1u && g_syx_pkts[0][4] == 'K' && g_syx_pkts[0][5] == 1u);
    assert(ms_mixlog_total_events(&g_app.mixlog) == 0u);

    ms_meta_t meta;
    assert(ms_app_meta_load(&meta));
    assert(meta.magic == MS_META_MAGIC);
    assert(meta.last_instrument == MS_SLOT_COUNT - 1);

    printf("ALL MOONSUITE 10 (10-IN-1) + MIXLOG + TELEMETRY HOST TESTS PASSED!\n");
    return 0;
}
