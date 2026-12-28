/* MOONAMBIENT Top-Level Portable Audio Engine (mab_core) */
#include "mab/engine.h"
#include <string.h>

void mab_project_init_default(mab_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->magic        = MAB_PROJECT_MAGIC;
    proj->version      = MAB_FORMAT_VERSION;
    proj->bpm          = 72u; /* Spacious Ambient pulse (50-90 BPM window) */
    proj->swing        = 50u; /* Subtle MPC groove */
    proj->chaos        = 35u; /* Creative sweet spot */
    proj->style        = MAB_STYLE_WESTCOAST;
    proj->root_pc      = 4u;  /* E Lydian (floating ambient default) */
    proj->scale        = MAB_SCALE_AEOLIAN;   /* Slot 0 = LYD */
    proj->active_scene = 0u;
    proj->auto_mode    = 0u;
    proj->sidechain    = 6u;  /* Minimal transparent sidechain (RUL-AMB-003) */
    proj->rng_seed     = 0x19940913u;

    /* Track defaults: 16 steps, balanced punchy mix */
    static const uint8_t k_def_vol[MAB_NUM_TRACKS] = { 62u, 86u, 88u, 78u };
    static const uint8_t k_def_pr[MAB_NUM_TRACKS]  = {
        MAB_KIT_WESTCOAST_94, MAB_BASS_WEST_MOOG, MAB_MID_BARK_TINE, MAB_HI_GFUNK_WHISTLE
    };
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        proj->tracks[t].preset = k_def_pr[t];
        mab_preset_defaults(t, k_def_pr[t], proj->tracks[t].p);
        proj->tracks[t].volume = k_def_vol[t];
        proj->tracks[t].pan    = 0;
        proj->tracks[t].mute   = 0u;
        proj->tracks[t].solo   = 0u;
        proj->tracks[t].length = 16u;
        proj->tracks[t].chop_mix = 100u; /* Ready for instant 27-key CHOP performance! */
    }

    /* Global FX defaults (clean & punchy on boot; Delay & Reverb warm light touch, Filter/Sat bypassed at 0%) */
    proj->fx.flt_cutoff = 50u;
    proj->fx.flt_res    = 22u;
    proj->fx.flt_tone   = 25u;
    proj->fx.flt_mix    = 0u;   /* Auto-bypass OFF */

    proj->fx.sat_drive  = 34u;
    proj->fx.sat_mode   = 0u;   /* Tape */
    proj->fx.sat_color  = 68u;
    proj->fx.sat_mix    = 18u;  /* Subtle Hip-Hop warmth */

    proj->fx.dly_div    = 2u;   /* 1/8 note */
    proj->fx.dly_fb     = 54u;
    proj->fx.dly_tone   = 55u;
    proj->fx.dly_mix    = 32u;   /* Auto-bypass OFF until dialed in */

    proj->fx.rev_decay  = 86u;
    proj->fx.rev_damp   = 38u;
    proj->fx.rev_size   = 50u;
    proj->fx.rev_mix    = 48u;  /* Light studio room glue */

    /* Populate initial West Coast 90s Hip-Hop showcase groove */
    uint32_t seed = proj->rng_seed;
    mab_gen_full_beat(proj, &seed);
    proj->bpm = 72u;
    proj->swing = 50u;
    proj->rng_seed = seed;
}

void mab_engine_init(mab_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sr = (sample_rate >= 8000u && sample_rate <= 96000u) ? sample_rate : 44118u;
    eng->rng = 0x9021094u;

    mab_spsc_init(&eng->cmd_q);
    mab_project_init_default(&eng->project);
    mab_analyze_harmony(&eng->project, &eng->harmony);

    float sr = (float)eng->sr;
    mab_drums_init(&eng->drums, sr);
    mab_bass_init(&eng->bass, sr);
    mab_mid_init(&eng->mid, sr);
    mab_hi_init(&eng->hi, sr);
    mab_mixer_fx_init(&eng->mixer, sr);
    mab_seq_init(&eng->seq, sr);
    mab_seq_sync_tempo(&eng->seq, &eng->project);
}

void mab_engine_sync_params(mab_engine_t *eng)
{
    if (!eng) return;
    mab_seq_sync_tempo(&eng->seq, &eng->project);
}

