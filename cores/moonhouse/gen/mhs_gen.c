/* MOONHOUSE v2.1 — Authentic 6-Style House & UK Garage Generator, Offbeat Bass & 32-Bar Club Auto-Mix
 * Fixes styles 2..5 (previously cloned Hip-Hop!) and implements Primata Research House Spec:
 * - 6 Authentic Styles: DEEP HSE (121), PIANO 90 (125), TECH HSE (126), SOUL HSE (120), CHICAGO (123), GARAGE (129)
 * - RUL-HSE-001: Extended m7/m9/11 parallel planing chords, syncopated stabs & 54-60% swing
 * - R-HOUSE-offbeat: Offbeat kick-bass separation & Garage 2-step displaced kicks
 * - Motif Memory (A -> A' -> B -> Turnaround) with 8 progressions/style & 12 House vocal/synth hook rhythms */
#include "mhs/gen.h"
#include "mhs/dsp.h"
#include "mhs/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MHS_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MHS_STYLE_COUNT] = {
    "DEEP HSE", "PIANO 90", "TECH HSE", "SOUL HSE", "CHICAGO", "GARAGE"
};

static const uint16_t k_scale_masks[MHS_SCALE_COUNT] = {
    0x0AD5u,
    0x0AD5u ^ (1u << 8) ^ (1u << 9),
    0x05ADu,
    0x0AB5u,
    0x05B3u,
    0x018Du,
    0x04A5u
};

static const uint8_t k_scale_lens[MHS_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MHS_SCALE_COUNT][7] = {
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
} mhs_prog_t;

/* 8 Authentic House & Garage Chord Progressions per style (48 progressions total!) */
static const mhs_prog_t k_progs[MHS_STYLE_COUNT][8] = {
    /* 0: DEEP HSE — Parallel planing m7/m9 (Dm9->Em9->Cm9, i-iv-bVII-i) */
    { { { 0, 2, 10, 0 }, { 0, 0, 0, 0 } },  { { 0, 5, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 3, 5, 10 }, { 0, 0, 0, 0 } },  { { 0, 0, 5, 7 },  { 0, 0, 0, 0 } },
      { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },  { { 0, 7, 5, 3 },  { 0, 0, 0, 0 } },
      { { 0, 2, 5, 7 },  { 0, 0, 0, 0 } },  { { 0, 8, 5, 7 },  { 0, 1, 0, 0 } } },
    /* 1: PIANO 90 — Uplifting 90s Italian/UK Piano House anthems */
    { { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },  { { 0, 3, 10, 5 }, { 0, 1, 1, 0 } },
      { { 0, 5, 8, 10 }, { 0, 0, 1, 1 } },  { { 0, 10, 5, 8 }, { 0, 1, 0, 1 } },
      { { 9, 5, 0, 7 },  { 0, 1, 1, 1 } },  { { 0, 3, 8, 10 }, { 0, 1, 1, 1 } },
      { { 0, 7, 8, 10 }, { 0, 0, 1, 1 } },  { { 2, 5, 0, 7 },  { 0, 1, 1, 2 } } },
    /* 2: TECH HSE — Minimal driving vamp & chromatic bVII/II tensions */
    { { { 0, 0, 0, 0 },  { 0, 0, 0, 0 } },  { { 0, 0, 10, 0 }, { 0, 0, 0, 0 } },
      { { 0, 0, 5, 0 },  { 0, 0, 0, 0 } },  { { 0, 10, 0, 3 }, { 0, 0, 0, 0 } },
      { { 0, 0, 7, 5 },  { 0, 0, 0, 0 } },  { { 0, 2, 0, 10 }, { 0, 0, 0, 0 } },
      { { 0, 0, 1, 0 },  { 0, 0, 3, 0 } },  { { 0, 5, 3, 0 },  { 0, 0, 0, 0 } } },
    /* 3: SOUL HSE — Gospel/Jazz Rhodes ii-V-I & Neo-Soul extensions */
    { { { 2, 7, 0, 9 },  { 0, 2, 1, 0 } },  { { 0, 5, 2, 7 },  { 1, 1, 0, 2 } },
      { { 4, 9, 2, 7 },  { 0, 0, 0, 2 } },  { { 0, 9, 5, 7 },  { 1, 0, 1, 2 } },
      { { 5, 4, 2, 0 },  { 1, 0, 0, 1 } },  { { 0, 5, 10, 7 }, { 0, 0, 1, 2 } },
      { { 2, 5, 9, 7 },  { 0, 1, 0, 2 } },  { { 0, 3, 5, 7 },  { 0, 1, 0, 2 } } },
    /* 4: CHICAGO — Classic Warehouse 80s Dorian/Minor raw vamps */
    { { { 0, 0, 5, 5 },  { 0, 0, 0, 0 } },  { { 0, 10, 0, 10 },{ 0, 1, 0, 1 } },
      { { 0, 5, 0, 7 },  { 0, 0, 0, 2 } },  { { 0, 3, 5, 0 },  { 0, 1, 0, 0 } },
      { { 0, 0, 10, 8 }, { 0, 0, 1, 1 } },  { { 0, 7, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 5, 3, 10 }, { 0, 0, 1, 1 } },  { { 0, 0, 0, 10 }, { 0, 0, 0, 1 } } },
    /* 5: GARAGE — UK 2-Step lush minor 9th & soulful bounce */
    { { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },  { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },
      { { 0, 3, 8, 10 }, { 0, 1, 1, 1 } },  { { 0, 5, 10, 8 }, { 0, 0, 1, 1 } },
      { { 2, 7, 0, 5 },  { 0, 2, 0, 0 } },  { { 0, 7, 8, 5 },  { 0, 0, 1, 0 } },
      { { 0, 2, 5, 7 },  { 0, 0, 0, 2 } },  { { 0, 10, 3, 5 }, { 0, 1, 1, 0 } } }
};

