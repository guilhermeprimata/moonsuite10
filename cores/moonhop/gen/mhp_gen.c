/* MOONHOP v2.1 — Golden-Era Boom-Bap, Dilla Microtiming, G-Funk & Jazz-Hop Generator + 32-Bar DJ Auto-Mix
 * Implements Primata Musicology Rules:
 * - RUL-HH-001: Authentic J Dilla / MPC per-role microtiming inside the beat bin (laid-back kicks & swung hats!)
 * - RUL-HH-002: Symmetrical 16-bar verse pockets, vocal-range breathing space & 1-2 beat dropouts on bar 4/8!
 * - 48 Curated Hip-Hop Progressions (8 per style x 6 styles) + 12 distinct Hip-Hop melodic/rhythmic cells
 * - Fixes Mid vs Hi similarity: Mid plays chopped jazz/soul chords, Hi plays distinct call-and-response hooks! */
#include "mhp/gen.h"
#include "mhp/dsp.h"
#include "mhp/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MHP_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MHP_STYLE_COUNT] = {
    "WEST 94", "BOOMBAP", "JAZZHOP", "LO-FI", "TRAP/DRL", "RAGGA"
};

static const uint16_t k_scale_masks[MHP_SCALE_COUNT] = {
    0x0AD5u,
    0x0AD5u ^ (1u << 8) ^ (1u << 9),
    0x05ADu,
    0x0AB5u,
    0x05B3u,
    0x018Du,
    0x04A5u
};

