/* MOONAMBIENT 4-Channel Performance Mixer + 4 Global FX + Ambient Microdynamics Master Bus
 * Implements Primata Musicology RUL-AMB-002 & RUL-AMB-003:
 *  - Reverb return HPF @ 300 Hz + silky 8.5 kHz LPF (keeps deep cosmic tails crystal clear)
 *  - Transparent microdynamics (no pumping bus compression; soft natural dynamics preservation)
 *  - Strict mono sub-bass coherence below 120 Hz (R-AMBIENT-mono)
 *  - Safe tanh-saturated delay feedback + gentle brickwall ceiling (zero NaN/Inf). */
#include "mab/fx.h"
#include <string.h>

void mab_mixer_fx_init(mab_mixer_fx_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        m->trk_gain[t] = 0.85f;
    }
    mab_svf_reset(&m->flt_l);
    mab_svf_reset(&m->flt_r);
    mab_onepole_reset(&m->sat_lp_l);
    mab_onepole_reset(&m->sat_lp_r);
    mab_onepole_reset(&m->dly_lp_l);
    mab_onepole_reset(&m->dly_lp_r);
    mab_onepole_reset(&m->dly_hp_l);
    mab_onepole_reset(&m->dly_hp_r);
    mab_onepole_set_hp(&m->dly_hp_l, 240.0f, m->sr * 0.5f);
    mab_onepole_set_hp(&m->dly_hp_r, 240.0f, m->sr * 0.5f);

    /* RUL-AMB-002: Reverb return HPF @ 300 Hz & warm 8.5 kHz LPF */
    mab_onepole_reset(&m->rev_hp_l);
    mab_onepole_reset(&m->rev_hp_r);
    mab_onepole_set_hp(&m->rev_hp_l, 300.0f, m->sr * 0.5f);
    mab_onepole_set_hp(&m->rev_hp_r, 300.0f, m->sr * 0.5f);
    mab_onepole_reset(&m->rev_lp_out_l);
    mab_onepole_reset(&m->rev_lp_out_r);
    mab_onepole_set_lp(&m->rev_lp_out_l, 8500.0f, m->sr * 0.5f);
    mab_onepole_set_lp(&m->rev_lp_out_r, 8500.0f, m->sr * 0.5f);

    /* R-AMBIENT-mono: Strict mono sub-bass below 120 Hz */
    mab_onepole_reset(&m->sub_mono_hp);
    mab_onepole_set_hp(&m->sub_mono_hp, 120.0f, m->sr);

    mab_chop_init(&m->chop, m->sr);
}

