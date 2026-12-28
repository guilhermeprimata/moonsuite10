/* MOONDUB v2.1 — Complete Authentic Jamaican & UK Dub Generator + King Tubby Console Auto-Mix
 * Complete Genre Reform purging cloned Hip-Hop code and implementing Primata Research Dub Spec:
 * - 6 Authentic Styles: 1-DROP (74), STEPPERS (136), DIGI RAG (88), KING DUB (70), RUB-A-DB (78), JNGL DUB (152)
 * - RUL-DUB-001: One-Drop (beat 1 empty, kick+rim on step 8), Rockers, Steppers, offbeat skank (2,6,10,14),
 *   organ bubble, and melodic leading dub bass with 25-45% rests!
 * - RUL-DUB-002: Console-as-instrument 32-bar Auto-Mix (subtractive mutes preserving Drums+Bass >=75% of bars,
 *   RE-201 delay bursts, HPF drum sweeps, spring reverb splashes!) */
#include "mdb/gen.h"
#include "mdb/dsp.h"
#include "mdb/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MDB_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MDB_STYLE_COUNT] = {
    "1-DROP", "STEPPERS", "DIGI RAG", "KING DUB", "RUB-A-DB", "JNGL DUB"
};

static const uint16_t k_scale_masks[MDB_SCALE_COUNT] = {
    0x0AD5u,
    0x0AD5u ^ (1u << 8) ^ (1u << 9),
    0x05ADu,
    0x0AB5u,
    0x05B3u,
    0x018Du,
    0x04A5u
};

static const uint8_t k_scale_lens[MDB_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MDB_SCALE_COUNT][7] = {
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
    uint8_t qual[4]; /* 0=min, 1=maj, 2=dom, 3=sus */
} mdb_prog_t;