const char *mhs_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mhs_scale_short(uint8_t scale)  { return k_scale_short[scale % MHS_SCALE_COUNT]; }
const char *mhs_style_name(uint8_t style)   { return k_style_names[style % MHS_STYLE_COUNT]; }

bool mhs_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MHS_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mhs_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mhs_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mhs_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mhs_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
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
            uint8_t alt = mhs_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mhs_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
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

void mhs_analyze_harmony(const mhs_project_t *proj, mhs_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mhs_scene_t *sc = &proj->scenes[proj->active_scene % MHS_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MHS_TRK_BASS].length ? proj->tracks[MHS_TRK_BASS].length : 16u;
    uint8_t mlen = proj->tracks[MHS_TRK_MID].length  ? proj->tracks[MHS_TRK_MID].length  : 16u;
    uint8_t hlen = proj->tracks[MHS_TRK_HI].length   ? proj->tracks[MHS_TRK_HI].length   : 16u;

    for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mhs_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mhs_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mhs_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MHS_SCALE_COUNT;
        const mhs_prog_t *pr = &k_progs[proj->style % MHS_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b]  = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root  = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MHS_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MHS_SCALE_COUNT; ++sc_id) {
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
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MHS_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) {
                best_score = score; best_root = r; best_scale = sc_id;
            }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mhs_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) { max_w = bar_hist[b][pc]; broot = pc; }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mhs_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mhs_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mhs_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;
        else                  out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== AUTHENTIC HOUSE & GARAGE GENERATORS ==================== */

