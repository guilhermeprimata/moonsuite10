#ifndef MAB_TYPES_H
#define MAB_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Product & Storage Identity (isolated slot 0x0D7000..0x0DF000, 2 x 16 KiB) */
#define MAB_PROJECT_MAGIC    0x424D414Du /* 'MAMB' */
#define MAB_FORMAT_VERSION   1u
#define MAB_FOREIGN_MNAC     0x43414E4Du /* MoonAcid */
#define MAB_FOREIGN_MLFI     0x49464C4Du /* MoonLoFi */
#define MAB_FOREIGN_MDRM     0x4D52444Du /* MoonDrum */

#define MAB_NUM_TRACKS       4u
#define MAB_MAX_STEPS        64u
#define MAB_NUM_PRESETS      18u
#define MAB_NUM_DRUM_VOICES  6u
#define MAB_MID_POLY         3u
#define MAB_HI_POLY          2u
#define MAB_NUM_SCENES       4u
#define MAB_NUM_FX           4u

/* Track indices (fixed 4-track Hip-Hop architecture) */
typedef enum {
    MAB_TRK_DRUMS = 0, /* Track 1: Parametric 6-piece Hip-Hop Drum Kit */
    MAB_TRK_BASS  = 1, /* Track 2: Mono/Legato Sub & Hip-Hop Bass (20..250 Hz) */
    MAB_TRK_MID   = 2, /* Track 3: 3-Voice Harmonic Chords / Leads (250..2500 Hz) */
    MAB_TRK_HI    = 3  /* Track 4: 2-Voice High Leads / Pads / Bells (2..14 kHz) */
} mab_track_id_t;

/* Track 1: 6 Drum Kits */
typedef enum {
    MAB_KIT_BOOMBAP_12B = 0,
    MAB_KIT_WESTCOAST_94,
    MAB_KIT_CIRCUIT_808,
    MAB_KIT_LOFI_ROOM,
    MAB_KIT_JAZZ_BRUSH,
    MAB_KIT_RAGGA_DUB
} mab_drum_kit_t;

/* Track 2: 6 Bass Presets */
typedef enum {
    MAB_BASS_WEST_MOOG = 0,
    MAB_BASS_SUB_808_GLIDE,
    MAB_BASS_FAT_SAW,
    MAB_BASS_PURE_SUB,
    MAB_BASS_REESE_PWM,
    MAB_BASS_DUB_ROUND
} mab_bass_preset_t;

/* Track 3: 6 Mid Presets */
typedef enum {
    MAB_MID_BARK_TINE = 0,
    MAB_MID_FM_EPIANO,
    MAB_MID_WEST_BRASS,
    MAB_MID_FAT_SAW,
    MAB_MID_DUB_ORGAN,
    MAB_MID_DUSTY_PLUCK
} mab_mid_preset_t;

/* Track 4: 6 Hi Presets */
typedef enum {
    MAB_HI_GFUNK_WHISTLE = 0,
    MAB_HI_DREAM_PAD,
    MAB_HI_DARK_BELL,
    MAB_HI_GLASS_PLUCK,
    MAB_HI_TAPE_FLUTE,
    MAB_HI_RAGGA_STAB
} mab_hi_preset_t;

/* Hip-Hop Style Profiles (for Chaos generator & Auto-Jam) */
typedef enum {
    MAB_STYLE_WESTCOAST = 0, /* 92-96 BPM G-Funk / West Coast 90s */
    MAB_STYLE_BOOMBAP,       /* 86-94 BPM Golden Era Boom-Bap */
    MAB_STYLE_JAZZHOP,       /* 84-94 BPM Jazz-Hop Rootless chords */
    MAB_STYLE_LOFI,          /* 74-86 BPM Dusty Lo-Fi Pocket */
    MAB_STYLE_TRAP,          /* 136-148 BPM Half-Time Trap/Drill */
    MAB_STYLE_RAGGADUB,      /* 90-100 BPM Dancehall / Dub 3+3+2 */
    MAB_STYLE_COUNT
} mab_style_t;