static const uint8_t k_scale_lens[MHP_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MHP_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 1, 4, 5, 7, 8, 10 },
    { 0, 2, 3, 7, 8, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

typedef struct {
    int8_t  roots[4];
    uint8_t qual[4]; /* 0=min7, 1=maj7, 2=dom9, 3=sus2 */
} mhp_prog_t;

/* 48 Curated Hip-Hop Chord Progressions (8 per style!) */
static const mhp_prog_t k_progs[MHP_STYLE_COUNT][8] = {
    /* 0: WEST 94 — G-Funk Dorian & P-Funk dominant bounce */
    { { { 0, 5, 0, 5 }, { 0, 2, 0, 2 } },   { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },
      { { 0, 3, 5, 7 }, { 0, 1, 2, 2 } },   { { 0, 0, 10, 5 }, { 0, 0, 1, 2 } },
      { { 0, 5, 8, 7 }, { 0, 2, 1, 2 } },   { { 0, 10, 5, 7 }, { 0, 1, 2, 2 } },
      { { 0, 2, 5, 7 }, { 0, 0, 2, 2 } },   { { 0, 7, 5, 10 }, { 0, 0, 2, 1 } } },
    /* 1: BOOMBAP — 90s East Coast dusty minor & soul chop loops */
    { { { 0, 0, 5, 5 }, { 0, 0, 0, 0 } },   { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },
      { { 0, 10, 8, 7 },{ 0, 1, 1, 2 } },   { { 0, 5, 3, 7 },  { 0, 0, 1, 2 } },
      { { 0, 8, 10, 7 },{ 0, 1, 1, 2 } },   { { 0, 3, 8, 5 },  { 0, 1, 1, 0 } },
      { { 0, 2, 8, 7 }, { 0, 0, 1, 2 } },   { { 0, 5, 10, 8 }, { 0, 0, 1, 1 } } },
    /* 2: JAZZHOP — Nujabes / Tribe / Dilla Bill Evans ii-V-I & Neo-Soul */
    { { { 2, 7, 0, 9 }, { 0, 2, 1, 0 } },   { { 0, 5, 10, 0 }, { 0, 0, 2, 0 } },
      { { 4, 9, 2, 7 }, { 0, 0, 0, 2 } },   { { 0, 9, 2, 7 },  { 1, 0, 0, 2 } },
      { { 5, 4, 2, 0 }, { 1, 0, 0, 1 } },   { { 2, 1, 0, 9 },  { 0, 2, 1, 0 } },
      { { 0, 5, 4, 9 }, { 1, 1, 0, 0 } },   { { 9, 2, 7, 0 },  { 0, 0, 2, 1 } } },
    /* 3: LO-FI — Warm dusty Maj7/m9 Rhodes nostalgic loops */
    { { { 0, 4, 9, 5 }, { 1, 0, 0, 1 } },   { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },
      { { 0, 5, 2, 7 }, { 1, 1, 0, 2 } },   { { 9, 5, 0, 7 },  { 0, 1, 1, 3 } },
      { { 2, 7, 4, 9 }, { 0, 2, 0, 0 } },   { { 0, 2, 5, 0 },  { 1, 3, 1, 1 } },
      { { 5, 7, 4, 9 }, { 1, 2, 0, 0 } },   { { 0, 7, 9, 5 },  { 1, 1, 0, 1 } } },
    /* 4: TRAP/DRL — Dark minor/Phrygian vamps */
    { { { 0, 8, 10, 0 },{ 0, 1, 1, 0 } },   { { 0, 0, 8, 7 },  { 0, 3, 1, 2 } },
      { { 0, 1, 8, 7 }, { 0, 1, 1, 2 } },   { { 0, 5, 8, 7 },  { 0, 0, 1, 2 } },
      { { 0, 0, 1, 0 }, { 0, 3, 1, 0 } },   { { 0, 8, 5, 1 },  { 0, 1, 0, 1 } },
      { { 0, 0, 8, 1 }, { 0, 3, 1, 1 } },   { { 0, 10, 8, 1 }, { 0, 1, 1, 1 } } },
    /* 5: RAGGA — Dancehall / Boom-Bap crossover riddims */
    { { { 0, 10, 5, 0 },{ 0, 1, 0, 0 } },   { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },
      { { 0, 10, 0, 10},{ 0, 1, 0, 1 } },   { { 0, 5, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 8, 5, 7 }, { 0, 1, 0, 2 } },   { { 0, 2, 10, 0 }, { 0, 3, 1, 0 } },
      { { 0, 3, 10, 5 },{ 0, 1, 1, 0 } },   { { 0, 0, 8, 7 },  { 0, 0, 1, 2 } } }
};

const char *mhp_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mhp_scale_short(uint8_t scale)  { return k_scale_short[scale % MHP_SCALE_COUNT]; }
const char *mhp_style_name(uint8_t style)   { return k_style_names[style % MHP_STYLE_COUNT]; }

bool mhp_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MHP_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mhp_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mhp_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mhp_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mhp_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

static uint8_t guard_anti_b9(uint8_t hi_note, uint8_t mid_root_pc, uint8_t mid_qual, uint8_t key_root, uint8_t scale)
{
    if (hi_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = mid_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((mid_root_pc + (mid_qual == 1u || mid_qual == 2u ? 4u : (mid_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((mid_root_pc + 7u) % 12u);
    uint8_t hpc = (uint8_t)(hi_note % 12u);
    for (int i = 0; i < 3; ++i) {
        if (((hpc + 12u - chord_pcs[i]) % 12u) == 1u) {
            uint8_t alt = mhp_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mhp_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

static bool euclid_hit(uint8_t step, uint8_t k, uint8_t n, uint8_t rot)
{
    if (n == 0u || k == 0u) return false;
    if (k >= n) return true;
    uint8_t s = (uint8_t)((step + rot) % n);
    uint32_t a = ((uint32_t)s * (uint32_t)k) / (uint32_t)n;
    uint32_t b = ((uint32_t)(s + 1u) * (uint32_t)k) / (uint32_t)n;
    return b > a;
}

/* ==================== LIVE HARMONY ANALYZER ==================== */

void mhp_analyze_harmony(const mhp_project_t *proj, mhp_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mhp_scene_t *sc = &proj->scenes[proj->active_scene % MHP_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MHP_TRK_BASS].length ? proj->tracks[MHP_TRK_BASS].length : 16u;
    uint8_t mlen = proj->tracks[MHP_TRK_MID].length  ? proj->tracks[MHP_TRK_MID].length  : 16u;
    uint8_t hlen = proj->tracks[MHP_TRK_HI].length   ? proj->tracks[MHP_TRK_HI].length   : 16u;

    for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mhp_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mhp_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mhp_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MHP_SCALE_COUNT;
        const mhp_prog_t *pr = &k_progs[proj->style % MHP_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b]  = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root  = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MHP_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MHP_SCALE_COUNT; ++sc_id) {
            uint16_t mask = k_scale_masks[sc_id];
            int32_t score = 0;
            for (uint8_t pc = 0u; pc < 12u; ++pc) {
                uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                if (mask & (1u << rel)) {
                    int32_t mult = (rel == 0u) ? 5 : ((rel == 7u) ? 4 : ((rel == 3u || rel == 4u) ? 3 : 2));
                    score += (int32_t)pc_hist[pc] * mult;
                } else {
                    score -= (int32_t)pc_hist[pc] * 4;
                }
            }
            if (sc_id < 4u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MHP_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) { best_score = score; best_root = r; best_scale = sc_id; }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mhp_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) { max_w = bar_hist[b][pc]; broot = pc; }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mhp_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mhp_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mhp_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;
        else                  out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== AUTHENTIC HIP-HOP / DILLA / BOOM-BAP GENERATORS ==================== */

static void build_drums_pattern(mhp_scene_t *sc, uint8_t len, mhp_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mhp_rng_next(rng) % 3u);
    uint8_t euclid_k = (uint8_t)(3u + (mhp_rng_next(rng) % 5u));
    uint8_t euclid_rot = (uint8_t)(mhp_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask  = 0u;
        uint8_t acc   = 0u;
        uint8_t vel   = 96u;
        int8_t  micro = 0;

        switch (style) {
        case MHP_STYLE_WESTCOAST: /* 94 G-Funk: heavy kick 0, 7, 10; crisp clap+snare 4, 12; funky 8th hats */
            if (p == 0u || (var != 2u && p == 7u) || p == 10u || (var == 2u && p == 2u)) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MHP_DRUM_BIT_SNARE | MHP_DRUM_BIT_CLAP); acc |= MHP_DRUM_BIT_SNARE; micro = 1; }
            if ((p & 1u) == 0u) { mask |= MHP_DRUM_BIT_CH; vel = ((p & 3u) == 0u) ? 92u : 74u; micro = 2; }
            if (p == 14u && (bar & 1u)) { mask |= MHP_DRUM_BIT_OH; vel = 86u; }
            break;

        case MHP_STYLE_BOOMBAP: /* Golden Era Boom-Bap + Dilla beat-bin microtiming (RUL-HH-001!) */
            if (var == 0u && (p == 0u || p == 3u || p == 8u || p == 10u)) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; micro = (p == 3u || p == 10u) ? 3 : 0; }
            else if (var == 1u && (p == 0u || p == 7u || p == 10u)) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; micro = (p == 7u) ? 4 : 0; }
            else if (var == 2u && (p == 0u || p == 6u || p == 8u || (p == 14u && (bar & 1u)))) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; micro = 2; }
            if (p == 4u || p == 12u) {
                mask |= MHP_DRUM_BIT_SNARE; acc |= MHP_DRUM_BIT_SNARE;
                /* Research S10: beat 2 snare slightly more laid-back than beat 4! */
                micro = (p == 4u) ? 3 : 1;
            }
            if ((p & 1u) == 0u) { mask |= MHP_DRUM_BIT_CH; vel = ((p & 3u) == 0u) ? 90u : 70u; micro = 3; }
            if (p == 11u && mhp_rng_unif(rng) < 0.50f + 0.25f * c) { mask |= MHP_DRUM_BIT_RIM; vel = 54u; micro = 2; } /* Ghost snare */
            if (p == 14u && (bar & 1u)) { mask |= MHP_DRUM_BIT_OH; vel = 80u; }
            break;

        case MHP_STYLE_JAZZHOP: /* Nujabes / Tribe Jazz-Hop: warm swung pocket + soft brush ghosts */
            if (p == 0u || p == 8u || (p == 11u && mhp_rng_unif(rng) < 0.65f)) { mask |= MHP_DRUM_BIT_KICK; micro = (p == 11u) ? 4 : 0; }
            if (p == 4u || p == 12u) { mask |= MHP_DRUM_BIT_SNARE; acc |= MHP_DRUM_BIT_SNARE; micro = (p == 4u) ? 3 : 1; }
            if (p == 0u || p == 4u || p == 6u || p == 8u || p == 12u || p == 14u) { mask |= MHP_DRUM_BIT_CH; vel = 76u; micro = 3; }
            if (p == 14u && (bar & 1u)) { mask |= MHP_DRUM_BIT_OH; vel = 74u; }
            if (p == 7u || p == 15u) { if (mhp_rng_unif(rng) < 0.48f + 0.30f * c) { mask |= MHP_DRUM_BIT_RIM; vel = 50u; micro = 3; } }
            break;

        case MHP_STYLE_LOFI: /* J Dilla / SP-303 Drunk Beat-Bin Lo-Fi (RUL-HH-001!) */
            if (p == 0u || p == 7u || p == 10u) { mask |= MHP_DRUM_BIT_KICK; micro = (p == 0u) ? 0 : 5; } /* Signature laid-back Dilla kicks! */
            if (p == 4u || p == 12u) { mask |= MHP_DRUM_BIT_SNARE; micro = (p == 4u) ? 4 : 2; vel = 94u; }
            if ((p & 1u) == 0u && mhp_rng_unif(rng) < 0.88f) { mask |= MHP_DRUM_BIT_CH; vel = 68u; micro = 4; }
            if (p == 15u && (bar & 1u)) { mask |= MHP_DRUM_BIT_RIM; vel = 52u; micro = 4; }
            break;

        case MHP_STYLE_TRAP: /* Half-time Trap/Drill crossover with 1/32 hi-hat ratchets! */
            if (p == 0u || p == 6u || (p == 10u && mhp_rng_unif(rng) < 0.78f)) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; }
            if (p == 8u) { mask |= (MHP_DRUM_BIT_SNARE | MHP_DRUM_BIT_CLAP); acc |= MHP_DRUM_BIT_SNARE; }
            if ((p & 1u) == 0u) { mask |= MHP_DRUM_BIT_CH; vel = 78u; }
            if ((p == 7u && (bar & 1u) == 0u) || (p == 14u && (bar & 1u) == 1u)) {
                mask |= MHP_DRUM_BIT_CH; acc |= (1u << 6); vel = 80u;
            }
            if (p == 12u && mhp_rng_unif(rng) < 0.50f) { mask |= MHP_DRUM_BIT_OH; }
            break;

        default: /* MHP_STYLE_RAGGADUB: Tresillo 3+3+2 Dancehall / Bounce */
            if (p == 0u || p == 4u || p == 8u || p == 12u) { mask |= MHP_DRUM_BIT_KICK; acc |= MHP_DRUM_BIT_KICK; }
            if (p == 3u || p == 6u || p == 11u || p == 14u) { mask |= MHP_DRUM_BIT_RIM; acc |= MHP_DRUM_BIT_RIM; micro = 2; }
            if (p == 4u || p == 12u) mask |= MHP_DRUM_BIT_CLAP;
            if ((p & 1u) == 0u) { mask |= MHP_DRUM_BIT_CH; vel = 76u; }
            break;
        }

        if (c > 0.14f && (acc >> 6) == 0u) {
            if (c > 0.48f && euclid_hit(p, euclid_k, 16u, euclid_rot) && mhp_rng_unif(rng) < (c - 0.32f) * 0.45f) {
                mask |= MHP_DRUM_BIT_RIM; vel = 62u;
            }
            int dv = (int)(mhp_rng_gauss_approx(rng) * (5.0f + 14.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 42 ? 42 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }

    /* RUL-HH-002: Bar-4 Hip-Hop Turnaround (either classic 1-2 beat rhythmic dropout or MPC fill!) */
    uint8_t ft = (uint8_t)(mhp_rng_next(rng) % 4u);
    if (ft == 0u) {
        /* Classic 1-beat Boom-Bap Dropout on beat 4 before bar 1 head-nod! */
        sc->drums[60].mask = MHP_DRUM_BIT_SNARE; sc->drums[60].vel = 112u;
        sc->drums[61].mask = 0u; sc->drums[62].mask = 0u; sc->drums[63].mask = 0u;
    } else if (ft == 1u) {
        sc->drums[61].mask |= MHP_DRUM_BIT_SNARE; sc->drums[61].vel = 72u;
        sc->drums[62].mask |= MHP_DRUM_BIT_SNARE; sc->drums[62].vel = 96u;
        sc->drums[63].mask |= (MHP_DRUM_BIT_SNARE | MHP_DRUM_BIT_CLAP); sc->drums[63].vel = 116u;
    } else if (ft == 2u) {
        sc->drums[62].mask |= MHP_DRUM_BIT_KICK;  sc->drums[62].vel = 102u;
        sc->drums[63].mask |= MHP_DRUM_BIT_RIM;   sc->drums[63].vel = 96u;
    } else {
        sc->drums[60].mask |= MHP_DRUM_BIT_RIM;   sc->drums[60].vel = 82u;
        sc->drums[62].mask |= MHP_DRUM_BIT_CLAP;  sc->drums[62].vel = 104u;
        sc->drums[63].mask |= MHP_DRUM_BIT_OH;    sc->drums[63].vel = 90u;
    }
    (void)len;
}

static void build_bass_pattern(mhp_scene_t *sc, const mhp_harmony_ctx_t *h, mhp_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;

    /* 1-bar relative bass interval motif so all 4 bars sound unified and musical! */
    int8_t b_iv[16];
    for (uint8_t p = 0u; p < 16u; ++p) {
        b_iv[p] = 0;
        if (p == 10u && mhp_rng_unif(rng) < 0.45f + 0.25f * c) b_iv[p] = 7;
        else if (p >= 13u && mhp_rng_unif(rng) < 0.55f) b_iv[p] = (mhp_rng_next(rng) & 1u) ? 10 : 7;
        else if (style == MHP_STYLE_JAZZHOP && p == 4u) b_iv[p] = 3;
        else if (style == MHP_STYLE_JAZZHOP && p == 8u) b_iv[p] = 7;
    }

    for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u);

        bool kick_hit = (sc->drums[s].mask & MHP_DRUM_BIT_KICK) != 0u;
        bool place = (p == 0u) || (kick_hit && mhp_rng_unif(rng) < (0.88f - 0.16f * c));
        if (!place && (p == 6u || p == 10u || p == 14u) && mhp_rng_unif(rng) < (0.18f + 0.42f * c)) place = true;
        if (!place && style == MHP_STYLE_JAZZHOP && (p & 3u) == 0u) place = true;
        if (!place) continue;

        int n = (int)base_midi + (int)b_iv[p];
        bool slide = ((style == MHP_STYLE_WESTCOAST || style == MHP_STYLE_TRAP) && p >= 10u && mhp_rng_unif(rng) < 0.35f + 0.30f * c);
        uint8_t note = mhp_quantize_to_scale((uint8_t)n, h->root_pc, h->scale);
        while (note > 46u) note = (uint8_t)(note - 12u);

        sc->bass[s].note     = note;
        sc->bass[s].vel      = (uint8_t)(98u + (p == 0u ? 18u : 0u));
        sc->bass[s].flags    = (uint8_t)(1u | (slide ? 2u : 0u) | (p == 0u ? 4u : 0u));
        sc->bass[s].gate_len = (style == MHP_STYLE_TRAP) ? 4u : 2u;
    }
}

static void build_mid_pattern(mhp_scene_t *sc, const mhp_harmony_ctx_t *h, mhp_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mhp_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        uint8_t voicing = MHP_CHORD_MIN7_A;
        if (qual == 1u)      voicing = MHP_CHORD_MAJ7_A;
        else if (qual == 2u) voicing = MHP_CHORD_DOM9;
        else if (qual == 3u) voicing = MHP_CHORD_SUS2;
        else                 voicing = (bar & 1u) ? MHP_CHORD_MIN7_B : MHP_CHORD_MIN7_A;
        if ((style == MHP_STYLE_JAZZHOP || style == MHP_STYLE_BOOMBAP) && bar == 2u && c > 0.25f) {
            voicing = MHP_CHORD_QUARTAL;
        }

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 4u;

            if (style == MHP_STYLE_WESTCOAST) {
                if (arch == 0u)      hit = (p == 0u || p == 6u || (p == 14u && (bar & 1u)));
                else if (arch == 1u) hit = (p == 0u || p == 3u || p == 10u);
                else if (arch == 2u) hit = (p == 2u || p == 6u || p == 12u);
                else                 hit = (p == 0u || p == 10u || p == 14u);
                glen = (p == 0u) ? 4u : 2u;
            } else if (style == MHP_STYLE_BOOMBAP) {
                /* Dusty chopped vinyl sample stabs with 2-bar call-and-response */
                if (arch == 0u)      hit = ((bar & 1u) == 0u) ? (p == 0u || p == 6u) : (p == 2u || p == 11u);
                else if (arch == 1u) hit = (p == 0u || p == 4u || (p == 10u && mhp_rng_unif(rng) < 0.65f));
                else if (arch == 2u) hit = (p == 0u || p == 3u || p == 8u);
                else                 hit = (p == 0u || p == 6u || p == 12u);
                glen = (p == 0u || p == 8u) ? 4u : 2u;
            } else if (style == MHP_STYLE_JAZZHOP) {
                if (arch == 0u)      hit = (p == 0u || p == 10u || (p == 14u && (bar & 1u)));
                else if (arch == 1u) hit = (p == 0u || p == 6u || p == 12u);
                else                 hit = (p == 2u || p == 8u || p == 14u);
                glen = (p == 14u) ? 3u : 6u;
            } else if (style == MHP_STYLE_TRAP) {
                hit = (p == 0u) || (arch == 1u && p == 6u);
                glen = (arch == 1u) ? 4u : 10u;
            } else if (style == MHP_STYLE_RAGGADUB) {
                hit = (p == 2u || p == 6u || p == 10u || p == 14u);
                glen = 1u;
            } else { /* LOFI */
                if (arch == 0u)      { hit = (p == 0u || p == 8u); glen = 7u; }
                else if (arch == 1u) { hit = (p == 0u || p == 10u); glen = 6u; }
                else                 { hit = (p == 0u); glen = 11u; }
            }

            if (!hit && (p == 3u || p == 14u) && mhp_rng_unif(rng) < c * 0.20f) { hit = true; glen = 2u; }
            if (!hit) continue;

            sc->mid[s].note     = root_midi;
            sc->mid[s].vel      = (uint8_t)(74u + (p == 0u ? 14u : 0u));
            sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
            sc->mid[s].gate_len = glen;
        }
    }
}

static void build_hi_pattern(mhp_scene_t *sc, const mhp_harmony_ctx_t *h, mhp_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MHP_SCALE_COUNT];
    uint8_t contour = (uint8_t)(mhp_rng_next(rng) % 8u);
    uint8_t rhy_id  = (uint8_t)(mhp_rng_next(rng) % 12u);

    /* 8 Distinct Hip-Hop Hook Contours (G-Funk portamento whistle, Jazz flute, Boom-Bap horn, Lo-Fi bell) */
    static const int8_t k_contours[8][6] = {
        { 4, 3, 2, 0, 2, 4 }, /* G-Funk West Coast Whistle Glide */
        { 0, 2, 4, 5, 4, 2 }, /* Soulful Ascending Flute */
        { 0, 4, 3, 2, 0, 2 }, /* Boom-Bap Brass Call-and-Response */
        { 2, 4, 6, 4, 2, 0 }, /* Jazz-Hop Broken 9th Phrase */
        { 4, 2, 1, 0, 2, 0 }, /* Lo-Fi Nostalgic Music-Box */
        { 0, 2, 3, 4, 2, 0 }, /* Pentatonic Head-Nod Riff */
        { 0, 1, 0, 4, 3, 0 }, /* Dark Trap/Drill Bell */
        { 2, 0, 4, 2, 5, 4 }  /* Ragga / Bounce Syncopated Hook */
    };

    /* 12 Interlocked Call-and-Response Rhythms (explicitly occupying gaps between Mid chords for RUL-HH-002!) */
    static const uint8_t k_rhy[12][6] = {
        { 2u, 6u, 10u, 14u, 255u, 255u }, /* Offbeat Answer */
        { 8u, 10u, 12u, 14u, 255u, 255u}, /* Second-Half Bar Call (leaves beats 1-2 open for flow!) */
        { 0u, 3u,  6u, 11u,  14u, 255u }, /* G-Funk Syncopated Whistle */
        { 4u, 7u, 10u, 14u, 255u, 255u }, /* Backbeat Horn Answer */
        { 2u, 5u,  8u, 14u, 255u, 255u }, /* Tresillo Groove Hook */
        { 1u, 6u, 11u, 15u, 255u, 255u }, /* Jazz-Hop Syncopated Pickup */
        { 0u, 6u, 10u, 255u, 255u, 255u}, /* Sparse Vocal Pocket Bell */
        { 3u, 6u, 12u, 14u, 255u, 255u }, /* Boom-Bap Sample Chop Echo */
        { 6u, 9u, 12u, 14u, 255u, 255u }, /* Dotted-8th Melodic Answer */
        { 0u, 4u,  8u, 14u, 255u, 255u }, /* Lo-Fi Gentle Pluck */
        { 2u, 8u, 11u, 14u, 255u, 255u }, /* Laid-Back Soul Hook */
        { 4u, 8u, 10u, 13u,  15u, 255u }  /* Energetic Turnaround Lead */
    };

    int8_t root_deg = (int8_t)(mhp_rng_next(rng) % slen);
    uint8_t base_oct = 60u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);
        int bar_shift = (bar == 2u) ? 2 : ((bar == 1u) ? 1 : 0);

        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t p = k_rhy[rhy_id][i];
            if (p >= 16u) break;

            /* RUL-HH-002: Keep Hi sparser than Mid on odd bars for vocal pocket clarity! */
            float prob = (i == 0u) ? 0.85f : (0.54f + 0.28f * c);
            if (bar == 1u && i >= 3u) prob *= 0.62f;
            if (mhp_rng_unif(rng) > prob) continue;

            uint8_t s = (uint8_t)(bar * 16u + p);
            /* Strict anti-overlap with Mid attack: nudge by +2 steps if Mid already fires on step p */
            if ((sc->mid[s].flags & 1u) && p <= 13u) {
                p = (uint8_t)(p + 2u);
                s = (uint8_t)(bar * 16u + p);
            }

            int idx = answer_bar ? (5 - (int)i) : (int)i;
            int d = (int)root_deg + (int)k_contours[contour][idx] + bar_shift;
            while (d < 0) d += (int)slen;
            uint8_t iv = k_scale_deg[h->scale % MHP_SCALE_COUNT][(uint8_t)(d % (int)slen)];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));

            if (bar == 2u && i < 2u && note <= 64u) note = (uint8_t)(note + 12u);
            if (bar == 3u && i >= 2u) {
                note = (uint8_t)(base_oct + ((h->root_pc + ((mhp_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }
            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note < 60u) note = (uint8_t)(note + 12u);
            while (note > 76u) note = (uint8_t)(note - 12u);

            bool slide = (style == MHP_STYLE_WESTCOAST) && (i > 0u) && (mhp_rng_unif(rng) < 0.45f);
            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((i == 0u) ? 100u : (((i & 1u) == 0u) ? 84u : 68u));
            sc->hi[s].flags    = (uint8_t)(1u | (slide ? 2u : 0u));
            sc->hi[s].gate_len = (style == MHP_STYLE_WESTCOAST && slide) ? 3u : (((i & 1u) == 0u) ? 2u : 1u);
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mhp_gen_full_beat(mhp_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) proj->style = (uint8_t)(mhp_rng_next(rng) % MHP_STYLE_COUNT);
    mhp_style_t st = (mhp_style_t)(proj->style % MHP_STYLE_COUNT);

    static const uint8_t k_hiphop_roots[8] = { 0u, 2u, 3u, 5u, 7u, 8u, 9u, 10u };
    proj->root_pc = k_hiphop_roots[mhp_rng_next(rng) % 8u];

    switch (st) {
    case MHP_STYLE_WESTCOAST: proj->scale = (c > 0.65f && (mhp_rng_next(rng) & 1u)) ? MHP_SCALE_PHRYGIAN : MHP_SCALE_DORIAN;
                              proj->bpm = (uint16_t)(91u + (mhp_rng_next(rng) % 6u)); proj->swing = 56u; break;
    case MHP_STYLE_BOOMBAP:   proj->scale = (c > 0.70f) ? MHP_SCALE_HIRAJOSHI : MHP_SCALE_AEOLIAN;
                              proj->bpm = (uint16_t)(86u + (mhp_rng_next(rng) % 9u)); proj->swing = 61u; break; /* RUL-HH-001: 60-64% MPC */
    case MHP_STYLE_JAZZHOP:   proj->scale = (c > 0.65f) ? MHP_SCALE_YO_QUARTAL : MHP_SCALE_DORIAN;
                              proj->bpm = (uint16_t)(84u + (mhp_rng_next(rng) % 10u)); proj->swing = 62u; break;
    case MHP_STYLE_LOFI:      proj->scale = (mhp_rng_next(rng) & 1u) ? MHP_SCALE_MAJOR : MHP_SCALE_DORIAN;
                              proj->bpm = (uint16_t)(74u + (mhp_rng_next(rng) % 12u)); proj->swing = 63u; break;
    case MHP_STYLE_TRAP:      proj->scale = (c > 0.50f) ? MHP_SCALE_PHRYG_DOM : MHP_SCALE_PHRYGIAN;
                              proj->bpm = (uint16_t)(136u + (mhp_rng_next(rng) % 12u)); proj->swing = 50u; break;
    default:                  proj->scale = MHP_SCALE_AEOLIAN;
                              proj->bpm = (uint16_t)(90u + (mhp_rng_next(rng) % 10u)); proj->swing = 55u; break;
    }

    mhp_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    const mhp_prog_t *pr = &k_progs[st][mhp_rng_next(rng) % 8u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    static const uint8_t k_style_presets[MHP_STYLE_COUNT][4] = {
        { MHP_KIT_WESTCOAST_94, MHP_BASS_WEST_MOOG,    MHP_MID_BARK_TINE, MHP_HI_GFUNK_WHISTLE },
        { MHP_KIT_BOOMBAP_12B,  MHP_BASS_FAT_SAW,      MHP_MID_WEST_BRASS,MHP_HI_TAPE_FLUTE    },
        { MHP_KIT_JAZZ_BRUSH,   MHP_BASS_DUB_ROUND,    MHP_MID_FM_EPIANO, MHP_HI_TAPE_FLUTE    },
        { MHP_KIT_LOFI_ROOM,    MHP_BASS_PURE_SUB,     MHP_MID_DUSTY_PLUCK,MHP_HI_DREAM_PAD    },
        { MHP_KIT_CIRCUIT_808,  MHP_BASS_SUB_808_GLIDE,MHP_MID_FAT_SAW,   MHP_HI_DARK_BELL     },
        { MHP_KIT_RAGGA_DUB,    MHP_BASS_DUB_ROUND,    MHP_MID_DUB_ORGAN, MHP_HI_RAGGA_STAB    }
    };
    for (uint8_t t = 0u; t < MHP_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mhp_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MHP_NUM_PRESETS);
        if (c > 0.45f && mhp_rng_unif(rng) < (c - 0.25f)) {
            p_id = (uint8_t)(mhp_rng_next(rng) % MHP_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mhp_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mhp_scene_t *sc = &proj->scenes[proj->active_scene % MHP_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MHP_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mhp_gen_vary_track_pattern(mhp_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHP_NUM_TRACKS;

    mhp_harmony_ctx_t h;
    mhp_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mhp_scene_t *sc = &proj->scenes[proj->active_scene % MHP_NUM_SCENES];
    mhp_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.25f + 0.65f * c;
    mhp_style_t st = (mhp_style_t)(proj->style % MHP_STYLE_COUNT);

    if (track_id == MHP_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MHP_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 0u || (s & 15u) == 4u || (s & 15u) == 12u);
            if (mhp_rng_unif(rng) < (anchor ? mut_prob * 0.30f : mut_prob)) sc->drums[s] = candidate.drums[s];
        }
        if (proj->chaos < 85u) sc->drums[0].mask |= MHP_DRUM_BIT_KICK;
    } else if (track_id == MHP_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
            if (mhp_rng_unif(rng) < mut_prob) sc->bass[s] = candidate.bass[s];
        }
    } else if (track_id == MHP_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
            if (mhp_rng_unif(rng) < 0.65f + 0.30f * c) sc->mid[s] = candidate.mid[s];
        }
    } else {
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHP_MAX_STEPS; ++s) {
            if (mhp_rng_unif(rng) < 0.75f + 0.22f * c) sc->hi[s] = candidate.hi[s];
        }
    }
}

void mhp_gen_mutate_track_params(mhp_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHP_NUM_TRACKS;
    mhp_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mhp_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mhp_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MHP_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MHP_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mhp_gen_new_track_preset(mhp_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHP_NUM_TRACKS;
    mhp_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MHP_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mhp_rng_next(rng) % (MHP_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MHP_NUM_PRESETS);
    tc->preset = next;
    mhp_preset_defaults(track_id, next, tc->p);
    mhp_gen_mutate_track_params(proj, track_id, rng);
}

void mhp_gen_clear_track(mhp_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mhp_scene_t *sc = &proj->scenes[proj->active_scene % MHP_NUM_SCENES];
    switch (track_id % MHP_NUM_TRACKS) {
    case MHP_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MHP_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MHP_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== 32-BAR / 4-ARCHETYPE HIP-HOP DJ AUTO-MIX ==================== */

const char *mhp_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "GRV", "BLD", "DRP", "HOK", "SWP", "DUB", "VAR" };
    return k_ph[phase % 7u];
}

void mhp_autojam_init(mhp_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mhp_autojam_set_active(mhp_autojam_t *aj, mhp_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase     = 0u;
        for (uint8_t t = 0u; t < MHP_NUM_TRACKS; ++t) {
            aj->saved_mutes[t]    = proj->tracks[t].mute;
            aj->saved_volumes[t]  = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MHP_NUM_TRACKS; ++t) {
            proj->tracks[t].mute   = aj->saved_mutes[t];
            proj->tracks[t].volume = aj->saved_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        aj->has_snapshot    = false;
    }
}

void mhp_autojam_on_bar(mhp_autojam_t *aj, mhp_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;          /* 16-bar Verse/Hook phrasing (RUL-HH-002!) */
    uint32_t arch  = (aj->bar_count >> 4) & 3u;

    if (cycle == 0u || cycle == 8u) {
        aj->phase = (cycle == 0u) ? 0u : 3u; /* GRV / HOK */
        for (uint8_t t = 0u; t < MHP_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (cycle == 8u && mhp_rng_unif(rng) < 0.48f + 0.45f * c) {
            uint8_t t = (uint8_t)(mhp_rng_next(rng) % MHP_NUM_TRACKS);
            mhp_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 2u && arch == 1u) {
        /* Smooth Verse Pocket Fader Ride (dip Hi/Mid so beat breathes for vocals!) */
        aj->phase = 4u; /* SWP */
        proj->tracks[MHP_TRK_HI].volume  = (uint8_t)(aj->target_volumes[MHP_TRK_HI] / 2u);
        proj->tracks[MHP_TRK_MID].volume = (uint8_t)(aj->target_volumes[MHP_TRK_MID] * 2u / 3u);
    } else if (cycle == 3u) {
        aj->phase = 1u; /* BLD */
        if (c > 0.15f) {
            proj->fx.flt_mix    = (uint8_t)(28u + (uint8_t)(c * 38.0f));
            proj->fx.flt_cutoff = (arch & 1u) ? 34u : 62u;
        }
    } else if (cycle == 4u) {
        /* Bar 5: Stripped Verse Pocket (Drums + Bass + Chords, mute Hi for 4 bars!) */
        aj->phase = 4u; /* SWP */
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->tracks[MHP_TRK_HI].mute = 1u;
    } else if (cycle == 7u) {
        /* Bar 8: Classic 1-Bar Boom-Bap Beat Drop-Out + Echo Throw into Hook! */
        aj->phase = 2u; /* DRP */
        proj->tracks[MHP_TRK_HI].mute   = 0u;
        proj->tracks[MHP_TRK_BASS].mute = 1u;
        if (arch == 0u || arch == 2u) proj->tracks[MHP_TRK_DRUMS].mute = 1u;
        proj->fx.dly_mix = (uint8_t)(28u + (uint8_t)(c * 30.0f));
        proj->fx.dly_fb  = (uint8_t)(46u + (uint8_t)(c * 24.0f));
    } else if (cycle == 11u) {
        aj->phase = 5u; /* DUB */
        if (c > 0.18f) {
            proj->fx.dly_mix = (uint8_t)(24u + (uint8_t)(c * 32.0f));
            proj->fx.dly_fb  = (uint8_t)(42u + (uint8_t)(c * 26.0f));
        }
    } else if (cycle == 12u) {
        aj->phase = 6u; /* VAR */
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mhp_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mhp_rng_next(rng) % 3u));
            mhp_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        aj->phase = 1u; /* BLD */
        proj->fx.flt_mix    = (uint8_t)(34u + (uint8_t)(c * 38.0f));
        proj->fx.flt_cutoff = 64u;
        if (mhp_rng_unif(rng) < 0.42f + 0.45f * c) mhp_gen_vary_track_pattern(proj, MHP_TRK_DRUMS, rng);
    }

    for (uint8_t t = 0u; t < MHP_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