static void build_drums_pattern(mhs_scene_t *sc, uint8_t len, mhs_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mhs_rng_next(rng) % 3u);
    uint8_t euclid_k = (uint8_t)(4u + (mhs_rng_next(rng) % 4u));
    uint8_t euclid_rot = (uint8_t)(mhs_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc  = 0u;
        uint8_t vel  = 96u;
        int8_t  micro = 0;

        switch ((uint8_t)style) {
        case 0u: /* DEEP HSE: Warm 4x4, crisp clap 2&4, offbeat OH, subtle swung shaker/CH */
            if ((p & 3u) == 0u) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MHS_DRUM_BIT_CLAP; acc |= MHS_DRUM_BIT_CLAP; micro = 2; }
            if ((p & 3u) == 2u) { mask |= MHS_DRUM_BIT_OH; vel = 88u; micro = 2; }
            if ((p & 3u) == 1u || (p & 3u) == 3u) {
                if (var != 2u || (p & 3u) == 3u) { mask |= MHS_DRUM_BIT_CH; vel = 62u; }
            }
            if ((p == 7u || p == 14u) && (bar & 1u) && mhs_rng_unif(rng) < 0.45f) { mask |= MHS_DRUM_BIT_RIM; vel = 66u; }
            break;

        case 1u: /* PIANO 90: Driving 909 House (4x4, layered snare+clap 2&4, bright offbeat OH + 16th CH) */
            if ((p & 3u) == 0u) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MHS_DRUM_BIT_SNARE | MHS_DRUM_BIT_CLAP); acc |= MHS_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MHS_DRUM_BIT_OH; acc |= MHS_DRUM_BIT_OH; }
            if ((p & 3u) == 0u || p == 15u) { mask |= MHS_DRUM_BIT_CH; vel = 76u; }
            if (p == 14u && (bar == 1u || bar == 3u)) { mask |= MHS_DRUM_BIT_SNARE; vel = 78u; }
            break;

        case 2u: /* TECH HSE: Punchy 4x4 + Euclidean rolling percussion + tight offbeat OH */
            if ((p & 3u) == 0u) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MHS_DRUM_BIT_CLAP; acc |= MHS_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MHS_DRUM_BIT_OH; vel = 92u; }
            if ((p & 1u) == 1u) { mask |= MHS_DRUM_BIT_CH; vel = 70u; }
            if (euclid_hit(p, euclid_k, 16u, euclid_rot) && (p & 3u) != 0u) { mask |= MHS_DRUM_BIT_RIM; vel = 76u; }
            break;

        case 3u: /* SOUL HSE: Laid-back organic 4x4, warm swung ghost rims, expressive hats */
            if ((p & 3u) == 0u) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MHS_DRUM_BIT_CLAP; micro = 3; }
            if ((p & 3u) == 2u) { mask |= MHS_DRUM_BIT_OH; vel = 80u; micro = 3; }
            if ((p & 1u) == 0u || p == 7u || p == 15u) { mask |= MHS_DRUM_BIT_CH; vel = 68u; micro = 2; }
            if ((p == 3u || p == 11u || p == 14u) && mhs_rng_unif(rng) < 0.50f + 0.25f * c) { mask |= MHS_DRUM_BIT_RIM; vel = 70u; micro = 3; }
            break;

        case 4u: /* CHICAGO: Raw 808/909 classic house (4x4, raw clap, punchy 16th hats, kick pickup on 14) */
            if ((p & 3u) == 0u || (p == 14u && (bar & 1u) && var != 0u)) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MHS_DRUM_BIT_CLAP; acc |= MHS_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MHS_DRUM_BIT_OH; acc |= MHS_DRUM_BIT_OH; }
            else { mask |= MHS_DRUM_BIT_CH; vel = ((p & 1u) == 0u) ? 84u : 64u; }
            break;

        default: /* 5: GARAGE — Authentic UK 2-Step Shuffle! Displaced kick (0, 10), crisp snare 4 & 12, skippy hats */
            if (var == 0u && (p == 0u || p == 10u)) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            else if (var == 1u && (p == 0u || p == 7u || p == 10u)) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            else if (var == 2u && (p == 0u || p == 10u || (p == 14u && (bar & 1u)))) { mask |= MHS_DRUM_BIT_KICK; acc |= MHS_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MHS_DRUM_BIT_SNARE | MHS_DRUM_BIT_CLAP); acc |= MHS_DRUM_BIT_SNARE; micro = 2; }
            if (p == 2u || p == 6u || p == 10u || p == 14u) { mask |= MHS_DRUM_BIT_CH; vel = 88u; micro = 3; }
            if (p == 3u || p == 9u || p == 15u) { mask |= MHS_DRUM_BIT_CH; vel = 62u; micro = 4; }
            if (p == 14u && (bar & 1u)) { mask |= MHS_DRUM_BIT_OH; vel = 82u; }
            if (p == 7u || p == 11u) { if (mhs_rng_unif(rng) < 0.50f + 0.30f * c) { mask |= MHS_DRUM_BIT_RIM; vel = 70u; } }
            break;
        }

        if (c > 0.15f) {
            int dv = (int)(mhs_rng_gauss_approx(rng) * (5.0f + 12.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 46 ? 46 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }

    /* Bar-4 House Club Turnaround Fill */
    uint8_t ft = (uint8_t)(mhs_rng_next(rng) % 4u);
    if (ft == 0u) {
        sc->drums[61].mask |= MHS_DRUM_BIT_SNARE; sc->drums[61].vel = 74u;
        sc->drums[62].mask |= MHS_DRUM_BIT_SNARE; sc->drums[62].vel = 96u;
        sc->drums[63].mask |= (MHS_DRUM_BIT_SNARE | MHS_DRUM_BIT_CLAP); sc->drums[63].vel = 114u;
    } else if (ft == 1u) {
        sc->drums[60].mask &= (uint8_t)~MHS_DRUM_BIT_KICK; /* Smooth 1-beat drop into bar 1 */
        sc->drums[62].mask |= MHS_DRUM_BIT_CLAP; sc->drums[62].vel = 102u;
        sc->drums[63].mask |= MHS_DRUM_BIT_OH;   sc->drums[63].vel = 94u;
    } else if (ft == 2u) {
        sc->drums[60].mask |= MHS_DRUM_BIT_RIM;  sc->drums[60].vel = 84u;
        sc->drums[62].mask |= MHS_DRUM_BIT_RIM;  sc->drums[62].vel = 98u;
        sc->drums[63].mask |= MHS_DRUM_BIT_CLAP; sc->drums[63].vel = 110u;
    } else {
        sc->drums[61].mask |= MHS_DRUM_BIT_CH;   sc->drums[61].vel = 76u;
        sc->drums[62].mask |= MHS_DRUM_BIT_OH;   sc->drums[62].vel = 96u;
        sc->drums[63].mask |= MHS_DRUM_BIT_SNARE;sc->drums[63].vel = 108u;
    }
    (void)len;
}

static void build_bass_pattern(mhs_scene_t *sc, const mhs_harmony_ctx_t *h, mhs_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mhs_rng_next(rng) % 6u);

    /* R-HOUSE-offbeat: Curated House & Garage bass masks prioritizing offbeat gaps between 4x4 kicks! */
    static const uint16_t k_house_bass[6] = {
        0x4444u, /* Pure Club Offbeat Bass: 2, 6, 10, 14 */
        0xA4A4u, /* Classic Deep House Syncopation: 2, 5, 7, 10, 13, 15 */
        0x4A49u, /* Piano 90 Pumping M1 Organ Bass: 0, 3, 6, 9, 11, 14 */
        0x6442u, /* Tech House Rolling Pocket: 1, 6, 10, 13, 14 */
        0x4849u, /* Soulful House Bounce: 0, 3, 6, 11, 14 */
        0x4421u  /* UK Garage 2-Step Sub: 0, 5, 10, 14 */
    };
    if ((uint8_t)style == 5u) arch = 5u;
    else if ((uint8_t)style == 2u) arch = (mhs_rng_next(rng) & 1u) ? 3u : 1u;

    /* 1-bar relative interval motif for musical House basslines */
    int8_t b_iv[16];
    for (uint8_t p = 0u; p < 16u; ++p) {
        b_iv[p] = 0;
        if (p == 6u || p == 10u) {
            if (mhs_rng_unif(rng) < 0.45f + 0.25f * c) b_iv[p] = (mhs_rng_next(rng) & 1u) ? 7 : 12;
        } else if (p >= 13u && mhs_rng_unif(rng) < 0.55f) {
            b_iv[p] = (mhs_rng_next(rng) & 1u) ? 10 : 3;
        }
    }

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u);

        for (uint8_t p = 0u; p < 16u; ++p) {
            if ((k_house_bass[arch] & (1u << p)) == 0u) continue;
            uint8_t s = (uint8_t)(bar * 16u + p);
            int n = (int)base_midi + (int)b_iv[p];
            if (bar == 3u && p >= 13u && mhs_rng_unif(rng) < 0.50f) {
                n = (int)base_midi + ((mhs_rng_next(rng) & 1u) ? 7 : 10);
            }
            uint8_t note = mhs_quantize_to_scale((uint8_t)n, h->root_pc, h->scale);
            while (note > 47u) note = (uint8_t)(note - 12u);

            bool slide = (p == 14u || p == 6u) && (mhs_rng_unif(rng) < 0.22f + 0.25f * c);
            sc->bass[s].note     = note;
            sc->bass[s].vel      = (uint8_t)((p == 2u || p == 10u || p == 0u) ? 112u : 94u);
            sc->bass[s].flags    = (uint8_t)(1u | (slide ? 2u : 0u) | ((p == 2u || p == 10u) ? 4u : 0u));
            sc->bass[s].gate_len = (arch == 5u) ? 3u : 2u;
        }
    }
}

