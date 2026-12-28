/* MOONAMBIENT Generative Composition, Modal Harmony & Slow-Evolution Auto-Mix (Primata v2.1)
 * Implements Primata Musicology RUL-AMB-001, R-AMBIENT-minimum_gap, R-AMBIENT-silence, R-AMBIENT-tail:
 *  - 6 authentic Ambient styles: SPACE AMB, DARK DRN, TAPE ETH, BIOLUM, ARCTIC, BERLIN
 *  - Accurate Lydian/Dorian/Minor/Major/Pentatonic/Hirajoshi/Quartal pitch-class bitmasks
 *  - 48 modal & open-voicing Ambient progressions (8/style) avoiding harsh functional tension
 *  - Brian Eno asynchronous polymetric track loops (16 / 24 / 32 / 20 steps) for non-repeating drift
 *  - Minimum-gap spacing (R-AMBIENT-minimum_gap) for sparse crystalline chimes & Berlin 12-step arps
 *  - 32-bar / 4-archetype Laurie Spiegel slow-swell Auto-Mix preserving reverb/delay tails. */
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

/* Explicit scale pitch-class bitmasks matching k_scale_short exactly */
static const uint16_t k_scale_masks[MAB_SCALE_COUNT] = {
    /* 0: LYDIAN     0, 2, 4, 6, 7, 9, 11 */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<11),
    /* 1: DORIAN     0, 2, 3, 5, 7, 9, 10 */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),
    /* 2: AEOLIAN    0, 2, 3, 5, 7, 8, 10 */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),
    /* 3: MAJOR      0, 2, 4, 5, 7, 9, 11 */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11),
    /* 4: PENTATONIC 0, 2, 4, 7, 9 */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<9),
    /* 5: HIRAJOSHI  0, 2, 3, 7, 8 */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<7)|(1u<<8),
    /* 6: QUARTAL/YO 0, 2, 5, 7, 10 */
    (1u<<0)|(1u<<2)|(1u<<5)|(1u<<7)|(1u<<10)
};

static const uint8_t k_scale_lens[MAB_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 5u, 5u, 5u };
static const uint8_t k_scale_deg[MAB_SCALE_COUNT][7] = {
    { 0, 2, 4, 6, 7, 9, 11 }, /* LYD */
    { 0, 2, 3, 5, 7, 9, 10 }, /* DOR */
    { 0, 2, 3, 5, 7, 8, 10 }, /* MIN */
    { 0, 2, 4, 5, 7, 9, 11 }, /* MAJ */
    { 0, 2, 4, 7, 9, 0,  0 }, /* PNT */
    { 0, 2, 3, 7, 8, 0,  0 }, /* HIR */
    { 0, 2, 5, 7, 10,0,  0 }  /* QRT */
};

/* 48 Ambient Modal Progressions (8 per style; quality 0=min, 1=maj, 2=open/dom, 3=sus2) */
typedef struct {
    int8_t  roots[4];
    uint8_t qual[4];
} mab_prog_t;