/* Scales (Western core + controlled global flavor scales) */
typedef enum {
    MAB_SCALE_AEOLIAN = 0,    /* Natural Minor */
    MAB_SCALE_DORIAN,         /* West Coast / Jazz Minor */
    MAB_SCALE_PHRYGIAN,       /* Dark Trap / Drill */
    MAB_SCALE_MAJOR,          /* Soul / Gospel / Lo-Fi */
    MAB_SCALE_PHRYG_DOM,      /* Hijaz / Middle-Eastern flavor */
    MAB_SCALE_HIRAJOSHI,      /* Japanese Koto / Tizita pentatonic */
    MAB_SCALE_YO_QUARTAL,     /* Japanese Yo / Quartal Jazz */
    MAB_SCALE_COUNT
} mab_scale_t;

/* Drum piece bitmask in a Drum step */
#define MAB_DRUM_BIT_KICK   (1u << 0)
#define MAB_DRUM_BIT_SNARE  (1u << 1)
#define MAB_DRUM_BIT_CLAP   (1u << 2)
#define MAB_DRUM_BIT_CH     (1u << 3)
#define MAB_DRUM_BIT_OH     (1u << 4)
#define MAB_DRUM_BIT_RIM    (1u << 5)

/* Compact step representations (designed so 4 tracks x 64 steps x 4 scenes fits easily in < 15 KiB!) */
typedef struct {
    uint8_t mask;        /* Bitmask MAB_DRUM_BIT_* */
    uint8_t vel;         /* Base velocity 0..127 */
    uint8_t accent_mask; /* Accent bits per piece (or roll flag in bits 6..7) */
    int8_t  micro;       /* Micro-offset (-32..+32 ticks @ 96 PPQN fraction) */
} mab_drum_step_t; /* 4 bytes */

typedef struct {
    uint8_t note;        /* Primary MIDI note (0 = rest) */
    uint8_t vel;         /* Velocity 0..127 */
    uint8_t flags;       /* bit0: gate, bit1: slide/legato, bit2: accent, bits4..7: chord_type (Track 3) */
    uint8_t gate_len;    /* Gate length in 16th steps (1..16) */
} mab_mel_step_t; /* 4 bytes */

/* Chord types packed into flags bits 4..7 for Track 3 (Mid) 3-voice voicings */
typedef enum {
    MAB_CHORD_SINGLE = 0,
    MAB_CHORD_MIN7_A,     /* Rootless Bill Evans Type A (b3, 5, b7, 9 -> 3-voice top) */
    MAB_CHORD_MIN7_B,     /* Rootless Bill Evans Type B (b7, 9, b3) */
    MAB_CHORD_MAJ7_A,     /* Maj9 rootless (3, 5, 7) */
    MAB_CHORD_DOM9,       /* Dom9 (3, b7, 9) */
    MAB_CHORD_QUARTAL,    /* So-What / Quartal (1, 4, b7) */
    MAB_CHORD_SUS2,       /* Dark Trap/Drill (1, 2, 5) */
    MAB_CHORD_POWER       /* Open 5th + oct (1, 5, 8) */
} mab_chord_voicing_t;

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
} mab_track_cfg_t; /* 12 bytes */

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
} mab_fx_cfg_t; /* 16 bytes */

/* One complete 4-track pattern scene (64 steps max per track) */
typedef struct {
    mab_drum_step_t drums[MAB_MAX_STEPS]; /* 256 B */
    mab_mel_step_t  bass[MAB_MAX_STEPS];  /* 256 B */
    mab_mel_step_t  mid[MAB_MAX_STEPS];   /* 256 B */
    mab_mel_step_t  hi[MAB_MAX_STEPS];    /* 256 B */
} mab_scene_t; /* 1024 B */