static void build_mid_pattern(mhs_scene_t *sc, const mhs_harmony_ctx_t *h, mhs_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mhs_rng_next(rng) % 6u);

    /* RUL-HSE-001: Syncopated House Piano / Deep Stab Rhythms */
    static const uint16_t k_mid_masks[6] = {
        0x4441u, /* Classic Deep House Stab: 0, 6, 10, 14 (research RUL-HSE-001!) */
        0x5449u, /* 90s Piano House Anthem: 0, 3, 6, 10, 12, 14 */
        0x0409u, /* Minimal Tech House Stab: 0, 3, 10 */
        0x4411u, /* Soulful Rhodes Comp: 0, 4, 10, 14 */
        0x4444u, /* Classic Chicago Offbeat Chords: 2, 6, 10, 14 */
        0x4841u  /* UK Garage 2-Step Chords: 0, 6, 11, 14 */
    };
    if ((uint8_t)style == 1u) arch = (mhs_rng_next(rng) & 1u) ? 1u : 0u;
    else if ((uint8_t)style == 2u) arch = 2u;
    else if ((uint8_t)style == 5u) arch = 5u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot); /* C3..B3 above bass (R-HOUSE-piano_low!) */

        /* R-HOUSE-voicing: Rootless Bill Evans Type A/B & Quartal for Deep/Soul House */
        uint8_t voicing = MHS_CHORD_MIN7_A;
        if (qual == 1u)      voicing = MHS_CHORD_MAJ7_A;
        else if (qual == 2u) voicing = MHS_CHORD_DOM9;
        else if (qual == 3u) voicing = MHS_CHORD_SUS2;
        else                 voicing = (bar & 1u) ? MHS_CHORD_MIN7_B : MHS_CHORD_MIN7_A;
        if (((uint8_t)style == 0u || (uint8_t)style == 3u) && bar == 2u && c > 0.25f) {
            voicing = MHS_CHORD_QUARTAL;
        }

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = (k_mid_masks[arch] & (1u << p)) != 0u;
            if (!hit && (p == 3u || p == 14u) && mhs_rng_unif(rng) < c * 0.22f) hit = true;
            if (!hit) continue;

            uint8_t glen = ((uint8_t)style == 2u || (uint8_t)style == 4u) ? 2u : ((p == 0u) ? 4u : 2u);
            sc->mid[s].note     = root_midi;
            sc->mid[s].vel      = (uint8_t)(78u + (p == 0u ? 16u : 0u));
            sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
            sc->mid[s].gate_len = glen;
        }
    }
}

