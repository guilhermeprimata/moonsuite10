/* MOONAMBIENT Harmony Analyzer, CAOS Generative/Variation Engine & Autonomous Auto-Jam
 * Implements: live tonality/harmony detection, Kick-Bass interlock, LIL & anti-b9 guards,
 * Euclidean overlays, MPC/Dilla style recipes, and bounded normal timbre mutations. */
#include "mab/gen.h"
#include "mab/dsp.h"
#include "mab/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MAB_SCALE_COUNT] = {
    "LYD", "DOR", "MIN", "MAJ", "PNT", "HIR", "QRT"
};

static const char *k_style_names[MAB_STYLE_COUNT] = {
    "SPACE AMB", "DARK DRN", "TAPE ETH", "BIOLUM", "ARCTIC", "BERLIN"
};

/* Scale pitch-class bitmasks (bit 0 = root .. bit 11 = maj7) */
static const uint16_t k_scale_masks[MAB_SCALE_COUNT] = {
    0x0AD5u, /* AEOLIAN:   0, 2, 3, 5, 7, 8, 10 */
    0x0AD5u ^ (1u << 8) ^ (1u << 9), /* DORIAN: 0, 2, 3, 5, 7, 9, 10 */
    0x05ADu, /* PHRYGIAN:  0, 1, 3, 5, 7, 8, 10 */
    0x0AB5u, /* MAJOR:     0, 2, 4, 5, 7, 9, 11 */
    0x05B3u, /* PHRYG_DOM: 0, 1, 4, 5, 7, 8, 10 (Hijaz) */
    0x018Du, /* HIRAJOSHI: 0, 2, 3, 7, 8 */
    0x04A5u  /* YO_QUARTAL:0, 2, 5, 7, 10 */
};

