/* MOONCHIP Generative Chiptune Composition, Tracker Arpeggios & Stage Auto-Mix (Primata v2.1)
 * Implements Primata Musicology RUL-CHP-001, R-CHIPTUNE-arp, R-CHIPTUNE-loop:
 *  - 6 authentic Chiptune styles: NES QST, DMG BOY, C64 SID, BOSS 16, FM ARCD, BITPOP
 *  - 48 authentic VGM / Demoscene chord progressions (8/style: Royal Road, Mega Man, Castlevania, SID)
 *  - Rapid tracker-style 16th-note broken-chord arpeggios in Mid & heroic A-A'-B-Turnaround melodies in Hi
 *  - Crisp Triangle/Wave/SID basslines + rapid 1/32 noise/snare tracker fills (accent_mask roll bits)
 *  - 32-bar / 4-archetype Arcade Stage Auto-Mix with smooth manual fader recovery. */
#include "mch/gen.h"
#include "mch/dsp.h"
#include "mch/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MCH_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MCH_STYLE_COUNT] = {
    "NES QST", "DMG BOY", "C64 SID", "BOSS 16", "FM ARCD", "BITPOP"
};

static const uint16_t k_scale_masks[MCH_SCALE_COUNT] = {
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  /* AEOLIAN */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<10),  /* DORIAN */
    (1u<<0)|(1u<<1)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  /* PHRYGIAN */
    (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11),  /* MAJOR */
    (1u<<0)|(1u<<1)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),  /* PHRYG_DOM */
    (1u<<0)|(1u<<2)|(1u<<3)|(1u<<7)|(1u<<8),                   /* HIRAJOSHI */
    (1u<<0)|(1u<<2)|(1u<<5)|(1u<<7)|(1u<<10)                   /* YO_QUARTAL */
};