/* 48 Authentic Jamaican 1-to-3 Chord Riddims (Roots, Steppers, Digital, King Tubby, Rub-a-Dub, Jungle Dub) */
static const mdb_prog_t k_progs[MDB_STYLE_COUNT][8] = {
    /* 0: 1-DROP — Classic Roots Reggae 2-chord & 3-chord riddims (i-iv, i-bVII, I-IV-V) */
    { { { 0, 0, 10, 10 }, { 0, 0, 1, 1 } }, { { 0, 5, 0, 5 },   { 0, 0, 0, 0 } },
      { { 0, 10, 0, 10 }, { 0, 1, 0, 1 } }, { { 0, 5, 7, 0 },   { 1, 1, 1, 1 } },
      { { 0, 8, 10, 0 },  { 0, 1, 1, 0 } }, { { 0, 0, 5, 7 },   { 0, 0, 0, 0 } },
      { { 0, 2, 0, 10 },  { 0, 0, 0, 1 } }, { { 0, 10, 5, 0 },  { 1, 1, 1, 1 } } },
    /* 1: STEPPERS — UK Sound System militant minor pedals & bVII lifts */
    { { { 0, 0, 0, 10 },  { 0, 0, 0, 1 } }, { { 0, 0, 5, 0 },   { 0, 0, 0, 0 } },
      { { 0, 0, 8, 7 },   { 0, 0, 1, 0 } }, { { 0, 10, 8, 7 },  { 0, 1, 1, 0 } },
      { { 0, 0, 0, 0 },   { 0, 0, 0, 0 } }, { { 0, 5, 10, 0 },  { 0, 0, 1, 0 } },
      { { 0, 0, 1, 0 },   { 0, 0, 1, 0 } }, { { 0, 8, 0, 10 },  { 0, 1, 0, 1 } } },
    /* 2: DIGI RAG — Sleng Teng / 80s Kingston Digital Ragga riddims */
    { { { 0, 10, 0, 10 }, { 1, 1, 1, 1 } }, { { 0, 5, 7, 5 },   { 1, 1, 2, 1 } },
      { { 0, 0, 10, 5 },  { 0, 0, 1, 0 } }, { { 0, 8, 10, 0 },  { 0, 1, 1, 0 } },
      { { 0, 3, 5, 7 },   { 0, 1, 0, 2 } }, { { 0, 5, 10, 7 },  { 0, 0, 1, 2 } },
      { { 0, 0, 5, 10 },  { 1, 1, 1, 1 } }, { { 0, 10, 8, 7 },  { 0, 1, 1, 2 } } },
    /* 3: KING DUB — King Tubby / Scientist hypnotic 1-2 chord minor dub plates */
    { { { 0, 0, 0, 0 },   { 0, 0, 0, 0 } }, { { 0, 0, 10, 0 },  { 0, 0, 1, 0 } },
      { { 0, 5, 0, 0 },   { 0, 0, 0, 0 } }, { { 0, 0, 5, 10 },  { 0, 0, 0, 1 } },
      { { 0, 10, 0, 7 },  { 0, 1, 0, 0 } }, { { 0, 8, 5, 0 },   { 0, 1, 0, 0 } },
      { { 0, 2, 0, 0 },   { 0, 0, 0, 0 } }, { { 0, 0, 8, 10 },  { 0, 0, 1, 1 } } },
    /* 4: RUB-A-DB — Studio One / Channel One warm major & Dorian Rockers */
    { { { 0, 5, 7, 5 },   { 1, 1, 1, 1 } }, { { 0, 2, 5, 7 },   { 1, 0, 1, 2 } },
      { { 0, 10, 5, 0 },  { 0, 1, 0, 0 } }, { { 0, 9, 5, 7 },   { 1, 0, 1, 2 } },
      { { 0, 5, 0, 7 },   { 0, 0, 0, 2 } }, { { 0, 3, 5, 0 },   { 0, 1, 0, 0 } },
      { { 0, 0, 5, 5 },   { 1, 1, 1, 1 } }, { { 0, 10, 0, 5 },  { 0, 1, 0, 0 } } },
    /* 5: JNGL DUB — Dubwise Jungle sound-system plates */
    { { { 0, 0, 10, 0 },  { 0, 0, 1, 0 } }, { { 0, 8, 10, 0 },  { 0, 1, 1, 0 } },
      { { 0, 5, 8, 7 },   { 0, 0, 1, 2 } }, { { 0, 0, 5, 0 },   { 0, 0, 0, 0 } },
      { { 0, 10, 8, 7 },  { 0, 1, 1, 2 } }, { { 0, 0, 1, 0 },   { 0, 0, 1, 0 } },
      { { 0, 3, 10, 0 },  { 0, 1, 1, 0 } }, { { 0, 0, 0, 10 },  { 0, 0, 0, 1 } } }
};

const char *mdb_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mdb_scale_short(uint8_t scale)  { return k_scale_short[scale % MDB_SCALE_COUNT]; }
const char *mdb_style_name(uint8_t style)   { return k_style_names[style % MDB_STYLE_COUNT]; }

bool mdb_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MDB_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mdb_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mdb_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mdb_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mdb_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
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
            uint8_t alt = mdb_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mdb_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

/* ==================== LIVE HARMONY ANALYZER ==================== */

void mdb_analyze_harmony(const mdb_project_t *proj, mdb_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mdb_scene_t *sc = &proj->scenes[proj->active_scene % MDB_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MDB_TRK_BASS].length ? proj->tracks[MDB_TRK_BASS].length : 16u;
    uint8_t mlen = proj->tracks[MDB_TRK_MID].length  ? proj->tracks[MDB_TRK_MID].length  : 16u;
    uint8_t hlen = proj->tracks[MDB_TRK_HI].length   ? proj->tracks[MDB_TRK_HI].length   : 16u;

    for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mdb_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 5u; /* Bass is tonal king in Dub! */
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mdb_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mdb_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MDB_SCALE_COUNT;
        const mdb_prog_t *pr = &k_progs[proj->style % MDB_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b]  = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root  = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MDB_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MDB_SCALE_COUNT; ++sc_id) {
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
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MDB_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) { best_score = score; best_root = r; best_scale = sc_id; }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mdb_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) { max_w = bar_hist[b][pc]; broot = pc; }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mdb_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mdb_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        if (has_M3) out_ctx->bar_qual[b] = 1u;
        else if (has_m3) out_ctx->bar_qual[b] = 0u;
        else out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== AUTHENTIC JAMAICAN / UK DUB GENERATORS ==================== */