static const mab_prog_t k_progs[MAB_STYLE_COUNT][8] = {
    /* 0: SPACE AMB — Floating Lydian & Eno Music for Airports progressions */
    { { { 0, 0, 2, 2 },  { 1, 3, 1, 3 } },  { { 0, 7, 2, 0 },  { 1, 3, 1, 1 } },
      { { 0, 4, 9, 7 },  { 1, 0, 0, 3 } },  { { 0, 2, 4, 2 },  { 1, 1, 0, 3 } },
      { { 0, 7, 9, 2 },  { 3, 1, 0, 1 } },  { { 0, 0, 7, 7 },  { 1, 1, 3, 3 } },
      { { 0, 9, 2, 7 },  { 1, 0, 1, 3 } },  { { 0, 5, 7, 0 },  { 1, 1, 3, 1 } } },
    /* 1: DARK DRN — Glacial Pedal Drones, Deep Minor/Phrygian Tectonic Shifts */
    { { { 0, 0, 0, 0 },  { 3, 0, 3, 0 } },  { { 0, 0, 8, 8 },  { 0, 3, 1, 3 } },
      { { 0, 0, 10, 0 }, { 0, 0, 3, 0 } },  { { 0, 7, 8, 0 },  { 3, 3, 1, 0 } },
      { { 0, 0, 5, 5 },  { 0, 3, 0, 3 } },  { { 0, 3, 8, 0 },  { 0, 1, 1, 3 } },
      { { 0, 10, 7, 0 }, { 3, 3, 0, 3 } },  { { 0, 8, 5, 0 },  { 0, 1, 0, 3 } } },
    /* 2: TAPE ETH — Warm Dorian/Ambient Dub Cassette Loops */
    { { { 0, 5, 0, 5 },  { 0, 1, 0, 3 } },  { { 0, 10, 5, 0 }, { 0, 1, 1, 0 } },
      { { 0, 2, 5, 0 },  { 0, 0, 1, 3 } },  { { 0, 7, 10, 5 }, { 0, 0, 1, 1 } },
      { { 0, 0, 10, 10 },{ 0, 3, 1, 3 } },  { { 0, 3, 5, 10 }, { 0, 1, 1, 1 } },
      { { 0, 9, 5, 2 },  { 1, 0, 1, 0 } },  { { 0, 5, 7, 0 },  { 3, 1, 0, 3 } } },
    /* 3: BIOLUM — Pentatonic & Hirajoshi Organic Forest Soundscapes */
    { { { 0, 7, 9, 4 },  { 3, 1, 0, 0 } },  { { 0, 2, 7, 0 },  { 3, 3, 3, 1 } },
      { { 0, 4, 7, 9 },  { 1, 0, 3, 0 } },  { { 0, 3, 7, 8 },  { 0, 1, 3, 1 } },
      { { 0, 5, 7, 10 }, { 3, 3, 3, 1 } },  { { 0, 2, 5, 7 },  { 3, 0, 1, 3 } },
      { { 0, 9, 4, 7 },  { 1, 0, 0, 3 } },  { { 0, 7, 2, 9 },  { 3, 1, 3, 0 } } },
    /* 4: ARCTIC — Crystalline Quartal & Open-Fifth Ice Landscapes */
    { { { 0, 0, 7, 5 },  { 3, 3, 3, 3 } },  { { 0, 5, 10, 7 }, { 3, 3, 1, 3 } },
      { { 0, 2, 7, 0 },  { 3, 3, 3, 3 } },  { { 0, 10, 5, 0 }, { 3, 1, 3, 3 } },
      { { 0, 7, 0, 10 }, { 3, 3, 3, 1 } },  { { 0, 3, 10, 5 }, { 0, 1, 3, 3 } },
      { { 0, 8, 10, 0 }, { 3, 1, 3, 3 } },  { { 0, 5, 0, 7 },  { 3, 3, 3, 3 } } },
    /* 5: BERLIN — Tangerine Dream / Klaus Schulze Hypnotic Modular Cycles */
    { { { 0, 0, 10, 8 }, { 0, 0, 1, 1 } },  { { 0, 0, 5, 7 },  { 0, 3, 0, 0 } },
      { { 0, 10, 5, 0 }, { 0, 1, 0, 3 } },  { { 0, 0, 3, 10 }, { 0, 0, 1, 1 } },
      { { 0, 7, 5, 0 },  { 0, 0, 1, 0 } },  { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },
      { { 0, 2, 5, 7 },  { 0, 3, 1, 0 } },  { { 0, 0, 7, 10 }, { 0, 3, 0, 1 } } }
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
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mab_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mab_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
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
        uint8_t diff = (uint8_t)((hpc + 12u - chord_pcs[i]) % 12u);
        if (diff == 1u) {
            uint8_t alt = mab_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mab_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

static uint8_t scale_degree_to_midi(uint8_t root_pc, uint8_t scale, int deg, uint8_t base_oct)
{
    uint8_t len = k_scale_lens[scale % MAB_SCALE_COUNT];
    int oct = (int)base_oct;
    while (deg < 0) { deg += (int)len; oct--; }
    while (deg >= (int)len) { deg -= (int)len; oct++; }
    int note = (oct + 1) * 12 + (int)(root_pc % 12u) + (int)k_scale_deg[scale % MAB_SCALE_COUNT][deg];
    if (note < 24) note = 24;
    if (note > 108) note = 108;
    return (uint8_t)note;
}

void mab_analyze_harmony(const mab_project_t *proj, mab_harmony_ctx_t *out)
{
    if (!proj || !out) return;
    memset(out, 0, sizeof(*out));
    const mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];

    uint16_t hist[12];
    memset(hist, 0, sizeof(hist));
    uint16_t total_w = 0u;

    for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
        if ((sc->bass[s].flags & 1u) && sc->bass[s].note > 0u) {
            uint8_t w = ((s & 15u) == 0u) ? 5u : 2u;
            hist[sc->bass[s].note % 12u] += w;
            total_w += w;
        }
        if ((sc->mid[s].flags & 1u) && sc->mid[s].note > 0u) {
            uint8_t r = sc->mid[s].note % 12u;
            hist[r] += 3u;
            hist[(r + 7u) % 12u] += 2u;
            total_w += 5u;
        }
        if ((sc->hi[s].flags & 1u) && sc->hi[s].note > 0u) {
            hist[sc->hi[s].note % 12u] += 1u;
            total_w += 1u;
        }
    }

    if (total_w < 4u) {
        out->root_pc = proj->root_pc % 12u;
        out->scale   = proj->scale % MAB_SCALE_COUNT;
        out->confidence = 0u;
    } else {
        int best_score = -10000;
        uint8_t best_r = proj->root_pc % 12u;
        uint8_t best_sc = proj->scale % MAB_SCALE_COUNT;
        for (uint8_t r = 0u; r < 12u; ++r) {
            for (uint8_t s_i = 0u; s_i < MAB_SCALE_COUNT; ++s_i) {
                uint16_t mask = k_scale_masks[s_i];
                int score = 0;
                for (uint8_t pc = 0u; pc < 12u; ++pc) {
                    uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                    if (mask & (1u << rel)) score += (int)hist[pc] * 3;
                    else                    score -= (int)hist[pc] * 4;
                }
                score += (int)hist[r] * 2;
                if (r == (proj->root_pc % 12u)) score += 3;
                if (s_i == (proj->scale % MAB_SCALE_COUNT)) score += 2;
                if (score > best_score) {
                    best_score = score;
                    best_r = r;
                    best_sc = s_i;
                }
            }
        }
        out->root_pc = best_r;
        out->scale   = best_sc;
        int conf = (total_w > 0u) ? (best_score * 25 / (int)total_w) : 0;
        out->confidence = (uint8_t)(conf < 0 ? 0 : (conf > 100 ? 100 : conf));
    }

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t b_root = out->root_pc;
        uint8_t b_qual = (out->scale == 0u || out->scale == 3u) ? 1u : 3u;
        bool found = false;
        for (uint8_t step = 0u; step < 16u; ++step) {
            uint8_t idx = (uint8_t)(bar * 16u + step);
            if ((sc->bass[idx].flags & 1u) && sc->bass[idx].note > 0u) {
                b_root = (uint8_t)(sc->bass[idx].note % 12u);
                found = true;
                break;
            }
        }
        if (!found) {
            for (uint8_t step = 0u; step < 16u; ++step) {
                uint8_t idx = (uint8_t)(bar * 16u + step);
                if ((sc->mid[idx].flags & 1u) && sc->mid[idx].note > 0u) {
                    b_root = (uint8_t)(sc->mid[idx].note % 12u);
                    break;
                }
            }
        }
        out->bar_roots[bar] = b_root;
        out->bar_qual[bar]  = b_qual;
    }
}

