/* MOONDNB Preset Metadata — 4 Tracks x 18 Curated Drum & Bass / Jungle Presets (72 total) */
#include "mnb/voices.h"

static const char *k_trk_names[MNB_NUM_TRACKS] = {
    "1:BREAKS", "2:REESE", "3:LIQUID", "4:NEURO"
};

static const char *k_trk_short[MNB_NUM_TRACKS] = {
    "BRK", "REE", "LIQ", "FXL"
};

static const char *k_presets[MNB_NUM_TRACKS][MNB_NUM_PRESETS] = {
    {
        "AMEN BREAK",   "TWO-STEP 174", "NEURO CRACK",  "THINK BREAK",  "JUNGLE 94 KT", "LIQUID ROLL",
        "HOTPANTS BRK", "DARKSTEP KIT", "TECHSTEP 98",  "APACHE BRK",   "RAGGA JUNGLE", "SOULFUL DNB",
        "CLEAN CLUB",   "JUMP UP SNAP", "NOISIA SNARE", "SHUFFLE RIDE", "OLD SKOOL 95", "MINIMAL DNB"
    },
    {
        "DETUNE REESE", "JUNGLE 808",   "NEURO GROWL",  "LIQUID SUB",   "FOGHORN SUB",  "JUMP UP WOB",
        "CLASSIC REES", "LONG 808 GL",  "FM NEURO BS",  "WARM SINE SB", "DARK BRASS B", "SCREECH WOB",
        "PHASE REESE",  "SUB PRESSURE", "DISTORT NEUR", "DEEP ROLLER",  "ACID REESE",   "CLEAN 808"
    },
    {
        "LIQUID RHODE", "JUNGLE ATMOS", "NEURO STAB",   "VOCAL PAD",    "LIQUID PIANO", "SCIFI CHORD",
        "HOSPITAL EP",  "94 PAD WASH",  "DARK REESE C", "CHOIR ATMOS",  "JAZZ DNB EP",  "CYBER PAD",
        "WARM MAJ9 EP", "INTELLIG DNB", "METAL STAB",   "ETHEREAL VOX", "DEEP KEYS",    "SPACE CHORD"
    },
    {
        "LIQUID BELL",  "JUNGLE FLUTE", "SCIFI LASER",  "NEURO LEAD",   "ATMOS HIGH",   "RAVE HORN",
        "CRYSTAL PLK",  "SOUL FLUTE",   "CYBER ARP",    "DARK SAW LD",  "AIR SHIMMER",  "OLD SKL HORN",
        "GLASS CHIME",  "TAPE VOCAL",   "TECH PULSE",   "REESE TOP",    "ANGEL PAD",    "DUB STAB HI"
    }
};

static const char *k_param_labels[MNB_NUM_TRACKS][4] = {
    { "TUNE", "DCAY", "SNAP", "GRIT" },
    { "CUTF", "GLID", "DRIV", "WOB " },
    { "CUTF", "COLR", "ENV ", "MOD " },
    { "CUTF", "GLID", "DCAY", "AIR " }
};

static const uint8_t k_preset_def[MNB_NUM_TRACKS][MNB_NUM_PRESETS][4] = {
    /* Track 1: Breaks */
    {
        { 58u, 36u, 86u, 48u }, { 56u, 34u, 88u, 28u }, { 62u, 32u, 92u, 54u },
        { 60u, 38u, 82u, 44u }, { 54u, 40u, 84u, 58u }, { 56u, 42u, 76u, 22u },
        { 64u, 34u, 80u, 46u }, { 52u, 36u, 90u, 62u }, { 58u, 30u, 94u, 50u },
        { 56u, 40u, 84u, 52u }, { 52u, 42u, 86u, 56u }, { 58u, 44u, 74u, 20u },
        { 54u, 32u, 88u, 24u }, { 62u, 30u, 92u, 38u }, { 66u, 28u, 96u, 60u },
        { 60u, 46u, 78u, 30u }, { 50u, 42u, 82u, 64u }, { 56u, 34u, 80u, 18u }
    },
    /* Track 2: Reese / 808 */
    {
        { 60u, 42u, 64u, 82u }, { 48u, 58u, 44u, 88u }, { 68u, 36u, 76u, 78u },
        { 34u, 30u, 20u, 84u }, { 64u, 48u, 72u, 86u }, { 70u, 28u, 68u, 74u },
        { 56u, 46u, 60u, 84u }, { 44u, 66u, 50u, 92u }, { 74u, 34u, 82u, 76u },
        { 30u, 26u, 18u, 88u }, { 60u, 52u, 78u, 82u }, { 76u, 24u, 74u, 70u },
        { 62u, 40u, 68u, 86u }, { 38u, 50u, 48u, 90u }, { 72u, 38u, 86u, 74u },
        { 42u, 32u, 30u, 82u }, { 66u, 44u, 70u, 80u }, { 36u, 46u, 28u, 86u }
    },
    /* Track 3: Liquid Chords */
    {
        { 64u, 48u, 66u, 46u }, { 56u, 56u, 84u, 62u }, { 70u, 60u, 36u, 28u },
        { 58u, 52u, 86u, 58u }, { 68u, 44u, 58u, 34u }, { 66u, 62u, 74u, 52u },
        { 60u, 46u, 70u, 50u }, { 52u, 60u, 88u, 66u }, { 74u, 64u, 32u, 30u },
        { 54u, 54u, 90u, 64u }, { 66u, 42u, 62u, 40u }, { 72u, 66u, 76u, 56u },
        { 62u, 48u, 68u, 48u }, { 58u, 58u, 82u, 60u }, { 76u, 68u, 30u, 26u },
        { 50u, 50u, 88u, 68u }, { 64u, 44u, 64u, 38u }, { 68u, 60u, 78u, 54u }
    },
    /* Track 4: Neuro / FX */
    {
        { 76u, 22u, 68u, 62u }, { 64u, 46u, 64u, 54u }, { 82u, 68u, 52u, 70u },
        { 78u, 40u, 56u, 64u }, { 68u, 32u, 84u, 72u }, { 74u, 26u, 44u, 58u },
        { 80u, 18u, 62u, 66u }, { 60u, 52u, 68u, 52u }, { 84u, 72u, 48u, 74u },
        { 76u, 44u, 54u, 68u }, { 64u, 38u, 88u, 76u }, { 78u, 22u, 42u, 60u },
        { 82u, 16u, 70u, 68u }, { 62u, 48u, 72u, 56u }, { 86u, 64u, 46u, 72u },
        { 74u, 42u, 58u, 66u }, { 66u, 36u, 90u, 78u }, { 72u, 28u, 48u, 54u }
    }
};

const char *mnb_track_name(uint8_t track_id) { return k_trk_names[track_id % MNB_NUM_TRACKS]; }
const char *mnb_track_short(uint8_t track_id) { return k_trk_short[track_id % MNB_NUM_TRACKS]; }
const char *mnb_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MNB_NUM_TRACKS][preset_idx % MNB_NUM_PRESETS]; }
const char *mnb_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MNB_NUM_TRACKS][param_idx & 3u]; }
void mnb_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MNB_NUM_TRACKS;
    uint8_t pr = preset_idx % MNB_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