void mab_mixer_fx_process(mab_mixer_fx_t *m,
                          const mab_project_t *proj,
                          const float *in_l[MAB_NUM_TRACKS],
                          const float *in_r[MAB_NUM_TRACKS],
                          float kick_env,
                          float *out_lr,
                          uint32_t frames)
{
    if (!m || !proj || !out_lr || frames == 0u) return;

    /* 1. Compute target channel gains honoring Mute & Solo */
    bool any_solo = false;
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        if (proj->tracks[t].solo) any_solo = true;
    }
    float target_g[MAB_NUM_TRACKS];
    float pan_l[MAB_NUM_TRACKS], pan_r[MAB_NUM_TRACKS];
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        bool audible = any_solo ? (proj->tracks[t].solo != 0u) : (proj->tracks[t].mute == 0u);
        target_g[t] = audible ? ((float)proj->tracks[t].volume * 0.01f) : 0.0f;
        float p = (t == MAB_TRK_BASS) ? 0.0f : mab_clampf((float)proj->tracks[t].pan * 0.02f, -1.0f, 1.0f);
        pan_l[t] = (p <= 0.0f) ? 1.0f : (1.0f - p * 0.7f);
        pan_r[t] = (p >= 0.0f) ? 1.0f : (1.0f + p * 0.7f);
    }

    /* 2. Block-precompute Global FX parameters & real CPU auto-bypass flags */
    const mab_fx_cfg_t *fx = &proj->fx;
    float flt_mix_t = (float)fx->flt_mix * 0.01f;
    float sat_mix_t = (float)fx->sat_mix * 0.01f;
    float dly_mix_t = (float)fx->dly_mix * 0.01f;
    float rev_mix_t = (float)fx->rev_mix * 0.01f;

    bool run_flt = (fx->flt_mix > 0u) || (m->flt_mix_sm > 0.002f);
    bool run_sat = (fx->sat_mix > 0u) || (m->sat_mix_sm > 0.002f);
    bool run_dly = (fx->dly_mix > 0u) || (m->dly_mix_sm > 0.002f);
    bool run_rev = (fx->rev_mix > 0u) || (m->rev_mix_sm > 0.002f);

    if (!run_flt && (m->flt_l.ic1eq != 0.0f || m->flt_r.ic1eq != 0.0f)) {
        mab_svf_reset(&m->flt_l);
        mab_svf_reset(&m->flt_r);
    }
    if (!run_dly && (m->dly_last_l != 0.0f || m->dly_last_r != 0.0f)) {
        memset(m->dly_buf_l, 0, sizeof(m->dly_buf_l));
        memset(m->dly_buf_r, 0, sizeof(m->dly_buf_r));
        m->dly_last_l = 0.0f;
        m->dly_last_r = 0.0f;
    }
    if (!run_rev && (m->rev_last_l != 0.0f || m->rev_last_r != 0.0f)) {
        memset(m->rev_b0, 0, sizeof(m->rev_b0));
        memset(m->rev_b1, 0, sizeof(m->rev_b1));
        memset(m->rev_b2, 0, sizeof(m->rev_b2));
        memset(m->rev_b3, 0, sizeof(m->rev_b3));
        memset(m->rev_lp, 0, sizeof(m->rev_lp));
        mab_onepole_reset(&m->rev_hp_l);
        mab_onepole_reset(&m->rev_hp_r);
        mab_onepole_reset(&m->rev_lp_out_l);
        mab_onepole_reset(&m->rev_lp_out_r);
        m->rev_last_l = 0.0f;
        m->rev_last_r = 0.0f;
    }

    /* FX 0: Bipolar DJ Filter setup */
    bool flt_is_hp = (fx->flt_cutoff >= 54u);
    bool flt_open  = (fx->flt_cutoff >= 47u && fx->flt_cutoff <= 53u);
    if (run_flt) {
        float fc = 16000.0f;
        float res = (float)fx->flt_res * 0.0072f;
        if (flt_open) {
            fc = 17500.0f;
            res *= 0.25f;
        } else if (!flt_is_hp) {
            float n = mab_clampf((float)fx->flt_cutoff / 46.0f, 0.0f, 1.0f);
            fc = 120.0f + n * n * 13500.0f;
        } else {
            float n = mab_clampf((float)(fx->flt_cutoff - 54u) / 46.0f, 0.0f, 1.0f);
            fc = 35.0f + n * n * 5200.0f;
        }
        mab_svf_set(&m->flt_l, fc, res, m->sr);
        mab_svf_set(&m->flt_r, fc, res, m->sr);
    }
    float flt_drive = 1.0f + (float)fx->flt_tone * 0.006f;

    /* FX 1: Warm Tape / Lo-Fi / Tube Saturation */
    float sat_drive = 1.0f + (float)fx->sat_drive * 0.048f;
    uint8_t sat_mode = fx->sat_mode % 3u;
    if (run_sat) {
        float lp = 2400.0f + (float)fx->sat_color * 105.0f;
        mab_onepole_set_lp(&m->sat_lp_l, lp, m->sr);
        mab_onepole_set_lp(&m->sat_lp_r, lp, m->sr);
    }

    /* FX 2: Ambient Synced Stereo Delay (2:1 decimated) */
    uint32_t dly_tap_l = 4096u, dly_tap_r = 4096u;
    float dly_fb = mab_clampf((float)fx->dly_fb * 0.0092f, 0.0f, 0.84f);
    if (run_dly) {
        static const float k_div_beats[5] = { 0.25f, 0.50f, 0.75f, 1.00f, 0.375f };
        float beats = k_div_beats[fx->dly_div % 5u];
        float bpm = mab_clampf((float)proj->bpm, 50.0f, 160.0f);
        float d_sec = (60.0f / bpm) * beats;
        uint32_t tap = (uint32_t)(d_sec * (m->sr * 0.5f));
        if (tap < 128u) tap = 128u;
        if (tap >= MAB_DELAY_MAX_SAMPLES - 64u) tap = MAB_DELAY_MAX_SAMPLES - 64u;
        dly_tap_l = tap;
        /* Golden-ratio-inspired stereo ping-pong spread for wide ambient trails */
        dly_tap_r = (tap > 300u) ? (uint32_t)(tap * 5u / 8u) : tap;
        float lp_hz = 1100.0f + (float)fx->dly_tone * 65.0f;
        mab_onepole_set_lp(&m->dly_lp_l, lp_hz, m->sr * 0.5f);
        mab_onepole_set_lp(&m->dly_lp_r, lp_hz, m->sr * 0.5f);
    }

    /* FX 3: Deep Cosmic 4x4 Hadamard FDN Reverb (2:1 decimated) */
    float rev_fb = 0.58f + (float)fx->rev_decay * 0.0034f; /* up to 0.92 for cathedral/space tails */
    float rev_damp = 0.10f + (float)fx->rev_damp * 0.0064f;
    float rev_one_m_damp = 1.0f - rev_damp;

    /* RUL-AMB-003: Ultra-gentle sidechain (max 28% so pads/drones never pump harshly!) */
    float sc_amt = (float)proj->sidechain * 0.0028f;
    float sc_target = mab_clampf(kick_env * 0.90f, 0.0f, 1.0f);
    float gain_sm = 0.008f; /* Silky slow ambient volume smoothing (~3ms) */
    float pk_decay = 0.9965f;

    float blk_pk[MAB_NUM_TRACKS] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float blk_mpk = 0.0f;

    float cmix[MAB_NUM_TRACKS];
    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        cmix[t] = mab_clampf((float)proj->tracks[t].chop_mix * 0.01f, 0.0f, 1.0f);
    }

    /* Stage 1: Mix 4 tracks into CHOP + DRY buses */
    for (uint32_t i = 0u; i < frames; ++i) {
        if (sc_target > m->sc_env) m->sc_env += (sc_target - m->sc_env) * 0.03f;
        else m->sc_env += (sc_target - m->sc_env) * 0.00035f;
        float bass_duck = 1.0f - sc_amt * m->sc_env;
        if (bass_duck < 0.70f) bass_duck = 0.70f;

        float cl = 0.0f, cr = 0.0f, dl = 0.0f, dr = 0.0f;
        for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
            m->trk_gain[t] += (target_g[t] - m->trk_gain[t]) * gain_sm;
            float g = m->trk_gain[t];
            if (t == MAB_TRK_BASS) g *= bass_duck;

            float sl = in_l[t][i] * g * pan_l[t];
            float sr_v = in_r[t][i] * g * pan_r[t];
            float cw = cmix[t];
            float dw = 1.0f - cw;
            cl += sl * cw;
            cr += sr_v * cw;
            dl += sl * dw;
            dr += sr_v * dw;

            float a = (sl < 0.0f ? -sl : sl);
            float b = (sr_v < 0.0f ? -sr_v : sr_v);
            float p = (a > b) ? a : b;
            if (p > blk_pk[t]) blk_pk[t] = p;
        }
        m->chop_bus_l[i] = cl;
        m->chop_bus_r[i] = cr;
        m->dry_bus_l[i]  = dl;
        m->dry_bus_r[i]  = dr;
    }

    /* Stage 2: 27-Key Live CHOP Performance Engine */
    mab_chop_process(&m->chop, m->chop_bus_l, m->chop_bus_r, frames, (float)proj->bpm);

    /* Stage 3: Global FX -> Strict Mono Sub (<120 Hz) -> Transparent Microdynamics Master */
    for (uint32_t i = 0u; i < frames; ++i) {
        float sum_l = m->dry_bus_l[i] + m->chop_bus_l[i];
        float sum_r = m->dry_bus_r[i] + m->chop_bus_r[i];

        if (run_flt) {
            m->flt_mix_sm += (flt_mix_t - m->flt_mix_sm) * 0.008f;
            float lp_l, hp_l, lp_r, hp_r;
            mab_svf_step(&m->flt_l, mab_soft_clip(sum_l * flt_drive), &lp_l, NULL, &hp_l);
            mab_svf_step(&m->flt_r, mab_soft_clip(sum_r * flt_drive), &lp_r, NULL, &hp_r);
            float wl = flt_is_hp ? hp_l : lp_l;
            float wr = flt_is_hp ? hp_r : lp_r;
            sum_l += (wl - sum_l) * m->flt_mix_sm;
            sum_r += (wr - sum_r) * m->flt_mix_sm;
        }

        if (run_sat) {
            m->sat_mix_sm += (sat_mix_t - m->sat_mix_sm) * 0.008f;
            float wl = sum_l, wr = sum_r;
            if (sat_mode == 1u) {
                if (++m->sat_hold_cnt >= 2u) {
                    m->sat_hold_cnt = 0u;
                    m->sat_hold_l = mab_soft_clip(wl * sat_drive);
                    m->sat_hold_r = mab_soft_clip(wr * sat_drive);
                }
                wl = m->sat_hold_l;
                wr = m->sat_hold_r;
            } else if (sat_mode == 2u) {
                wl = mab_soft_clip(wl * sat_drive + 0.10f * wl * wl);
                wr = mab_soft_clip(wr * sat_drive + 0.10f * wr * wr);
            } else {
                wl = mab_soft_clip(wl * sat_drive);
                wr = mab_soft_clip(wr * sat_drive);
            }
            wl = mab_onepole_lp(&m->sat_lp_l, wl);
            wr = mab_onepole_lp(&m->sat_lp_r, wr);
            sum_l += (wl - sum_l) * m->sat_mix_sm;
            sum_r += (wr - sum_r) * m->sat_mix_sm;
        }

        if (run_dly) {
            m->dly_mix_sm += (dly_mix_t - m->dly_mix_sm) * 0.008f;
            if ((m->dly_decim ^= 1u) == 0u) {
                uint32_t rl = (m->dly_w + MAB_DELAY_MAX_SAMPLES - dly_tap_l) & (MAB_DELAY_MAX_SAMPLES - 1u);
                uint32_t rr = (m->dly_w + MAB_DELAY_MAX_SAMPLES - dly_tap_r) & (MAB_DELAY_MAX_SAMPLES - 1u);
                float dl = (float)m->dly_buf_l[rl] * (1.0f / 32767.0f);
                float dr = (float)m->dly_buf_r[rr] * (1.0f / 32767.0f);
                dl = mab_onepole_hp(&m->dly_hp_l, mab_onepole_lp(&m->dly_lp_l, dl));
                dr = mab_onepole_hp(&m->dly_hp_r, mab_onepole_lp(&m->dly_lp_r, dr));
                float wl = mab_soft_clip(sum_l + dr * dly_fb);
                float wr = mab_soft_clip(sum_r + dl * dly_fb);
                m->dly_buf_l[m->dly_w] = (int16_t)(mab_clampf(wl, -0.92f, 0.92f) * 32767.0f);
                m->dly_buf_r[m->dly_w] = (int16_t)(mab_clampf(wr, -0.92f, 0.92f) * 32767.0f);
                m->dly_w = (m->dly_w + 1u) & (MAB_DELAY_MAX_SAMPLES - 1u);
                m->dly_last_l = dl;
                m->dly_last_r = dr;
            }
            sum_l += m->dly_last_l * m->dly_mix_sm;
            sum_r += m->dly_last_r * m->dly_mix_sm;
        }

        if (run_rev) {
            m->rev_mix_sm += (rev_mix_t - m->rev_mix_sm) * 0.008f;
            if ((m->rev_decim ^= 1u) == 0u) {
                float x0 = m->rev_b0[m->rev_i0];
                float x1 = m->rev_b1[m->rev_i1];
                float x2 = m->rev_b2[m->rev_i2];
                float x3 = m->rev_b3[m->rev_i3];

                m->rev_lp[0] = rev_one_m_damp * x0 + rev_damp * m->rev_lp[0];
                m->rev_lp[1] = rev_one_m_damp * x1 + rev_damp * m->rev_lp[1];
                m->rev_lp[2] = rev_one_m_damp * x2 + rev_damp * m->rev_lp[2];
                m->rev_lp[3] = rev_one_m_damp * x3 + rev_damp * m->rev_lp[3];

                float y0 = m->rev_lp[0], y1 = m->rev_lp[1];
                float y2 = m->rev_lp[2], y3 = m->rev_lp[3];

                float h0 = 0.5f * ( y0 + y1 + y2 + y3);
                float h1 = 0.5f * ( y0 - y1 + y2 - y3);
                float h2 = 0.5f * ( y0 + y1 - y2 - y3);
                float h3 = 0.5f * ( y0 - y1 - y2 + y3);

                float in_m = 0.45f * (sum_l + sum_r);
                m->rev_b0[m->rev_i0] = mab_soft_clip(in_m + h0 * rev_fb);
                m->rev_b1[m->rev_i1] = mab_soft_clip(sum_l * 0.45f + h1 * rev_fb);
                m->rev_b2[m->rev_i2] = mab_soft_clip(sum_r * 0.45f + h2 * rev_fb);
                m->rev_b3[m->rev_i3] = mab_soft_clip(-in_m * 0.5f + h3 * rev_fb);

                if (++m->rev_i0 >= MAB_REV_D0) m->rev_i0 = 0u;
                if (++m->rev_i1 >= MAB_REV_D1) m->rev_i1 = 0u;
                if (++m->rev_i2 >= MAB_REV_D2) m->rev_i2 = 0u;
                if (++m->rev_i3 >= MAB_REV_D3) m->rev_i3 = 0u;

                /* RUL-AMB-002: Clean reverb return HPF (300 Hz) + silky LPF (8.5 kHz) */
                float rl_raw = 0.50f * (y0 + y2);
                float rr_raw = 0.50f * (y1 + y3);
                m->rev_last_l = mab_onepole_lp(&m->rev_lp_out_l, mab_onepole_hp(&m->rev_hp_l, rl_raw));
                m->rev_last_r = mab_onepole_lp(&m->rev_lp_out_r, mab_onepole_hp(&m->rev_hp_r, rr_raw));
            }
            sum_l += m->rev_last_l * m->rev_mix_sm;
            sum_r += m->rev_last_r * m->rev_mix_sm;
        }

        /* R-AMBIENT-mono: Strict mono sub-bass below 120 Hz (preserve wide highs above) */
        float mid  = 0.5f * (sum_l + sum_r);
        float side = 0.5f * (sum_l - sum_r);
        float side_hi = mab_onepole_hp(&m->sub_mono_hp, side);
        sum_l = mid + side_hi;
        sum_r = mid - side_hi;

        /* RUL-AMB-003 / R-AMBIENT-microdyn: Ultra-transparent microdynamics (NO harsh bus squeeze) */
        float a_l = (sum_l < 0.0f ? -sum_l : sum_l);
        float a_r = (sum_r < 0.0f ? -sum_r : sum_r);
        float pk = (a_l > a_r) ? a_l : a_r;

        if (pk > m->comp_env) m->comp_env += (pk - m->comp_env) * 0.0025f;
        else m->comp_env += (pk - m->comp_env) * 0.00012f;
        float comp_g = 1.0f;
        if (m->comp_env > 0.72f) {
            comp_g = 0.72f + (m->comp_env - 0.72f) * 0.65f; /* Very gentle 1.5:1 crest polish */
            comp_g /= m->comp_env;
        }

        /* Clean transparent headroom makeup (balanced parity with Moon Series) */
        sum_l *= comp_g * 1.18f;
        sum_r *= comp_g * 1.18f;

        /* Transparent soft-knee safety limiter (ceiling 0.96, zero NaN/Inf) */
        float lp = (sum_l < 0.0f ? -sum_l : sum_l);
        float rp = (sum_r < 0.0f ? -sum_r : sum_r);
        float mp = (lp > rp) ? lp : rp;
        if (mp > m->lim_env) m->lim_env += (mp - m->lim_env) * 0.25f;
        else m->lim_env += (mp - m->lim_env) * 0.0006f;
        if (m->lim_env > 0.94f) {
            float lg = 0.94f / m->lim_env;
            sum_l *= lg;
            sum_r *= lg;
        }

        sum_l = mab_clampf(sum_l, -0.98f, 0.98f);
        sum_r = mab_clampf(sum_r, -0.98f, 0.98f);
        if (!(sum_l == sum_l)) sum_l = 0.0f;
        if (!(sum_r == sum_r)) sum_r = 0.0f;

        out_lr[i * 2u]      = sum_l;
        out_lr[i * 2u + 1u] = sum_r;

        float om = (sum_l < 0.0f ? -sum_l : sum_l);
        float or_v = (sum_r < 0.0f ? -sum_r : sum_r);
        if (or_v > om) om = or_v;
        if (om > blk_mpk) blk_mpk = om;

        if ((i & 7u) == 0u) {
            m->scope[m->scope_w] = 0.5f * (sum_l + sum_r);
            m->scope_w = (uint8_t)((m->scope_w + 1u) & 63u);
        }
    }

    for (uint8_t t = 0u; t < MAB_NUM_TRACKS; ++t) {
        if (blk_pk[t] > m->peak[t]) m->peak[t] = blk_pk[t];
        else m->peak[t] *= pk_decay;
    }
    if (blk_mpk > m->master_peak) m->master_peak = blk_mpk;
    else m->master_peak *= pk_decay;
}