static const uint8_t k_scale_lens[MCH_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MCH_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 1, 4, 5, 7, 8, 10 },
    { 0, 2, 3, 7, 8, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

/* 48 Authentic VGM & Demoscene Chord Progressions (8 per style; qual: 0=min, 1=maj, 2=dom, 3=sus2) */
typedef struct {
    int8_t  roots[4];
    uint8_t qual[4];
} mch_prog_t;

static const mch_prog_t k_progs[MCH_STYLE_COUNT][8] = {
    /* 0: NES QST — Heroic 8-bit Overworld, Mega Man & Royal Road (IV-V-iii-vi) */
    { { { 0, 7, 9, 5 },  { 1, 1, 0, 1 } },  { { 5, 7, 4, 9 },  { 1, 2, 0, 0 } },
      { { 0, 10, 5, 7 }, { 1, 1, 1, 2 } },  { { 0, 8, 10, 0 }, { 1, 1, 1, 1 } }, /* Mario cadence! */
      { { 0, 5, 7, 0 },  { 1, 1, 2, 1 } },  { { 9, 5, 0, 7 },  { 0, 1, 1, 2 } },
      { { 0, 4, 5, 7 },  { 1, 0, 1, 2 } },  { { 2, 7, 0, 9 },  { 0, 2, 1, 0 } } },
    /* 1: DMG BOY — LSDJ / Game Boy Pocket Electronic & Energetic Minor/Major */
    { { { 0, 8, 3, 10 }, { 0, 1, 1, 1 } },  { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },
      { { 0, 5, 10, 7 }, { 0, 0, 1, 2 } },  { { 0, 3, 5, 10 }, { 0, 1, 0, 1 } },
      { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },  { { 0, 7, 8, 10 }, { 0, 0, 1, 1 } },
      { { 0, 10, 5, 8 }, { 0, 1, 0, 1 } },  { { 5, 7, 9, 0 },  { 1, 1, 0, 1 } } },
    /* 2: C64 SID — Rob Hubbard / Martin Galway / Commando Demoscene Minor */
    { { { 0, 8, 10, 0 }, { 0, 1, 1, 0 } },  { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },
      { { 0, 3, 8, 7 },  { 0, 1, 1, 2 } },  { { 0, 5, 8, 10 }, { 0, 0, 1, 1 } },
      { { 0, 0, 10, 8 }, { 0, 0, 1, 1 } },  { { 0, 7, 10, 5 }, { 0, 0, 1, 0 } },
      { { 0, 8, 5, 7 },  { 0, 1, 0, 2 } },  { { 0, 2, 3, 7 },  { 0, 0, 1, 2 } } },
    /* 3: BOSS 16 — Final Boss Phrygian / Castlevania / Harmonic Minor Intensity */
    { { { 0, 1, 10, 0 }, { 0, 1, 1, 0 } },  { { 0, 8, 1, 7 },  { 0, 1, 1, 2 } },
      { { 0, 1, 8, 7 },  { 0, 1, 1, 2 } },  { { 0, 5, 1, 7 },  { 0, 0, 1, 2 } },
      { { 0, 10, 8, 7 }, { 0, 1, 1, 2 } },  { { 0, 1, 3, 1 },  { 0, 1, 1, 1 } },
      { { 0, 7, 8, 1 },  { 0, 2, 1, 1 } },  { { 0, 0, 1, 7 },  { 0, 0, 1, 2 } } },
    /* 4: FM ARCD — Sega Genesis / OutRun / Streets of Rage YM2612 Fusion */
    { { { 5, 7, 4, 9 },  { 1, 2, 0, 0 } },  { { 2, 7, 0, 5 },  { 0, 2, 1, 1 } },
      { { 0, 10, 5, 7 }, { 0, 1, 1, 2 } },  { { 0, 5, 10, 3 }, { 0, 0, 2, 1 } },
      { { 0, 3, 5, 7 },  { 0, 1, 1, 2 } },  { { 9, 2, 7, 0 },  { 0, 0, 2, 1 } },
      { { 0, 8, 10, 7 }, { 0, 1, 1, 2 } },  { { 5, 4, 2, 7 },  { 1, 0, 0, 2 } } },
    /* 5: BITPOP — Modern Anamanaguchi / Hyper-Bright Chiptune Pop */
    { { { 0, 7, 9, 5 },  { 1, 1, 0, 1 } },  { { 9, 5, 0, 7 },  { 0, 1, 1, 1 } },
      { { 5, 7, 0, 9 },  { 1, 1, 1, 0 } },  { { 0, 5, 9, 7 },  { 1, 1, 0, 1 } },
      { { 0, 4, 5, 7 },  { 1, 0, 1, 1 } },  { { 5, 0, 7, 9 },  { 1, 1, 1, 0 } },
      { { 0, 9, 5, 7 },  { 1, 0, 1, 2 } },  { { 2, 5, 0, 7 },  { 0, 1, 1, 1 } } }
};

const char *mch_note_name_pc(uint8_t pc) { return k_note_pc[pc % 12u]; }
const char *mch_scale_short(uint8_t scale) { return k_scale_short[scale % MCH_SCALE_COUNT]; }
const char *mch_style_name(uint8_t style) { return k_style_names[style % MCH_STYLE_COUNT]; }

bool mch_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MCH_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mch_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mch_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mch_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mch_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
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
            uint8_t alt = mch_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mch_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

static uint8_t scale_degree_to_midi(uint8_t root_pc, uint8_t scale, int deg, uint8_t base_oct)
{
    uint8_t len = k_scale_lens[scale % MCH_SCALE_COUNT];
    int oct = (int)base_oct;
    while (deg < 0) { deg += (int)len; oct--; }
    while (deg >= (int)len) { deg -= (int)len; oct++; }
    int note = (oct + 1) * 12 + (int)(root_pc % 12u) + (int)k_scale_deg[scale % MCH_SCALE_COUNT][deg];
    if (note < 24) note = 24;
    if (note > 108) note = 108;
    return (uint8_t)note;
}

void mch_analyze_harmony(const mch_project_t *proj, mch_harmony_ctx_t *out)
{
    if (!proj || !out) return;
    memset(out, 0, sizeof(*out));
    const mch_scene_t *sc = &proj->scenes[proj->active_scene % MCH_NUM_SCENES];

    uint16_t hist[12];
    memset(hist, 0, sizeof(hist));
    uint16_t total_w = 0u;

    for (uint8_t s = 0u; s < MCH_MAX_STEPS; ++s) {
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
        out->scale   = proj->scale % MCH_SCALE_COUNT;
        out->confidence = 0u;
    } else {
        int best_score = -10000;
        uint8_t best_r = proj->root_pc % 12u;
        uint8_t best_sc = proj->scale % MCH_SCALE_COUNT;
        for (uint8_t r = 0u; r < 12u; ++r) {
            for (uint8_t s_i = 0u; s_i < MCH_SCALE_COUNT; ++s_i) {
                uint16_t mask = k_scale_masks[s_i];
                int score = 0;
                for (uint8_t pc = 0u; pc < 12u; ++pc) {
                    uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                    if (mask & (1u << rel)) score += (int)hist[pc] * 3;
                    else                    score -= (int)hist[pc] * 4;
                }
                score += (int)hist[r] * 2;
                if (r == (proj->root_pc % 12u)) score += 3;
                if (s_i == (proj->scale % MCH_SCALE_COUNT)) score += 2;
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
        uint8_t b_qual = (out->scale == MCH_SCALE_MAJOR) ? 1u : 0u;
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

static void build_drum_pattern(mch_scene_t *sc, mch_style_t style, uint8_t chaos, uint8_t len, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;
    uint8_t var = (uint8_t)(mch_rng_next(rng) % 4u);

    for (uint8_t s = 0u; s < MCH_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask  = 0u;
        uint8_t acc   = 0u;
        uint8_t vel   = 96u;
        int8_t  micro = 0; /* Chiptune is grid-locked to 60 Hz frame clock! */

        switch ((uint8_t)style) {
        case 0u: /* NES QST: Classic Mega Man / DuckTales crisp driving 8-bit rock */
            if (p == 0u || p == 6u || p == 8u || (p == 14u && (var & 1u))) {
                mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK;
            }
            if (p == 4u || p == 12u) { mask |= MCH_DRUM_BIT_SNARE; acc |= MCH_DRUM_BIT_SNARE; }
            if ((p & 1u) == 0u) { mask |= MCH_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 88u : 70u; }
            if (p == 14u) { mask |= MCH_DRUM_BIT_OH; vel = 82u; }
            break;

        case 1u: /* DMG BOY: Punchy LSDJ 4-channel Game Boy break/electro */
            if (p == 0u || p == 3u || p == 10u || (p == 8u && (bar & 1u))) {
                mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK;
            }
            if (p == 4u || p == 12u) { mask |= (MCH_DRUM_BIT_SNARE | MCH_DRUM_BIT_CLAP); acc |= MCH_DRUM_BIT_SNARE; }
            if (p == 2u || p == 6u || p == 10u || p == 14u) { mask |= MCH_DRUM_BIT_OH; vel = 86u; }
            else { mask |= MCH_DRUM_BIT_CH; vel = 68u; }
            break;

        case 2u: /* C64 SID: Classic 4-on-floor & syncopated European demoscene pulse */
            if ((p & 3u) == 0u || (p == 14u && (bar & 1u))) { mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MCH_DRUM_BIT_SNARE; acc |= MCH_DRUM_BIT_SNARE; }
            if ((p & 1u) == 0u) { mask |= MCH_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 90u : 68u; }
            break;

        case 3u: /* BOSS 16: Relentless double-kick Final Boss 16-bit assault! */
            if (p == 0u || p == 2u || p == 6u || p == 8u || p == 10u || p == 14u) {
                mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK; vel = 112u;
            }
            if (p == 4u || p == 12u) { mask |= (MCH_DRUM_BIT_SNARE | MCH_DRUM_BIT_CLAP); acc |= MCH_DRUM_BIT_SNARE; vel = 116u; }
            mask |= ((p & 3u) == 2u) ? MCH_DRUM_BIT_OH : MCH_DRUM_BIT_CH;
            break;

        case 4u: /* FM ARCD: Streets of Rage / Sega YM2612 arcade house-breakbeat */
            if (p == 0u || p == 4u || p == 8u || p == 10u || p == 12u) { mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= MCH_DRUM_BIT_CLAP; acc |= MCH_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MCH_DRUM_BIT_OH; vel = 90u; }
            else { mask |= MCH_DRUM_BIT_CH; vel = 72u; }
            break;

        default: /* 5: BITPOP — Hyper-energetic indie chiptune rock/pop */
            if ((p & 3u) == 0u || (p == 10u && (var != 0u))) { mask |= MCH_DRUM_BIT_KICK; acc |= MCH_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MCH_DRUM_BIT_SNARE | MCH_DRUM_BIT_CLAP); acc |= MCH_DRUM_BIT_SNARE; }
            if ((p & 1u) == 0u) { mask |= MCH_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 92u : 74u; }
            if (p == 14u) { mask |= MCH_DRUM_BIT_OH; vel = 88u; }
            break;
        }

        if (c > 0.20f && mch_rng_unif(rng) < 0.14f * c && p == 15u) {
            mask |= MCH_DRUM_BIT_SNARE;
            vel = 84u;
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }

    /* Bar-4 Classic Tracker Rapid 1/32 Noise/Snare Fill (using accent_mask roll bits 6..7!) */
    sc->drums[60].mask |= MCH_DRUM_BIT_SNARE; sc->drums[60].vel = 90u;
    sc->drums[61].mask |= MCH_DRUM_BIT_SNARE; sc->drums[61].vel = 98u;
    sc->drums[62].mask |= MCH_DRUM_BIT_SNARE; sc->drums[62].vel = 104u;
    sc->drums[62].accent_mask = (uint8_t)((sc->drums[62].accent_mask & 0x3Fu) | (1u << 6)); /* 1/32 double */
    sc->drums[63].mask |= (MCH_DRUM_BIT_SNARE | MCH_DRUM_BIT_CLAP); sc->drums[63].vel = 116u;
    sc->drums[63].accent_mask = (uint8_t)((sc->drums[63].accent_mask & 0x3Fu) | (2u << 6)); /* 1/32 triplet burst! */
    (void)len;
}

static void build_bass_pattern(mch_scene_t *sc, const mch_harmony_ctx_t *h, mch_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mch_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t next_root = h->bar_roots[(bar + 1u) & 3u] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 31u) base_midi = (uint8_t)(base_midi + 12u); /* NES Triangle clarity >= G1 */

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool place = false;
            uint8_t note = base_midi;
            uint8_t glen = 2u;

            if ((uint8_t)style == 3u) { /* BOSS 16: Relentless 16th-note galloping octave bass! */
                place = ((p & 3u) != 1u); /* Classic metal/Castlevania gallop: X . X X */
                if ((p & 3u) == 2u) note = (uint8_t)(base_midi + 12u);
                else if (p == 14u) note = mch_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                glen = 1u;
            } else if ((uint8_t)style == 2u) { /* C64 SID: Driving 16th octave bounce */
                place = ((p & 1u) == 0u) || (arch == 1u && (p == 3u || p == 11u));
                if ((p & 3u) == 2u) note = (uint8_t)(base_midi + 12u);
                else if (p == 12u) note = mch_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                glen = 1u;
            } else if ((uint8_t)style == 4u) { /* FM ARCD: Funky Genesis Slap-FM syncopation */
                place = (p == 0u || p == 2u || p == 6u || p == 8u || p == 10u || p == 14u);
                if (p == 2u || p == 10u) note = (uint8_t)(base_midi + 12u);
                else if (p == 6u || p == 14u) note = mch_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                glen = 2u;
            } else { /* NES QST / DMG BOY / BITPOP: Crisp bouncing 8th-note Triangle/Wave bass! */
                place = ((p & 1u) == 0u);
                if ((arch & 1u) == 0u) {
                    if ((p & 3u) == 2u) note = (uint8_t)(base_midi + 12u);
                } else {
                    if (p == 4u || p == 12u) note = mch_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                    else if (p == 6u || p == 14u) note = (uint8_t)(base_midi + 12u);
                }
                if (p == 14u && mch_rng_unif(rng) < (0.40f + 0.30f * c)) {
                    uint8_t nr = (uint8_t)(24u + next_root);
                    if (nr < 31u) nr = (uint8_t)(nr + 12u);
                    note = (nr > base_midi) ? (uint8_t)(nr - 2u) : (uint8_t)(nr + 2u);
                    note = mch_quantize_to_scale(note, h->root_pc, h->scale);
                }
                glen = 2u;
            }

            if (!place) continue;
            while (note > 50u) note = (uint8_t)(note - 12u);

            sc->bass[s].note     = note;
            sc->bass[s].vel      = (uint8_t)((p == 0u || p == 8u) ? 112u : 94u);
            sc->bass[s].flags    = (uint8_t)(1u | (p == 0u ? 4u : 0u));
            sc->bass[s].gate_len = glen;
        }
    }
}

static void build_mid_pattern(mch_scene_t *sc, const mch_harmony_ctx_t *h, mch_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;

    /* R-CHIPTUNE-arp: Classic 8-bit/C64 rapid tracker broken-chord arpeggio patterns! */
    static const uint8_t k_arp_orders[4][8] = {
        { 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u }, /* Up 0-3-7-12 */
        { 0u, 2u, 1u, 3u, 2u, 1u, 0u, 2u }, /* Classic C64 weave */
        { 3u, 2u, 1u, 0u, 3u, 2u, 1u, 0u }, /* Down waterfall */
        { 0u, 1u, 2u, 1u, 0u, 2u, 3u, 2u }  /* NES castle shimmer */
    };
    uint8_t arp_i = (uint8_t)(mch_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        uint8_t third = (qual == 1u || qual == 2u) ? 4u : ((qual == 3u) ? 2u : 3u);
        uint8_t chord_iv[4] = { 0u, third, 7u, 12u };

        uint8_t voicing = (qual == 1u) ? MCH_CHORD_MAJ7_A : ((qual == 2u) ? MCH_CHORD_DOM9 : MCH_CHORD_MIN7_A);

        if ((uint8_t)style == 4u || (uint8_t)style == 5u) {
            /* FM ARCD / BITPOP: Crisp rhythm guitar / FM chord stabs + offbeat pulses */
            static const uint16_t k_stab_masks[3] = { 0x4444u, 0x5249u, 0x1111u };
            uint16_t sm = k_stab_masks[arp_i % 3u];
            for (uint8_t p = 0u; p < 16u; ++p) {
                if (((sm >> p) & 1u) == 0u) continue;
                uint8_t s = (uint8_t)(bar * 16u + p);
                sc->mid[s].note     = root_midi;
                sc->mid[s].vel      = (uint8_t)((p == 0u) ? 94u : 80u);
                sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
                sc->mid[s].gate_len = 2u;
            }
        } else {
            /* NES QST / DMG BOY / C64 SID / BOSS 16: Authentic 16th-note tracker arpeggio stream! */
            uint8_t step_inc = ((uint8_t)style == 2u || (uint8_t)style == 3u || c > 0.45f) ? 1u : 2u;
            for (uint8_t p = 0u; p < 16u; p = (uint8_t)(p + step_inc)) {
                uint8_t s = (uint8_t)(bar * 16u + p);
                uint8_t tone_idx = k_arp_orders[arp_i][p & 7u];
                uint8_t note = (uint8_t)(root_midi + chord_iv[tone_idx]);
                /* Single-voice crisp note voicing for fast tracker clarity without voice-steal mud */
                sc->mid[s].note     = note;
                sc->mid[s].vel      = (uint8_t)((p == 0u || p == 8u) ? 88u : 74u);
                sc->mid[s].flags    = (uint8_t)(1u | (((uint8_t)MCH_CHORD_SINGLE & 0x0Fu) << 4));
                sc->mid[s].gate_len = 1u;
            }
        }
    }
}

static void build_hi_pattern(mch_scene_t *sc, const mch_harmony_ctx_t *h, mch_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;

    /* 12 Heroic VGM Melodic Rhythms (Mega Man, Sonic, Zelda, Castlevania, Bitpop) */
    static const uint16_t k_vgm_rhy[12] = {
        0x5555u, 0x5455u, 0x4949u, 0x554Du,
        0x2A55u, 0x5154u, 0x5B55u, 0x4555u,
        0x5529u, 0x6D6Du, 0x5515u, 0x4A55u
    };
    /* 10 Heroic A-B-A-Turnaround Melodic Contours */
    static const int8_t k_contours[10][8] = {
        { 0, 2, 4, 7, 6, 4, 2, 4 },   /* Heroic quest climb */
        { 4, 4, 5, 7, 7, 5, 4, 2 },   /* Classic overworld anthem */
        { 7, 4, 2, 0, 2, 4, 5, 4 },   /* Mega Man descent + bounce */
        { 0, 4, 3, 4, 7, 4, 5, 4 },   /* Boss castle arpeggio hook */
        { 2, 4, 7, 9, 7, 4, 2, 0 },   /* Sega FM arcade soaring hook */
        { 0, 0, 4, 2, 5, 4, 2, 0 },   /* Game Boy bouncy riff */
        { 4, 7, 6, 7, 9, 7, 4, 2 },   /* High energy chorus */
        { 0, 1, 4, 3, 0, 1, 5, 4 },   /* Phrygian boss tension */
        { 7, 5, 4, 2, 4, 5, 7, 9 },   /* Uplifting bitpop run */
        { 0, 2, 4, 2, 0, 4, 7, 4 }    /* C64 heroic fanfare */
    };

    uint8_t rhy_a = (uint8_t)(mch_rng_next(rng) % 12u);
    uint8_t rhy_b = (uint8_t)((rhy_a + 1u + (mch_rng_next(rng) % 5u)) % 12u);
    uint8_t cnt_a = ((uint8_t)style == 3u) ? 7u : (uint8_t)(mch_rng_next(rng) % 10u);
    uint8_t cnt_b = (uint8_t)((cnt_a + 2u) % 10u);

    /* Cohesive A -> A' -> B -> Turnaround 4-bar VGM melody! */
    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint16_t rmask = (bar == 2u) ? k_vgm_rhy[rhy_b] : k_vgm_rhy[rhy_a];
        uint8_t  ci    = (bar == 2u) ? cnt_b : cnt_a;
        int transpose  = (bar == 1u) ? 1 : ((bar == 3u) ? 2 : 0);

        uint8_t idx = 0u;
        for (uint8_t p = 0u; p < 16u; ++p) {
            if (((rmask >> p) & 1u) == 0u) continue;
            if (bar == 3u && p >= 14u) {
                /* Cadential turnaround lead-in back to bar 0 tonic! */
                uint8_t s = (uint8_t)(bar * 16u + p);
                uint8_t note = scale_degree_to_midi(h->root_pc, h->scale, (p == 14u) ? 4 : 6, 4u);
                note = guard_anti_b9(note, broot, qual, h->root_pc, h->scale);
                while (note < 62u) note = (uint8_t)(note + 12u);
                while (note > 86u) note = (uint8_t)(note - 12u);
                sc->hi[s].note     = note;
                sc->hi[s].vel      = 104u;
                sc->hi[s].flags    = 1u;
                sc->hi[s].gate_len = 1u;
                continue;
            }
            uint8_t s = (uint8_t)(bar * 16u + p);
            int deg = (int)k_contours[ci][idx & 7u] + transpose;
            if (c > 0.40f && mch_rng_unif(rng) < 0.16f * c) deg += 2;
            uint8_t note = scale_degree_to_midi(h->root_pc, h->scale, deg, 4u);
            note = guard_anti_b9(note, broot, qual, h->root_pc, h->scale);
            while (note < 62u) note = (uint8_t)(note + 12u);
            while (note > 88u) note = (uint8_t)(note - 12u);

            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((p == 0u || p == 8u) ? 106u : 90u);
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = ((p & 3u) == 0u) ? 2u : 1u;
            idx++;
        }
    }
}

void mch_gen_mutate_track_params(mch_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MCH_NUM_TRACKS || !rng) return;
    float c = 0.20f + (float)proj->chaos * 0.008f;
    uint8_t base[4];
    mch_preset_defaults(track_id, proj->tracks[track_id].preset, base);

    for (uint8_t k = 0u; k < 4u; ++k) {
        int cur = (int)proj->tracks[track_id].p[k];
        float spread = 14.0f * c;
        int delta = (int)(mch_rng_gauss_approx(rng) * spread);
        int nv = cur + delta;
        int lo = (int)base[k] - 26; if (lo < 8) lo = 8;
        int hi = (int)base[k] + 26; if (hi > 94) hi = 94;
        if (nv < lo) nv = lo;
        if (nv > hi) nv = hi;
        proj->tracks[track_id].p[k] = (uint8_t)nv;
    }
}

