#ifndef MCH_TYPES_H
#define MCH_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Product & Storage Identity (isolated slot 0x0D7000..0x0DF000, 2 x 16 KiB) */
#define MCH_PROJECT_MAGIC    0x5048434Du /* 'MCHP' */
#define MCH_FORMAT_VERSION   1u
#define MCH_FOREIGN_MNAC     0x43414E4Du /* MoonAcid */
#define MCH_FOREIGN_MLFI     0x49464C4Du /* MoonLoFi */
#define MCH_FOREIGN_MDRM     0x4D52444Du /* MoonDrum */

#define MCH_NUM_TRACKS       4u
#define MCH_MAX_STEPS        64u
#define MCH_NUM_PRESETS      18u
#define MCH_NUM_DRUM_VOICES  6u
#define MCH_MID_POLY         3u
#define MCH_HI_POLY          2u
#define MCH_NUM_SCENES       4u
#define MCH_NUM_FX           4u

/* Track indices (fixed 4-track Hip-Hop architecture) */
typedef enum {
    MCH_TRK_DRUMS = 0, /* Track 1: Parametric 6-piece Hip-Hop Drum Kit */
    MCH_TRK_BASS  = 1, /* Track 2: Mono/Legato Sub & Hip-Hop Bass (20..250 Hz) */
    MCH_TRK_MID   = 2, /* Track 3: 3-Voice Harmonic Chords / Leads (250..2500 Hz) */
    MCH_TRK_HI    = 3  /* Track 4: 2-Voice High Leads / Pads / Bells (2..14 kHz) */
} mch_track_id_t;

/* Track 1: 6 Drum Kits */
typedef enum {
    MCH_KIT_BOOMBAP_12B = 0,
    MCH_KIT_WESTCOAST_94,
    MCH_KIT_CIRCUIT_808,
    MCH_KIT_LOFI_ROOM,
    MCH_KIT_JAZZ_BRUSH,
    MCH_KIT_RAGGA_DUB
} mch_drum_kit_t;

/* Track 2: 6 Bass Presets */
typedef enum {
    MCH_BASS_WEST_MOOG = 0,
    MCH_BASS_SUB_808_GLIDE,
    MCH_BASS_FAT_SAW,
    MCH_BASS_PURE_SUB,
    MCH_BASS_REESE_PWM,
    MCH_BASS_DUB_ROUND
} mch_bass_preset_t;

/* Track 3: 6 Mid Presets */
typedef enum {
    MCH_MID_BARK_TINE = 0,
    MCH_MID_FM_EPIANO,
    MCH_MID_WEST_BRASS,
    MCH_MID_FAT_SAW,
    MCH_MID_DUB_ORGAN,
    MCH_MID_DUSTY_PLUCK
} mch_mid_preset_t;

/* Track 4: 6 Hi Presets */
typedef enum {
    MCH_HI_GFUNK_WHISTLE = 0,
    MCH_HI_DREAM_PAD,
    MCH_HI_DARK_BELL,
    MCH_HI_GLASS_PLUCK,
    MCH_HI_TAPE_FLUTE,
    MCH_HI_RAGGA_STAB
} mch_hi_preset_t;

/* Hip-Hop Style Profiles (for Chaos generator & Auto-Jam) */
typedef enum {
    MCH_STYLE_WESTCOAST = 0, /* 92-96 BPM G-Funk / West Coast 90s */
    MCH_STYLE_BOOMBAP,       /* 86-94 BPM Golden Era Boom-Bap */
    MCH_STYLE_JAZZHOP,       /* 84-94 BPM Jazz-Hop Rootless chords */
    MCH_STYLE_LOFI,          /* 74-86 BPM Dusty Lo-Fi Pocket */
    MCH_STYLE_TRAP,          /* 136-148 BPM Half-Time Trap/Drill */
    MCH_STYLE_RAGGADUB,      /* 90-100 BPM Dancehall / Dub 3+3+2 */
    MCH_STYLE_COUNT
} mch_style_t;

/* Scales (Western core + controlled global flavor scales) */
typedef enum {
    MCH_SCALE_AEOLIAN = 0,    /* Natural Minor */
    MCH_SCALE_DORIAN,         /* West Coast / Jazz Minor */
    MCH_SCALE_PHRYGIAN,       /* Dark Trap / Drill */
    MCH_SCALE_MAJOR,          /* Soul / Gospel / Lo-Fi */
    MCH_SCALE_PHRYG_DOM,      /* Hijaz / Middle-Eastern flavor */
    MCH_SCALE_HIRAJOSHI,      /* Japanese Koto / Tizita pentatonic */
    MCH_SCALE_YO_QUARTAL,     /* Japanese Yo / Quartal Jazz */
    MCH_SCALE_COUNT
} mch_scale_t;