/* Scale degree tables (up to 7 intervals per scale) */
static const uint8_t k_scale_lens[MAB_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MAB_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 1, 4, 5, 7, 8, 10 },
    { 0, 2, 3, 7, 8, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

/* Curated Hip-Hop chord progressions (relative semitone offsets + quality 0=min,1=maj,2=dom,3=sus2) */
typedef struct {
    int8_t  roots[4];
    uint8_t qual[4];
} mab_prog_t;

static const mab_prog_t k_progs[MAB_STYLE_COUNT][6] = {
    /* WESTCOAST 94 */
    { { { 0, 5, 0, 5 }, { 0, 2, 0, 2 } },   { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },
      { { 0, 3, 5, 7 }, { 0, 1, 2, 2 } },   { { 0, 0, 10, 5 }, { 0, 0, 1, 2 } },
      { { 0, 5, 8, 7 }, { 0, 2, 1, 2 } },   { { 0, 10, 5, 7 }, { 0, 1, 2, 2 } } },
    /* BOOMBAP */
    { { { 0, 0, 5, 5 }, { 0, 0, 0, 0 } },   { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },
      { { 0, 10, 8, 7 },{ 0, 1, 1, 2 } },   { { 0, 5, 3, 7 },  { 0, 0, 1, 2 } },
      { { 0, 8, 10, 7 },{ 0, 1, 1, 2 } },   { { 0, 3, 8, 5 },  { 0, 1, 1, 0 } } },
    /* JAZZHOP */
    { { { 2, 7, 0, 9 }, { 0, 2, 1, 0 } },   { { 0, 5, 10, 0 }, { 0, 0, 2, 0 } },
      { { 4, 9, 2, 7 }, { 0, 0, 0, 2 } },   { { 0, 9, 2, 7 },  { 1, 0, 0, 2 } },
      { { 5, 4, 2, 0 }, { 1, 0, 0, 1 } },   { { 2, 1, 0, 9 },  { 0, 2, 1, 0 } } },
    /* LOFI */
    { { { 0, 4, 9, 5 }, { 1, 0, 0, 1 } },   { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },
      { { 0, 5, 2, 7 }, { 1, 1, 0, 2 } },   { { 9, 5, 0, 7 },  { 0, 1, 1, 3 } },
      { { 2, 7, 4, 9 }, { 0, 2, 0, 0 } },   { { 0, 2, 5, 0 },  { 1, 3, 1, 1 } } },
    /* TRAP / DRILL */
    { { { 0, 8, 10, 0 },{ 0, 1, 1, 0 } },   { { 0, 0, 8, 7 },  { 0, 3, 1, 2 } },
      { { 0, 1, 8, 7 }, { 0, 1, 1, 2 } },   { { 0, 5, 8, 7 },  { 0, 0, 1, 2 } },
      { { 0, 0, 1, 0 }, { 0, 3, 1, 0 } },   { { 0, 8, 5, 1 },  { 0, 1, 0, 1 } } },
    /* RAGGA / DUB */
    { { { 0, 10, 5, 0 },{ 0, 1, 0, 0 } },   { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },
      { { 0, 10, 0, 10},{ 0, 1, 0, 1 } },   { { 0, 5, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 8, 5, 7 }, { 0, 1, 0, 2 } },   { { 0, 2, 10, 0 }, { 0, 3, 1, 0 } } }
};

const char *mab_note_name_pc(uint8_t pc) { return k_note_pc[pc % 12u]; }
const char *mab_scale_short(uint8_t scale) { return k_scale_short[scale % MAB_SCALE_COUNT]; }
const char *mab_style_name(uint8_t style) { return k_style_names[style % MAB_STYLE_COUNT]; }

bool mab_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MAB_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mab_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mab_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    /* Search +-1, +-2 semitones for closest in-scale note */
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mab_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mab_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

/* Check anti-b9 rule: avoid 13-semitone (or 1-semitone mod 12) harsh clash against Mid chord tones */
static uint8_t guard_anti_b9(uint8_t hi_note, uint8_t mid_root_pc, uint8_t mid_qual, uint8_t key_root, uint8_t scale)
{
    if (hi_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = mid_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((mid_root_pc + (mid_qual == 1u || mid_qual == 2u ? 4u : (mid_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((mid_root_pc + 7u) % 12u);

    uint8_t hpc = (uint8_t)(hi_note % 12u);
    for (int i = 0; i < 3; ++i) {
        uint8_t diff = (uint8_t)((hpc + 12u - chord_pcs[i]) % 12u);
        if (diff == 1u) { /* Minor 9th / minor 2nd clash! Nudge up or down to nearest legal scale tone */
            uint8_t alt = mab_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mab_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

/* Euclidean Bjorklund helper: returns true if step i has a hit in E(k, n) with rotation rot */
static bool euclid_hit(uint8_t step, uint8_t k, uint8_t n, uint8_t rot)
{
    if (n == 0u || k == 0u) return false;
    if (k >= n) return true;
    uint8_t s = (uint8_t)((step + rot) % n);
    uint32_t a = ((uint32_t)s * (uint32_t)k) / (uint32_t)n;
    uint32_t b = ((uint32_t)(s + 1u) * (uint32_t)k) / (uint32_t)n;
    return b > a;
}

/* ==================== LIVE HARMONY & TONALITY ANALYZER ==================== */

void mab_analyze_harmony(const mab_project_t *proj, mab_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MAB_TRK_BASS].length;
    uint8_t mlen = proj->tracks[MAB_TRK_MID].length;
    uint8_t hlen = proj->tracks[MAB_TRK_HI].length;
    if (blen == 0u) blen = 16u;
    if (mlen == 0u) mlen = 16u;
    if (hlen == 0u) hlen = 16u;

    /* Scan up to 64 steps across Bass (heaviest tonal anchor), Mid, and Hi */
    for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mab_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mab_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
        const mab_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w;
            bar_hist[bar][pc] += w;
            total_w += w;
        }
    }

    /* Empty beat -> inherit project key/scale cleanly */
    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale = proj->scale % MAB_SCALE_COUNT;
        const mab_prog_t *pr = &k_progs[proj->style % MAB_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b] = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    /* Correlate pitch-class histogram against all 12 roots x 7 scales */
    int32_t best_score = -1000000;
    uint8_t best_root = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MAB_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MAB_SCALE_COUNT; ++sc_id) {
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
            /* Small tie-breaker bias toward current project key/scale and 7-note Western modes */
            if (sc_id < 4u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MAB_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) {
                best_score = score;
                best_root = r;
                best_scale = sc_id;
            }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale = best_scale;
    out_ctx->confidence = (uint8_t)mab_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    /* Per-bar chord root & quality inference */
    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) {
                max_w = bar_hist[b][pc];
                broot = pc;
            }
        }
        if (max_w == 0u) {
            broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        }
        out_ctx->bar_roots[b] = broot;
        /* Determine quality from scale membership of major vs minor 3rd above bar root */
        bool has_m3 = mab_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mab_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mab_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;      /* Dom7 */
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;      /* Major */
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;      /* Minor */
        else                  out_ctx->bar_qual[b] = 3u;      /* Sus2 */
    }
}

/* ==================== PATTERN GENERATORS PER TRACK ==================== */

static void build_drums_pattern(mab_scene_t *sc, uint8_t len, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t euclid_k = (uint8_t)(3u + (mab_rng_next(rng) % 5u));
    uint8_t euclid_rot = (uint8_t)(mab_rng_next(rng) % 8u);

    for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask = 0u;
        uint8_t acc = 0u;
        uint8_t vel = 96u;
        int8_t micro = 0;

        /* Canonical Hip-Hop recipes per style */
        switch (style) {
        case MAB_STYLE_WESTCOAST:
            /* 94 West Coast: punchy kick 1, 7/8, 11; layered snare+clap on 5 & 13 */
            if (p == 0u || p == 10u) { mask |= MAB_DRUM_BIT_KICK; acc |= MAB_DRUM_BIT_KICK; }
            if (p == 7u && (bar & 1u)) mask |= MAB_DRUM_BIT_KICK;
            if (p == 8u && (bar & 1u)) { mask |= MAB_DRUM_BIT_RIM; }
            if ((p & 1u) == 0u) mask |= MAB_DRUM_BIT_CH;
            if (p == 14u) mask |= MAB_DRUM_BIT_OH;
            if (p == 2u || p == 6u || p == 14u) { if (mab_rng_unif(rng) < 0.35f + 0.35f * c) mask |= MAB_DRUM_BIT_RIM; }
            break;

        case MAB_STYLE_BOOMBAP:
            /* Golden Era Boom-Bap: syncopated kick + heavy 2/4 snare + ghost notes */
            if (p == 0u || p == 10u || (p == 7u && mab_rng_unif(rng) < 0.65f)) { mask |= MAB_DRUM_BIT_KICK; if (p == 0u) acc |= MAB_DRUM_BIT_KICK; }
            if (p == 12u && (bar == 1u || bar == 3u)) { mask |= MAB_DRUM_BIT_OH; }
            if ((p == 9u || p == 15u) && mab_rng_unif(rng) < 0.30f + 0.45f * c) { mask |= MAB_DRUM_BIT_SNARE; vel = 48u; }
            if ((p & 1u) == 0u) mask |= MAB_DRUM_BIT_CH;
            if (p == 14u && (bar == 1u || bar == 3u)) mask |= MAB_DRUM_BIT_OH;
            break;

        case MAB_STYLE_JAZZHOP:
            if (p == 0u || p == 8u || (p == 11u && mab_rng_unif(rng) < 0.6f)) mask |= MAB_DRUM_BIT_KICK;
            if (p == 12u && (bar == 1u || bar == 3u)) { mask |= MAB_DRUM_BIT_OH; }
            if (p == 0u || p == 4u || p == 6u || p == 8u || p == 12u || p == 14u) mask |= MAB_DRUM_BIT_CH;
            if (p == 14u) mask |= MAB_DRUM_BIT_OH;
            if (p == 7u || p == 15u) { if (mab_rng_unif(rng) < 0.40f + 0.35f * c) mask |= MAB_DRUM_BIT_RIM; }
            break;

        case MAB_STYLE_LOFI:
            if (p == 0u || p == 7u || p == 10u) mask |= MAB_DRUM_BIT_KICK;
            if (p == 4u || p == 12u) { mask |= MAB_DRUM_BIT_SNARE; micro = 4; }
            if ((p & 1u) == 0u && mab_rng_unif(rng) < 0.85f) mask |= MAB_DRUM_BIT_CH;
            if (p == 15u && bar == 3u) mask |= MAB_DRUM_BIT_RIM;
            break;

        case MAB_STYLE_TRAP:
            /* Half-time: Snare+Clap on beat 3 (step 8); rapid hats & skip kicks */
            if (p == 0u || p == 6u || (p == 10u && mab_rng_unif(rng) < 0.75f)) { mask |= MAB_DRUM_BIT_KICK; acc |= MAB_DRUM_BIT_KICK; }
            if (p == 8u) { mask |= (MAB_DRUM_BIT_SNARE | MAB_DRUM_BIT_CLAP); acc |= MAB_DRUM_BIT_SNARE; }
            if (p == 14u && c > 0.35f && mab_rng_unif(rng) < c) mask |= MAB_DRUM_BIT_RIM;
            mask |= MAB_DRUM_BIT_CH; /* continuous 16th hats */
            if (p == 12u && mab_rng_unif(rng) < 0.55f) { mask &= (uint8_t)~MAB_DRUM_BIT_CH; mask |= MAB_DRUM_BIT_OH; }
            break;

        default: /* MAB_STYLE_RAGGADUB (Tresillo 3+3+2 Dembow) */
            if (p == 0u || p == 4u || p == 8u || p == 12u) { mask |= MAB_DRUM_BIT_KICK; acc |= MAB_DRUM_BIT_KICK; }
            if (p == 3u || p == 6u || p == 11u || p == 14u) { mask |= MAB_DRUM_BIT_RIM; acc |= MAB_DRUM_BIT_RIM; }
            if (p == 4u || p == 12u) mask |= MAB_DRUM_BIT_CLAP;
            if ((p & 1u) == 0u) mask |= MAB_DRUM_BIT_CH;
            break;
        }

        /* CAOS-controlled musical surprises (syncopated pickups, Euclidean rim/perc, turnaround fills) */
        if (c > 0.12f) {
            if ((p == 3u || p == 13u || p == 14u) && mab_rng_unif(rng) < c * 0.32f) {
                mask |= MAB_DRUM_BIT_KICK;
            }
            if (c > 0.45f && euclid_hit(p, euclid_k, 16u, euclid_rot) && mab_rng_unif(rng) < (c - 0.30f) * 0.65f) {
                mask |= MAB_DRUM_BIT_RIM;
            }
            if (bar == 3u && p >= 13u && mab_rng_unif(rng) < c * 0.55f) {
                mask |= (p == 15u ? MAB_DRUM_BIT_SNARE : MAB_DRUM_BIT_CLAP);
            }
            /* Subtle velocity humanization (never robotic) */
            int dv = (int)(mab_rng_gauss_approx(rng) * (6.0f + 16.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 42 ? 42 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask = mask;
        sc->drums[s].vel = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro = micro;
    }
    /* 4-Bar Musical Drum Evolution: Bar-2 subtle ghost pickup + Bar-4 dynamic turnaround fill! */
    {
        uint8_t fill_type = (uint8_t)(mab_rng_next(rng) % 4u);
        /* Bar 2 (steps 16..31) subtle answer ghost */
        if (sc->drums[30].mask == 0u && mab_rng_unif(rng) < (0.55f + 0.30f * c)) {
            sc->drums[30].mask |= MAB_DRUM_BIT_RIM;
            sc->drums[30].vel = 66u;
        }
        /* Bar 4 (steps 60..63) dynamic turnaround fill with ascending velocity ramp! */
        if (fill_type == 0u) {
            sc->drums[61].mask |= MAB_DRUM_BIT_SNARE; sc->drums[61].vel = 72u;
            sc->drums[62].mask |= MAB_DRUM_BIT_SNARE; sc->drums[62].vel = 94u;
            sc->drums[63].mask |= (MAB_DRUM_BIT_SNARE | MAB_DRUM_BIT_CLAP); sc->drums[63].vel = 116u;
        } else if (fill_type == 1u) {
            sc->drums[60].mask |= MAB_DRUM_BIT_RIM; sc->drums[60].vel = 84u;
            sc->drums[62].mask |= MAB_DRUM_BIT_CLAP; sc->drums[62].vel = 104u;
            sc->drums[63].mask |= MAB_DRUM_BIT_OH; sc->drums[63].vel = 92u;
        } else if (fill_type == 2u) {
            sc->drums[62].mask |= MAB_DRUM_BIT_KICK; sc->drums[62].vel = 96u;
            sc->drums[63].mask |= MAB_DRUM_BIT_RIM; sc->drums[63].vel = 108u;
        } else {
            sc->drums[61].mask |= MAB_DRUM_BIT_CH; sc->drums[61].vel = 76u;
            sc->drums[62].mask |= MAB_DRUM_BIT_OH; sc->drums[62].vel = 98u;
            sc->drums[63].mask |= MAB_DRUM_BIT_SNARE; sc->drums[63].vel = 112u;
        }
    }
    (void)len;
}

static void build_bass_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;

    for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
        uint8_t p = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot); /* C1..B1 */
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u); /* Keep solid E1..Eb2 sub weight */

        /* Kick-Bass Interlock: anchor strongly onto Kick hits & downbeats */
        bool kick_hit = (sc->drums[s].mask & MAB_DRUM_BIT_KICK) != 0u;
        bool place = false;
        if (p == 0u) place = true;
        else if (kick_hit && mab_rng_unif(rng) < (0.88f - 0.20f * c)) place = true;
        else if ((p == 6u || p == 10u || p == 14u) && mab_rng_unif(rng) < (0.18f + 0.48f * c)) place = true;
        else if (style == MAB_STYLE_JAZZHOP && (p & 3u) == 0u) place = true; /* Walking bass! */

        if (!place) continue;

        uint8_t note = base_midi;
        bool slide = false;
        uint8_t glen = (style == MAB_STYLE_TRAP) ? 4u : 2u;

        if (p == 0u) {
            note = base_midi; /* Always anchor root on beat 1 */
        } else if (p >= 12u && mab_rng_unif(rng) < 0.35f + 0.45f * c) {
            /* Turnaround pickup: 5th, b7, or octave jump/slide */
            uint32_t r = mab_rng_next(rng) % 4u;
            if (r == 0u) note = (uint8_t)(base_midi + 7u);
            else if (r == 1u) note = (uint8_t)(base_midi + 12u);
            else if (r == 2u) note = mab_quantize_to_scale((uint8_t)(base_midi + 10u), h->root_pc, h->scale);
            else note = mab_quantize_to_scale((uint8_t)(base_midi + 3u), h->root_pc, h->scale);
            if (mab_rng_unif(rng) < 0.30f + 0.45f * c) slide = true;
        } else if (mab_rng_unif(rng) < 0.20f + 0.50f * c) {
            /* Passing / 5th / 3rd within detected scale */
            int8_t iv = (mab_rng_next(rng) & 1u) ? 7 : ((h->bar_qual[bar] == 1u || h->bar_qual[bar] == 2u) ? 4 : 3);
            note = mab_quantize_to_scale((uint8_t)((int)base_midi + iv), h->root_pc, h->scale);
            if (style == MAB_STYLE_WESTCOAST || style == MAB_STYLE_TRAP) {
                if (mab_rng_unif(rng) < 0.25f + 0.35f * c) slide = true;
            }
        }

        if (note > 46u) note = (uint8_t)(note - 12u);
        sc->bass[s].note = note;
        sc->bass[s].vel = (uint8_t)(98u + (p == 0u ? 18u : 0u));
        sc->bass[s].flags = (uint8_t)(1u | (slide ? 2u : 0u) | (p == 0u ? 4u : 0u));
        sc->bass[s].gate_len = glen;
    }
}

static void build_mid_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mab_rng_next(rng) % 3u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual = h->bar_qual[bar];
        /* LIL Guard: Mid chords sit cleanly in C3..B3 (48..59) */
        uint8_t root_midi = (uint8_t)(48u + broot);

        /* Alternate Bill Evans Rootless Type A/B across bars for minimal L1 voice-leading! */
        uint8_t voicing = MAB_CHORD_MIN7_A;
        if (qual == 1u) voicing = MAB_CHORD_MAJ7_A;
        else if (qual == 2u) voicing = MAB_CHORD_DOM9;
        else if (qual == 3u) voicing = MAB_CHORD_SUS2;
        else voicing = (bar & 1u) ? MAB_CHORD_MIN7_B : MAB_CHORD_MIN7_A;
        if ((style == MAB_STYLE_JAZZHOP || style == MAB_STYLE_BOOMBAP) && (bar == 2u) && c > 0.25f) {
            voicing = MAB_CHORD_QUARTAL;
        }

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 4u;

            if (style == MAB_STYLE_RAGGADUB) {
                /* Classic offbeat skank on & of 1, 2, 3, 4 (steps 2, 6, 10, 14) */
                hit = (p == 2u || p == 6u || p == 10u || p == 14u);
                if (arch == 1u && bar == 3u && p == 14u) hit = false;
                glen = 1u;
            } else if (style == MAB_STYLE_WESTCOAST) {
                /* Funky G-Funk clav/brass stabs */
                if (arch == 0u)      hit = (p == 0u || p == 6u || (p == 14u && (bar & 1u)));
                else if (arch == 1u) hit = (p == 0u || p == 3u || p == 10u);
                else                 hit = (p == 2u || p == 6u || p == 12u);
                glen = 14u;
            } else if (style == MAB_STYLE_BOOMBAP) {
                /* Dusty chopped jazz-sample stabs with 2-bar call-and-response */
                if (arch == 0u)      hit = ((bar & 1u) == 0u) ? (p == 0u || p == 6u) : (p == 2u || p == 11u);
                else if (arch == 1u) hit = (p == 0u || p == 4u || (p == 10u && mab_rng_unif(rng) < 0.65f));
                else                 hit = (p == 0u || p == 3u || p == 8u || (p == 12u && (bar & 1u)));
                glen = 14u;
            } else if (style == MAB_STYLE_TRAP) {
                /* Dark cinematic pads or ominous brass hits */
                if (arch == 0u)      { hit = (p == 0u); glen = 12u; }
                else if (arch == 1u) { hit = (p == 0u || p == 6u || p == 12u); glen = 3u; }
                else                 { hit = (p == 0u) || (p == 10u && (bar & 1u)); glen = 7u; }
            } else if (style == MAB_STYLE_JAZZHOP) {
                /* Neo-Soul Rhodes comps with anticipated turnarounds */
                if (arch == 0u)      hit = (p == 0u || p == 10u || (p == 14u && (bar & 1u)));
                else if (arch == 1u) hit = (p == 0u || p == 6u || p == 12u);
                else                 hit = (p == 2u || p == 8u || p == 14u);
                glen = 14u;
            } else { /* LOFI */
                if (arch == 0u)      { hit = (p == 0u || p == 8u); glen = 7u; }
                else if (arch == 1u) { hit = (p == 0u || (p == 10u && mab_rng_unif(rng) < 0.60f)); glen = 6u; }
                else                 { hit = (p == 0u); glen = 11u; }
            }

            /* CAOS rhythmic stab syncopation */
            if (!hit && (p == 3u || p == 14u) && mab_rng_unif(rng) < c * 0.28f) {
                hit = true;
                glen = 2u;
            }

            if (hit) {
                sc->mid[s].note = root_midi;
                sc->mid[s].vel = (uint8_t)(76u + (p == 0u ? 16u : 0u));
                sc->mid[s].flags = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
                sc->mid[s].gate_len = glen;
            }
        }
    }
}