static void handle_midi_byte(mab_engine_t *eng, uint8_t b)
{
    if (b == 0xFAu) { /* MIDI Start */
        mab_seq_start(&eng->seq, &eng->project);
    } else if (b == 0xFCu) { /* MIDI Stop */
        mab_seq_stop(&eng->seq, &eng->bass, &eng->mid, &eng->hi);
    } else if (b == 0xFBu) { /* MIDI Continue */
        eng->seq.playing = true;
    }
}

static void drain_commands(mab_engine_t *eng)
{
    mab_msg_t msg;
    while (mab_spsc_pop(&eng->cmd_q, &msg)) {
        switch (msg.type) {
        case MAB_CMD_PLAY_TOGGLE:
            if (eng->seq.playing) {
                mab_seq_stop(&eng->seq, &eng->bass, &eng->mid, &eng->hi);
                mab_chop_set_keys(&eng->mixer.chop, 0u, 255u, 255u);
            } else {
                mab_seq_start(&eng->seq, &eng->project);
            }
            break;
        case MAB_CMD_NOTE_ON: {
            uint8_t trk = msg.a % MAB_NUM_TRACKS;
            uint8_t note = msg.b;
            uint8_t vel = msg.c ? msg.c : 104u;
            if (trk == MAB_TRK_DRUMS) {
                uint8_t mask = (uint8_t)(1u << (note % MAB_NUM_DRUM_VOICES));
                mab_drums_trigger(&eng->drums, mask, vel, 0u, &eng->project.tracks[MAB_TRK_DRUMS]);
            } else if (trk == MAB_TRK_BASS) {
                mab_bass_note_on(&eng->bass, note, vel, false, &eng->project.tracks[MAB_TRK_BASS]);
            } else if (trk == MAB_TRK_MID) {
                mab_mid_note_on(&eng->mid, note, vel, MAB_CHORD_MIN7_A, &eng->project.tracks[MAB_TRK_MID]);
            } else {
                mab_hi_note_on(&eng->hi, note, vel, false, &eng->project.tracks[MAB_TRK_HI]);
            }
            break;
        }
        case MAB_CMD_NOTE_OFF: {
            uint8_t trk = msg.a % MAB_NUM_TRACKS;
            if (trk == MAB_TRK_BASS) mab_bass_note_off(&eng->bass);
            else if (trk == MAB_TRK_MID) mab_mid_all_notes_off(&eng->mid);
            else if (trk == MAB_TRK_HI) mab_hi_all_notes_off(&eng->hi);
            break;
        }
        case MAB_CMD_PANIC:
            mab_bass_note_off(&eng->bass);
            mab_mid_all_notes_off(&eng->mid);
            mab_hi_all_notes_off(&eng->hi);
            mab_chop_set_keys(&eng->mixer.chop, 0u, 255u, 255u);
            memset(eng->mixer.dly_buf_l, 0, sizeof(eng->mixer.dly_buf_l));
            memset(eng->mixer.dly_buf_r, 0, sizeof(eng->mixer.dly_buf_r));
            memset(eng->mixer.rev_b0, 0, sizeof(eng->mixer.rev_b0));
            memset(eng->mixer.rev_b1, 0, sizeof(eng->mixer.rev_b1));
            memset(eng->mixer.rev_b2, 0, sizeof(eng->mixer.rev_b2));
            memset(eng->mixer.rev_b3, 0, sizeof(eng->mixer.rev_b3));
            memset(eng->mixer.rev_lp, 0, sizeof(eng->mixer.rev_lp));
            mab_svf_reset(&eng->mixer.flt_l);
            mab_svf_reset(&eng->mixer.flt_r);
            break;
        case MAB_CMD_MIDI_BYTE:
            handle_midi_byte(eng, msg.a);
            break;
        case MAB_CMD_CHOP_KEYS:
            mab_chop_set_keys(&eng->mixer.chop, (uint32_t)msg.i32, msg.a, msg.b);
            break;
        default:
            break;
        }
    }
}