static void build_drum_pattern(mab_scene_t *sc, mab_style_t style, uint8_t chaos, uint8_t len, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mab_rng_next(rng) % 4u);

    for (uint8_t s = 0u; s < MAB_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask  = 0u;
        uint8_t acc   = 0u;
        uint8_t vel   = 62u;
        int8_t  micro = 0;

        switch ((uint8_t)style) {
        case 0u: /* SPACE AMB: Subtle cosmic heartbeat + soft distant shimmer */
            if (p == 0u && (bar & 1u) == 0u) { mask |= MAB_DRUM_BIT_KICK; vel = 56u; }
            if (p == 10u && (var != 0u || (bar & 1u))) { mask |= MAB_DRUM_BIT_RIM; vel = 44u; micro = 4; }
            if (p == 6u && mab_rng_unif(rng) < (0.35f + 0.25f * c)) { mask |= MAB_DRUM_BIT_CH; vel = 38u; micro = 3; }
            break;

        case 1u: /* DARK DRN: Near-beatless tectonic low throb every 2 bars */
            if (p == 0u && bar == 0u) { mask |= MAB_DRUM_BIT_KICK; vel = 64u; }
            if (p == 12u && bar == 2u) { mask |= MAB_DRUM_BIT_RIM; vel = 36u; micro = 5; }
            break;

        case 2u: /* TAPE ETH: Gentle Ambient Dub pulse (deep soft kick + muted rim) */
            if (p == 0u || (p == 10u && (bar & 1u))) { mask |= MAB_DRUM_BIT_KICK; vel = 76u; }
            if (p == 8u) { mask |= MAB_DRUM_BIT_RIM; vel = 62u; micro = 3; }
            if ((p & 3u) == 2u) { mask |= MAB_DRUM_BIT_CH; vel = 46u; micro = 3; }
            break;

        case 3u: /* BIOLUM: Organic woodland droplets & soft bamboo clicks (Euclidean 5/16) */
            if (((p * 5u) % 16u) < 5u && (p != 0u || (bar & 1u) == 0u)) {
                mask |= (p & 1u) ? MAB_DRUM_BIT_CH : MAB_DRUM_BIT_RIM;
                vel = (uint8_t)(42u + (p & 3u) * 6u);
                micro = (int8_t)((p & 1u) ? 4 : 1);
            }
            if (p == 0u && bar == 0u) { mask |= MAB_DRUM_BIT_KICK; vel = 58u; }
            break;

        case 4u: /* ARCTIC: Ultra-sparse crystalline clicks (mostly silent!) */
            if (p == 4u && (bar == 0u || bar == 2u)) { mask |= MAB_DRUM_BIT_RIM; vel = 42u; micro = 4; }
            if (p == 14u && bar == 3u) { mask |= MAB_DRUM_BIT_OH; vel = 38u; }
            break;

        default: /* 5: BERLIN — Hypnotic Tangerine Dream muted modular pulse! */
            if (p == 0u || p == 8u) { mask |= MAB_DRUM_BIT_KICK; vel = 78u; }
            if ((p & 1u) == 0u) { mask |= MAB_DRUM_BIT_CH; vel = ((p & 3u) == 0u) ? 62u : 46u; }
            if (p == 4u || p == 12u) { mask |= MAB_DRUM_BIT_RIM; vel = 58u; micro = 1; }
            break;
        }

        if (mask != 0u && c > 0.15f) {
            int dv = (int)(mab_rng_gauss_approx(rng) * (4.0f + 8.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 28 ? 28 : (nv > 102 ? 102 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }
    (void)len;
}

static void build_bass_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;

    /* Berlin School 8-step hypnotic analog octave bassline */
    static const int8_t k_berlin_seq[4][8] = {
        { 0, 0, 12, 0, 7, 0, 10, 0 },
        { 0, 12, 0, 7, 0, 12, 5, 7 },
        { 0, 0, 7, 12, 0, 0, 10, 7 },
        { 0, 7, 12, 7, 0, 5, 7, 10 }
    };
    uint8_t bpat = (uint8_t)(mab_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 28u) base_midi = (uint8_t)(base_midi + 12u);

        if ((uint8_t)style == 5u) { /* BERLIN: Hypnotic driving 8th-note modular bass! */
            for (uint8_t p = 0u; p < 16u; p += 2u) {
                uint8_t s = (uint8_t)(bar * 16u + p);
                int8_t iv = k_berlin_seq[bpat][(p >> 1) & 7u];
                uint8_t note = mab_quantize_to_scale((uint8_t)(base_midi + iv), h->root_pc, h->scale);
                while (note > 48u) note = (uint8_t)(note - 12u);
                sc->bass[s].note     = note;
                sc->bass[s].vel      = (uint8_t)((p == 0u || p == 8u) ? 98u : 82u);
                sc->bass[s].flags    = (uint8_t)(1u | (p == 0u ? 4u : 0u));
                sc->bass[s].gate_len = 2u;
            }
        } else if ((uint8_t)style == 1u) { /* DARK DRN: Deep continuous pedal sub drone */
            uint8_t s = (uint8_t)(bar * 16u);
            sc->bass[s].note     = base_midi;
            sc->bass[s].vel      = 96u;
            sc->bass[s].flags    = (uint8_t)(1u | (bar > 0u ? 2u : 0u)); /* Smooth legato glide */
            sc->bass[s].gate_len = 16u;
        } else { /* SPACE AMB / TAPE ETH / BIOLUM / ARCTIC: Long warm breathing bass tones */
            uint8_t s = (uint8_t)(bar * 16u);
            sc->bass[s].note     = base_midi;
            sc->bass[s].vel      = 92u;
            sc->bass[s].flags    = 1u;
            sc->bass[s].gate_len = 14u;
            /* Occasional soft fifth or octave swell on beat 3 (step 8 or 10) */
            if ((uint8_t)style == 2u || mab_rng_unif(rng) < (0.30f + 0.30f * c)) {
                uint8_t s2 = (uint8_t)(bar * 16u + ((uint8_t)style == 2u ? 10u : 8u));
                uint8_t n2 = mab_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                while (n2 > 48u) n2 = (uint8_t)(n2 - 12u);
                sc->bass[s2].note     = n2;
                sc->bass[s2].vel      = 78u;
                sc->bass[s2].flags    = (uint8_t)(1u | 2u); /* Soft glide */
                sc->bass[s2].gate_len = 6u;
            }
        }
    }
}

static void build_mid_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        /* Open low-dissonance voicings: SUS2, MAJ7, MIN7 (R-AMBIENT-drift) */
        uint8_t voicing = MAB_CHORD_SUS2;
        if (qual == 0u)      voicing = (bar & 1u) ? MAB_CHORD_MIN7_B : MAB_CHORD_MIN7_A;
        else if (qual == 1u) voicing = MAB_CHORD_MAJ7_A;
        else                 voicing = MAB_CHORD_SUS2;

        if ((uint8_t)style == 5u) { /* BERLIN: Lush sustained pad on bar 0 & 2 */
            if ((bar & 1u) == 0u) {
                uint8_t s = (uint8_t)(bar * 16u);
                sc->mid[s].note     = root_midi;
                sc->mid[s].vel      = 84u;
                sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
                sc->mid[s].gate_len = 16u;
            }
        } else {
            /* Offset chord entry gently for organic bloom (step 0 or step 2/4 on odd bars) */
            uint8_t offset = ((bar & 1u) && mab_rng_unif(rng) < (0.35f + 0.30f * c)) ? 2u : 0u;
            uint8_t s = (uint8_t)(bar * 16u + offset);
            sc->mid[s].note     = root_midi;
            sc->mid[s].vel      = (uint8_t)(76u + (bar == 0u ? 8u : 0u));
            sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
            sc->mid[s].gate_len = (uint8_t)(15u - offset);
        }
    }
}