static void build_hi_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MAB_SCALE_COUNT];
    uint8_t arch = (uint8_t)(mab_rng_next(rng) % 3u);

    /* Build a memorable 6-note motif with style-authentic interval leaps (not just +/-1!) */
    int8_t motif_deg[6];
    motif_deg[0] = (int8_t)(mab_rng_next(rng) % slen);
    for (int i = 1; i < 6; ++i) {
        int step = (int)(mab_rng_next(rng) % 5u) - 2; /* -2..+2 */
        if (style == MAB_STYLE_WESTCOAST || style == MAB_STYLE_TRAP) {
            /* Wider 4th/5th/octave-feeling leaps */
            if ((mab_rng_next(rng) & 1u) == 0u) step = (step >= 0) ? 2 : -2;
        }
        if (step == 0 && (mab_rng_next(rng) & 1u)) step = 1;
        int d = (int)motif_deg[i - 1] + step;
        while (d < 0) d += (int)slen;
        motif_deg[i] = (int8_t)(d % (int)slen);
    }

    /* Style-distinct rhythmic placements that interlock in call-and-response with MID */
    uint8_t phrase_steps[6] = { 4u, 7u, 10u, 14u, 2u, 12u };
    uint8_t n_pts = 4u;
    if (style == MAB_STYLE_WESTCOAST) {
        if (arch == 0u)      { phrase_steps[0]=2u; phrase_steps[1]=5u; phrase_steps[2]=8u;  phrase_steps[3]=11u; phrase_steps[4]=14u; n_pts=5u; }
        else if (arch == 1u) { phrase_steps[0]=1u; phrase_steps[1]=4u; phrase_steps[2]=7u;  phrase_steps[3]=10u; phrase_steps[4]=13u; n_pts=5u; }
        else                 { phrase_steps[0]=4u; phrase_steps[1]=6u; phrase_steps[2]=11u; phrase_steps[3]=14u; n_pts=4u; }
    } else if (style == MAB_STYLE_BOOMBAP) {
        if (arch == 0u)      { phrase_steps[0]=4u; phrase_steps[1]=7u; phrase_steps[2]=10u; phrase_steps[3]=14u; n_pts=4u; }
        else if (arch == 1u) { phrase_steps[0]=3u; phrase_steps[1]=8u; phrase_steps[2]=11u; phrase_steps[3]=15u; n_pts=4u; }
        else                 { phrase_steps[0]=2u; phrase_steps[1]=9u; phrase_steps[2]=12u; phrase_steps[3]=14u; n_pts=4u; }
    } else if (style == MAB_STYLE_JAZZHOP) {
        if (arch == 0u)      { phrase_steps[0]=2u; phrase_steps[1]=4u; phrase_steps[2]=6u;  phrase_steps[3]=9u;  phrase_steps[4]=11u; phrase_steps[5]=14u; n_pts=6u; }
        else if (arch == 1u) { phrase_steps[0]=0u; phrase_steps[1]=3u; phrase_steps[2]=5u;  phrase_steps[3]=7u;  phrase_steps[4]=10u; phrase_steps[5]=13u; n_pts=6u; }
        else                 { phrase_steps[0]=4u; phrase_steps[1]=6u; phrase_steps[2]=11u; phrase_steps[3]=13u; phrase_steps[4]=15u; n_pts=5u; }
    } else if (style == MAB_STYLE_TRAP) {
        if (arch == 0u)      { phrase_steps[0]=0u; phrase_steps[1]=3u; phrase_steps[2]=6u;  phrase_steps[3]=9u;  phrase_steps[4]=12u; phrase_steps[5]=14u; n_pts=6u; }
        else if (arch == 1u) { phrase_steps[0]=2u; phrase_steps[1]=5u; phrase_steps[2]=8u;  phrase_steps[3]=12u; phrase_steps[4]=15u; n_pts=5u; }
        else                 { phrase_steps[0]=0u; phrase_steps[1]=4u; phrase_steps[2]=7u;  phrase_steps[3]=10u; n_pts=4u; }
    } else if (style == MAB_STYLE_RAGGADUB) {
        phrase_steps[0]=4u; phrase_steps[1]=11u; phrase_steps[2]=14u; n_pts=3u;
    } else { /* LOFI */
        if (arch == 0u)      { phrase_steps[0]=3u; phrase_steps[1]=7u; phrase_steps[2]=12u; n_pts=3u; }
        else if (arch == 1u) { phrase_steps[0]=4u; phrase_steps[1]=10u; phrase_steps[2]=14u; n_pts=3u; }
        else                 { phrase_steps[0]=2u; phrase_steps[1]=6u; phrase_steps[2]=11u; phrase_steps[3]=15u; n_pts=4u; }
    }

    uint8_t base_oct = 60u; /* Warm C4..D5 ambient register (zero shrill high fatigue) */ /* C6..B6 vs C5..B5 */

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        /* Bar 1 & 3 answer bar 0 & 2 in call-and-response */
        bool answer_bar = (bar == 1u || bar == 3u);

        for (uint8_t i = 0u; i < n_pts; ++i) {
            float prob = (i == 0u) ? 0.78f : (0.45f + 0.42f * c);
            if (style == MAB_STYLE_RAGGADUB && answer_bar) prob *= 0.65f;
            if (mab_rng_unif(rng) > prob) continue;

            uint8_t p = phrase_steps[i];
            /* Avoid landing directly on MID step 0 unless Trap/Jazz run */
            if (p == 0u && style != MAB_STYLE_TRAP && style != MAB_STYLE_JAZZHOP) p = 2u;
            uint8_t s = (uint8_t)(bar * 16u + p);

            int m_idx = answer_bar ? ((int)n_pts - 1 - (int)i) : (int)i;
            if (m_idx < 0) m_idx = 0;
            uint8_t deg = (uint8_t)((motif_deg[m_idx % 6] + (bar == 2u ? 2 : 0)) % slen);
            uint8_t iv = k_scale_deg[h->scale % MAB_SCALE_COUNT][deg];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));
            if (answer_bar && base_oct == 72u && mab_rng_unif(rng) < 0.42f + 0.30f * c) {
                note = (uint8_t)(note + 12u);
            }

            /* Cadential resolution on bar 3 final phrase note -> root or 5th */
            if (bar == 3u && i + 1u == n_pts) {
                note = (uint8_t)(base_oct + ((h->root_pc + ((mab_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }

            /* Anti-b9 guard against Mid chord */
            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note > 74u) note = (uint8_t)(note - 12u);

            bool slide = (style == MAB_STYLE_WESTCOAST || style == MAB_STYLE_JAZZHOP) && (i > 0u) && (mab_rng_unif(rng) < 0.50f);
            sc->hi[s].note = note;
            sc->hi[s].vel = (uint8_t)(74u + (i == 0u ? 18u : 0u));
            sc->hi[s].flags = (uint8_t)(1u | (slide ? 2u : 0u));
            sc->hi[s].gate_len = (style == MAB_STYLE_WESTCOAST) ? 4u : ((style == MAB_STYLE_TRAP) ? 2u : 3u);
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mab_gen_full_beat(mab_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    /* Choose coherent Hip-Hop style + key + scale */
    if (c > 0.35f) {
        proj->style = (uint8_t)(mab_rng_next(rng) % MAB_STYLE_COUNT);
    }
    mab_style_t st = (mab_style_t)(proj->style % MAB_STYLE_COUNT);

    static const uint8_t k_hiphop_roots[8] = { 0u, 2u, 3u, 5u, 7u, 8u, 9u, 10u }; /* C, D, Eb, F, G, Ab, A, Bb */
    proj->root_pc = k_hiphop_roots[mab_rng_next(rng) % 8u];

    switch (st) {
    case MAB_STYLE_WESTCOAST: proj->scale = (c > 0.65f && (mab_rng_next(rng) & 1u)) ? MAB_SCALE_PHRYGIAN : MAB_SCALE_DORIAN; break;
    case MAB_STYLE_BOOMBAP:   proj->scale = (c > 0.70f) ? MAB_SCALE_HIRAJOSHI : MAB_SCALE_AEOLIAN; break;
    case MAB_STYLE_JAZZHOP:   proj->scale = (c > 0.65f) ? MAB_SCALE_YO_QUARTAL : MAB_SCALE_DORIAN; break;
    case MAB_STYLE_LOFI:      proj->scale = (mab_rng_next(rng) & 1u) ? MAB_SCALE_MAJOR : MAB_SCALE_DORIAN; break;
    case MAB_STYLE_TRAP:      proj->scale = (c > 0.50f) ? MAB_SCALE_PHRYG_DOM : MAB_SCALE_PHRYGIAN; break;
    default:                  proj->scale = MAB_SCALE_AEOLIAN; break;
    }

    /* Set stylistically authentic tempo & swing only on full beat generation */
    switch (st) {
    case MAB_STYLE_WESTCOAST: proj->bpm = (uint16_t)(64u + (mab_rng_next(rng) % 14u)); proj->swing = 50u; break;
    case MAB_STYLE_BOOMBAP:   proj->bpm = (uint16_t)(58u + (mab_rng_next(rng) % 12u)); proj->swing = 50u; break;
    case MAB_STYLE_JAZZHOP:   proj->bpm = (uint16_t)(70u + (mab_rng_next(rng) % 14u)); proj->swing = 52u; break;
    case MAB_STYLE_LOFI:      proj->bpm = (uint16_t)(74u + (mab_rng_next(rng) % 16u)); proj->swing = 50u; break;
    case MAB_STYLE_TRAP:      proj->bpm = (uint16_t)(62u + (mab_rng_next(rng) % 12u)); proj->swing = 50u; break;
    default:                  proj->bpm = (uint16_t)(94u + (mab_rng_next(rng) % 18u)); proj->swing = 50u; break;
    }

    /* Build harmony context from style progression */
    mab_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale = proj->scale;
    const mab_prog_t *pr = &k_progs[st][mab_rng_next(rng) % 6u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b] = pr->qual[b];
    }

    /* Match curated presets to style while respecting Chaos */
    static const uint8_t k_style_presets[MAB_STYLE_COUNT][4] = {
        { MAB_KIT_WESTCOAST_94, MAB_BASS_WEST_MOOG,    MAB_MID_BARK_TINE, MAB_HI_GFUNK_WHISTLE },
        { MAB_KIT_BOOMBAP_12B,  MAB_BASS_FAT_SAW,      MAB_MID_WEST_BRASS,MAB_HI_TAPE_FLUTE    },
        { MAB_KIT_JAZZ_BRUSH,   MAB_BASS_DUB_ROUND,    MAB_MID_FM_EPIANO, MAB_HI_TAPE_FLUTE    },
        { MAB_KIT_LOFI_ROOM,    MAB_BASS_PURE_SUB,     MAB_MID_DUSTY_PLUCK,MAB_HI_DREAM_PAD    },
        { MAB_KIT_CIRCUIT_808,  MAB_BASS_SUB_808_GLIDE,MAB_MID_FAT_SAW,   MAB_HI_DARK_BELL     },
        { MAB_KIT_RAGGA_DUB,    MAB_BASS_DUB_ROUND,    MAB_MID_DUB_ORGAN, MAB_HI_RAGGA_STAB    }
    };
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mab_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MAB_NUM_PRESETS);
        if (c > 0.45f && mab_rng_unif(rng) < (c - 0.25f)) {
            p_id = (uint8_t)(mab_rng_next(rng) % MAB_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mab_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MAB_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mab_gen_vary_track_pattern(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MAB_NUM_TRACKS;

    /* Step 1: ALWAYS analyze the live harmony & key of what is currently playing! */
    mab_harmony_ctx_t h;
    mab_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale = h.scale;

    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    mab_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    /* Blend probability: low CAOS keeps ~75% of existing loop; high CAOS reimagines ~85% */
    float mut_prob = 0.22f + 0.68f * c;
    mab_style_t st = (mab_style_t)(proj->style % MAB_STYLE_COUNT);

    if (track_id == MAB_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MAB_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 0u || (s & 15u) == 4u || (s & 15u) == 12u);
            if (mab_rng_unif(rng) < (anchor ? mut_prob * 0.35f : mut_prob)) {
                sc->drums[s] = candidate.drums[s];
            }
        }
        /* Guarantee kick on step 0 unless extreme chaos */
        if (proj->chaos < 85u) sc->drums[0].mask |= MAB_DRUM_BIT_KICK;
    } else if (track_id == MAB_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
            bool existing = (sc->bass[s].flags & 1u) != 0u;
            if (!existing || mab_rng_unif(rng) < mut_prob) {
                sc->bass[s] = candidate.bass[s];
            } else if (mab_rng_unif(rng) < 0.35f + 0.35f * c) {
                /* Harmonic variation of existing note: octave/5th/scale neighbor */
                int8_t shift = (mab_rng_next(rng) & 1u) ? 7 : ((mab_rng_next(rng) & 1u) ? 12 : -5);
                int n = (int)sc->bass[s].note + shift;
                while (n < 28) n += 12;
                while (n > 46) n -= 12;
                sc->bass[s].note = mab_quantize_to_scale((uint8_t)n, h.root_pc, h.scale);
            }
        }
    } else if (track_id == MAB_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        float mid_mut = 0.65f + 0.30f * c;
        for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
            if (mab_rng_unif(rng) < mid_mut) {
                sc->mid[s] = candidate.mid[s];
            }
        }
    } else { /* MAB_TRK_HI */
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        float hi_mut = 0.72f + 0.25f * c;
        for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
            if (mab_rng_unif(rng) < hi_mut) {
                sc->hi[s] = candidate.hi[s];
            } else if ((sc->hi[s].flags & 1u) && sc->hi[s].note > 0u) {
                uint8_t bar = (uint8_t)((s / 16u) & 3u);
                sc->hi[s].note = guard_anti_b9(mab_quantize_to_scale(sc->hi[s].note, h.root_pc, h.scale),
                                               h.bar_roots[bar], h.bar_qual[bar], h.root_pc, h.scale);
            }
        }
    }
    /* Note: proj->tracks[track_id].preset and .p[0..3] are strictly UNTOUCHED! */
}