void mab_engine_process(mab_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_commands(eng);

    uint32_t done = 0u;
    while (done < frames) {
        uint32_t chunk = frames - done;
        if (chunk > MAB_MAX_BLOCK_FRAMES) chunk = MAB_MAX_BLOCK_FRAMES;

        /* Sub-block sample-accurate stepping: split chunk cleanly at next sequencer step edge! */
        uint32_t sub = chunk;
        if (eng->seq.playing) {
            if (eng->seq.sample_in_step == 0u) {
                /* Fire step right now at sample 0 of this sub-block */
                mab_seq_tick_sample(&eng->seq, &eng->project, &eng->drums, &eng->bass, &eng->mid, &eng->hi, &eng->rng);
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (eng->seq.pend_drum_rem > 0u && eng->seq.pend_drum_rem < rem) rem = eng->seq.pend_drum_rem;
                if (sub > rem) sub = rem;
                /* Advance remaining (sub - 1) samples in step counter */
                eng->seq.sample_in_step += (sub - 1u);
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            } else {
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (eng->seq.pend_drum_rem > 0u && eng->seq.pend_drum_rem < rem) rem = eng->seq.pend_drum_rem;
                if (sub > rem) sub = rem;
                eng->seq.sample_in_step += sub;
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            }
        }

        /* Render all 4 tracks into static scratch buffers */
        mab_drums_process(&eng->drums, &eng->project.tracks[MAB_TRK_DRUMS],
                          eng->buf_l[MAB_TRK_DRUMS], eng->buf_r[MAB_TRK_DRUMS], sub);
        mab_bass_process(&eng->bass, &eng->project.tracks[MAB_TRK_BASS],
                         eng->buf_l[MAB_TRK_BASS], sub);
        /* Bass is strict mono below 120 Hz -> share identical L/R pointer! */
        mab_mid_process(&eng->mid, &eng->project.tracks[MAB_TRK_MID],
                        eng->buf_l[MAB_TRK_MID], eng->buf_r[MAB_TRK_MID], sub);
        mab_hi_process(&eng->hi, &eng->project.tracks[MAB_TRK_HI],
                       eng->buf_l[MAB_TRK_HI], eng->buf_r[MAB_TRK_HI], sub);

        const float *in_l[MAB_NUM_TRACKS] = {
            eng->buf_l[MAB_TRK_DRUMS], eng->buf_l[MAB_TRK_BASS],
            eng->buf_l[MAB_TRK_MID],   eng->buf_l[MAB_TRK_HI]
        };
        const float *in_r[MAB_NUM_TRACKS] = {
            eng->buf_r[MAB_TRK_DRUMS], eng->buf_l[MAB_TRK_BASS], /* mono bass */
            eng->buf_r[MAB_TRK_MID],   eng->buf_r[MAB_TRK_HI]
        };

        mab_mixer_fx_process(&eng->mixer, &eng->project, in_l, in_r,
                             eng->drums.kick_env_out, &out_lr[done * 2u], sub);
        if (eng->seq.playing) {
            mab_seq_advance_pending(&eng->seq, &eng->project, &eng->drums, sub);
        }
        done += sub;
    }
}

bool mab_engine_post_play_toggle(mab_engine_t *eng)
{
    if (!eng) return false;
    mab_msg_t m = { .type = MAB_CMD_PLAY_TOGGLE };
    return mab_spsc_push(&eng->cmd_q, &m);
}

bool mab_engine_post_note(mab_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on)
{
    if (!eng) return false;
    mab_msg_t m = { .type = (uint8_t)(on ? MAB_CMD_NOTE_ON : MAB_CMD_NOTE_OFF), .a = track_id, .b = midi_note, .c = vel };
    return mab_spsc_push(&eng->cmd_q, &m);
}

bool mab_engine_post_midi_byte(mab_engine_t *eng, uint8_t byte)
{
    if (!eng) return false;
    mab_msg_t m = { .type = MAB_CMD_MIDI_BYTE, .a = byte };
    return mab_spsc_push(&eng->cmd_q, &m);
}

bool mab_engine_post_panic(mab_engine_t *eng)
{
    if (!eng) return false;
    mab_msg_t m = { .type = MAB_CMD_PANIC };
    return mab_spsc_push(&eng->cmd_q, &m);
}

bool mab_engine_post_chop_keys(mab_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    if (!eng) return false;
    mab_msg_t m = { .type = MAB_CMD_CHOP_KEYS, .a = white_idx, .b = black_idx, .i32 = (int32_t)key_mask };
    return mab_spsc_push(&eng->cmd_q, &m);
}

size_t mab_engine_pop_midi_tx(mab_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && eng->seq.midi_tx_r != eng->seq.midi_tx_w) {
        dst[n++] = eng->seq.midi_tx_buf[eng->seq.midi_tx_r];
        eng->seq.midi_tx_r = (uint8_t)((eng->seq.midi_tx_r + 1u) & 31u);
    }
    return n;
}