void mch_gen_new_track_preset(mch_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MCH_NUM_TRACKS || !rng) return;
    uint8_t cur = proj->tracks[track_id].preset;
    uint8_t np = (uint8_t)((cur + 1u + (mch_rng_next(rng) % (MCH_NUM_PRESETS - 1u))) % MCH_NUM_PRESETS);
    proj->tracks[track_id].preset = np;
    mch_preset_defaults(track_id, np, proj->tracks[track_id].p);
    mch_gen_mutate_track_params(proj, track_id, rng);
}

void mch_gen_clear_track(mch_project_t *proj, uint8_t track_id)
{
    if (!proj || track_id >= MCH_NUM_TRACKS) return;
    mch_scene_t *sc = &proj->scenes[proj->active_scene % MCH_NUM_SCENES];
    if (track_id == MCH_TRK_DRUMS)     memset(sc->drums, 0, sizeof(sc->drums));
    else if (track_id == MCH_TRK_BASS) memset(sc->bass, 0, sizeof(sc->bass));
    else if (track_id == MCH_TRK_MID)  memset(sc->mid, 0, sizeof(sc->mid));
    else if (track_id == MCH_TRK_HI)   memset(sc->hi, 0, sizeof(sc->hi));
}

void mch_gen_vary_track_pattern(mch_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || track_id >= MCH_NUM_TRACKS || !rng) return;
    mch_scene_t *sc = &proj->scenes[proj->active_scene % MCH_NUM_SCENES];
    mch_harmony_ctx_t h;
    mch_analyze_harmony(proj, &h);
    mch_style_t st = (mch_style_t)(proj->style % MCH_STYLE_COUNT);

    if (track_id == MCH_TRK_DRUMS) {
        build_drum_pattern(sc, st, proj->chaos, proj->tracks[MCH_TRK_DRUMS].length, rng);
    } else if (track_id == MCH_TRK_BASS) {
        build_bass_pattern(sc, &h, st, proj->chaos, rng);
    } else if (track_id == MCH_TRK_MID) {
        build_mid_pattern(sc, &h, st, proj->chaos, rng);
    } else if (track_id == MCH_TRK_HI) {
        build_hi_pattern(sc, &h, st, proj->chaos, rng);
    }
}