void mab_gen_mutate_track_params(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MAB_NUM_TRACKS;
    mab_track_cfg_t *tc = &proj->tracks[track_id];

    /* Safe truncated-normal mutation around current timbre values scaled by CAOS */
    float spread = 8.0f + 0.42f * (float)proj->chaos; /* 8..50 units */
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mab_rng_gauss_approx(rng) * spread);
        /* Avoid zero no-op mutation on tap */
        if (delta == 0) delta = (mab_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        /* Guard musical safe bounds (never mute cutoff to 0 or blow out tune) */
        int lo = (i == 0u && track_id == MAB_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MAB_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mab_gen_new_track_preset(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MAB_NUM_TRACKS;
    mab_track_cfg_t *tc = &proj->tracks[track_id];

    /* Pick a DIFFERENT preset from current one */
    uint8_t cur = tc->preset % MAB_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mab_rng_next(rng) % (MAB_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MAB_NUM_PRESETS);
    tc->preset = next;
    mab_preset_defaults(track_id, next, tc->p);
    mab_gen_mutate_track_params(proj, track_id, rng);
}

void mab_gen_clear_track(mab_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    switch (track_id % MAB_NUM_TRACKS) {
    case MAB_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MAB_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MAB_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== AUTONOMOUS HIP-HOP DJ AUTO-MIX ARRANGER (6 GLO TAP) ==================== */

const char *mab_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "DRF", "SWL", "SHM", "FLT", "ECH", "GLW", "MOR" };
    return k_ph[phase % 7u];
}

void mab_autojam_init(mab_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mab_autojam_set_active(mab_autojam_t *aj, mab_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        /* Preserve user's existing composition, mutes & FX as exact starting point! */
        aj->bar_count = 0u;
        aj->phase = 0u;
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
            aj->saved_mutes[t] = proj->tracks[t].mute;
            aj->saved_volumes[t] = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = aj->saved_mutes[t];
            proj->tracks[t].volume = aj->saved_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        aj->has_snapshot = false;
    }
}

void mab_autojam_on_bar(mab_autojam_t *aj, mab_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;          /* 16-bar DJ phrasing cycle */
    uint32_t arch  = (aj->bar_count >> 4) & 3u;    /* 4 alternating arrangement archetypes! */

    /* Bar 1 & Bar 9: Phrase anchors — restore clean FX & unmute with organic fader swell */
    if (cycle == 0u || cycle == 8u) {
        aj->phase = (cycle == 0u) ? 0u : 3u; /* GRV / HOK */
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) {
                proj->tracks[t].volume = aj->target_volumes[t];
            }
        }
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (cycle == 8u && mab_rng_unif(rng) < 0.48f + 0.45f * c) {
            uint8_t t = (uint8_t)(mab_rng_next(rng) % MAB_NUM_TRACKS);
            mab_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 2u && arch == 1u) {
        /* Archetype 1 (Progressive Fader-Riding): smoothly dip Mid/Hi volume instead of hard mute! */
        aj->phase = 4u;
        proj->tracks[MAB_TRK_HI].volume  = (uint8_t)(aj->target_volumes[MAB_TRK_HI] / 2u);
        proj->tracks[MAB_TRK_MID].volume = (uint8_t)(aj->target_volumes[MAB_TRK_MID] * 2u / 3u);
    } else if (cycle == 3u) {
        aj->phase = 1u; /* BLD */
        if (c > 0.12f) {
            proj->fx.flt_mix = (uint8_t)(28u + (uint8_t)(c * 42.0f));
            proj->fx.flt_cutoff = (arch == 2u) ? 34u : 64u; /* Dub LPF dip vs Club HPF rise */
        }
    } else if (cycle == 4u) {
        aj->phase = 4u; /* SWP */
        proj->fx.flt_mix = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        if (arch == 3u) {
            /* Dynamic breakdown: strip Hi & dim Mid */
            proj->tracks[MAB_TRK_HI].mute = 1u;
            proj->tracks[MAB_TRK_MID].volume = (uint8_t)(aj->target_volumes[MAB_TRK_MID] / 2u);
        } else if (mab_rng_unif(rng) < 0.55f + 0.30f * c) {
            proj->tracks[MAB_TRK_HI].mute = 1u;
        }
    } else if (cycle == 7u) {
        /* Bar 8: Classic 1-Bar Pre-Drop Tension + Post-Fader Dub Echo Throw */
        aj->phase = 2u; /* DRP */
        proj->tracks[MAB_TRK_HI].mute = 0u;
        proj->tracks[MAB_TRK_BASS].mute = 1u;
        if (c > 0.32f || arch == 3u) proj->tracks[MAB_TRK_DRUMS].mute = 1u;
        proj->fx.dly_mix = (uint8_t)(26u + (uint8_t)(c * 34.0f));
        proj->fx.dly_fb  = (uint8_t)(46u + (uint8_t)(c * 26.0f));
    } else if (cycle == 11u) {
        aj->phase = 5u; /* DUB */
        if (c > 0.18f) {
            proj->fx.dly_mix = (uint8_t)(22u + (uint8_t)(c * 36.0f));
            proj->fx.dly_fb  = (uint8_t)(40u + (uint8_t)(c * 30.0f));
            if (arch == 2u) {
                proj->fx.flt_mix = 36u;
                proj->fx.flt_cutoff = 38u;
            }
        }
    } else if (cycle == 12u) {
        aj->phase = 6u; /* VAR */
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        proj->fx.flt_mix = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        if (c > 0.18f && mab_rng_unif(rng) < 0.50f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mab_rng_next(rng) % 3u));
            mab_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        aj->phase = 1u; /* BLD */
        proj->fx.flt_mix = (uint8_t)(34u + (uint8_t)(c * 42.0f));
        proj->fx.flt_cutoff = 67u;
        if (mab_rng_unif(rng) < 0.45f + 0.45f * c) {
            mab_gen_vary_track_pattern(proj, MAB_TRK_DRUMS, rng);
        }
    }

    /* Smooth continuous fader-riding recovery for any active lowered channel */
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t step_v = (arch == 1u) ? 14u : 22u;
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + step_v);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