static void build_hi_pattern(mab_scene_t *sc, const mab_harmony_ctx_t *h, mab_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;

    /* R-AMBIENT-minimum_gap: Sparse crystalline chime slots (min 4..6 steps gap!) */
    static const uint16_t k_amb_rhy[8] = {
        0x0401u, 0x1010u, 0x0204u, 0x4001u,
        0x0802u, 0x2008u, 0x0100u, 0x1004u
    };
    /* Berlin School hypnotic 12-step & 8-step modular arpeggio shapes */
    static const int8_t k_berlin_arp[4][8] = {
        { 0, 2, 4, 6, 4, 2, 4, 1 },
        { 0, 4, 2, 5, 4, 7, 5, 2 },
        { 4, 2, 0, 2, 4, 6, 4, 2 },
        { 0, 1, 4, 5, 7, 5, 4, 2 }
    };
    static const int8_t k_contours[6][4] = {
        { 0, 2, 4, 2 }, { 4, 2, 0, 4 }, { 0, 4, 6, 4 },
        { 2, 4, 1, 0 }, { 5, 4, 2, 0 }, { 0, 3, 2, 4 }
    };

    uint8_t rhy_i = (uint8_t)(mab_rng_next(rng) % 8u);
    uint8_t cnt_i = (uint8_t)(mab_rng_next(rng) % 6u);
    uint8_t barp  = (uint8_t)(mab_rng_next(rng) % 4u);
    uint8_t last_step = 200u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint16_t rmask = k_amb_rhy[(rhy_i + bar) % 8u];

        if ((uint8_t)style == 5u) { /* BERLIN: Hypnotic continuous 16th/8th modular sequence! */
            for (uint8_t p = 0u; p < 16u; p += 2u) {
                uint8_t s = (uint8_t)(bar * 16u + p);
                int deg = k_berlin_arp[barp][((p >> 1) + bar * 2u) & 7u];
                uint8_t note = scale_degree_to_midi(h->root_pc, h->scale, deg, 4u);
                note = guard_anti_b9(note, broot, qual, h->root_pc, h->scale);
                while (note < 60u) note = (uint8_t)(note + 12u);
                while (note > 84u) note = (uint8_t)(note - 12u);
                sc->hi[s].note     = note;
                sc->hi[s].vel      = (uint8_t)((p == 0u || p == 8u) ? 92u : 74u);
                sc->hi[s].flags    = 1u;
                sc->hi[s].gate_len = 2u;
            }
            continue;
        }

        uint8_t min_gap = ((uint8_t)style == 1u || (uint8_t)style == 4u) ? 8u : 5u;
        uint8_t phrase_i = 0u;

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            if (((rmask >> p) & 1u) == 0u) continue;
            /* Enforce R-AMBIENT-minimum_gap so sparse chimes always have air & reverb tail! */
            if (last_step != 200u && (uint8_t)(s - last_step) < min_gap) continue;
            if ((uint8_t)style == 1u && (bar & 1u) == 1u && mab_rng_unif(rng) > 0.35f) continue;

            int deg = k_contours[cnt_i][(phrase_i + bar) & 3u];
            if (mab_rng_unif(rng) < 0.25f * c) deg += 2;
            uint8_t oct = ((uint8_t)style == 4u) ? 5u : 4u;
            uint8_t note = scale_degree_to_midi(h->root_pc, h->scale, deg, oct);
            note = guard_anti_b9(note, broot, qual, h->root_pc, h->scale);
            while (note < 62u) note = (uint8_t)(note + 12u);
            while (note > 88u) note = (uint8_t)(note - 12u);

            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)(64u + (uint8_t)(mab_rng_next(rng) % 24u));
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = (uint8_t)(6u + (uint8_t)(mab_rng_next(rng) % 4u));
            last_step = s;
            phrase_i++;
        }
    }
}