static void build_drums_pattern(mdb_scene_t *sc, uint8_t len, mdb_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mdb_rng_next(rng) % 3u);

    for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask  = 0u;
        uint8_t acc   = 0u;
        uint8_t vel   = 96u;
        int8_t  micro = 0;

        switch ((uint8_t)style) {
        case 0u: /* 1-DROP (RUL-DUB-001): Beat 1 EMPTY, Kick + Rimshot together on Beat 3 (step 8)! */
            if (p == 8u) { mask |= (MDB_DRUM_BIT_KICK | MDB_DRUM_BIT_RIM); acc |= MDB_DRUM_BIT_KICK; vel = 114u; }
            if ((p & 1u) == 0u) { mask |= MDB_DRUM_BIT_CH; vel = (p == 2u || p == 6u || p == 10u || p == 14u) ? 88u : 66u; micro = 2; }
            if (p == 12u && (bar & 1u)) { mask |= MDB_DRUM_BIT_OH; vel = 76u; }
            if ((p == 4u || p == 14u) && var != 0u && mdb_rng_unif(rng) < 0.35f) { mask |= MDB_DRUM_BIT_RIM; vel = 68u; micro = 2; }
            break;

        case 1u: /* STEPPERS (UK Sound System): Militant 4-on-the-floor kick + heavy beat-3 snare/rim! */
            if ((p & 3u) == 0u) { mask |= MDB_DRUM_BIT_KICK; acc |= MDB_DRUM_BIT_KICK; vel = 116u; }
            if (p == 8u) { mask |= (MDB_DRUM_BIT_SNARE | MDB_DRUM_BIT_RIM); acc |= MDB_DRUM_BIT_SNARE; vel = 118u; }
            if ((p & 1u) == 0u) { mask |= MDB_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 90u : 68u; }
            if (p == 6u || p == 14u) { mask |= MDB_DRUM_BIT_OH; vel = 82u; }
            break;

        case 2u: /* DIGI RAG: Digital Dancehall / Sleng Teng 3+3+2 dembow syncopation */
            if (p == 0u || p == 6u || p == 8u || (p == 14u && (bar & 1u))) { mask |= MDB_DRUM_BIT_KICK; acc |= MDB_DRUM_BIT_KICK; }
            if (p == 3u || p == 6u || p == 11u || p == 14u) { mask |= MDB_DRUM_BIT_RIM; acc |= MDB_DRUM_BIT_RIM; }
            if (p == 4u || p == 12u) { mask |= MDB_DRUM_BIT_SNARE; vel = 104u; }
            if ((p & 1u) == 0u) { mask |= MDB_DRUM_BIT_CH; vel = 80u; }
            break;

        case 3u: /* KING DUB: Deep Roots King Tubby One-Drop with echoing rimshots & open space! */
            if (p == 8u || (bar == 3u && p == 14u)) { mask |= MDB_DRUM_BIT_KICK; acc |= MDB_DRUM_BIT_KICK; vel = 116u; }
            if (p == 8u) { mask |= MDB_DRUM_BIT_RIM; acc |= MDB_DRUM_BIT_RIM; }
            if (p == 4u && (bar & 1u) == 1u) { mask |= MDB_DRUM_BIT_SNARE; vel = 108u; } /* Dub splash snare! */
            if (p == 0u || p == 2u || p == 6u || p == 8u || p == 10u || p == 14u) { mask |= MDB_DRUM_BIT_CH; vel = 76u; micro = 3; }
            break;

        case 4u: /* RUB-A-DB: Sly Dunbar Rockers (kick 0, 8, 10 + driving snare/rim 4 & 12!) */
            if (p == 0u || p == 8u || (var != 2u && p == 10u)) { mask |= MDB_DRUM_BIT_KICK; acc |= MDB_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MDB_DRUM_BIT_RIM; acc |= MDB_DRUM_BIT_RIM; micro = 2; }
            if (p == 8u && var == 1u) { mask |= MDB_DRUM_BIT_SNARE; vel = 102u; }
            if ((p & 1u) == 0u) { mask |= MDB_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 88u : 68u; micro = 2; }
            if (p == 14u && (bar & 1u)) { mask |= MDB_DRUM_BIT_OH; vel = 80u; }
            break;

        default: /* 5: JNGL DUB: Dubwise Jungle two-step breakbeat with half-time dub echo feel */
            if (p == 0u || p == 10u) { mask |= MDB_DRUM_BIT_KICK; acc |= MDB_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MDB_DRUM_BIT_SNARE; acc |= MDB_DRUM_BIT_SNARE; }
            if (p == 7u || p == 9u || p == 15u) { mask |= MDB_DRUM_BIT_RIM; vel = 50u; }
            if ((p & 1u) == 0u) { mask |= MDB_DRUM_BIT_CH; vel = 78u; }
            if (p == 14u) { mask |= MDB_DRUM_BIT_OH; vel = 82u; }
            break;
        }

        if (c > 0.14f) {
            int dv = (int)(mdb_rng_gauss_approx(rng) * (5.0f + 12.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 44 ? 44 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }

    /* Bar-4 Classic Jamaican Timbale / Rimshot Dub Turnaround Fill! */
    uint8_t ft = (uint8_t)(mdb_rng_next(rng) % 4u);
    if (ft == 0u) {
        sc->drums[60].mask |= MDB_DRUM_BIT_RIM;   sc->drums[60].vel = 88u;
        sc->drums[62].mask |= MDB_DRUM_BIT_SNARE; sc->drums[62].vel = 104u;
        sc->drums[63].mask |= MDB_DRUM_BIT_RIM;   sc->drums[63].vel = 116u;
    } else if (ft == 1u) {
        sc->drums[61].mask |= MDB_DRUM_BIT_SNARE; sc->drums[61].vel = 80u;
        sc->drums[62].mask |= MDB_DRUM_BIT_SNARE; sc->drums[62].vel = 100u;
        sc->drums[63].mask |= (MDB_DRUM_BIT_SNARE | MDB_DRUM_BIT_CLAP); sc->drums[63].vel = 118u;
    } else if (ft == 2u) {
        sc->drums[62].mask |= MDB_DRUM_BIT_KICK;  sc->drums[62].vel = 102u;
        sc->drums[63].mask |= MDB_DRUM_BIT_OH;    sc->drums[63].vel = 92u;
    } else {
        /* Space Drop into beat 1! */
        sc->drums[60].mask = MDB_DRUM_BIT_SNARE; sc->drums[60].vel = 114u;
        sc->drums[61].mask = 0u; sc->drums[62].mask = 0u; sc->drums[63].mask = 0u;
    }
    (void)len;
}

static void build_bass_pattern(mdb_scene_t *sc, const mdb_harmony_ctx_t *h, mdb_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mdb_rng_next(rng) % 6u);

    /* RUL-DUB-001: Melodic, syncopated Jamaican Dub Basslines with 25-45% structural rests! */
    static const uint16_t k_dub_bass[6] = {
        0x2491u, /* Classic Roots One-Drop: 0, 4, 7, 10, 13 (deep space on beats 2 & 4!) */
        0x4449u, /* King Tubby Hypnotic Sub: 0, 3, 6, 10, 14 */
        0x1249u, /* Steppers Militant Drive: 0, 3, 6, 9, 12 */
        0x4845u, /* Rub-a-Dub Melodic Riff: 0, 2, 6, 11, 14 */
        0x2441u, /* Heavy Spacious Dub Plate: 0, 6, 10, 13 */
        0x5249u  /* Digi Ragga Sleng Bounce: 0, 3, 6, 9, 12, 14 */
    };
    if ((uint8_t)style == 1u) arch = 2u;
    else if ((uint8_t)style == 2u) arch = 5u;

    /* 1-bar relative melodic Dub bass motif (Root, 3rd, 5th, b7, Oct) */
    static const int8_t k_dub_mel[6][8] = {
        { 0, 0, 7, 10, 7, 5, 3, 0 },
        { 0, 7, 12, 10, 7, 3, 5, 0 },
        { 0, 0, 3, 5, 7, 5, 3, 0 },
        { 0, 10, 7, 5, 0, 3, 7, 0 },
        { 0, 0, 7, 5, 3, 0, 10, 0 },
        { 0, 5, 7, 10, 12, 10, 7, 5 }
    };
    uint8_t mel_id = (uint8_t)(mdb_rng_next(rng) % 6u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u);

        uint8_t hit_i = 0u;
        for (uint8_t p = 0u; p < 16u; ++p) {
            if ((k_dub_bass[arch] & (1u << p)) == 0u) continue;
            uint8_t s = (uint8_t)(bar * 16u + p);

            int8_t iv = k_dub_mel[mel_id][hit_i & 7u];
            if (bar == 3u && p >= 12u) iv = (mdb_rng_next(rng) & 1u) ? 7 : 10; /* Turnaround walk */
            if (p == 0u) iv = 0;
            hit_i++;

            uint8_t note = mdb_quantize_to_scale((uint8_t)((int)base_midi + (int)iv), h->root_pc, h->scale);
            while (note > 46u) note = (uint8_t)(note - 12u);

            bool slide = (p >= 10u) && (mdb_rng_unif(rng) < 0.22f + 0.25f * c);
            sc->bass[s].note     = note;
            sc->bass[s].vel      = (uint8_t)((p == 0u || p == 10u) ? 116u : 98u);
            sc->bass[s].flags    = (uint8_t)(1u | (slide ? 2u : 0u) | (p == 0u ? 4u : 0u));
            sc->bass[s].gate_len = (p == 0u || p == 6u) ? 3u : 2u;
        }
    }
}

