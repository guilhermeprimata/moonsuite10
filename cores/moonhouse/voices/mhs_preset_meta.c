/* MOONHOUSE Preset Metadata — 4 Tracks x 18 Curated House Presets (72 total) */
#include "mhs/voices.h"

static const char *k_trk_names[MHS_NUM_TRACKS] = {
    "1:HSEDRM", "2:HSEBAS", "3:KEYS", "4:PAD"
};

static const char *k_trk_short[MHS_NUM_TRACKS] = {
    "DRM", "BAS", "KEY", "PAD"
};

static const char *k_presets[MHS_NUM_TRACKS][MHS_NUM_PRESETS] = {
    {
        "DEEP 909 KT",  "PIANO 90 KT",  "TECH DRY KT",  "SOUL BRUSH",   "CHICAGO 88",   "GARAGE 909",
        "NY DEEP KT",   "CLUB 909",     "MINIMAL RIM",  "JAZZ HOUSE K", "IBIZA SUNSET", "CLASSIC 909",
        "WARM VINYL K", "BRIGHT CLAP",  "TRIBAL TECH",  "NEO SOUL KT",  "PUMPING 909",  "DISCO HOUSE"
    },
    {
        "DEEP TRI SUB", "90S SAW SUB",  "TECH 37% PLS", "SOUL FM 1:1",  "M1 ORGAN BS",  "GARAGE SUB",
        "WARM SINE B",  "PUMP SAW BS",  "PLUCK PULSE",  "SMOOTH FM BS", "LATELY BASS",  "DEEP ROLL BS",
        "SUB WEIGHT",   "ANALOG SAW",   "ACID TECH BS", "RHODES SUB",   "BOUNCY ORG",   "ROUND HOUSE"
    },
    {
        "DEEP FM EP",   "90S PIANO",    "TECH ORGAN",   "SOUL BELL EP", "CHORD STAB",   "JAZZ RHODES",
        "TREMOLO EP",   "M1 HOUSE PN",  "8+4 ORGAN",    "FM TINE EP",   "DUB HOUSE CH", "WARM WURLI",
        "VELVET EP",    "BRIGHT 90 PN", "SHORT ORGAN",  "CRYSTAL EP",   "DETROIT STAB", "SOUL CLAV"
    },
    {
        "DUAL SAW PD",  "STRINGS 2.4K", "NARROW TRI",   "SOUL CHOIR",   "SUNSET PAD",   "WARM JUNO",
        "WIDE SAW PD",  "SILK STRINGS", "SOFT TRI PD",  "ANGEL CHOIR",  "IBIZA ATMOS",  "DEEP CLOUD",
        "ANALOG WASH",  "SOLINA STRG",  "PURE PAD",     "VOX PAD",      "AIR SHIMMER",  "LOUNGE PAD"
    }
};

static const char *k_param_labels[MHS_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "GRIT" },
    { "CUTF", "GLID", "DRIV", "DCAY" },
    { "CUTF", "COLR", "ENV ", "TREM" },
    { "CUTF", "CHOR", "ATK ", "AIR " }
};

static const uint8_t k_preset_def[MHS_NUM_TRACKS][MHS_NUM_PRESETS][4] = {
    /* T1: House Drums */
    {
        { 48u, 52u, 76u, 18u }, { 54u, 56u, 82u, 22u }, { 46u, 36u, 86u, 28u },
        { 52u, 58u, 68u, 14u }, { 50u, 48u, 80u, 34u }, { 52u, 44u, 78u, 20u },
        { 46u, 54u, 74u, 24u }, { 56u, 52u, 84u, 26u }, { 44u, 32u, 88u, 32u },
        { 54u, 60u, 64u, 16u }, { 50u, 56u, 72u, 18u }, { 52u, 50u, 82u, 22u },
        { 44u, 58u, 70u, 42u }, { 58u, 50u, 86u, 20u }, { 48u, 38u, 84u, 36u },
        { 50u, 62u, 66u, 14u }, { 52u, 46u, 90u, 28u }, { 56u, 54u, 80u, 24u }
    },
    /* T2: House Bass */
    {
        { 38u, 18u, 18u, 72u }, { 56u, 16u, 36u, 64u }, { 62u, 14u, 44u, 46u },
        { 46u, 20u, 22u, 74u }, { 54u, 12u, 30u, 52u }, { 42u, 24u, 26u, 78u },
        { 32u, 20u, 14u, 76u }, { 60u, 18u, 42u, 60u }, { 68u, 12u, 50u, 42u },
        { 48u, 22u, 26u, 70u }, { 58u, 14u, 38u, 48u }, { 36u, 28u, 20u, 82u },
        { 28u, 16u, 16u, 80u }, { 64u, 14u, 46u, 56u }, { 72u, 22u, 58u, 44u },
        { 44u, 18u, 20u, 72u }, { 52u, 10u, 34u, 50u }, { 40u, 20u, 24u, 74u }
    },
    /* T3: House Keys (EP / Additive 90s Piano / 8+4 Organ / Bell EP) */
    {
        { 58u, 48u, 62u, 56u }, { 78u, 62u, 58u, 18u }, { 70u, 52u, 34u, 24u },
        { 68u, 66u, 68u, 48u }, { 64u, 54u, 42u, 30u }, { 56u, 44u, 66u, 52u },
        { 54u, 46u, 64u, 68u }, { 82u, 68u, 54u, 14u }, { 74u, 58u, 30u, 28u },
        { 72u, 70u, 72u, 42u }, { 58u, 50u, 38u, 40u }, { 62u, 52u, 58u, 50u },
        { 50u, 42u, 70u, 62u }, { 86u, 74u, 50u, 12u }, { 68u, 48u, 26u, 32u },
        { 76u, 74u, 76u, 38u }, { 66u, 60u, 36u, 26u }, { 70u, 56u, 44u, 44u }
    },
    /* T4: House Pad */
    {
        { 56u, 44u, 76u, 48u }, { 62u, 50u, 82u, 54u }, { 44u, 36u, 72u, 40u },
        { 58u, 58u, 84u, 62u }, { 64u, 48u, 80u, 56u }, { 54u, 52u, 78u, 46u },
        { 60u, 56u, 80u, 52u }, { 68u, 54u, 86u, 60u }, { 40u, 32u, 76u, 36u },
        { 62u, 64u, 88u, 68u }, { 66u, 52u, 84u, 62u }, { 48u, 46u, 82u, 44u },
        { 58u, 58u, 78u, 50u }, { 70u, 60u, 84u, 58u }, { 46u, 38u, 74u, 42u },
        { 56u, 62u, 86u, 64u }, { 72u, 56u, 82u, 70u }, { 52u, 44u, 80u, 48u }
    }
};

const char *mhs_track_name(uint8_t track_id) { return k_trk_names[track_id % MHS_NUM_TRACKS]; }
const char *mhs_track_short(uint8_t track_id) { return k_trk_short[track_id % MHS_NUM_TRACKS]; }
const char *mhs_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MHS_NUM_TRACKS][preset_idx % MHS_NUM_PRESETS]; }
const char *mhs_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MHS_NUM_TRACKS][param_idx & 3u]; }
void mhs_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MHS_NUM_TRACKS;
    uint8_t pr = preset_idx % MHS_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