/* Drum piece bitmask in a Drum step */
#define MCH_DRUM_BIT_KICK   (1u << 0)
#define MCH_DRUM_BIT_SNARE  (1u << 1)
#define MCH_DRUM_BIT_CLAP   (1u << 2)
#define MCH_DRUM_BIT_CH     (1u << 3)
#define MCH_DRUM_BIT_OH     (1u << 4)
#define MCH_DRUM_BIT_RIM    (1u << 5)

/* Compact step representations (designed so 4 tracks x 64 steps x 4 scenes fits easily in < 15 KiB!) */
typedef struct {
    uint8_t mask;        /* Bitmask MCH_DRUM_BIT_* */
    uint8_t vel;         /* Base velocity 0..127 */
    uint8_t accent_mask; /* Accent bits per piece (or roll flag in bits 6..7) */
    int8_t  micro;       /* Micro-offset (-32..+32 ticks @ 96 PPQN fraction) */
} mch_drum_step_t; /* 4 bytes */

typedef struct {
    uint8_t note;        /* Primary MIDI note (0 = rest) */
    uint8_t vel;         /* Velocity 0..127 */
    uint8_t flags;       /* bit0: gate, bit1: slide/legato, bit2: accent, bits4..7: chord_type (Track 3) */
    uint8_t gate_len;    /* Gate length in 16th steps (1..16) */
} mch_mel_step_t; /* 4 bytes */

/* Chord types packed into flags bits 4..7 for Track 3 (Mid) 3-voice voicings */
typedef enum {
    MCH_CHORD_SINGLE = 0,
    MCH_CHORD_MIN7_A,     /* Rootless Bill Evans Type A (b3, 5, b7, 9 -> 3-voice top) */
    MCH_CHORD_MIN7_B,     /* Rootless Bill Evans Type B (b7, 9, b3) */
    MCH_CHORD_MAJ7_A,     /* Maj9 rootless (3, 5, 7) */
    MCH_CHORD_DOM9,       /* Dom9 (3, b7, 9) */
    MCH_CHORD_QUARTAL,    /* So-What / Quartal (1, 4, b7) */
    MCH_CHORD_SUS2,       /* Dark Trap/Drill (1, 2, 5) */
    MCH_CHORD_POWER       /* Open 5th + oct (1, 5, 8) */
} mch_chord_voicing_t;

/* Per-track timbre + mixer settings */
typedef struct {
    uint8_t preset;      /* 0..5 */
    uint8_t p[4];        /* 4 adjustable timbre macros (0..100), randomized by Chaos */
    uint8_t volume;      /* 0..100 */
    int8_t  pan;         /* -50..+50 (Bass always mono-anchored below 120 Hz) */
    uint8_t mute;        /* 0 or 1 */
    uint8_t solo;        /* 0 or 1 */
    uint8_t length;      /* Valid discrete values: 4, 8, 12, 16, 24, 32, 64 */
    uint8_t chop_mix;    /* 0..100%: how much of this track is affected by 27-key CHOP FX */
    uint8_t reserved[1];
} mch_track_cfg_t; /* 12 bytes */

/* Global 4-FX configuration (5th FX page is a 4-knob Mix panel with auto-bypass at 0%) */
typedef struct {
    /* FX 0: Global Filter (bipolar LP/HP DJ filter) */
    uint8_t flt_cutoff;  /* 0..100 (50 = neutral, <50 LP, >50 HP) */
    uint8_t flt_res;     /* 0..100 */
    uint8_t flt_tone;    /* 0..100 (warmth/slope) */
    uint8_t flt_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 1: Global Saturation (Tape / 12-bit SP / Tube) */
    uint8_t sat_drive;   /* 0..100 */
    uint8_t sat_mode;    /* 0=TAPE, 1=12BIT, 2=TUBE */
    uint8_t sat_color;   /* 0..100 (LPF warmth) */
    uint8_t sat_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 2: Global Synced Delay */
    uint8_t dly_div;     /* 0=1/16, 1=1/8, 2=3/16, 3=1/4, 4=1/8D */
    uint8_t dly_fb;      /* 0..88 (%) */
    uint8_t dly_tone;    /* 0..100 (bandpass warmth in feedback) */
    uint8_t dly_mix;     /* 0..100 (0 = auto-bypass OFF) */

    /* FX 3: Global Reverb (2:1 decimated FDN 4x4) */
    uint8_t rev_decay;   /* 0..100 */
    uint8_t rev_damp;    /* 0..100 */
    uint8_t rev_size;    /* 0..100 */
    uint8_t rev_mix;     /* 0..100 (0 = auto-bypass OFF) */
} mch_fx_cfg_t; /* 16 bytes */