static void build_mid_pattern(mdb_scene_t *sc, const mdb_harmony_ctx_t *h, mdb_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mdb_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        uint8_t voicing = (qual == 1u) ? MDB_CHORD_MAJ7_A : ((qual == 2u) ? MDB_CHORD_DOM9 : MDB_CHORD_MIN7_A);

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 1u; /* RUL-DUB-001: Crisp short Jamaican guitar/organ skank (gate 1)! */

            /* Authentic Kingston Offbeat Skank on & of 1, 2, 3, 4 (steps 2, 6, 10, 14) + Organ Bubble! */
            if (p == 2u || p == 6u || p == 10u || p == 14u) hit = true;
            if (arch == 1u && (p == 3u || p == 11u)) hit = true;              /* Double-skank chop! */
            else if (arch == 2u && (p == 4u || p == 12u)) hit = true;         /* Organ bubble interlock! */
            else if (arch == 3u && (uint8_t)style == 3u && (bar & 1u) == 1u && p >= 10u) hit = false; /* King Tubby space! */

            if (!hit && p == 15u && bar == 3u && mdb_rng_unif(rng) < 0.25f * c) hit = true;
            if (!hit) continue;

            sc->mid[s].note     = root_midi;
            sc->mid[s].vel      = (uint8_t)((p == 2u || p == 10u) ? 98u : 84u);
            sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
            sc->mid[s].gate_len = glen;
        }
    }
}

