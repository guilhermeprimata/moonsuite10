/* MOONCHIP 4-Channel Performance Mixer + 4 Global FX + Crisp Chiptune Hardware Master Bus
 * Implements Primata Musicology RUL-CHP-002:
 *  - Authentic crisp hardware headroom (minimal bus compression so 4-bit envelopes stay razor-punchy!)
 *  - Clean reverb return HPF @ 300 Hz + 7.5 kHz LPF (zero mud or digital metallic ring)
 *  - Strict mono sub-bass coherence below 140 Hz (NES Triangle / C64 SID bass precision)
 *  - Safe soft-clipped delay feedback & transparent brickwall limiter (zero NaN/Inf). */
#include "mch/fx.h"
#include <string.h>

void mch_mixer_fx_init(mch_mixer_fx_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        m->trk_gain[t] = 0.85f;
    }
    mch_svf_reset(&m->flt_l);
    mch_svf_reset(&m->flt_r);
    mch_onepole_reset(&m->sat_lp_l);
    mch_onepole_reset(&m->sat_lp_r);
    mch_onepole_reset(&m->dly_lp_l);
    mch_onepole_reset(&m->dly_lp_r);
    mch_onepole_reset(&m->dly_hp_l);
    mch_onepole_reset(&m->dly_hp_r);
    mch_onepole_set_hp(&m->dly_hp_l, 280.0f, m->sr * 0.5f);
    mch_onepole_set_hp(&m->dly_hp_r, 280.0f, m->sr * 0.5f);

    /* RUL-CHP-002: Tight reverb return HPF 300 Hz + 7.5 kHz anti-fizz LPF */
    mch_onepole_reset(&m->rev_hp_l);
    mch_onepole_reset(&m->rev_hp_r);
    mch_onepole_set_hp(&m->rev_hp_l, 300.0f, m->sr * 0.5f);
    mch_onepole_set_hp(&m->rev_hp_r, 300.0f, m->sr * 0.5f);
    mch_onepole_reset(&m->rev_lp_out_l);
    mch_onepole_reset(&m->rev_lp_out_r);
    mch_onepole_set_lp(&m->rev_lp_out_l, 7500.0f, m->sr * 0.5f);
    mch_onepole_set_lp(&m->rev_lp_out_r, 7500.0f, m->sr * 0.5f);

    /* Strict mono sub-bass below 140 Hz */
    mch_onepole_reset(&m->sub_mono_hp);
    mch_onepole_set_hp(&m->sub_mono_hp, 140.0f, m->sr);

    mch_chop_init(&m->chop, m->sr);
}

