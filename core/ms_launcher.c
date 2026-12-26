#include "ms/ms_app.h"
#include "ms_hal.h"
#include "mtn/ui.h"

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | ((b) >> 3)))
#define COL_BG      RGB565(8, 10, 20)
#define COL_HEADER  RGB565(18, 22, 42)
#define COL_CARD    RGB565(16, 20, 34)
#define COL_CARD_HI RGB565(26, 34, 56)
#define COL_DIM     RGB565(120, 132, 160)
#define COL_WHITE   0xFFFFu

typedef struct {
    const char *title;
    const char *sub;
    uint16_t    accent;
} ms_card_info_t;

static const ms_card_info_t k_cards[MS_SLOT_COUNT] = {
    { "1 TECHNO", "DETROIT 909", RGB565(255, 48, 48) },
    { "2 HOUSE", "90S PIANO", RGB565(255, 168, 32) },
    { "3 DNB", "174 BREAKS", RGB565(40, 255, 160) },
    { "4 AMBIENT", "SPACE DRONE", RGB565(40, 240, 220) },
    { "5 ACID", "303 RAVE", RGB565(56, 255, 72) },
    { "6 HOP", "BOOM-BAP", RGB565(255, 224, 64) },
    { "7 TRAP", "808 DRILL", RGB565(64, 255, 96) },
    { "8 DUB", "RAGGA SOUND", RGB565(255, 200, 32) },
    { "9 WAVE", "80S OUTRUN", RGB565(0, 240, 255) },
    { "0 CHIP", "8-BIT NES", RGB565(255, 64, 184) }
};

void ms_launcher_init(ms_launcher_t *l, uint16_t *fb, uint8_t initial_sel)
{
    l->active = true;
    l->selected = (initial_sel < MS_SLOT_COUNT) ? initial_sel : 0u;
    l->anim_ms = 0u;
    l->anim_frame = 0u;
    l->needs_redraw = true;
    l->dirty = true;
    l->fb = fb;
}

void ms_launcher_service(ms_launcher_t *l, uint32_t dt_ms)
{
    if (!l || !l->active) return;
    l->anim_ms += dt_ms;
    if (l->anim_ms >= 200u) {
        l->anim_ms = 0u;
        l->anim_frame++;
        l->needs_redraw = true;
    }
}

void ms_launcher_render(ms_launcher_t *l, const ms_meta_t *meta)
{
    (void)meta;
    if (!l || !l->active || !l->fb || !l->needs_redraw) return;

    mtn_gfx_t g;
    mtn_gfx_init(&g, l->fb);
    mtn_gfx_fill_rect(&g, 0u, 0u, MS_DISP_W, MS_DISP_H, COL_BG);

    mtn_gfx_fill_rect(&g, 0u, 0u, MS_DISP_W, 21u, COL_HEADER);
    mtn_gfx_draw_text(&g, 8u, 6u, "MOONSUITE 10", COL_WHITE, COL_HEADER, 1u);
    mtn_gfx_draw_text(&g, 174u, 6u, "10-IN-1", k_cards[0].accent, COL_HEADER, 1u);

    for (uint8_t i = 0u; i < MS_SLOT_COUNT; ++i) {
        uint16_t col = (uint16_t)(i & 1u);
        uint16_t row = (uint16_t)(i >> 1u);
        uint16_t x = (uint16_t)(6u + col * 116u);
        uint16_t y = (uint16_t)(24u + row * 38u);
        uint16_t w = 112u;
        uint16_t h = 35u;
        bool sel = (i == l->selected);
        uint16_t bg = sel ? COL_CARD_HI : COL_CARD;
        uint16_t bd = sel ? k_cards[i].accent : RGB565(48, 56, 80);

        mtn_gfx_fill_rect(&g, x, y, w, h, bg);
        mtn_gfx_draw_rect(&g, x, y, w, h, bd);
        if (sel) {
            mtn_gfx_draw_rect(&g, (uint16_t)(x + 1u), (uint16_t)(y + 1u), (uint16_t)(w - 2u), (uint16_t)(h - 2u), bd);
        }
        /* Animated color accent bar on left edge of each compact 10-in-1 tile */
        uint16_t bar_c = (sel && (l->anim_frame & 1u)) ? COL_WHITE : k_cards[i].accent;
        mtn_gfx_fill_rect(&g, (uint16_t)(x + 3u), (uint16_t)(y + 4u), 4u, (uint16_t)(h - 8u), bar_c);
        mtn_gfx_draw_text(&g, (uint16_t)(x + 11u), (uint16_t)(y + 5u),
                                k_cards[i].title, sel ? COL_WHITE : k_cards[i].accent, bg, 1u);
        mtn_gfx_draw_text(&g, (uint16_t)(x + 11u), (uint16_t)(y + 20u),
                                k_cards[i].sub, sel ? k_cards[i].accent : COL_DIM, bg, 1u);
    }

    mtn_gfx_fill_rect(&g, 0u, 218u, MS_DISP_W, 22u, COL_HEADER);
    mtn_gfx_draw_text(&g, 6u, 225u, "KEYS 1-10/ENC:OPEN HOME+GLO:EXIT", COL_DIM, COL_HEADER, 1u);

    l->needs_redraw = false;
    l->dirty = true;
}