static void build_hi_pattern(mdb_scene_t *sc, const mdb_harmony_ctx_t *h, mdb_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MDB_SCALE_COUNT];
    uint8_t contour = (uint8_t)(mdb_rng_next(rng) % 6u);
    uint8_t rhy_id  = (uint8_t)(mdb_rng_next(rng) % 8u);
    (void)style;

    /* 6 Augustus Pablo Melodica / Dub Horn / Dub Siren Contours (sparse & soulful!) */
    static const int8_t k_contours[6][6] = {
        { 0, 2, 4, 2, 0, 4 }, /* Augustus Pablo Far East Melodica */
        { 4, 3, 2, 0, 2, 0 }, /* Kingston Brass Horn Answer */
        { 0, 4, 5, 4, 2, 0 }, /* Roots Dub Call */
        { 2, 4, 2, 0, 4, 2 }, /* Rub-a-Dub Organ Counter */
        { 0, 0, 4, 3, 2, 0 }, /* Sound-System Siren Ping */
        { 4, 2, 3, 4, 2, 0 }  /* Jungle Dubwise Stab */
    };

    /* 8 Sparse Dub Echo Call-and-Response Rhythms (leaving vast air for RE-201 delay tails!) */
    static const uint8_t k_rhy[8][6] = {
        { 0u, 6u, 12u, 255u, 255u, 255u },
        { 4u, 10u, 14u, 255u, 255u, 255u },
        { 0u, 8u, 255u, 255u, 255u, 255u },
        { 2u, 10u, 255u, 255u, 255u, 255u },
        { 0u, 3u, 8u, 14u, 255u, 255u },
        { 6u, 14u, 255u, 255u, 255u, 255u },
        { 0u, 4u, 10u, 255u, 255u, 255u },
        { 8u, 11u, 14u, 255u, 255u, 255u }
    };

    int8_t root_deg = (int8_t)(mdb_rng_next(rng) % slen);
    uint8_t base_oct = 60u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        /* Leave bar 1 or bar 3 airy so delay echoes become part of the melody! */
        if (bar == 1u && mdb_rng_unif(rng) < 0.45f) continue;

        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);

        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t p = k_rhy[rhy_id][i];
            if (p >= 16u) break;
            if (mdb_rng_unif(rng) > (0.62f + 0.25f * c)) continue;

            uint8_t s = (uint8_t)(bar * 16u + p);
            int idx = answer_bar ? (5 - (int)i) : (int)i;
            int d = (int)root_deg + (int)k_contours[contour][idx];
            while (d < 0) d += (int)slen;
            uint8_t iv = k_scale_deg[h->scale % MDB_SCALE_COUNT][(uint8_t)(d % (int)slen)];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));

            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note < 60u) note = (uint8_t)(note + 12u);
            while (note > 75u) note = (uint8_t)(note - 12u);

            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((i == 0u) ? 94u : 78u);
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = (i == 0u) ? 3u : 2u;
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mdb_gen_full_beat(mdb_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) proj->style = (uint8_t)(mdb_rng_next(rng) % MDB_STYLE_COUNT);
    mdb_style_t st = (mdb_style_t)(proj->style % MDB_STYLE_COUNT);

    static const uint8_t k_dub_roots[8] = { 0u, 2u, 4u, 5u, 7u, 9u, 10u, 11u };
    proj->root_pc = k_dub_roots[mdb_rng_next(rng) % 8u];

    switch ((uint8_t)st) {
    case 0u: proj->scale = MDB_SCALE_AEOLIAN; proj->bpm = (uint16_t)(68u + (mdb_rng_next(rng) % 10u)); proj->swing = 58u; break; /* 1-DROP */
    case 1u: proj->scale = MDB_SCALE_AEOLIAN; proj->bpm = (uint16_t)(132u + (mdb_rng_next(rng) % 10u));proj->swing = 52u; break; /* STEPPERS */
    case 2u: proj->scale = MDB_SCALE_DORIAN;  proj->bpm = (uint16_t)(84u + (mdb_rng_next(rng) % 10u)); proj->swing = 55u; break; /* DIGI RAG */
    case 3u: proj->scale = MDB_SCALE_AEOLIAN; proj->bpm = (uint16_t)(64u + (mdb_rng_next(rng) % 10u)); proj->swing = 59u; break; /* KING DUB */
    case 4u: proj->scale = (mdb_rng_next(rng) & 1u) ? MDB_SCALE_MAJOR : MDB_SCALE_DORIAN;
             proj->bpm = (uint16_t)(74u + (mdb_rng_next(rng) % 10u)); proj->swing = 57u; break; /* RUB-A-DB */
    default: proj->scale = MDB_SCALE_AEOLIAN; proj->bpm = (uint16_t)(146u + (mdb_rng_next(rng) % 14u));proj->swing = 50u; break; /* JNGL DUB */
    }

    mdb_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    const mdb_prog_t *pr = &k_progs[st][mdb_rng_next(rng) % 8u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    static const uint8_t k_style_presets[MDB_STYLE_COUNT][4] = {
        { MDB_KIT_RAGGA_DUB,    MDB_BASS_DUB_ROUND,     MDB_MID_DUB_ORGAN,   MDB_HI_TAPE_FLUTE   }, /* 1-DROP */
        { MDB_KIT_CIRCUIT_808,  MDB_BASS_PURE_SUB,      MDB_MID_DUB_ORGAN,   MDB_HI_RAGGA_STAB   }, /* STEPPERS */
        { MDB_KIT_WESTCOAST_94, MDB_BASS_WEST_MOOG,     MDB_MID_BARK_TINE,   MDB_HI_RAGGA_STAB   }, /* DIGI RAG */
        { MDB_KIT_LOFI_ROOM,    MDB_BASS_DUB_ROUND,     MDB_MID_FM_EPIANO,   MDB_HI_TAPE_FLUTE   }, /* KING DUB */
        { MDB_KIT_JAZZ_BRUSH,   MDB_BASS_DUB_ROUND,     MDB_MID_DUB_ORGAN,   MDB_HI_GFUNK_WHISTLE}, /* RUB-A-DB */
        { MDB_KIT_BOOMBAP_12B,  MDB_BASS_SUB_808_GLIDE, MDB_MID_DUSTY_PLUCK, MDB_HI_RAGGA_STAB   }  /* JNGL DUB */
    };
    for (uint8_t t = 0u; t < MDB_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mdb_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MDB_NUM_PRESETS);
        if (c > 0.48f && mdb_rng_unif(rng) < (c - 0.28f)) {
            p_id = (uint8_t)(mdb_rng_next(rng) % MDB_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mdb_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mdb_scene_t *sc = &proj->scenes[proj->active_scene % MDB_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MDB_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mdb_gen_vary_track_pattern(mdb_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MDB_NUM_TRACKS;

    mdb_harmony_ctx_t h;
    mdb_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mdb_scene_t *sc = &proj->scenes[proj->active_scene % MDB_NUM_SCENES];
    mdb_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.25f + 0.62f * c;
    mdb_style_t st = (mdb_style_t)(proj->style % MDB_STYLE_COUNT);

    if (track_id == MDB_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MDB_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
            bool anchor = ((s & 15u) == 8u); /* Beat-3 One-Drop anchor! */
            if (mdb_rng_unif(rng) < (anchor ? 0.15f : mut_prob)) sc->drums[s] = candidate.drums[s];
        }
    } else if (track_id == MDB_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
            if (mdb_rng_unif(rng) < mut_prob) sc->bass[s] = candidate.bass[s];
        }
    } else if (track_id == MDB_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
            if (mdb_rng_unif(rng) < 0.65f + 0.30f * c) sc->mid[s] = candidate.mid[s];
        }
    } else {
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MDB_MAX_STEPS; ++s) {
            if (mdb_rng_unif(rng) < 0.72f + 0.25f * c) sc->hi[s] = candidate.hi[s];
        }
    }
}

