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

bool ms_hal_audio_start(ms_audio_cb_t cb, uint32_t sr, uint32_t bs, void *u) { (void)cb; (void)sr; (void)bs; (void)u; return true; }
void ms_hal_audio_stop(void) {}
void ms_hal_audio_set_muted(bool muted) { g_sim_muted = muted; }
uint32_t ms_hal_audio_sample_rate(void) { return 44118u; }
bool ms_hal_input_poll(ms_input_event_t *out_evt) { (void)out_evt; return false; }
void ms_hal_led_set_level(uint16_t led_id, uint8_t level) { (void)led_id; (void)level; }
uint16_t *ms_hal_display_framebuffer(void) { return g_sim_fb; }
void ms_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h) { (void)x; (void)y; (void)w; (void)h; }
bool ms_hal_midi_send(ms_midi_port_t port, const uint8_t *data, size_t len) { (void)port; (void)data; (void)len; return true; }
size_t ms_hal_midi_recv(ms_midi_port_t port, uint8_t *buf, size_t max_len) { (void)port; (void)buf; (void)max_len; return 0u; }
uint32_t ms_hal_time_us(void) { return g_sim_us; }
uint8_t ms_hal_cpu_load_pct(void) { return 15u; }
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

        ms_app_on_button(&g_app, 1u, true);
        ms_app_on_button(&g_app, 1u, false);
        ms_app_audio_process(&g_app, audio, 256u);
        for (int i = 0; i < 512; ++i) assert(isfinite(audio[i]));
        ms_app_update_leds(&g_app);
        ms_app_service(&g_app, 20u, g_sim_us);
        (void)ms_app_render(&g_app, &dx0, &dy0, &dw, &dh);

        ms_app_on_button(&g_app, 8u, true);
        ms_app_on_button(&g_app, 7u, true);
        ms_app_service(&g_app, 520u, g_sim_us + 520000u);
        assert(g_app.mode == MS_MODE_LAUNCHER);
    }

    ms_meta_t meta;
    assert(ms_app_meta_load(&meta));
    assert(meta.magic == MS_META_MAGIC);
    assert(meta.last_instrument == MS_SLOT_COUNT - 1);

    printf("ALL MOONSUITE 10 (10-IN-1) HOST TESTS PASSED!\n");
    return 0;
}
