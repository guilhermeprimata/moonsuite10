/* MOONCHIP Preset Metadata — 4 Tracks x 18 Curated 8-Bit/16-Bit Chiptune Presets (72 total) */
#include "mch/voices.h"

static const char *k_trk_names[MCH_NUM_TRACKS] = {
    "1:CHPDRM", "2:TRIBAS", "3:PLSARP", "4:CHPLDS"
};

static const char *k_trk_short[MCH_NUM_TRACKS] = {
    "DRM", "BAS", "ARP", "LED"
};

static const char *k_presets[MCH_NUM_TRACKS][MCH_NUM_PRESETS] = {
    {
        "NES NOISE KT", "DMG GAMEBOY",  "C64 SID DRM",  "ARCADE 16B",   "DPCM PUNCH",   "BITPOP KIT",
        "FAMICOM 85",   "POCKET 4BIT",  "SID RING DRM", "YM2612 KIT",   "LO-BIT CRSH",  "PIXEL SNAP",
        "BOSS FIGHT K", "CHIP FUNK",    "COMMODORE K",  "SEGA FM DRM",  "NES TOM KIT",  "HYPER 8-BIT"
    },
    {
        "NES 4B TRI",   "DMG 25% PWM",  "C64 SID SAW",  "GB WAVE RAM",  "YM2612 SLAP",  "OCTAVE CHIP",
        "8-BIT FUNK B", "THIN 12% BAS", "RESO SID BS",  "PIXEL SUB",    "FM ARCADE BS", "SQUARE PUMP",
        "CASTLE TRI",   "POCKET PULSE", "ACID SID BS",  "CHIP SUB 808", "MEGA SLAP FM", "RETRO OCTAVE"
    },
    {
        "NES 25% ARP",  "C64 60HZ ARP", "DMG 12% PLS",  "SID PWM CHD",  "YM16 BRASS",   "PIXEL PLUCK",
        "HERO CHORDS",  "SID TRIAD",    "GAMEBOY ARP",  "CHIP STRINGS", "FM POLY 16B",  "8-BIT HARP",
        "LEVEL 1 ARP",  "HYPER SID",    "THIN PULSE",   "RETRO ORGAN",  "ARCADE STAB",  "COIN CHIME"
    },
    {
        "NES HERO LD",  "C64 SID LEAD", "YM2612 FM LD", "DMG 12% LEAD", "CHIP BELL",    "BOSS SAW LD",
        "8-BIT VIBRTO", "SID PWM SOLO", "ARCADE FM LD", "POCKET LEAD",  "COIN BELL",    "FINAL BOSS",
        "PIXEL WHISTL", "LASER SID",    "16-BIT SYNTH", "GAMEBOY SOLO", "STAR CHIME",   "MEGA LEAD"
    }
};

static const char *k_param_labels[MCH_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "CRSH" },
    { "CUTF", "GLID", "BITS", "DCAY" },
    { "DUTY", "ARPR", "ENV ", "MOD " },
    { "DUTY", "VIBR", "DCAY", "FM  " }
};

static const uint8_t k_preset_def[MCH_NUM_TRACKS][MCH_NUM_PRESETS][4] = {
    /* Track 1: Chip Drums */
    {
        { 52u, 42u, 80u, 72u }, { 56u, 38u, 76u, 80u }, { 48u, 46u, 82u, 64u },
        { 50u, 44u, 84u, 48u }, { 44u, 50u, 86u, 76u }, { 54u, 40u, 78u, 62u },
        { 58u, 36u, 74u, 78u }, { 60u, 34u, 72u, 86u }, { 46u, 52u, 80u, 70u },
        { 48u, 48u, 86u, 44u }, { 42u, 54u, 88u, 88u }, { 56u, 38u, 82u, 66u },
        { 46u, 48u, 90u, 74u }, { 54u, 42u, 78u, 68u }, { 50u, 46u, 80u, 72u },
        { 48u, 50u, 84u, 50u }, { 62u, 44u, 76u, 70u }, { 56u, 36u, 88u, 82u }
    },
    /* Track 2: Chip Bass */
    {
        { 58u, 12u, 38u, 62u }, { 64u, 16u, 44u, 56u }, { 68u, 22u, 56u, 68u },
        { 52u, 14u, 48u, 64u }, { 74u, 10u, 52u, 52u }, { 62u, 18u, 42u, 60u },
        { 60u, 14u, 44u, 58u }, { 72u, 18u, 50u, 50u }, { 76u, 24u, 64u, 70u },
        { 42u, 16u, 32u, 72u }, { 78u, 12u, 58u, 48u }, { 66u, 20u, 46u, 62u },
        { 54u, 10u, 40u, 66u }, { 68u, 14u, 48u, 54u }, { 80u, 26u, 68u, 74u },
        { 46u, 22u, 36u, 76u }, { 82u, 10u, 60u, 46u }, { 64u, 16u, 44u, 58u }
    },
    /* Track 3: Pulse Arp Chords */
    {
        { 76u, 58u, 48u, 42u }, { 80u, 74u, 54u, 64u }, { 84u, 62u, 40u, 38u },
        { 72u, 68u, 62u, 56u }, { 78u, 54u, 50u, 34u }, { 82u, 48u, 36u, 44u },
        { 74u, 60u, 52u, 48u }, { 86u, 80u, 56u, 70u }, { 88u, 66u, 38u, 40u },
        { 68u, 62u, 70u, 60u }, { 80u, 58u, 48u, 36u }, { 84u, 52u, 34u, 46u },
        { 78u, 64u, 46u, 50u }, { 82u, 86u, 58u, 74u }, { 90u, 58u, 36u, 42u },
        { 70u, 50u, 64u, 52u }, { 76u, 66u, 42u, 32u }, { 86u, 46u, 38u, 48u }
    },
    /* Track 4: Chip Leads */
    {
        { 78u, 52u, 64u, 42u }, { 82u, 64u, 70u, 58u }, { 86u, 38u, 62u, 68u },
        { 84u, 48u, 56u, 46u }, { 88u, 24u, 66u, 64u }, { 80u, 42u, 68u, 54u },
        { 76u, 68u, 66u, 40u }, { 84u, 72u, 74u, 62u }, { 88u, 34u, 58u, 72u },
        { 86u, 54u, 52u, 44u }, { 90u, 20u, 70u, 68u }, { 82u, 46u, 72u, 60u },
        { 74u, 62u, 60u, 36u }, { 86u, 76u, 64u, 66u }, { 84u, 40u, 66u, 74u },
        { 88u, 58u, 54u, 48u }, { 92u, 26u, 72u, 70u }, { 80u, 50u, 70u, 58u }
    }
};

const char *mch_track_name(uint8_t track_id) { return k_trk_names[track_id % MCH_NUM_TRACKS]; }
const char *mch_track_short(uint8_t track_id) { return k_trk_short[track_id % MCH_NUM_TRACKS]; }
const char *mch_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MCH_NUM_TRACKS][preset_idx % MCH_NUM_PRESETS]; }
const char *mch_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MCH_NUM_TRACKS][param_idx & 3u]; }
void mch_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MCH_NUM_TRACKS;
    uint8_t pr = preset_idx % MCH_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