/* One complete 4-track pattern scene (64 steps max per track) */
typedef struct {
    mch_drum_step_t drums[MCH_MAX_STEPS]; /* 256 B */
    mch_mel_step_t  bass[MCH_MAX_STEPS];  /* 256 B */
    mch_mel_step_t  mid[MCH_MAX_STEPS];   /* 256 B */
    mch_mel_step_t  hi[MCH_MAX_STEPS];    /* 256 B */
} mch_scene_t; /* 1024 B */

/* Complete persistent project (fits easily inside a 16 KiB Flash slot!) */
typedef struct {
    uint32_t        magic;
    uint16_t        version;
    uint16_t        bpm;          /* 60..170 BPM */
    uint8_t         swing;        /* 50..75 % (MPC 96-PPQN pair swing) */
    uint8_t         chaos;        /* 0..100 % (CAOS generative novelty dial) */
    uint8_t         style;        /* mch_style_t */
    uint8_t         root_pc;      /* 0..11 (C..B) */
    uint8_t         scale;        /* mch_scale_t */
    uint8_t         active_scene; /* 0..MCH_NUM_SCENES-1 */
    uint8_t         auto_mode;    /* 0 or 1 (GLO quick tap Auto-Jam) */
    uint8_t         sidechain;    /* 0..100 (Kick->Bass ducking) */
    uint32_t        rng_seed;
    mch_track_cfg_t tracks[MCH_NUM_TRACKS]; /* 48 B */
    mch_fx_cfg_t    fx;                     /* 16 B */
    mch_scene_t     scenes[MCH_NUM_SCENES]; /* 4096 B */
} mch_project_t; /* ~4184 bytes -> fits 3.8x inside 16 KiB Flash slot! */

/* Detected live harmony context (computed by mch_analyze_harmony) */
typedef struct {
    uint8_t root_pc;         /* Detected key root 0..11 */
    uint8_t scale;           /* Detected mch_scale_t */
    uint8_t bar_roots[4];    /* Detected chord root pitch class per bar (bars 0..3) */
    uint8_t bar_qual[4];     /* 0=minor, 1=major, 2=dom7, 3=sus2 */
    uint8_t confidence;      /* 0..100 */
} mch_harmony_ctx_t;

/* Canonical panel button IDs (0..13) */
typedef enum {
    MCH_BTN_OCT_MINUS = 0,  /* Tap: Step page / Hold: Save to Flash */
    MCH_BTN_OCT_PLUS  = 1,  /* Tap: PLAY / STOP transport */
    MCH_BTN_FX        = 2,  /* 1 FX: Global FX pages 1/5..5/5 */
    MCH_BTN_SEL       = 3,  /* 2 SEL: Pattern variation Track 1 (Drums) */
    MCH_BTN_ENV       = 4,  /* 3 ENV: Pattern variation Track 2 (Bass) */
    MCH_BTN_LFO       = 5,  /* 4 LFO: Pattern variation Track 3 (Mid) */
    MCH_BTN_EDIT      = 6,  /* 5 EDIT: Pattern variation Track 4 (Hi) */
    MCH_BTN_GLO       = 7,  /* 6 GLO: Tap Auto-Jam / Hold New Full Beat */
    MCH_BTN_HOME      = 8,  /* 7 HOME: Tap Live Mixer / Hold MAIN */
    MCH_BTN_SAVE      = 9,  /* 8 SAVE: Timbre Track 1 (Tap Params / Hold Preset) */
    MCH_BTN_ARP       = 10, /* 9 ARP: Timbre Track 2 (Tap Params / Hold Preset) */
    MCH_BTN_SEQ       = 11, /* 10 SEQ: Timbre Track 3 (Tap Params / Hold Preset) */
    MCH_BTN_PLAY      = 12, /* 11 PLAY: Timbre Track 4 (Tap Params / Hold Preset) */
    MCH_BTN_REC       = 13, /* 12 REC: Tap Rec Arm / Hold Clear Track */
    MCH_BTN_COUNT     = 14
} mch_btn_t;

/* Canonical physical FM-1 encoder IDs */
typedef enum {
    MCH_ENC_K1        = 0,
    MCH_ENC_K2        = 1,
    MCH_ENC_K3        = 2,
    MCH_ENC_K4        = 3,
    MCH_ENC_ALGORITHM = 4,
    MCH_ENC_PRESETS   = 5,
    MCH_ENC_SELECT    = 6,
    MCH_ENC_COUNT     = 7
} mch_enc_t;

/* Valid discrete loop lengths from user spec: 4, 8, 12, 16, 24, 32, 64 */
#define MCH_NUM_STEP_LENGTHS 7u
static const uint8_t k_mch_step_lengths[MCH_NUM_STEP_LENGTHS] = {
    4u, 8u, 12u, 16u, 24u, 32u, 64u
};

#endif /* MCH_TYPES_H */