void mab_gen_mutate_track_params(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MAB_NUM_TRACKS || !rng) return;
    float c = 0.20f + (float)proj->chaos * 0.008f;
    uint8_t base[4];
    mab_preset_defaults(track_id, proj->tracks[track_id].preset, base);

    for (uint8_t k = 0u; k < 4u; ++k) {
        int cur = (int)proj->tracks[track_id].p[k];
        float spread = 14.0f * c;
        int delta = (int)(mab_rng_gauss_approx(rng) * spread);
        int nv = cur + delta;
        int lo = (int)base[k] - 26; if (lo < 8) lo = 8;
        int hi = (int)base[k] + 26; if (hi > 94) hi = 94;
        if (nv < lo) nv = lo;
        if (nv > hi) nv = hi;
        proj->tracks[track_id].p[k] = (uint8_t)nv;
    }
}

void mab_gen_new_track_preset(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MAB_NUM_TRACKS || !rng) return;
    uint8_t cur = proj->tracks[track_id].preset;
    uint8_t np = (uint8_t)((cur + 1u + (mab_rng_next(rng) % (MAB_NUM_PRESETS - 1u))) % MAB_NUM_PRESETS);
    proj->tracks[track_id].preset = np;
    mab_preset_defaults(track_id, np, proj->tracks[track_id].p);
    mab_gen_mutate_track_params(proj, track_id, rng);
}

