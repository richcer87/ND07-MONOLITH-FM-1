/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the chain block by block (stage_src .. stage_out), PRINT, the audio interrupt.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
static void stage_src(uint32_t n)               /* the envelope, the glide, 01 the sources (in flash: 11 waves, big) */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t env15, o = 0, s = 0, sig = 0;
        switch (V.stage) {
        case ST_A: V.env += K.a_inc; if (V.env >= ENV_MAX) { V.env = ENV_MAX; V.stage = ST_D; } break;
        case ST_D: V.env += (int32_t)(((int64_t)(K.sus23 - V.env) * K.d_a) >> 16); break;
        case ST_R:                              /* (SUSTAIN on the sample alone: its STOP part ends the note, not RELEASE) */
            if (K.sloop == 2u && K.mode == 1u && V.sp_on && !K.gmode) break;
            V.env -= (int32_t)(((int64_t)V.env * K.r_a) >> 16) + 1; if (V.env <= 0) { V.env = 0; V.stage = ST_OFF; } break;
        default: break;
        }
        env15 = V.env >> 8;
        if (K.glide_a) V.ratio += (uint32_t)(int32_t)(((int64_t)((int32_t)K.tr_ratio - (int32_t)V.ratio) * K.glide_a) >> 16);
        else V.ratio = K.tr_ratio;
        if (V.stage != ST_OFF || K.gfrz) {
            uint32_t ratio = V.ratio;
            if (K.c_on) {                       /* 14 CHIP: the frame clock */
                if (--V.c_fr <= 0) {
                    V.c_fr = CHIP_FR[K.eng < NENG ? K.eng : 0];
                    chip_frame();
                    if (K.m_len[0]) V.c_vq = 0;   /* (a new volume step: taken just below) */
                }
                if (K.m_len[0]) {               /* VOL: 16 levels, the macro's step times the envelope, held a frame (up at
                                                   once while attacking: no late hits) */
                    int32_t q = (env15 * V.c_vm + 16384) >> 15;
                    if (!V.c_vq || (V.stage == ST_A && q * 2184 > V.c_vq)) V.c_vq = q ? q * 2184 : 1;
                    env15 = V.c_vq > 1 ? V.c_vq : 0;
                }
                ratio = (uint32_t)(((uint64_t)ratio * V.c_mul) >> 16);
            }
            if (K.pass_mul != 65536u) ratio = (uint32_t)(((uint64_t)ratio * K.pass_mul) >> 16);   /* (12 PASS-BY) */
            if (K.eng) {                        /* 01 ENGINE: the chip makes the voice */
                int32_t a = (int32_t)((int64_t)(K.gfrz && V.stage == ST_OFF ? 32767 : env15) * K.velg >> 15);
                if (K.eng == 2u && K.o_alg != 8u) {   /* (the YM2612: the envelope rides on the carriers' attenuation,
                                                   inside the chip, so a fading note meets its 9-bit DAC as it did) */
                    EN.catt = clampi(K.o_ctl + opn_att(a), 0, 1023);
                    sig = eng_tick(ratio);
                } else sig = (int32_t)(((int64_t)eng_tick(ratio) * a) >> 15);
                blk_e[i] = env15; blk_b[i] = sig;
                continue;
            }
            if (K.wo) o = osc_tick((uint32_t)(((uint64_t)C4_INC * ratio) >> 16));
            if (K.ws) s = (K.gfrz || K.gmode) ? grain_tick() : smp_tick(ratio >> 5);
            if (K.ly_n) {                       /* 03 LAYERS */
                uint32_t k;
                int32_t lo = 0, ls = 0;
                for (k = 0; k < K.ly_n; k++) {
                    uint32_t r2 = (uint32_t)(((uint64_t)ratio * K.ly_mul[k]) >> 16);
                    if (K.wo) lo += osc_layer(k, (uint32_t)(((uint64_t)C4_INC * r2) >> 16));
                    if (K.ws && K.unity && !K.gfrz && !K.gmode) ls += smp_layer(k, r2 >> 5);
                }
                o = (int32_t)(((int64_t)(o + (int32_t)(((int64_t)lo * K.ly_g) >> 15)) * K.ly_norm) >> 15);
                s = (int32_t)(((int64_t)(s + (int32_t)(((int64_t)ls * K.ly_g) >> 15)) * K.ly_norm) >> 15);
            }
            sig = (int32_t)(((int64_t)o * K.wo + (int64_t)s * K.ws) >> 15);
            sig = (int32_t)(((int64_t)sig * (K.gfrz && V.stage == ST_OFF ? 32767 : env15) >> 15) * K.velg >> 15);
        }
        blk_e[i] = env15;
        blk_b[i] = sig;
    }
    amp_env15 = n ? blk_e[n - 1u] : 0;          /* (the LFO shape AMP ENV, next block) */
}
DSP_RAM void stage_pre(uint32_t n)              /* 02 RESONATOR, 04 TRANSIENT, 06 DESTROY */
{
    uint32_t i, lvl = tm_lvl;
    int32_t *b = blk_b;
    for (i = 0; i < n; i++) b[i] = dcblock(b[i], &V.dc_x, &V.dc_y);
    if (K.zmix) for (i = 0; i < n; i++) b[i] = reso_tick(b[i]);
    if (K.t_on) for (i = 0; i < n; i++) b[i] = trans_tick(b[i]);
    if (K.x_on) for (i = 0; i < n; i++) b[i] = destroy_tick(b[i]);
    for (i = 0; i < n; i++) lvl = (lvl * 31u + (uint32_t)absi(b[i])) >> 5;
    tm_lvl = lvl;
}
DSP_RAM void stage_flt(uint32_t n)              /* 05 RES MOD FILTER */
{
    uint32_t i;
    for (i = 0; i < n; i++) blk_b[i] = rf_tick(blk_b[i], blk_e[i]);
}
DSP_RAM void stage_ott(uint32_t n)              /* 08 OTT (PRE or POST) */
{
    uint32_t i;
    for (i = 0; i < n; i++) blk_b[i] = ott_tick(blk_b[i]);
}
DSP_RAM void stage_fx(uint32_t n)               /* 09 DELAY + FLANGER, 10 REVERB */
{
    uint32_t i;
    for (i = 0; i < n; i++) blk_b[i] = dlyflg(blk_b[i]);
    if (K.rv_wet) for (i = 0; i < n; i++) blk_b[i] = reverb(blk_b[i]);
}
DSP_RAM void stage_out(int32_t *out, uint32_t n)   /* no DC (before the limiter: a high-pass after it would overshoot
                                                   the ceiling), gain, soft knee, a peak limiter; mono to L and R */
{
    int32_t lim = V.lim, lg = V.lg, gain = K.gain, v, pk;
    uint32_t i, lcnt = V.lcnt, quiet = V.quiet, peak = tm_peak, still = V.stage == ST_OFF && !K.gfrz, sw = tm_sc_w;
    int16_t *sc = tm_scope;
    if (K.sp_on) {                              /* 12 SPACE: air / wall low-pass, the distance's level */
        int32_t y = V.sp_y, a = K.sp_a, g = K.sp_g;
        for (i = 0; i < n; i++) { y += (int32_t)(((int64_t)(blk_b[i] - y) * a) >> 15); blk_b[i] = (int32_t)(((int64_t)y * g) >> 15); }
        V.sp_y = y;
    } else if (n) V.sp_y = blk_b[n - 1u];       /* (switched on later: no jump) */
    for (i = 0; i < n; i++) {
        v = dcblock(blk_b[i], &V.ol_x, &V.ol_y);
        v = softk_q((int32_t)(((int64_t)v * gain) >> 15));
        pk = absi(v);
        if (pk > lim) { lim = pk; lcnt = 0; }
        else lim = LIM_CEIL + (int32_t)(((int64_t)(lim - LIM_CEIL) * LIM_REL_Q16) >> 16);
        if (lim > LIM_CEIL) {                   /* (the division: on a new peak, then every 4th sample of the release) */
            if (!(lcnt++ & 3u)) lg = (int32_t)((uint32_t)LIM_CEIL * 32768u / (uint32_t)lim);
            v = v * lg >> 15;
        }
        v = clampi(v, -LIM_CEIL, LIM_CEIL);
        peak = (uint32_t)pk > peak ? (uint32_t)pk : (peak * 4031u) >> 12;
        quiet = still && pk <= 2 ? quiet + 1u : 0u;
        blk_b[i] = v;
        sc[(sw + i) & 1023u] = (int16_t)v;
        out[2u * i] += v;
        out[2u * i + 1u] += v;
    }
    tm_sc_w = sw + n;
    tm_gr = lim > LIM_CEIL ? lg : 32768;
    V.lim = lim; V.lg = lg; V.lcnt = lcnt; V.quiet = quiet; tm_peak = peak;
}
/* 09 3-BAND EQ (in flash, as 01: off, it costs nothing): LOW shelf > MID bell > HIGH shelf, in series, then OUT. Inside,
 * the signal x 64: the low shelf's poles sit near 1, and plain integers there would hum on their own rounding */