static void build_hi_pattern(mhs_scene_t *sc, const mhs_harmony_ctx_t *h, mhs_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MHS_SCALE_COUNT];
    uint8_t contour = (uint8_t)(mhs_rng_next(rng) % 8u);
    uint8_t rhy_id  = (uint8_t)(mhs_rng_next(rng) % 12u);

    /* 8 Uplifting & Deep House Vocal/Synth Hook Contours */
    static const int8_t k_contours[8][6] = {
        { 0, 2, 4, 5, 4, 2 }, /* Soulful Ascending Hook */
        { 4, 3, 2, 0, 2, 0 }, /* Classic 90s Piano Top-Line */
        { 0, 2, 4, 6, 4, 2 }, /* Deep House Broken m9 Arp */
        { 0, 4, 3, 2, 4, 0 }, /* Call-and-Response 5th Leap */
        { 2, 4, 2, 5, 4, 2 }, /* Garage Skippy Vocal Chop */
        { 0, 2, 3, 4, 2, 0 }, /* Pentatonic Club Sing-Along */
        { 4, 4, 2, 0, 2, 4 }, /* Chicago Organ Riff */
        { 0, 3, 2, 4, 5, 4 }  /* Tech House Hypnotic Pluck */
    };

    /* 12 House & Garage Rhythmic Phrase Templates */
    static const uint8_t k_rhy[12][6] = {
        { 2u, 6u, 10u, 14u, 255u, 255u }, /* Classic Offbeat Pluck */
        { 0u, 3u,  6u, 10u,  14u, 255u }, /* Charleston House Bounce */
        { 2u, 5u,  8u, 11u,  14u, 255u }, /* Syncopated Vocal Hook */
        { 0u, 6u, 10u, 12u,  14u, 255u }, /* 90s Piano Anthem */
        { 4u, 7u, 10u, 14u, 255u, 255u }, /* Backbeat Answer */
        { 0u, 3u,  7u, 10u,  14u, 255u }, /* UK Garage 2-Step Chop */
        { 2u, 6u, 11u, 14u, 255u, 255u }, /* Deep House Stab Answer */
        { 0u, 4u,  7u, 10u,  13u, 255u }, /* Driving Tech Pluck */
        { 3u, 6u,  9u, 12u,  14u, 255u }, /* Dotted-8th Club Hook */
        { 0u, 2u,  6u, 10u,  14u, 255u }, /* Soulful Rhodes Top */
        { 1u, 4u,  6u, 11u,  14u, 255u }, /* Jazz-House Syncopation */
        { 2u, 8u, 10u, 14u, 255u, 255u }  /* Spacious Deep Pad Pluck */
    };

    int8_t root_deg = (int8_t)(mhs_rng_next(rng) % slen);
    uint8_t base_oct = 60u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);
        int bar_shift = (bar == 2u) ? 2 : ((bar == 1u) ? 1 : 0);

        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t p = k_rhy[rhy_id][i];
            if (p >= 16u) break;

            float prob = (i == 0u) ? 0.88f : (0.58f + 0.28f * c);
            if (bar == 1u && i >= 3u) prob *= 0.72f;
            if (mhs_rng_unif(rng) > prob) continue;

            uint8_t s = (uint8_t)(bar * 16u + p);
            if (p == 0u && (sc->mid[s].flags & 1u) && (rhy_id & 1u) == 0u) {
                p = 2u;
                s = (uint8_t)(bar * 16u + p);
            }

            int idx = answer_bar ? (5 - (int)i) : (int)i;
            int d = (int)root_deg + (int)k_contours[contour][idx] + bar_shift;
            while (d < 0) d += (int)slen;
            uint8_t iv = k_scale_deg[h->scale % MHS_SCALE_COUNT][(uint8_t)(d % (int)slen)];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));

            if (bar == 2u && i < 2u && note <= 64u) note = (uint8_t)(note + 12u);
            if (bar == 3u && i >= 3u) {
                note = (uint8_t)(base_oct + ((h->root_pc + ((mhs_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }
            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note < 60u) note = (uint8_t)(note + 12u);
            while (note > 76u) note = (uint8_t)(note - 12u);

            uint8_t glen = ((uint8_t)style == 0u && i == 0u) ? 3u : (((i & 1u) == 0u) ? 2u : 1u);
            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((i == 0u) ? 102u : (((i & 1u) == 0u) ? 86u : 70u));
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = glen;
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mhs_gen_full_beat(mhs_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) {
        proj->style = (uint8_t)(mhs_rng_next(rng) % MHS_STYLE_COUNT);
    }
    mhs_style_t st = (mhs_style_t)(proj->style % MHS_STYLE_COUNT);

    static const uint8_t k_house_roots[8] = { 0u, 2u, 4u, 5u, 7u, 9u, 10u, 11u };
    proj->root_pc = k_house_roots[mhs_rng_next(rng) % 8u];

    switch ((uint8_t)st) {
    case 0u: proj->scale = MHS_SCALE_DORIAN;  proj->bpm = (uint16_t)(119u + (mhs_rng_next(rng) % 6u)); proj->swing = 57u; break; /* DEEP HSE */
    case 1u: proj->scale = MHS_SCALE_AEOLIAN; proj->bpm = (uint16_t)(122u + (mhs_rng_next(rng) % 6u)); proj->swing = 55u; break; /* PIANO 90 */
    case 2u: proj->scale = MHS_SCALE_PHRYGIAN;proj->bpm = (uint16_t)(124u + (mhs_rng_next(rng) % 6u)); proj->swing = 54u; break; /* TECH HSE */
    case 3u: proj->scale = (mhs_rng_next(rng) & 1u) ? MHS_SCALE_MAJOR : MHS_SCALE_DORIAN;
             proj->bpm = (uint16_t)(118u + (mhs_rng_next(rng) % 6u)); proj->swing = 58u; break; /* SOUL HSE */
    case 4u: proj->scale = MHS_SCALE_DORIAN;  proj->bpm = (uint16_t)(120u + (mhs_rng_next(rng) % 6u)); proj->swing = 53u; break; /* CHICAGO */
    default: proj->scale = MHS_SCALE_AEOLIAN; proj->bpm = (uint16_t)(126u + (mhs_rng_next(rng) % 7u)); proj->swing = 61u; break; /* GARAGE 2-step */
    }

    mhs_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    const mhs_prog_t *pr = &k_progs[st][mhs_rng_next(rng) % 8u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    static const uint8_t k_style_presets[MHS_STYLE_COUNT][4] = {
        { MHS_KIT_BOOMBAP_12B,  MHS_BASS_DUB_ROUND,     MHS_MID_FM_EPIANO,   MHS_HI_DREAM_PAD    }, /* DEEP */
        { MHS_KIT_WESTCOAST_94, MHS_BASS_WEST_MOOG,     MHS_MID_BARK_TINE,   MHS_HI_GLASS_PLUCK  }, /* PIANO 90 */
        { MHS_KIT_CIRCUIT_808,  MHS_BASS_FAT_SAW,       MHS_MID_DUB_ORGAN,   MHS_HI_DARK_BELL    }, /* TECH */
        { MHS_KIT_JAZZ_BRUSH,   MHS_BASS_PURE_SUB,      MHS_MID_FM_EPIANO,   MHS_HI_TAPE_FLUTE   }, /* SOUL */
        { MHS_KIT_LOFI_ROOM,    MHS_BASS_WEST_MOOG,     MHS_MID_WEST_BRASS,  MHS_HI_RAGGA_STAB   }, /* CHICAGO */
        { MHS_KIT_RAGGA_DUB,    MHS_BASS_SUB_808_GLIDE, MHS_MID_DUSTY_PLUCK, MHS_HI_GFUNK_WHISTLE}  /* GARAGE */
    };
    for (uint8_t t = 0u; t < MHS_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mhs_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MHS_NUM_PRESETS);
        if (c > 0.48f && mhs_rng_unif(rng) < (c - 0.28f)) {
            p_id = (uint8_t)(mhs_rng_next(rng) % MHS_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mhs_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mhs_scene_t *sc = &proj->scenes[proj->active_scene % MHS_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MHS_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mhs_gen_vary_track_pattern(mhs_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHS_NUM_TRACKS;

    mhs_harmony_ctx_t h;
    mhs_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mhs_scene_t *sc = &proj->scenes[proj->active_scene % MHS_NUM_SCENES];
    mhs_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.30f + 0.58f * c;
    mhs_style_t st = (mhs_style_t)(proj->style % MHS_STYLE_COUNT);

    if (track_id == MHS_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MHS_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
            bool anchor = ((uint8_t)st == 5u) ? ((s & 15u) == 0u || (s & 15u) == 4u || (s & 15u) == 12u)
                                              : ((s & 3u) == 0u);
            if (mhs_rng_unif(rng) < (anchor ? 0.15f : mut_prob)) {
                sc->drums[s] = candidate.drums[s];
            }
        }
        if (proj->chaos < 85u) sc->drums[0].mask |= MHS_DRUM_BIT_KICK;
    } else if (track_id == MHS_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
            if (mhs_rng_unif(rng) < mut_prob) sc->bass[s] = candidate.bass[s];
        }
    } else if (track_id == MHS_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
            if (mhs_rng_unif(rng) < 0.65f + 0.30f * c) sc->mid[s] = candidate.mid[s];
        }
    } else {
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MHS_MAX_STEPS; ++s) {
            if (mhs_rng_unif(rng) < 0.72f + 0.25f * c) sc->hi[s] = candidate.hi[s];
        }
    }
}

void mhs_gen_mutate_track_params(mhs_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHS_NUM_TRACKS;
    mhs_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mhs_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mhs_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MHS_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MHS_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mhs_gen_new_track_preset(mhs_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MHS_NUM_TRACKS;
    mhs_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MHS_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mhs_rng_next(rng) % (MHS_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MHS_NUM_PRESETS);
    tc->preset = next;
    mhs_preset_defaults(track_id, next, tc->p);
    mhs_gen_mutate_track_params(proj, track_id, rng);
}

void mhs_gen_clear_track(mhs_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mhs_scene_t *sc = &proj->scenes[proj->active_scene % MHS_NUM_SCENES];
    switch (track_id % MHS_NUM_TRACKS) {
    case MHS_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MHS_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MHS_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== 32-BAR / 4-ARCHETYPE HOUSE DJ AUTO-MIX ==================== */

const char *mhs_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "HSE", "BLD", "DRP", "PNO", "FLT", "PAD", "CLB" };
    return k_ph[phase % 7u];
}

void mhs_autojam_init(mhs_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mhs_autojam_set_active(mhs_autojam_t *aj, mhs_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase     = 0u;
        for (uint8_t t = 0u; t < MHS_NUM_TRACKS; ++t) {
            aj->saved_mutes[t]    = proj->tracks[t].mute;
            aj->saved_volumes[t]  = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 82u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MHS_NUM_TRACKS; ++t) {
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

void mhs_autojam_on_bar(mhs_autojam_t *aj, mhs_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;          /* 16-bar House club phrasing */
    uint32_t arch  = (aj->bar_count >> 4) & 3u;    /* 4 alternating House set archetypes */

    if (cycle == 0u || cycle == 8u) {
        aj->phase = (cycle == 0u) ? 0u : 6u; /* HSE / CLB */
        for (uint8_t t = 0u; t < MHS_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (cycle == 8u && mhs_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mhs_rng_next(rng) % 3u));
            mhs_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 2u && arch == 1u) {
        /* Deep House smooth fader riding: tuck Pad/Hi back to spotlight Piano/Keys + Bass */
        aj->phase = 3u; /* PNO */
        proj->tracks[MHS_TRK_HI].volume = (uint8_t)(aj->target_volumes[MHS_TRK_HI] / 2u);
    } else if (cycle == 4u) {
        /* Bar 5: Stripped Groove Pocket (Drums + Bass + Keys, hold Hi hook for bar 9!) */
        aj->phase = 3u; /* PNO */
        proj->tracks[MHS_TRK_HI].mute = 1u;
    } else if (cycle == 6u || cycle == 7u) {
        /* Bars 7..8: Classic House Bass-Out Filter Breakdown (Piano + Pad + HPF sweep!) */
        aj->phase = (cycle == 6u) ? 4u : 2u; /* FLT -> DRP */
        proj->tracks[MHS_TRK_HI].mute   = 0u;
        proj->tracks[MHS_TRK_BASS].mute = 1u;
        if (cycle == 7u && (arch == 0u || arch == 2u)) proj->tracks[MHS_TRK_DRUMS].mute = 1u;
        proj->fx.flt_mix    = (uint8_t)(38u + (uint8_t)(c * 36.0f));
        proj->fx.flt_cutoff = (cycle == 6u) ? 58u : 68u;
        proj->fx.dly_mix    = (uint8_t)(24u + (uint8_t)(c * 28.0f));
        proj->fx.dly_fb     = (uint8_t)(46u + (uint8_t)(c * 22.0f));
    } else if (cycle == 11u) {
        /* Bar 12: Warm Dub Chord Echo Throw */
        aj->phase = 5u; /* PAD */
        proj->fx.dly_mix = (uint8_t)(24u + (uint8_t)(c * 30.0f));
        proj->fx.dly_fb  = (uint8_t)(44u + (uint8_t)(c * 24.0f));
    } else if (cycle == 12u) {
        aj->phase = 0u;
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mhs_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mhs_rng_next(rng) % 3u));
            mhs_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        /* Bar 16: Pre-Drop French/Club Filter Build */
        aj->phase = 1u; /* BLD */
        proj->fx.flt_mix    = (uint8_t)(36u + (uint8_t)(c * 38.0f));
        proj->fx.flt_cutoff = 65u;
        if (arch == 3u && mhs_rng_unif(rng) < 0.45f + 0.40f * c) {
            mhs_gen_vary_track_pattern(proj, MHS_TRK_DRUMS, rng);
        }
    }

    for (uint8_t t = 0u; t < MHS_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