void mdb_gen_mutate_track_params(mdb_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MDB_NUM_TRACKS;
    mdb_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mdb_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mdb_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MDB_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MDB_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mdb_gen_new_track_preset(mdb_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MDB_NUM_TRACKS;
    mdb_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MDB_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mdb_rng_next(rng) % (MDB_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MDB_NUM_PRESETS);
    tc->preset = next;
    mdb_preset_defaults(track_id, next, tc->p);
    mdb_gen_mutate_track_params(proj, track_id, rng);
}

void mdb_gen_clear_track(mdb_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mdb_scene_t *sc = &proj->scenes[proj->active_scene % MDB_NUM_SCENES];
    switch (track_id % MDB_NUM_TRACKS) {
    case MDB_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MDB_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MDB_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== 32-BAR KING TUBBY CONSOLE-AS-INSTRUMENT AUTO-MIX ==================== */

const char *mdb_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "DUB", "DRP", "ECH", "SKK", "SRN", "BUB", "BRK" };
    return k_ph[phase % 7u];
}

void mdb_autojam_init(mdb_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mdb_autojam_set_active(mdb_autojam_t *aj, mdb_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase     = 0u;
        for (uint8_t t = 0u; t < MDB_NUM_TRACKS; ++t) {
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
        for (uint8_t t = 0u; t < MDB_NUM_TRACKS; ++t) {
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

void mdb_autojam_on_bar(mdb_autojam_t *aj, mdb_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;          /* 16-bar Dub Version cycle */
    uint32_t arch  = (aj->bar_count >> 4) & 3u;    /* 4 King Tubby mixing desk scripts */

    /* RUL-DUB-002: Keep Drums + Bass anchored >=75% of bars while sculpting Skank/Siren & RE-201 sends! */
    if (cycle == 0u || cycle == 8u) {
        /* Bar 1 & Bar 9: Full Riddim Drop */
        aj->phase = (cycle == 0u) ? 0u : 1u; /* DUB / DRP */
        for (uint8_t t = 0u; t < MDB_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (cycle == 8u && mdb_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(2u + (mdb_rng_next(rng) & 1u)); /* Evolve Skank or Siren */
            mdb_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 2u || cycle == 3u) {
        /* Bars 3..4: Subtractive Bass + Drum Strip (mute Skank, let RE-201 tail dissolve!) */
        aj->phase = 3u; /* SKK */
        proj->tracks[MDB_TRK_MID].mute = 1u;
        proj->fx.dly_mix = (uint8_t)(42u + (uint8_t)(c * 24.0f));
        proj->fx.dly_fb  = (uint8_t)(68u + (uint8_t)(c * 18.0f)); /* Safe tanh RE-201 swell! */
    } else if (cycle == 5u) {
        /* Bar 6: Bring Skank back in, mute Siren for bubbling organ pocket */
        aj->phase = 5u; /* BUB */
        proj->tracks[MDB_TRK_MID].mute = 0u;
        proj->tracks[MDB_TRK_HI].mute  = 1u;
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
    } else if (cycle == 7u) {
        /* Bar 8: King Tubby HPF Sweep + Dub Echo Explosion (1-bar Bass/Drum break!) */
        aj->phase = 2u; /* ECH */
        proj->tracks[MDB_TRK_HI].mute   = 0u;
        proj->tracks[MDB_TRK_BASS].mute = (arch == 1u) ? 0u : 1u;
        proj->fx.flt_mix    = (uint8_t)(46u + (uint8_t)(c * 34.0f));
        proj->fx.flt_cutoff = 68u; /* Classic Tubby high-pass console filter! */
        proj->fx.dly_mix    = (uint8_t)(52u + (uint8_t)(c * 28.0f));
        proj->fx.dly_fb     = (uint8_t)(76u + (uint8_t)(c * 12.0f)); /* Near self-oscillation, tanh-protected! */
    } else if (cycle == 11u) {
        /* Bar 12: Dub Siren / Horn Echo Splash over Drums+Bass */
        aj->phase = 4u; /* SRN */
        proj->tracks[MDB_TRK_MID].mute = 1u;
        proj->tracks[MDB_TRK_HI].mute  = 0u;
        proj->fx.dly_mix = (uint8_t)(48u + (uint8_t)(c * 26.0f));
        proj->fx.dly_fb  = (uint8_t)(72u + (uint8_t)(c * 14.0f));
    } else if (cycle == 12u) {
        /* Bar 13: Pull feedback back cleanly (RUL-DUB-003: never hold self-oscillation > 2 bars!) */
        aj->phase = 0u;
        proj->tracks[MDB_TRK_MID].mute = 0u;
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mdb_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mdb_rng_next(rng) % 3u));
            mdb_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        /* Bar 16: Drum+Echo Break into next Dub Version */
        aj->phase = 6u; /* BRK */
        proj->tracks[MDB_TRK_MID].mute = 1u;
        proj->fx.flt_mix    = (uint8_t)(38u + (uint8_t)(c * 32.0f));
        proj->fx.flt_cutoff = 64u;
    }

    for (uint8_t t = 0u; t < MDB_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