static void stage_eq(uint32_t n)
{
    uint32_t i, b;
    int32_t *x = blk_b;
    for (b = 0; b < 3u; b++) {
        int32_t a1 = K.eq_a1[b], a2 = K.eq_a2[b], a3 = K.eq_a3[b], m0 = K.eq_m[b][0], m1 = K.eq_m[b][1], m2 = K.eq_m[b][2];
        int32_t s1 = V.eq_s[b][0], s2 = V.eq_s[b][1];
        if (!(K.eq_b >> b & 1u)) { V.eq_s[b][0] = V.eq_s[b][1] = 0; continue; }
        for (i = 0; i < n; i++) {
            int32_t v0 = x[i] << 6, v3 = v0 - s2, v1, v2;
            v1 = (int32_t)(((int64_t)a1 * s1) >> 16) + (int32_t)(((int64_t)a2 * v3) >> 30);
            v2 = s2 + (int32_t)(((int64_t)a2 * s1) >> 30) + (int32_t)(((int64_t)a3 * v3) >> 30);
            s1 = clampi(2 * v1 - s1, -400000000, 400000000);
            s2 = clampi(2 * v2 - s2, -400000000, 400000000);
            x[i] = (int32_t)(((int64_t)m0 * v0 + (int64_t)m1 * v1 + (int64_t)m2 * v2) >> 22);
        }
        V.eq_s[b][0] = s1; V.eq_s[b][1] = s2;
    }
    if (K.eq_out != 4096) for (i = 0; i < n; i++) x[i] = (int32_t)(((int64_t)x[i] * K.eq_out) >> 12);
}
/* PRINT, ENGINE C (in flash, as 09: off, it costs nothing). The whole chain, printed through a console's sound chip: each
 * takes the sound at its own sample clock (RATE, no anti-alias filter, as the hardware) and through its own DAC:
 *   YM2149  the volume register as a DAC (the Atari ST's digi-drums): 32 log steps, 16 with GRIT; 1.5 .. 6 dB apart
 *   YM2612  the Mega Drive's 8-bit DAC channel, 9 .. 6 bits out, and the ladder's step at zero (crossover grit)
 *   S-DSP   the SNES: BRR (4-bit ADPCM, 16-sample blocks, filter 1) at 32 kHz or less, Gaussian-like interpolation
 *   SCSP    the Saturn: linear PCM 16 .. 8 bits, linear interpolation
 *   DMG     the Game Boy's wave channel: 4-bit samples, the volume shift, and the output capacitor's high-pass
 * then the console's analog low-pass (the Mega Drive's); MIX against the sound before it. Its echo is the SPC700
 * engine's own */
