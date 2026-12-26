/* MOONAMBIENT Preset Metadata — 4 Tracks x 18 Curated Ambient Presets (72 total) */
#include "mab/voices.h"

static const char *k_trk_names[MAB_NUM_TRACKS] = {
    "1:TEXTUR", "2:SUBDRN", "3:PADS", "4:ARPS"
};

static const char *k_trk_short[MAB_NUM_TRACKS] = {
    "TEX", "SUB", "PAD", "ARP"
};

static const char *k_presets[MAB_NUM_TRACKS][MAB_NUM_PRESETS] = {
    {
        "SPACE PULSE",  "GLACIAL WIND", "CRYSTAL PING", "TAPE DUST",    "RAIN BRUSH",   "DEEP CHIME",
        "NEBULA THUMP", "SOLAR BREATH", "GLASS DROP",   "VINYL HISS",   "OCEAN SWELL",  "TIBETAN BOWL",
        "ORBIT CLICK",  "AURORA WASH",  "ICE SHARD",    "LOFI CRACKLE", "MIST SHAKER",  "TEMPLE GONG"
    },
    {
        "SPACE SINE",   "MOOG DRONE",   "TAPE PEDAL",   "FIFTH DRONE",  "BOWED SUB",    "HOLLOW GLASS",
        "ABYSSAL SUB",  "WARM ANALOG",  "CHURCH ORGAN", "OCTAVE DRONE", "CELLO DRONE",  "CRYSTAL SUB",
        "GRAVITY WELL", "DARK SAW DRN", "REED PEDAL",   "QUARTAL DRN",  "TAPE BOWED",   "ETHEREAL SUB"
    },
    {
        "SHIMMER PAD",  "TAPE CHOIR",   "BIOLUM GLASS", "WARM JUNO",    "FROZEN STRG",  "QUARTAL CLD",
        "STARLIGHT PD", "ANGEL VOX",    "WATER PAD",    "ANALOG VELVT", "ICE STRINGS",  "LYDIAN MIST",
        "COSMIC WASH",  "ETHEREAL HUM", "DEEP SEA PD",  "PROPHET SWL",  "ARCTIC PAD",   "DRIFT CLOUD"
    },
    {
        "CELEST BELL",  "WATER MARIMB", "TAPE KALIMBA", "GLASS HARP",   "ARCTIC SINE",  "STAR PLUCK",
        "NEBULA CHIME", "BAMBOO DROP",  "THUMB PIANO",  "CRYSTAL ARP",  "PURE FLUTE",   "BERLIN SEQ",
        "ASTRAL BELL",  "RAIN PLUCK",   "MUSIC BOX",    "PRISM HARP",   "BREATH SINE",  "COSMIC PULSE"
    }
};

static const char *k_param_labels[MAB_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "SOFT", "SHIM" },
    { "CUTF", "DRFT", "WARM", "REL " },
    { "CUTF", "SHIM", "ATK ", "DETN" },
    { "CUTF", "GLID", "DCAY", "AIR " }
};

static const uint8_t k_preset_def[MAB_NUM_TRACKS][MAB_NUM_PRESETS][4] = {
    /* Track 1: Textures [TUNE, DECAY, SOFT, SHIM] */
    {
        { 46u, 72u, 62u, 44u }, { 50u, 84u, 76u, 52u }, { 58u, 78u, 54u, 66u },
        { 44u, 66u, 70u, 38u }, { 52u, 80u, 68u, 48u }, { 42u, 88u, 60u, 58u },
        { 40u, 76u, 66u, 36u }, { 54u, 88u, 82u, 60u }, { 64u, 72u, 50u, 74u },
        { 48u, 62u, 74u, 42u }, { 46u, 90u, 78u, 54u }, { 38u, 92u, 64u, 62u },
        { 56u, 60u, 48u, 52u }, { 52u, 86u, 80u, 70u }, { 68u, 70u, 46u, 78u },
        { 42u, 68u, 72u, 34u }, { 58u, 74u, 66u, 50u }, { 36u, 94u, 68u, 64u }
    },
    /* Track 2: Sub Drone [CUTOFF, DRIFT, WARM, REL] */
    {
        { 32u, 48u, 22u, 84u }, { 44u, 56u, 42u, 82u }, { 40u, 42u, 36u, 88u },
        { 48u, 52u, 30u, 86u }, { 50u, 60u, 46u, 90u }, { 56u, 46u, 24u, 84u },
        { 26u, 54u, 28u, 92u }, { 42u, 50u, 48u, 80u }, { 38u, 36u, 40u, 88u },
        { 52u, 58u, 34u, 84u }, { 46u, 66u, 52u, 92u }, { 60u, 44u, 20u, 86u },
        { 24u, 62u, 32u, 94u }, { 54u, 52u, 58u, 78u }, { 44u, 40u, 38u, 86u },
        { 50u, 48u, 28u, 88u }, { 48u, 64u, 44u, 90u }, { 36u, 56u, 26u, 92u }
    },
    /* Track 3: Pads [CUTOFF, SHIMMER, ATK/ENV, DETUNE] */
    {
        { 62u, 68u, 76u, 58u }, { 54u, 52u, 82u, 64u }, { 68u, 74u, 70u, 52u },
        { 58u, 44u, 74u, 68u }, { 64u, 60u, 86u, 62u }, { 56u, 58u, 78u, 54u },
        { 70u, 78u, 80u, 60u }, { 50u, 56u, 88u, 70u }, { 64u, 70u, 72u, 56u },
        { 52u, 40u, 76u, 74u }, { 72u, 66u, 90u, 66u }, { 60u, 62u, 82u, 50u },
        { 66u, 82u, 84u, 64u }, { 48u, 48u, 90u, 72u }, { 56u, 72u, 78u, 58u },
        { 60u, 46u, 72u, 76u }, { 74u, 68u, 88u, 60u }, { 54u, 54u, 86u, 66u }
    },
    /* Track 4: Arps/Bells [CUTOFF, GLIDE, DECAY, AIR] */
    {
        { 72u, 24u, 78u, 68u }, { 62u, 18u, 64u, 48u }, { 58u, 16u, 60u, 44u },
        { 76u, 22u, 74u, 72u }, { 60u, 46u, 72u, 56u }, { 68u, 14u, 54u, 52u },
        { 78u, 28u, 84u, 76u }, { 64u, 16u, 58u, 42u }, { 56u, 12u, 56u, 40u },
        { 80u, 20u, 76u, 74u }, { 54u, 54u, 78u, 62u }, { 70u, 10u, 48u, 50u },
        { 74u, 30u, 86u, 80u }, { 60u, 22u, 62u, 46u }, { 66u, 14u, 66u, 54u },
        { 82u, 18u, 80u, 78u }, { 58u, 50u, 82u, 66u }, { 72u, 12u, 52u, 58u }
    }
};

const char *mab_track_name(uint8_t track_id) { return k_trk_names[track_id % MAB_NUM_TRACKS]; }
const char *mab_track_short(uint8_t track_id) { return k_trk_short[track_id % MAB_NUM_TRACKS]; }
const char *mab_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MAB_NUM_TRACKS][preset_idx % MAB_NUM_PRESETS]; }
const char *mab_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MAB_NUM_TRACKS][param_idx & 3u]; }
void mab_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MAB_NUM_TRACKS;
    uint8_t pr = preset_idx % MAB_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