void mch_mixer_fx_process(mch_mixer_fx_t *m,
                          const mch_project_t *proj,
                          const float *in_l[MCH_NUM_TRACKS],
                          const float *in_r[MCH_NUM_TRACKS],
                          float kick_env,
                          float *out_lr,
                          uint32_t frames)
{
    if (!m || !proj || !out_lr || frames == 0u) return;

    /* 1. Compute target channel gains honoring Mute & Solo (+ classic DMG/C64 panning behavior) */
    bool any_solo = false;
    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        if (proj->tracks[t].solo) any_solo = true;
    }
    bool is_mono_sid = ((uint8_t)proj->style == 2u); /* C64 SID authentic mono-tight image */
    float target_g[MCH_NUM_TRACKS];
    float pan_l[MCH_NUM_TRACKS], pan_r[MCH_NUM_TRACKS];
    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        bool audible = any_solo ? (proj->tracks[t].solo != 0u) : (proj->tracks[t].mute == 0u);
        target_g[t] = audible ? ((float)proj->tracks[t].volume * 0.01f) : 0.0f;
        float p = (t == MCH_TRK_BASS || is_mono_sid)
                ? 0.0f
                : mch_clampf((float)proj->tracks[t].pan * 0.02f, -1.0f, 1.0f);
        pan_l[t] = (p <= 0.0f) ? 1.0f : (1.0f - p * 0.7f);
        pan_r[t] = (p >= 0.0f) ? 1.0f : (1.0f + p * 0.7f);
    }

    /* 2. Block-precompute Global FX parameters & real CPU auto-bypass flags */
    const mch_fx_cfg_t *fx = &proj->fx;
    float flt_mix_t = (float)fx->flt_mix * 0.01f;
    float sat_mix_t = (float)fx->sat_mix * 0.01f;
    float dly_mix_t = (float)fx->dly_mix * 0.01f;
    float rev_mix_t = (float)fx->rev_mix * 0.01f;

    bool run_flt = (fx->flt_mix > 0u) || (m->flt_mix_sm > 0.002f);
    bool run_sat = (fx->sat_mix > 0u) || (m->sat_mix_sm > 0.002f);
    bool run_dly = (fx->dly_mix > 0u) || (m->dly_mix_sm > 0.002f);
    bool run_rev = (fx->rev_mix > 0u) || (m->rev_mix_sm > 0.002f);

    if (!run_flt && (m->flt_l.ic1eq != 0.0f || m->flt_r.ic1eq != 0.0f)) {
        mch_svf_reset(&m->flt_l);
        mch_svf_reset(&m->flt_r);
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
        mch_onepole_reset(&m->rev_hp_l);
        mch_onepole_reset(&m->rev_hp_r);
        mch_onepole_reset(&m->rev_lp_out_l);
        mch_onepole_reset(&m->rev_lp_out_r);
        m->rev_last_l = 0.0f;
        m->rev_last_r = 0.0f;
    }

    /* FX 0: Bipolar DJ / SID Filter */
    bool flt_is_hp = (fx->flt_cutoff >= 54u);
    bool flt_open  = (fx->flt_cutoff >= 47u && fx->flt_cutoff <= 53u);
    if (run_flt) {
        float fc = 16000.0f;
        float res = (float)fx->flt_res * 0.0082f;
        if (flt_open) {
            fc = 17500.0f;
            res *= 0.25f;
        } else if (!flt_is_hp) {
            float n = mch_clampf((float)fx->flt_cutoff / 46.0f, 0.0f, 1.0f);
            fc = 120.0f + n * n * 13500.0f;
        } else {
            float n = mch_clampf((float)(fx->flt_cutoff - 54u) / 46.0f, 0.0f, 1.0f);
            fc = 40.0f + n * n * 5800.0f;
        }
        mch_svf_set(&m->flt_l, fc, res, m->sr);
        mch_svf_set(&m->flt_r, fc, res, m->sr);
    }
    float flt_drive = 1.0f + (float)fx->flt_tone * 0.008f;

    /* FX 1: Chip Bitcrush / Tape / Overdrive Saturation */
    float sat_drive = 1.0f + (float)fx->sat_drive * 0.060f;
    uint8_t sat_mode = fx->sat_mode % 3u;
    if (run_sat) {
        float lp = 2800.0f + (float)fx->sat_color * 110.0f;
        mch_onepole_set_lp(&m->sat_lp_l, lp, m->sr);
        mch_onepole_set_lp(&m->sat_lp_r, lp, m->sr);
    }

    /* FX 2: Crisp Synced Tracker Echo (2:1 decimated) */
    uint32_t dly_tap_l = 4096u, dly_tap_r = 4096u;
    float dly_fb = mch_clampf((float)fx->dly_fb * 0.0090f, 0.0f, 0.80f);
    if (run_dly) {
        static const float k_div_beats[5] = { 0.25f, 0.50f, 0.75f, 1.00f, 0.375f };
        float beats = k_div_beats[fx->dly_div % 5u];
        float bpm = mch_clampf((float)proj->bpm, 60.0f, 188.0f);
        float d_sec = (60.0f / bpm) * beats;
        uint32_t tap = (uint32_t)(d_sec * (m->sr * 0.5f));
        if (tap < 128u) tap = 128u;
        if (tap >= MCH_DELAY_MAX_SAMPLES - 64u) tap = MCH_DELAY_MAX_SAMPLES - 64u;
        dly_tap_l = tap;
        dly_tap_r = is_mono_sid ? tap : ((tap > 300u) ? (uint32_t)(tap * 3u / 4u) : tap);
        float lp_hz = 1600.0f + (float)fx->dly_tone * 80.0f;
        mch_onepole_set_lp(&m->dly_lp_l, lp_hz, m->sr * 0.5f);
        mch_onepole_set_lp(&m->dly_lp_r, lp_hz, m->sr * 0.5f);
    }

    /* FX 3: Tight Arcade Room Reverb (2:1 decimated 4x4 Hadamard FDN) */
    float rev_fb = 0.44f + (float)fx->rev_decay * 0.0038f;
    float rev_damp = 0.16f + (float)fx->rev_damp * 0.0068f;
    float rev_one_m_damp = 1.0f - rev_damp;

    /* RUL-CHP-002: Fast subtle kick pocket (classic chip keeps Triangle bass crisp, Bitpop pumps slightly) */
    float sc_scale = ((uint8_t)proj->style == 5u) ? 0.0055f : 0.0028f;
    float sc_amt = (float)proj->sidechain * sc_scale;
    float sc_target = mch_clampf(kick_env * 1.05f, 0.0f, 1.0f);
    float gain_sm = 0.015f;
    float pk_decay = 0.9965f;

    float blk_pk[MCH_NUM_TRACKS] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float blk_mpk = 0.0f;

    float cmix[MCH_NUM_TRACKS];
    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        cmix[t] = mch_clampf((float)proj->tracks[t].chop_mix * 0.01f, 0.0f, 1.0f);
    }

    /* Stage 1: Mix 4 tracks into CHOP + DRY buses */
    for (uint32_t i = 0u; i < frames; ++i) {
        if (sc_target > m->sc_env) m->sc_env += (sc_target - m->sc_env) * 0.09f;
        else m->sc_env += (sc_target - m->sc_env) * 0.0012f;
        float bass_duck = 1.0f - sc_amt * m->sc_env;
        if (bass_duck < 0.45f) bass_duck = 0.45f;

        float cl = 0.0f, cr = 0.0f, dl = 0.0f, dr = 0.0f;
        for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
            m->trk_gain[t] += (target_g[t] - m->trk_gain[t]) * gain_sm;
            float g = m->trk_gain[t];
            if (t == MCH_TRK_BASS) g *= bass_duck;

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
    mch_chop_process(&m->chop, m->chop_bus_l, m->chop_bus_r, frames, (float)proj->bpm);

    /* Stage 3: Global FX -> Mono Sub (<140 Hz) -> Crisp Chiptune Headroom Limiter */
    for (uint32_t i = 0u; i < frames; ++i) {
        float sum_l = m->dry_bus_l[i] + m->chop_bus_l[i];
        float sum_r = m->dry_bus_r[i] + m->chop_bus_r[i];

        if (run_flt) {
            m->flt_mix_sm += (flt_mix_t - m->flt_mix_sm) * 0.008f;
            float lp_l, hp_l, lp_r, hp_r;
            mch_svf_step(&m->flt_l, mch_soft_clip(sum_l * flt_drive), &lp_l, NULL, &hp_l);
            mch_svf_step(&m->flt_r, mch_soft_clip(sum_r * flt_drive), &lp_r, NULL, &hp_r);
            float wl = flt_is_hp ? hp_l : lp_l;
            float wr = flt_is_hp ? hp_r : lp_r;
            sum_l += (wl - sum_l) * m->flt_mix_sm;
            sum_r += (wr - sum_r) * m->flt_mix_sm;
        }

        if (run_sat) {
            m->sat_mix_sm += (sat_mix_t - m->sat_mix_sm) * 0.008f;
            float wl = sum_l, wr = sum_r;
            if (sat_mode == 1u) { /* Crisp 8-bit/12-bit DAC crunch */
                if (++m->sat_hold_cnt >= 2u) {
                    m->sat_hold_cnt = 0u;
                    m->sat_hold_l = mch_soft_clip(wl * sat_drive);
                    m->sat_hold_r = mch_soft_clip(wr * sat_drive);
                }
                wl = m->sat_hold_l;
                wr = m->sat_hold_r;
            } else if (sat_mode == 2u) { /* Arcade console amp warmth */
                wl = mch_soft_clip(wl * sat_drive + 0.12f * wl * wl);
                wr = mch_soft_clip(wr * sat_drive + 0.12f * wr * wr);
            } else {
                wl = mch_soft_clip(wl * sat_drive);
                wr = mch_soft_clip(wr * sat_drive);
            }
            wl = mch_onepole_lp(&m->sat_lp_l, wl);
            wr = mch_onepole_lp(&m->sat_lp_r, wr);
            sum_l += (wl - sum_l) * m->sat_mix_sm;
            sum_r += (wr - sum_r) * m->sat_mix_sm;
        }

        if (run_dly) {
            m->dly_mix_sm += (dly_mix_t - m->dly_mix_sm) * 0.008f;
            if ((m->dly_decim ^= 1u) == 0u) {
                uint32_t rl = (m->dly_w + MCH_DELAY_MAX_SAMPLES - dly_tap_l) & (MCH_DELAY_MAX_SAMPLES - 1u);
                uint32_t rr = (m->dly_w + MCH_DELAY_MAX_SAMPLES - dly_tap_r) & (MCH_DELAY_MAX_SAMPLES - 1u);
                float dl = (float)m->dly_buf_l[rl] * (1.0f / 32767.0f);
                float dr = (float)m->dly_buf_r[rr] * (1.0f / 32767.0f);
                dl = mch_onepole_hp(&m->dly_hp_l, mch_onepole_lp(&m->dly_lp_l, dl));
                dr = mch_onepole_hp(&m->dly_hp_r, mch_onepole_lp(&m->dly_lp_r, dr));
                float wl = mch_soft_clip(sum_l + dr * dly_fb);
                float wr = mch_soft_clip(sum_r + dl * dly_fb);
                m->dly_buf_l[m->dly_w] = (int16_t)(mch_clampf(wl, -0.92f, 0.92f) * 32767.0f);
                m->dly_buf_r[m->dly_w] = (int16_t)(mch_clampf(wr, -0.92f, 0.92f) * 32767.0f);
                m->dly_w = (m->dly_w + 1u) & (MCH_DELAY_MAX_SAMPLES - 1u);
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
                m->rev_b0[m->rev_i0] = mch_soft_clip(in_m + h0 * rev_fb);
                m->rev_b1[m->rev_i1] = mch_soft_clip(sum_l * 0.45f + h1 * rev_fb);
                m->rev_b2[m->rev_i2] = mch_soft_clip(sum_r * 0.45f + h2 * rev_fb);
                m->rev_b3[m->rev_i3] = mch_soft_clip(-in_m * 0.5f + h3 * rev_fb);

                if (++m->rev_i0 >= MCH_REV_D0) m->rev_i0 = 0u;
                if (++m->rev_i1 >= MCH_REV_D1) m->rev_i1 = 0u;
                if (++m->rev_i2 >= MCH_REV_D2) m->rev_i2 = 0u;
                if (++m->rev_i3 >= MCH_REV_D3) m->rev_i3 = 0u;

                /* RUL-CHP-002: Tight 300 Hz HPF + 7.5 kHz LPF on reverb return */
                float rl_raw = 0.48f * (y0 + y2);
                float rr_raw = 0.48f * (y1 + y3);
                m->rev_last_l = mch_onepole_lp(&m->rev_lp_out_l, mch_onepole_hp(&m->rev_hp_l, rl_raw));
                m->rev_last_r = mch_onepole_lp(&m->rev_lp_out_r, mch_onepole_hp(&m->rev_hp_r, rr_raw));
            }
            sum_l += m->rev_last_l * m->rev_mix_sm;
            sum_r += m->rev_last_r * m->rev_mix_sm;
        }

        /* Strict mono sub-bass below 140 Hz (and authentic mono focus for C64 SID) */
        float mid  = 0.5f * (sum_l + sum_r);
        float side = 0.5f * (sum_l - sum_r);
        float side_hi = mch_onepole_hp(&m->sub_mono_hp, side);
        if (is_mono_sid) side_hi *= 0.25f;
        sum_l = mid + side_hi;
        sum_r = mid - side_hi;

        /* RUL-CHP-002: Crisp hardware headroom (high threshold 0.72, minimal pump) */
        float a_l = (sum_l < 0.0f ? -sum_l : sum_l);
        float a_r = (sum_r < 0.0f ? -sum_r : sum_r);
        float pk = (a_l > a_r) ? a_l : a_r;

        if (pk > m->comp_env) m->comp_env += (pk - m->comp_env) * 0.015f;
        else m->comp_env += (pk - m->comp_env) * 0.0006f;
        float comp_g = 1.0f;
        if (m->comp_env > 0.72f) {
            comp_g = 0.72f + (m->comp_env - 0.72f) * 0.55f;
            comp_g /= m->comp_env;
        }

        /* Crisp punchy makeup gain */
        sum_l *= comp_g * 1.16f;
        sum_r *= comp_g * 1.16f;

        /* Fast brickwall limiter (ceiling 0.96, zero NaN/Inf) */
        float lp = (sum_l < 0.0f ? -sum_l : sum_l);
        float rp = (sum_r < 0.0f ? -sum_r : sum_r);
        float mp = (lp > rp) ? lp : rp;
        if (mp > m->lim_env) m->lim_env += (mp - m->lim_env) * 0.40f;
        else m->lim_env += (mp - m->lim_env) * 0.0010f;
        if (m->lim_env > 0.95f) {
            float lg = 0.95f / m->lim_env;
            sum_l *= lg;
            sum_r *= lg;
        }

        sum_l = mch_clampf(sum_l, -0.98f, 0.98f);
        sum_r = mch_clampf(sum_r, -0.98f, 0.98f);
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

    for (uint8_t t = 0u; t < MCH_NUM_TRACKS; ++t) {
        if (blk_pk[t] > m->peak[t]) m->peak[t] = blk_pk[t];
        else m->peak[t] *= pk_decay;
    }
    if (blk_mpk > m->master_peak) m->master_peak = blk_mpk;
    else m->master_peak *= pk_decay;
}