void mab_gen_clear_track(mab_project_t *proj, uint8_t track_id)
{
    if (!proj || track_id >= MAB_NUM_TRACKS) return;
    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    if (track_id == MAB_TRK_DRUMS)     memset(sc->drums, 0, sizeof(sc->drums));
    else if (track_id == MAB_TRK_BASS) memset(sc->bass, 0, sizeof(sc->bass));
    else if (track_id == MAB_TRK_MID)  memset(sc->mid, 0, sizeof(sc->mid));
    else if (track_id == MAB_TRK_HI)   memset(sc->hi, 0, sizeof(sc->hi));
}

void mab_gen_vary_track_pattern(mab_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MAB_NUM_TRACKS || !rng) return;
    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];
    mab_harmony_ctx_t h;
    mab_analyze_harmony(proj, &h);
    mab_style_t st = (mab_style_t)(proj->style % MAB_STYLE_COUNT);

    if (track_id == MAB_TRK_DRUMS) {
        build_drum_pattern(sc, st, proj->chaos, proj->tracks[MAB_TRK_DRUMS].length, rng);
    } else if (track_id == MAB_TRK_BASS) {
        build_bass_pattern(sc, &h, st, proj->chaos, rng);
    } else if (track_id == MAB_TRK_MID) {
        build_mid_pattern(sc, &h, st, proj->chaos, rng);
    } else if (track_id == MAB_TRK_HI) {
        build_hi_pattern(sc, &h, st, proj->chaos, rng);
    }
}