/* Complete persistent project (fits easily inside a 16 KiB Flash slot!) */
typedef struct {
    uint32_t        magic;
    uint16_t        version;
    uint16_t        bpm;          /* 60..170 BPM */
    uint8_t         swing;        /* 50..75 % (MPC 96-PPQN pair swing) */
    uint8_t         chaos;        /* 0..100 % (CAOS generative novelty dial) */
    uint8_t         style;        /* mab_style_t */
    uint8_t         root_pc;      /* 0..11 (C..B) */
    uint8_t         scale;        /* mab_scale_t */
    uint8_t         active_scene; /* 0..MAB_NUM_SCENES-1 */
    uint8_t         auto_mode;    /* 0 or 1 (GLO quick tap Auto-Jam) */
    uint8_t         sidechain;    /* 0..100 (Kick->Bass ducking) */
    uint32_t        rng_seed;
    mab_track_cfg_t tracks[MAB_NUM_TRACKS]; /* 48 B */
    mab_fx_cfg_t    fx;                     /* 16 B */
    mab_scene_t     scenes[MAB_NUM_SCENES]; /* 4096 B */
} mab_project_t; /* ~4184 bytes -> fits 3.8x inside 16 KiB Flash slot! */

/* Detected live harmony context (computed by mab_analyze_harmony) */
typedef struct {
    uint8_t root_pc;         /* Detected key root 0..11 */
    uint8_t scale;           /* Detected mab_scale_t */
    uint8_t bar_roots[4];    /* Detected chord root pitch class per bar (bars 0..3) */
    uint8_t bar_qual[4];     /* 0=minor, 1=major, 2=dom7, 3=sus2 */
    uint8_t confidence;      /* 0..100 */
} mab_harmony_ctx_t;

/* Canonical panel button IDs (0..13) */
typedef enum {
    MAB_BTN_OCT_MINUS = 0,  /* Tap: Step page / Hold: Save to Flash */
    MAB_BTN_OCT_PLUS  = 1,  /* Tap: PLAY / STOP transport */
    MAB_BTN_FX        = 2,  /* 1 FX: Global FX pages 1/5..5/5 */
    MAB_BTN_SEL       = 3,  /* 2 SEL: Pattern variation Track 1 (Drums) */
    MAB_BTN_ENV       = 4,  /* 3 ENV: Pattern variation Track 2 (Bass) */
    MAB_BTN_LFO       = 5,  /* 4 LFO: Pattern variation Track 3 (Mid) */
    MAB_BTN_EDIT      = 6,  /* 5 EDIT: Pattern variation Track 4 (Hi) */
    MAB_BTN_GLO       = 7,  /* 6 GLO: Tap Auto-Jam / Hold New Full Beat */
    MAB_BTN_HOME      = 8,  /* 7 HOME: Tap Live Mixer / Hold MAIN */
    MAB_BTN_SAVE      = 9,  /* 8 SAVE: Timbre Track 1 (Tap Params / Hold Preset) */
    MAB_BTN_ARP       = 10, /* 9 ARP: Timbre Track 2 (Tap Params / Hold Preset) */
    MAB_BTN_SEQ       = 11, /* 10 SEQ: Timbre Track 3 (Tap Params / Hold Preset) */
    MAB_BTN_PLAY      = 12, /* 11 PLAY: Timbre Track 4 (Tap Params / Hold Preset) */
    MAB_BTN_REC       = 13, /* 12 REC: Tap Rec Arm / Hold Clear Track */
    MAB_BTN_COUNT     = 14
} mab_btn_t;

/* Canonical physical FM-1 encoder IDs */
typedef enum {
    MAB_ENC_K1        = 0,
    MAB_ENC_K2        = 1,
    MAB_ENC_K3        = 2,
    MAB_ENC_K4        = 3,
    MAB_ENC_ALGORITHM = 4,
    MAB_ENC_PRESETS   = 5,
    MAB_ENC_SELECT    = 6,
    MAB_ENC_COUNT     = 7
} mab_enc_t;

/* Valid discrete loop lengths from user spec: 4, 8, 12, 16, 24, 32, 64 */
#define MAB_NUM_STEP_LENGTHS 7u
static const uint8_t k_mab_step_lengths[MAB_NUM_STEP_LENGTHS] = {
    4u, 8u, 12u, 16u, 24u, 32u, 64u
};

#endif /* MAB_TYPES_H */
