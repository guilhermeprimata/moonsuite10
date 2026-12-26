/* MOONDUB Preset Metadata — 4 Tracks x 18 Curated Ragga/Dub Presets (72 total) */
#include "mdb/voices.h"

static const char *k_trk_names[MDB_NUM_TRACKS] = {
    "1:DUBDRM", "2:SUBBAS", "3:SKANK", "4:SIREN"
};

static const char *k_trk_short[MDB_NUM_TRACKS] = {
    "DRM", "SUB", "SKK", "SRN"
};

static const char *k_presets[MDB_NUM_TRACKS][MDB_NUM_PRESETS] = {
    {
        "ROOTS 1-DROP", "STEPPERS 4X4", "DIGI SLENG",   "KING TUBBY",   "ROCKERS KIT",  "JUNGLE DUB",
        "KINGSTON 76",  "UK STEPPER",   "CASIO RAGGA",  "SCIENTIST DB", "NYABINGHI",    "RUB-A-DUB",
        "WOOD RIMSHOT", "HEAVY KICK",   "DANCEHALL 88", "SPRING SNARE", "ANALOG ROOTS", "SOUND SYSTEM"
    },
    {
        "KINGSTON SUB", "ROUND DUB",    "SLENG BASS",   "TAPE P-BASS",  "STEPPER SUB",  "ORGAN PEDAL",
        "HEAVY 40HZ",   "WARM TRI SUB", "DIGI PULSE",   "ROOTS JAZZ B", "UK SUB WT",    "DUB OCTAVE",
        "SOUND SYS BS", "DEEP SINE DB", "RAGGA SQUARE", "MUTE P-BASS",  "PRESSURE SUB", "TUBBY BASS"
    },
    {
        "GUITAR SKANK", "BUBBLE ORGAN", "DUB CLAVINET", "ROOTS PIANO",  "BRASS STAB",   "MELODICA CHD",
        "SPRING SKANK", "HAMMOND BUB",  "WAH CLAV",     "TAPE CHOP PN", "HORN SECTION", "ECHO ORGAN",
        "CHOP GUITAR",  "LESLIE ORG",   "FUNKY CLAV",   "KINGSTON PN",  "DUB STAB",     "SKANK BRASS"
    },
    {
        "DUB SIREN",    "BRASS HORN",   "MELODICA LD",  "SPACE ZAP",    "STEPPER WHST", "ROOTS FLUTE",
        "ANALOG SIREN", "SOUND HORN",   "AUGUSTUS MEL", "LASER ECHO",   "DUB WHISTLE",  "BAMBOO FLUTE",
        "KING SIREN",   "REGGAE BRASS", "TAPE MELODCA", "COSMIC ZAP",   "SIREN SWEEP",  "ECHO FLUTE"
    }
};

static const char *k_param_labels[MDB_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "PNCH", "GRIT" },
    { "CUTF", "GLID", "WARM", "DCAY" },
    { "CUTF", "CHOP", "ENV ", "TREM" },
    { "RATE", "SWP ", "DCAY", "ECHO" }
};

static const uint8_t k_preset_def[MDB_NUM_TRACKS][MDB_NUM_PRESETS][4] = {
    /* Track 1: Dub Drums [TUNE, DECAY, PUNCH, GRIT] */
    {
        { 46u, 52u, 76u, 36u }, { 48u, 48u, 84u, 28u }, { 54u, 44u, 72u, 46u },
        { 44u, 58u, 70u, 52u }, { 50u, 50u, 78u, 32u }, { 52u, 46u, 82u, 40u },
        { 42u, 56u, 74u, 48u }, { 46u, 44u, 86u, 34u }, { 58u, 40u, 68u, 54u },
        { 40u, 60u, 72u, 58u }, { 52u, 62u, 64u, 30u }, { 48u, 54u, 76u, 38u },
        { 54u, 46u, 80u, 32u }, { 40u, 64u, 88u, 42u }, { 56u, 42u, 78u, 48u },
        { 46u, 66u, 74u, 56u }, { 48u, 52u, 72u, 36u }, { 42u, 58u, 90u, 44u }
    },
    /* Track 2: Dub Sub Bass [CUTOFF, GLIDE, WARM, DECAY] */
    {
        { 28u, 26u, 22u, 76u }, { 32u, 22u, 18u, 72u }, { 44u, 18u, 38u, 64u },
        { 38u, 20u, 30u, 62u }, { 34u, 28u, 26u, 80u }, { 30u, 24u, 20u, 78u },
        { 22u, 30u, 16u, 86u }, { 36u, 24u, 24u, 74u }, { 48u, 16u, 44u, 58u },
        { 40u, 22u, 34u, 66u }, { 26u, 32u, 28u, 84u }, { 34u, 28u, 22u, 76u },
        { 24u, 26u, 32u, 88u }, { 20u, 20u, 14u, 82u }, { 52u, 18u, 48u, 54u },
        { 36u, 18u, 28u, 60u }, { 28u, 34u, 36u, 86u }, { 30u, 24u, 26u, 78u }
    },
    /* Track 3: Skank & Bubble Organ [CUTOFF, CHOP, ENV, TREM] */
    {
        { 64u, 44u, 26u, 32u }, { 58u, 52u, 34u, 68u }, { 70u, 56u, 24u, 42u },
        { 62u, 42u, 30u, 26u }, { 66u, 54u, 38u, 22u }, { 60u, 46u, 50u, 48u },
        { 68u, 48u, 22u, 40u }, { 56u, 58u, 30u, 74u }, { 74u, 62u, 22u, 54u },
        { 58u, 40u, 34u, 32u }, { 72u, 58u, 36u, 24u }, { 62u, 50u, 44u, 60u },
        { 66u, 46u, 20u, 36u }, { 54u, 54u, 36u, 78u }, { 76u, 60u, 24u, 46u },
        { 60u, 44u, 28u, 28u }, { 70u, 56u, 32u, 30u }, { 64u, 48u, 38u, 44u }
    },
    /* Track 4: Dub Siren & Horns [RATE, SWEEP, DECAY, ECHO/AIR] */
    {
        { 72u, 78u, 68u, 62u }, { 66u, 34u, 54u, 48u }, { 62u, 42u, 66u, 54u },
        { 80u, 86u, 52u, 70u }, { 68u, 58u, 70u, 56u }, { 58u, 48u, 64u, 52u },
        { 76u, 84u, 74u, 66u }, { 70u, 30u, 58u, 50u }, { 60u, 46u, 72u, 58u },
        { 84u, 90u, 46u, 74u }, { 72u, 64u, 68u, 60u }, { 56u, 52u, 66u, 50u },
        { 74u, 82u, 76u, 68u }, { 68u, 36u, 52u, 46u }, { 64u, 40u, 70u, 56u },
        { 82u, 88u, 50u, 72u }, { 78u, 92u, 72u, 64u }, { 60u, 44u, 68u, 54u }
    }
};

const char *mdb_track_name(uint8_t track_id) { return k_trk_names[track_id % MDB_NUM_TRACKS]; }
const char *mdb_track_short(uint8_t track_id) { return k_trk_short[track_id % MDB_NUM_TRACKS]; }
const char *mdb_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MDB_NUM_TRACKS][preset_idx % MDB_NUM_PRESETS]; }
const char *mdb_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MDB_NUM_TRACKS][param_idx & 3u]; }
void mdb_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MDB_NUM_TRACKS;
    uint8_t pr = preset_idx % MDB_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