void mab_gen_full_beat(mab_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;
    mab_style_t st = (mab_style_t)(proj->style % MAB_STYLE_COUNT);
    mab_scene_t *sc = &proj->scenes[proj->active_scene % MAB_NUM_SCENES];

    /* Style-authentic Ambient BPM & scale recipes */
    static const uint8_t k_bpm_lo[MAB_STYLE_COUNT]   = { 64u, 52u, 70u, 62u, 56u, 96u };
    static const uint8_t k_bpm_span[MAB_STYLE_COUNT] = { 16u, 14u, 18u, 16u, 14u, 18u };
    static const uint8_t k_def_sc[MAB_STYLE_COUNT]   = { 0u,  2u,  1u,  4u,  6u,  1u  }; /* LYD, MIN, DOR, PNT, QRT, DOR */
    static const uint8_t k_roots[6] = { 4u, 2u, 0u, 9u, 7u, 5u }; /* E, D, C, A, G, F */

    proj->bpm     = (uint8_t)(k_bpm_lo[st] + (mab_rng_next(rng) % k_bpm_span[st]));
    proj->swing   = 50u;
    proj->root_pc = k_roots[mab_rng_next(rng) % 6u];
    proj->scale   = k_def_sc[st];

    /* RUL-AMB-001: Brian Eno asynchronous polymetric track loops (non-repeating phase drift!) */
    if ((uint8_t)st == 5u) { /* Berlin School: hypnotic 16/16/32/24 phase */
        proj->tracks[MAB_TRK_DRUMS].length = 16u;
        proj->tracks[MAB_TRK_BASS].length  = 16u;
        proj->tracks[MAB_TRK_MID].length   = 32u;
        proj->tracks[MAB_TRK_HI].length    = 24u;
    } else { /* Classic Eno asynchronous ambient loops */
        proj->tracks[MAB_TRK_DRUMS].length = 16u;
        proj->tracks[MAB_TRK_BASS].length  = 32u;
        proj->tracks[MAB_TRK_MID].length   = 24u;
        proj->tracks[MAB_TRK_HI].length    = 20u;
    }

    const mab_prog_t *pr = &k_progs[st][mab_rng_next(rng) % 8u];
    mab_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    h.confidence = 100u;
    for (uint8_t b = 0u; b < 4u; ++b) {
        h.bar_roots[b] = (uint8_t)((proj->root_pc + (uint8_t)pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    build_drum_pattern(sc, st, proj->chaos, proj->tracks[MAB_TRK_DRUMS].length, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);

    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        mab_gen_new_track_preset(proj, t, rng);
    }

    /* Ambient spatial FX calibration per style */
    proj->sidechain  = ((uint8_t)st == 5u) ? 14u : 6u;
    proj->fx.dly_div = ((uint8_t)st == 5u) ? 4u : 2u;
    proj->fx.dly_fb  = ((uint8_t)st == 1u) ? 58u : 52u;
    proj->fx.dly_mix = ((uint8_t)st == 5u) ? 34u : 28u;
    proj->fx.rev_decay = ((uint8_t)st == 1u || (uint8_t)st == 4u) ? 90u : 84u;
    proj->fx.rev_mix   = ((uint8_t)st == 5u) ? 38u : 46u;
}

/* ============================================================================
 * 32-Bar / 4-Archetype Ambient Slow-Evolution Auto-Mix (Laurie Spiegel Drift)
 * NO sudden hard cuts! Smooth fader swells preserving reverb/delay tails.
 * ============================================================================ */
static const char *k_aj_phases[7] = { "DRF", "SWL", "BLM", "SUS", "WSH", "SPC", "EVO" };

const char *mab_autojam_phase_short(uint8_t phase)
{
    return k_aj_phases[phase % 7u];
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
        aj->bar_count = 0u;
        aj->phase = 0u;
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
            aj->saved_mutes[t] = proj->tracks[t].mute;
            aj->saved_volumes[t] = (proj->tracks[t].volume >= 30u) ? proj->tracks[t].volume : 78u;
            aj->target_volumes[t] = aj->saved_volumes[t];
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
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

void mab_autojam_on_bar(mab_autojam_t *aj, mab_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng) return;
    if (!aj->has_snapshot) mab_autojam_set_active(aj, proj, true);

    aj->bar_count++;
    uint32_t b32 = aj->bar_count % 32u;
    uint32_t arch = (aj->bar_count / 32u) & 3u;

    /* Ambient NEVER hard-mutes tracks mid-phrase (preserves tails via smooth fader swells!) */
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        proj->tracks[t].mute = 0u;
        aj->target_volumes[t] = aj->saved_volumes[t];
    }

    if (b32 < 6u) {
        aj->phase = 0u; /* DRF: Open warm drone + pads settling in */
        aj->target_volumes[MAB_TRK_DRUMS] = (uint8_t)(aj->saved_volumes[MAB_TRK_DRUMS] * 60u / 100u);
        aj->target_volumes[MAB_TRK_HI]    = (uint8_t)(aj->saved_volumes[MAB_TRK_HI] * 70u / 100u);
        proj->fx.flt_mix = 0u;
        proj->fx.dly_mix = aj->saved_dly_mix;
    } else if (b32 < 12u) {
        aj->phase = 1u; /* SWL: Gradual swell bringing chimes & texture up */
        proj->fx.flt_mix    = 18u;
        proj->fx.flt_cutoff = (uint8_t)(38u + (b32 - 6u) * 2u);
    } else if (b32 < 20u) {
        aj->phase = 2u; /* BLM: Full lush harmonic bloom */
        proj->fx.flt_mix = 0u;
        proj->fx.dly_mix = (uint8_t)((aj->saved_dly_mix + 8u <= 60u) ? (aj->saved_dly_mix + 8u) : 60u);
        if (b32 == 14u) {
            mab_gen_vary_track_pattern(proj, MAB_TRK_HI, rng);
        }
    } else if (b32 < 26u) {
        aj->phase = (arch == 1u) ? 5u : 4u; /* WSH / SPC: Deep wash, bass recedes softly */
        aj->target_volumes[MAB_TRK_DRUMS] = (uint8_t)(aj->saved_volumes[MAB_TRK_DRUMS] * 35u / 100u);
        aj->target_volumes[MAB_TRK_BASS]  = (uint8_t)(aj->saved_volumes[MAB_TRK_BASS] * 55u / 100u);
        proj->fx.flt_mix    = 28u;
        proj->fx.flt_cutoff = 36u;
        proj->fx.dly_mix    = 44u;
        proj->fx.dly_fb     = 64u;
    } else {
        aj->phase = 6u; /* EVO: Gentle return & subtle organic timbre mutation */
        proj->fx.flt_mix    = 14u;
        proj->fx.flt_cutoff = 46u;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (b32 == 28u) {
            mab_gen_mutate_track_params(proj, (uint8_t)((arch & 1u) ? MAB_TRK_MID : MAB_TRK_HI), rng);
        }
        if (b32 == 31u) {
            mab_gen_vary_track_pattern(proj, MAB_TRK_DRUMS, rng);
        }
    }

    /* Smooth slow fader recovery & swells (never jumps abruptly!) */
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        int cur = (int)proj->tracks[t].volume;
        int tgt = (int)aj->target_volumes[t];
        int step = 8; /* Extra-gentle ambient fader glide per bar */
        if (cur < tgt) cur = (cur + step > tgt) ? tgt : (cur + step);
        else if (cur > tgt) cur = (cur - step < tgt) ? tgt : (cur - step);
        proj->tracks[t].volume = (uint8_t)cur;
    }
}