static struct { uint32_t ph; int32_t dmc, h[4], hp_x, hp_y, lp, sz[4], bprev, bprev2, bin[16], bout[16]; uint32_t bi; uint8_t last; } EMV;
static int32_t emu_take(int32_t x)              /* one sample at the chip's clock: through its DAC */
{
    int32_t y, q;
    x = clampi(x, -32767, 32767);
    switch (K.em) {
    case 6:                                     /* the 2A03's DMC: one bit a sample, its 7-bit counter up or down by 2 */
        EMV.dmc = clampi(EMV.dmc + ((x >> 9) + 64 > EMV.dmc ? 2 : -2), 0, 127);
        return (EMV.dmc - 64) << 9;
    case 1: {                                   /* the nearest log step (a binary search) */
        int32_t u = x + 32768, lo = 0, hi = K.em_n - 1;
        while (hi - lo > 1) { int32_t mid = (lo + hi) >> 1; if (K.em_lv[mid] <= u) lo = mid; else hi = mid; }
        return (u - K.em_lv[lo] < K.em_lv[hi] - u ? K.em_lv[lo] : K.em_lv[hi]) - 32768;
    }
    case 2:
        q = (((x >> 8) * 2) >> (9 - K.em_bits)) << (9 - K.em_bits);   /* the DAC channel: 8 bits in, as 9; GRIT: fewer;
                                                   the DAC's ladder: +4 from 0 up, -3 below (as the engine) */
        return (q * 2 + (q >= 0 ? 7 : -7)) * 63;
    case 3: {                                   /* BRR: 16 in, then the block coded and played back, 16 out */
        EMV.bin[EMV.bi] = x;
        y = EMV.bout[EMV.bi];
        if (++EMV.bi >= 16u) { brr_block(EMV.bin, EMV.bout, &EMV.bprev, &EMV.bprev2, K.em_sh); EMV.bi = 0; }
        return y;
    }
    case 4: return x >> (16 - K.em_bits) << (16 - K.em_bits);
    default: q = (x + 32768) >> 12 >> K.em_sh << K.em_sh; return q * 4096 + (2048 << K.em_sh) - 32768;   /* DMG: 16 / 8 / 4 levels */
    }
}
static void stage_emu(uint32_t n)
{
    uint32_t i;
    int32_t *b = blk_b;
    if (K.em != EMV.last) { EMV.hp_x = EMV.hp_y = 0; EMV.lp = 0; EMV.sz[0] = EMV.sz[1] = EMV.sz[2] = EMV.sz[3] = 0; EMV.last = K.em; }
    for (i = 0; i < n; i++) {
        int32_t x = b[i], y, t;
        uint32_t ph = EMV.ph + K.em_inc;
        if (ph < EMV.ph) { EMV.h[3] = EMV.h[2]; EMV.h[2] = EMV.h[1]; EMV.h[1] = EMV.h[0]; EMV.h[0] = emu_take(x); }
        EMV.ph = ph;
        t = (int32_t)(ph >> 17);                /* (where between the chip's samples: 0 .. 32767) */
        if (K.em == 3) y = spc_gauss(EMV.h, t);   /* the S-DSP's Gaussian */
        else if (K.em == 4) y = EMV.h[1] + (int32_t)(((int64_t)(EMV.h[0] - EMV.h[1]) * t) >> 15);
        else y = EMV.h[0];
        if (K.em == 1 || K.em == 5) {           /* (the unipolar DACs: their DC out; the Game Boy's capacitor, stronger) */
            int32_t a = K.em == 5 ? 32640 : 32740, hy = y - EMV.hp_x + (int32_t)(((int64_t)EMV.hp_y * a) >> 15);
            EMV.hp_x = y; EMV.hp_y = hy; y = hy;
        }
        if (K.em_lp < 32768) y = EMV.lp += (int32_t)(((int64_t)(y - EMV.lp) * K.em_lp) >> 15);   /* the console's low-pass */
        else if (K.em == 3) y = snes_lp(EMV.sz, y);
        b[i] = x + (int32_t)(((int64_t)(y - x) * K.em_mix) >> 15);
    }
}
static void dsp_block(int32_t *out, uint32_t n) /* one block of the chain */
{
    uint32_t i, on = V.stage != ST_OFF || K.gfrz;
    int32_t v;
    if (V.quiet > 48000u && !on && rec_state != REC_ON) {   /* ~1.1 s of silence: the chain sleeps */
        tm_sleep = 1; tm_peak = 0; tm_lvl = 0;
        return;
    }
    tm_sleep = 0;
    stage_src(n);
    if (V.pquiet < 4096u || on || V.stage != ST_OFF) {   /* the voice's own chain; ~90 ms after it fell silent only */
        uint32_t pq = V.pquiet;                         /* the FX tails are left to compute */
        RAM_CALL(stage_pre)(n);
        if (K.eq_on) stage_eq(n);
        if (K.rfmode) RAM_CALL(stage_flt)(n);
        if (K.ott && !K.opost) RAM_CALL(stage_ott)(n);
        if (V.stage == ST_OFF && !K.gfrz) { for (i = 0; i < n; i++) pq = absi(blk_b[i]) <= 1 ? pq + 1u : 0u; }
        else pq = 0;
        V.pquiet = pq;
    } else { for (i = 0; i < n; i++) blk_b[i] = 0; tm_lvl = 0; }
    RAM_CALL(stage_fx)(n);
    if (!K.rv_wet) V.rv_off = 1;
    if (K.ott && K.opost) RAM_CALL(stage_ott)(n);         /* POST FX: on the tails too */
    if (K.em) stage_emu(n);                     /* PRINT: last */
    if (!K.ott) tm_gd[0] = tm_gd[1] = tm_gd[2] = 0;
    RAM_CALL(stage_out)(out, n);
    if (rec_state == REC_ON)                    /* the recorder: to 22.05 kHz through a [1 2 1] / 4 low-pass, mu-law */
        for (i = 0; i < n && rec_state == REC_ON; i++) {
            if (rec_odd ^= 1u) { rec_prev = blk_b[i]; continue; }
            v = (rec_pp + 2 * rec_prev + blk_b[i]) >> 2;
            rec_pp = blk_b[i];
            rec.d[rec_n++] = ulaw_enc(v);
            rec_quiet = (V.stage == ST_OFF || V.stage == ST_R) && absi(v) < 96 ? rec_quiet + 1u : 0u;
            if (rec_n >= SMP_MAX || rec_quiet > 13230u) rec_state = REC_DONE;
        }
}

/* ======================================================================== the audio interrupt */
static void app_audio(int32_t *out, uint32_t n)  /* (in flash: the control between the blocks; the blocks in RAM) */
{
    uint32_t i, m;
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_ticks();
#endif
    for (i = 0; i < n; i += m) {
        m = n - i < BLK ? n - i : BLK;
        voice_events(lfo_block(m));
        dsp_block(out + 2u * i, m);
    }
    if (rec_state == REC_STOP) rec_state = REC_DONE;
    if (K.zmix) for (i = 0; i < 6u; i++) {      /* the modes ringing, for the screen */
        int32_t z = absi(V.zy1[i] >> 10), o = tm_z[i] - (tm_z[i] >> 3);
        tm_z[i] = z > o ? z : o;
    }
    tm_env = V.env >> 8;
    tm_stage = V.stage;
    tm_awake = V.stage != ST_OFF;
#ifndef DINGHY_HOST
    tm_cpu = (tm_cpu * 7u + (fm1_ticks() - t0) / FM1_TICKS_PER_US * 100u / 5805u) >> 3;
#endif
}