void mch_gen_full_beat(mch_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;
    mch_style_t st = (mch_style_t)(proj->style % MCH_STYLE_COUNT);
    mch_scene_t *sc = &proj->scenes[proj->active_scene % MCH_NUM_SCENES];

    /* Style-authentic Chiptune BPM (95-180 BPM range from chiptune.json) & scales */
    static const uint8_t k_bpm_lo[MCH_STYLE_COUNT]   = { 132u, 138u, 124u, 156u, 128u, 136u };
    static const uint8_t k_bpm_span[MCH_STYLE_COUNT] = { 18u,  20u,  14u,  20u,  14u,  18u  };
    static const uint8_t k_def_sc[MCH_STYLE_COUNT]   = {
        MCH_SCALE_MAJOR, MCH_SCALE_AEOLIAN, MCH_SCALE_AEOLIAN,
        MCH_SCALE_PHRYGIAN, MCH_SCALE_DORIAN, MCH_SCALE_MAJOR
    };
    static const uint8_t k_roots[6] = { 0u, 9u, 2u, 7u, 4u, 5u }; /* C, A, D, G, E, F */

    proj->bpm     = (uint8_t)(k_bpm_lo[st] + (mch_rng_next(rng) % k_bpm_span[st]));
    proj->swing   = ((uint8_t)st == 4u) ? 53u : 50u; /* Tight 60 Hz clock (slight swing on FM Arcade) */
    proj->root_pc = k_roots[mch_rng_next(rng) % 6u];
    proj->scale   = k_def_sc[st];

    const mch_prog_t *pr = &k_progs[st][mch_rng_next(rng) % 8u];
    mch_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    h.confidence = 100u;
    for (uint8_t b = 0u; b < 4u; ++b) {
        h.bar_roots[b] = (uint8_t)((proj->root_pc + (uint8_t)pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    build_drum_pattern(sc, st, proj->chaos, proj->tracks[MCH_TRK_DRUMS].length, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);

    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        mch_gen_new_track_preset(proj, t, rng);
    }

    /* Crisp chiptune FX balance */
    proj->sidechain  = ((uint8_t)st == 5u) ? 32u : 12u;
    proj->fx.rev_mix = ((uint8_t)st == 5u || (uint8_t)st == 4u) ? 14u : 6u;
    proj->fx.dly_mix = ((uint8_t)st == 2u) ? 16u : 10u;
    proj->fx.sat_mix = ((uint8_t)st == 1u || (uint8_t)st == 2u) ? 16u : 8u;
}

/* ============================================================================
 * 32-Bar / 4-Archetype Arcade Stage Auto-Mix (Stage -> PowerUp -> Boss -> Clear)
 * ============================================================================ */
static const char *k_aj_phases[7] = { "STG", "BUI", "BOS", "PWR", "BRK", "WRP", "CLR" };

const char *mch_autojam_phase_short(uint8_t phase)
{
    return k_aj_phases[phase % 7u];
}

void mch_autojam_init(mch_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mch_autojam_set_active(mch_autojam_t *aj, mch_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase = 0u;
        for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
            aj->saved_mutes[t] = proj->tracks[t].mute;
            aj->saved_volumes[t] = (proj->tracks[t].volume >= 30u) ? proj->tracks[t].volume : 84u;
            aj->target_volumes[t] = aj->saved_volumes[t];
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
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

void mch_autojam_on_bar(mch_autojam_t *aj, mch_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng) return;
    if (!aj->has_snapshot) mch_autojam_set_active(aj, proj, true);

    aj->bar_count++;
    uint32_t b32  = aj->bar_count % 32u;
    uint32_t arch = (aj->bar_count / 32u) & 3u;

    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        proj->tracks[t].mute = 0u;
        aj->target_volumes[t] = aj->saved_volumes[t];
    }

    if (b32 < 8u) {
        aj->phase = 0u; /* STG: Main Stage Groove (full crisp 4-channel chip band) */
        if (b32 < 2u && arch == 0u) proj->tracks[MCH_TRK_HI].mute = 1u; /* 2-bar intro arp */
        proj->fx.flt_mix = 0u;
        proj->fx.dly_mix = aj->saved_dly_mix;
    } else if (b32 < 12u) {
        aj->phase = 1u; /* BUI: Power-up tension sweep */
        proj->fx.flt_mix    = 36u;
        proj->fx.flt_cutoff = (uint8_t)(56u + (b32 - 8u) * 5u);
        if (b32 == 11u) proj->tracks[MCH_TRK_BASS].mute = 1u; /* Classic 1-bar pre-drop cutout */
    } else if (b32 < 20u) {
        aj->phase = (arch == 2u) ? 2u : 3u; /* BOS / PWR: Full energy drop! */
        proj->fx.flt_mix = 0u;
        proj->fx.dly_mix = (uint8_t)((aj->saved_dly_mix + 6u <= 36u) ? (aj->saved_dly_mix + 6u) : 36u);
        if (b32 == 16u) {
            mch_gen_vary_track_pattern(proj, MCH_TRK_HI, rng);
        }
    } else if (b32 < 26u) {
        aj->phase = (arch == 3u) ? 5u : 4u; /* BRK / WRP: Pure chiptune arp + bass solo breakdown */
        proj->tracks[MCH_TRK_DRUMS].mute = (b32 < 24u) ? 1u : 0u;
        proj->fx.flt_mix    = 28u;
        proj->fx.flt_cutoff = 38u;
        proj->fx.dly_mix    = 26u;
        proj->fx.dly_fb     = 48u;
    } else {
        aj->phase = 6u; /* CLR: Stage Clear variation & triumphant turnaround */
        proj->fx.flt_mix    = 0u;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (b32 == 27u) {
            mch_gen_vary_track_pattern(proj, MCH_TRK_MID, rng);
        }
        if (b32 == 30u) {
            mch_gen_mutate_track_params(proj, (uint8_t)(MCH_TRK_MID + (arch & 1u)), rng);
        }
    }

    /* Smooth manual fader recovery */
    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        int cur = (int)proj->tracks[t].volume;
        int tgt = (int)aj->target_volumes[t];
        int step = 14;
        if (cur < tgt) cur = (cur + step > tgt) ? tgt : (cur + step);
        else if (cur > tgt) cur = (cur - step < tgt) ? tgt : (cur - step);
        proj->tracks[t].volume = (uint8_t)cur;
    }
}
