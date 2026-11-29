/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the LFOs, the voice: the oscillators, the sample, the grains and the effects, sample by sample.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== the LFOs (11): E = P + modulation */
static uint32_t l_ph[2];
static int32_t l_sh[2], l_dr[2];
static volatile int32_t tm_lfo[2];
static int32_t lfo_val(uint32_t i, uint32_t shp, uint32_t chz, uint32_t n)
{
    uint32_t old = l_ph[i], t;
    l_ph[i] += chz * LFO_PH_PER_CHZ * n;
    if (l_ph[i] < old) l_sh[i] = (int32_t)(xrand(&rng_isr) >> 16) - 32768;
    t = l_ph[i] >> 16;
    switch (shp) {
    case 0: return isin(l_ph[i]);
    case 1: return (int32_t)(t < 32768u ? t * 2u : (65535u - t) * 2u) - 32768;
    case 2: return (int32_t)t - 32768;
    case 3: return 32767 - (int32_t)t;
    case 4: return t < 32768u ? 32767 : -32767;
    case 5: return l_sh[i];
    case 6: l_dr[i] += (l_sh[i] - l_dr[i]) >> 4; return l_dr[i];
    case 7: return hit_rnd[i];                  /* a new value at each note (each variation its own) */
    default: return amp_env15 * 2 - 32767;      /* the amp envelope: -100 % silent .. +100 % full */
    }
}
static void lfo_apply(int32_t *t8, uint32_t t, int32_t v, int32_t mix)   /* Q8: the LFO moves the parameter in fine steps */
{
    int32_t lo = PD[t].lo, hi = PD[t].hi, off = (((v * mix) / 100) * (hi - lo)) >> 8;
    t8[t] = clampi(t8[t] + off, lo * 256, hi * 256);
}
static int32_t tabv(const uint16_t *t, int32_t v8, int32_t hi)
{
    int32_t i = v8 >> 8, f = v8 & 255;
    if (v8 < 0) return t[0];
    if (i >= hi) return t[hi];
    return t[i] + ((((int32_t)t[i + 1] - (int32_t)t[i]) * f) >> 8);
}
/* 12 MORPH: A and B, stored patches; while morphing, every unlocked parameter but these sits between them */
static int16_t snapA[NP], snapB[NP];
static volatile uint8_t has_ab, morph_on;      /* has_ab: bit 0 A, bit 1 B */
static uint8_t NOMORPH[NP];                     /* the slot, the theme, the MORPH page itself */
/* VARY: on each note, a random nudge to these (in steps of the parameter, at VARY 100 %) */
static const uint8_t VTGT[8] = {P_PITCH, P_RFFREQ, P_DEC, P_ZDEC, P_ZPITCH, P_XDRV, P_VOL, P_GPOS};
static const uint8_t VAMT[8] = {5, 4, 4, 4, 1, 6, 4, 6};
static int32_t vr[8];                           /* this note's nudges, Q15 */
static volatile uint8_t vary_mute;              /* (a BATCH A>B: the steps only, no randomness) */
/* 16 RTPC: one value (0..10000) through a curve onto three parameters, as a game engine's RTPC drives a sound; SEL
 * sweeps it 0 -> 100 % over SWEEP with the last note held (an engine revving up, a charge filling) */
static volatile uint32_t rt_on, rt_cur, tm_rtpc;
static int32_t fc_coef(int32_t hz)              /* a one-pole low-pass at hz: 1 - e^(-2 pi hz / 44100), Q15 */
{
    return 32768 - (int32_t)(exp2_q16(-(hz * 5262 / 100000)) >> 1);
}
/* 13 C, SPACE: DIST (level, air absorption, more reverb), OCCLUDE (a wall: muffled, quieter), PASS-BY (each note
 * flies past: closest halfway through PASS-BY, the pitch falling by DOPPLER as it goes, the level and the air with it) */
static uint32_t ps_t, ps_seq;
/* 06 ENVELOPES, set C: the MOD ENV, one shot from each note: up in M ATK, down in M DEC (a curve), M AMT of the way
 * (+-) onto any parameter: an impact's pitch drop, a laser's sweep, a filter opening */
static uint32_t ns_t = 0x7FFFFFFFu, ns_seq;     /* samples since the note began */
static volatile int32_t tm_menv;
static int32_t menv_at(uint32_t t, uint32_t am, uint32_t dm)   /* 0..32767 at t samples; am, dm: the times in ms */
{
    uint32_t A = am * 44u + 1u, D = dm * 44u + 1u, sh = 0;
    int32_t x;
    if (t < A) { while ((A >> sh) > 60000u) sh++; return (int32_t)((t >> sh) * 32767u / ((A >> sh) + 1u)); }
    t -= A;
    if (t >= D) return 0;
    while ((D >> sh) > 60000u) sh++;
    x = 32767 - (int32_t)((t >> sh) * 32767u / ((D >> sh) + 1u));
    return x * x >> 15;
}
/* 19 the pad's GESTURE: a move of the pad recorded (50 points a second, 4 s), played again by every note */
#define GEST_MAX 200u
static uint8_t g_x[GEST_MAX], g_y[GEST_MAX];
static volatile uint32_t g_n, g_act, g_pos;
static volatile uint32_t tm_awake;
static volatile int32_t tm_px, tm_sg, tm_sfc = 20000;           /* (the screen: the source's place, -1024 .. 1024, and the gain) */
static void space_block(int32_t *t8, uint32_t n)
{
    int32_t d = t8[P_SDIST] >> 8, o = t8[P_SOCCL] >> 8, pt = P[P_SPASS], g, fc, f2, x = 0;
    uint32_t pm = 65536u;
    K.sp_on = (uint8_t)(d || o || pt);
    if (!K.sp_on) { K.pass_mul = 65536u; tm_sg = 32768; tm_sfc = 20000; return; }
    t8[P_RMIX] = clampi(t8[P_RMIX] + d * 90 + o * 38, 0, 100 * 256);   /* (far: more of the room) */
    g = (int32_t)(exp2_q16(-(d * 102 + o * 51) / 10) >> 1);           /* -24 dB far, -12 dB behind a wall */
    fc = (int32_t)((20000u * exp2_q16(-d * 768 / 100)) >> 16);        /* air: 20 kHz near .. 2.5 kHz far */
    f2 = (int32_t)((20000u * exp2_q16(-o * 1434 / 100)) >> 16);       /* the wall: .. 400 Hz */
    if (f2 < fc) fc = f2;
    if (pt) {
        uint32_t T = (uint32_t)pt * 4410u;
        int32_t h = 256, r, pg;
        if (v_seq != ps_seq) { ps_seq = v_seq; ps_t = 0; }
        x = ((int32_t)(2u * ps_t) - (int32_t)T) / (int32_t)(T >> 10);  /* -1024 coming .. 0 closest .. 1024 gone */
        if (x > 3072) x = 3072;
        if (ps_t < 8u * T) ps_t += n;
        r = (int32_t)isqrt32((uint32_t)(x * x + h * h));
        pm = exp2_q16(-(P[P_SDOPP] * x / r) * 256 / 12);              /* coming: up; going: down */
        pg = h * h * 512 / (x * x + h * h) * 64;   /* (32-bit: no 64-bit division on the chip) */
        g = (int32_t)((int64_t)g * pg >> 15);
        f2 = 1500 + (int32_t)((int64_t)16000 * pg >> 15);
        if (f2 < fc) fc = f2;
    }
    K.pass_mul = pm; K.sp_g = g; K.sp_a = fc_coef(fc);
    tm_px = x; tm_sg = g; tm_sfc = fc;
}
static void rtpc_block(int32_t *t8)
{
    int32_t r = rt_on ? (int32_t)rt_cur : t8[P_QINT] * 100 / 256, c, v;
    r = clampi(r, 0, 10000);
    switch (P[P_QCRV]) {
    case 1: c = r * r / 10000; break;                                  /* EXP: slow, then fast */
    case 2: c = 10000 - (10000 - r) * (10000 - r) / 10000; break;     /* LOG: fast, then slow */
    case 3: c = r * r / 10000 * (30000 - 2 * r) / 10000; break;       /* S-CURVE */
    default: c = r;
    }
    tm_rtpc = (uint32_t)c;
    v = c * 6553 / 1000;                        /* 100 %: the full range of the parameter */
    if (P[P_Q1A]) lfo_apply(t8, TGT[P[P_Q1T]], v, P[P_Q1A]);
    if (P[P_Q2A]) lfo_apply(t8, TGT[P[P_Q2T]], v, P[P_Q2A]);
    if (P[P_Q3A]) lfo_apply(t8, TGT[P[P_Q3T]], v, P[P_Q3A]);
}
static volatile uint16_t v_var;                 /* the note's variation: 0 free, 1.. the seed's variation n (13 VARIATION) */
static uint32_t var_hash(uint32_t seed, uint32_t n)   /* a variation's random stream: the same seed and n, the same sound */
{
    uint32_t h = seed * 0x9E3779B1u ^ (n + 1u) * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h ? h : 1u;
}
static uint32_t lfo_block(uint32_t n)           /* every 64 samples: MORPH, VARY, the LFOs; then every parameter glides to
                                                   where it goes. Returns the modules whose parameters moved */
{
    int32_t t8[NP], v1, v2, m1 = P[P_L1MIX], m2;
    uint32_t i, g1 = TGT[P[P_L1TGT]], g2 = TGT[P[P_L2TGT]], chg = 0;
    for (i = 0; i < NP; i++) t8[i] = P[i] * 256;
    v1 = lfo_val(0, (uint32_t)P[P_L1SHP], (uint32_t)tabv(T_LRATE_CHZ, t8[P_L1RATE], 63), n);
    tm_lfo[0] = v1;
    if (m1 && g1 == P_L2MIX) lfo_apply(t8, g1, v1, m1);   /* (LFO 1 on LFO 2's mix) */
    m2 = t8[P_L2MIX] >> 8;
    v2 = lfo_val(1, (uint32_t)(t8[P_L2SHP] >> 8), (uint32_t)tabv(T_LRATE_CHZ, t8[P_L2RATE], 63), n);
    tm_lfo[1] = v2;
    if (m1 && g1 == P_MORPH) lfo_apply(t8, P_MORPH, v1, m1);
    if (m2 && g2 == P_MORPH) lfo_apply(t8, P_MORPH, v2, m2);
    if (morph_on) {
        int32_t f16 = t8[P_MORPH] * 655 >> 8;  /* 0 .. 65500 */
        for (i = 0; i < NP; i++) {
            int32_t a = snapA[i], b = snapB[i];
            if (NOMORPH[i] || lock_get(i)) continue;
            t8[i] = CONT[i] ? a * 256 + (((b - a) * f16) >> 8) : (f16 >= 32768 ? b : a) * 256;
        }
    }
    if (P[P_VARY])
        for (i = 0; i < 8u; i++) {
            uint32_t t = VTGT[i];
            t8[t] = clampi(t8[t] + ((vr[i] * (int32_t)VAMT[i] * P[P_VARY] / 100) >> 7), PD[t].lo * 256, PD[t].hi * 256);
        }
    if (m1 && g1 != P_MORPH && g1 != P_L2MIX) lfo_apply(t8, g1, v1, m1);
    if (m2 && g2 != P_MORPH) lfo_apply(t8, g2, v2, m2);
    if (v_seq != ns_seq) { ns_seq = v_seq; ns_t = 0; }
    {                                           /* the pad: each axis moves its parameter around where it is set; no
                                                   finger on it: the GESTURE, from the note's start */
        uint32_t gi = ns_t / 882u, gn = g_n;
        int32_t px = pad_x, py = pad_y, on = P[P_SECRET] && (pad_on || pad_held);
        g_act = 0;
        if (!on && P[P_SECRET] && P[P_GEST] && gn && tm_awake && (P[P_GEST] == 2 || gi < gn)) {
            gi %= gn; px = g_x[gi]; py = g_y[gi]; on = 1; g_act = 1; g_pos = gi;
        }
        if (on) {
            if (P[P_XAMT]) lfo_apply(t8, TGT[P[P_XTGT]], (px - 64) * 512, P[P_XAMT]);
            if (P[P_YAMT]) lfo_apply(t8, TGT[P[P_YTGT]], (py - 64) * 512, P[P_YAMT]);
        }
    }
    if (t8[P_MAMT] >> 8) {                      /* the MOD ENV */
        int32_t v = menv_at(ns_t, T_ATT_MS[P[P_MATK]], T_DEC_MS[P[P_MDEC]]);
        tm_menv = v;
        if (v) lfo_apply(t8, TGT[P[P_MTGT]], v * 2, t8[P_MAMT] >> 8);
    } else tm_menv = 0;
    if (ns_t < 0x70000000u) ns_t += n;
    {
        int32_t at = at_keys > at_midi ? at_keys : at_midi;
        if (at && P[P_ATAMT] && P[P_SECRET]) lfo_apply(t8, TGT[P[P_ATTGT]], at * 258, P[P_ATAMT]);
    }
    if (P[P_SECRET] && (rt_on || P[P_QINT])) rtpc_block(t8); else tm_rtpc = 0;
    space_block(t8, n);
    for (i = 0; i < NP; i++) {
        int32_t sv = S8[i], nv;
        nv = CONT[i] ? sv + ((t8[i] - sv + (t8[i] > sv ? 3 : 0)) >> 2) : t8[i];   /* ~6 ms glide */
        if (nv != sv) { S8[i] = nv; chg |= 1u << PMOD[i]; }
        E[i] = (int16_t)((nv + 128) >> 8);
    }
    return chg;
}

/* ======================================================================== the voice */
static struct {
    uint8_t stage, sp_on, is_rev;
    int32_t env;                                /* Q23 */
    uint32_t ratio, seq, pseq;
    uint32_t oph[5], spos, cpos, tb[2], tg[2], g_phase, g_start, g_win, g_wstep;
    int32_t nz, dc_x, dc_y, ol_x, ol_y, ddc;
    int32_t s1a, s1b, s2a, s2b, rf_env, rf_sh, rf_mod, rf_cnt, rf_a1, rf_a2, rf_a3, rf_k;
    uint32_t rf_lfo, rfz;
    int32_t ox[2][2][2];                        /* OTT: [crossover][stage][ic1 ic2] */
    uint32_t oms[3], ozero;
    int32_t ogdb[3], og[3], ocnt;
    uint32_t odet;
    uint8_t rv_off;
    uint32_t dw, dcur, fw, fph, pw, fcnt, fdl;
    int32_t dlp;
    uint32_t rw, aw1, aw2, rodd, rm1, rm2, rof[2];
    int32_t rlo[4], rhi[4], rdc[4], racc, rcl, rpl;
    int32_t lim, lg;
    uint32_t lcnt;
    int32_t zy1[6], zy2[6];                     /* 02 the modes (Q25) */
    uint32_t zq;
    int32_t te_f, te_s, te_r, t_g, t_cnt;       /* 04 the followers (Q23), the gain (Q12) */
    int32_t x_hold, x_dc, x_lp1, x_lp2;         /* 06 */
    uint32_t x_acc, x_rph;
    uint32_t quiet, pquiet;                     /* samples of silence: out (past ~1 s the chain sleeps); the voice's chain */
    int32_t sp_y;                               /* 12 SPACE: its low-pass */
    int32_t eq_s[3][2];                         /* 09 EQ: the bands' integrators (the signal x 64) */
    uint32_t lph[2][5], lsp[2], l_nph[2], l_lfsr[2]; /* 03 LAYERS: their oscillators, their places in the sample */
    uint8_t lon[2];
    uint32_t shp[6], sh_g, sh_mul, sh_cnt;      /* 01 SHEPARD: six octaves' phases, the glide (Q24 of an octave) */
    int32_t c_fr, c_sw, c_vq, c_vm, c_tim;      /* 14 CHIP: samples to the next frame; the sweep (1/4096 oct); the volume;
                                                   the macros' VOL (0 .. 15) and TIMBRE now */
    uint32_t c_mul, c_n, c_fn, c_ai, c_lfsr, c_nph;   /* the pitch factor (Q16); frames: this arp step, all; the arp step;
                                                     the noise */
} V;
enum { ST_A, ST_D, ST_R, ST_OFF };
static volatile uint32_t tm_play, tm_awake, tm_rf_li, tm_gi, tm_peak, tm_lvl, tm_cpu, tm_rv;
static int16_t tm_scope[1024];                  /* the output's last 1024 samples (stage_out), for the screen's motion layer */
static volatile uint32_t tm_sc_w;
static volatile int32_t tm_mod, tm_gd[3], tm_benv[3], tm_gr, tm_env, tm_stage = ST_OFF, tm_fd, tm_tg, tm_z[6];
static volatile uint8_t tm_sleep;
static volatile uint16_t tm_gpos[16];
static volatile uint8_t tm_grev[16];
/* the recorder: armed, it starts at the next note and stops at 1.48 s or after 0.6 s of silence */
enum { REC_IDLE, REC_ARMED, REC_ON, REC_DONE, REC_STOP, REC_USB };   /* REC_USB: a sample coming in over SysEx */
static volatile uint8_t rec_state;
static int rec_state_busy(void) { return rec_state != 0u; }
static volatile uint32_t rec_n;
static uint32_t rec_quiet;
static int32_t rec_prev, rec_pp;
static uint32_t rec_odd;

static void fx_clear(void)
{
    uint32_t i, j;
    for (i = 0; i < DLY_N; i++) dly_buf[i] = 0;
    for (i = 0; i < FLG_N; i++) flg_buf[i] = 0;
    for (i = 0; i < PRE_N; i++) rv_pre[i] = 0;
    for (j = 0; j < 4u; j++) for (i = 0; i < RV_N; i++) rv_line[j][i] = 0;
    for (i = 0; i < 128u; i++) rv_ap1[i] = 0;
    for (i = 0; i < 256u; i++) rv_ap2[i] = 0;
    for (i = 0; i < EM_N; i++) em_buf[i] = 0;
    for (i = 0; i < 3u; i++) { V.og[i] = 4096; V.ogdb[i] = 0; }
    for (i = 0; i < 6u; i++) V.zy1[i] = V.zy2[i] = 0;
    V.t_g = 4096;
    V.lim = LIM_CEIL;
    V.stage = ST_OFF;
    V.ratio = ONE16;
    V.dcur = K.d_tq8;
}

DSP int32_t blep(uint32_t ph, uint32_t inc)  /* PolyBLEP correction, Q15 */
{
    int32_t t = (int32_t)(ph >> 16), dt = (int32_t)(inc >> 16), x;
    if (dt < 1) dt = 1;
    if (dt > 16384) dt = 16384;
    if (t < dt) { x = (t << 15) / dt; return x + x - ((x * x) >> 15) - 32768; }
    if (t > 65535 - dt) { x = ((t - 65536) << 15) / dt; return ((x * x) >> 15) + x + x + 32768; }
    return 0;
}
DSP int32_t saw_b(uint32_t ph, uint32_t inc) { return ((int32_t)(ph >> 16) - 32768) - blep(ph, inc); }
DSP int32_t osc_tick(uint32_t inc)           /* 01 OSC: one sample, Q15 */
{
    uint32_t ph = (V.oph[0] += inc);
    int32_t m = K.color, s;
    switch (K.wave) {
    case 0: return isin(ph);
    case 1: { int32_t t = (int32_t)(ph >> 16); return (t < 32768 ? t * 2 : (65535 - t) * 2) - 32768; }
    case 2: return saw_b(ph, inc);
    case 3: return (saw_b(ph, inc) - saw_b(ph + 0x80000000u, inc)) >> 1;
    case 4: { uint32_t pw = 0x0CCCCCCCu + (uint32_t)m * 108000u; return (saw_b(ph, inc) - saw_b(ph + pw, inc)) >> 1; }   /* 5..95 % */
    case 5: {                                    /* five saws, COLOR = detune */
        static const int8_t DT[5] = {0, 7, -7, 17, -17};
        uint32_t k;
        s = saw_b(ph, inc);
        for (k = 1; k < 5u; k++) {
            uint32_t ik = inc + (uint32_t)(int32_t)(((int64_t)inc * DT[k] * m) >> 25);   /* up to +-1.7 % */
            s += saw_b(V.oph[k] += ik, ik);
        }
        return s * 7 >> 4;
    }
    case 6: {                                    /* COLOR = brightness */
        int32_t n = (int32_t)(xrand(&rng_isr) >> 16) - 32768;
        V.nz += (int32_t)(((int64_t)(n - V.nz) * (2000 + m * 2)) >> 16);
        return m > 32000 ? n : V.nz + (V.nz >> 1);
    }
    case 7:                                      /* SUB-SAW: COLOR = morph */
        return ((((int32_t)(ph >> 16) - 32768) * (11469 + (m * 14746 >> 15))) >> 15) + (isin(ph) * 18022 >> 15)
             + ((isin(ph << 1) * m >> 15) * 11469 >> 15);
    case 8: {                                    /* FORMANT */
        uint32_t p2 = (uint32_t)(((uint64_t)ph * (98304u + (uint32_t)m * 13u)) >> 16);
        return (isin(p2) * (int32_t)T_HANN[ph >> 24] >> 15) + (isin(ph) >> 1);
    }
    case 9: {                                    /* METAL FM */
        uint32_t n = 2u + (uint32_t)(m * 6 >> 15), idx = 273426110u + (uint32_t)m * 75098u;
        return isin(ph + (uint32_t)(int32_t)(((int64_t)isin(ph * n) * idx) >> 15));
    }
    case W_PADSCAN: {                            /* PAD SCAN: cycles cut from the sample, COLOR = where */
        int32_t len = (int32_t)smp_len, off;
        if (smp_busy || len < 1100) return 0;
        off = (int32_t)(((int64_t)m * (len - 520)) >> 15);
        s = herm16(smp_ptr + off, (int32_t)(ph >> 23), (ph >> 11) & 4095u, 512);
        return s * (int32_t)T_SQSIN[ph >> 24] >> 15;
    }
    case W_CPLS:                                 /* 14 CHIP: the console's pulse, its 4 duties (band-limited: no */
        return (saw_b(ph, inc) - saw_b(ph + (K.m_len[2] && V.c_tim && V.c_tim <= 4 ? pulse_w(V.c_tim) : K.c_pw), inc)) >> 1;   /* fizz at 44.1 kHz; the grit is the volume steps) */
    case W_CTRI: {                               /* 32 steps of 4 bits, down and up (no volume control on a NES) */
        int32_t st = (int32_t)(ph >> 27);
        return ((st < 16 ? 15 - st : st - 16) * 2 - 15) * 2184;
    }
    case W_CNSE: {                               /* a 15-bit LFSR clocked at 8..64 x the note; SHORT: 93 steps (COLOR) */
        uint32_t ni = inc << (3u + K.c_nsh), o = V.c_nph;
        if (ni < inc) ni = 0xFFFFFFFFu;         /* (past 44.1 kHz: a step every sample) */
        V.c_nph += ni;
        if (V.c_nph < o || ni == 0xFFFFFFFFu) {
            uint32_t sh = K.m_len[2] && (V.c_tim == 5 || V.c_tim == 6) ? V.c_tim == 5 : K.c_short;   /* (TIMBRE: N SHORT, N LONG) */
            uint32_t r = V.c_lfsr ? V.c_lfsr : 1u, fb = (r ^ (r >> (sh ? 6u : 1u))) & 1u;
            V.c_lfsr = (r >> 1) | (fb << 14);
        }
        return V.c_lfsr & 1u ? -26000 : 26000;
    }
    case W_SHEP: {                               /* six sines an octave apart under a bell: the endless glide */
        uint32_t k, g = V.sh_g;
        int32_t sum = 0;
        if (!V.sh_cnt--) { V.sh_cnt = 31; V.sh_mul = exp2_q16((int32_t)(g >> 16)); }
        for (k = 0; k < 6u; k++) {
            uint32_t ik = (uint32_t)(((uint64_t)(inc >> 3) * V.sh_mul) >> 16) << k;
            sum += isin(V.shp[k] += ik) * (int32_t)T_HANN[((k << 16) + (g >> 8)) / 6u >> 8] >> 15;
        }
        g += (uint32_t)K.sh_inc;
        if (g >= 1u << 24) {                     /* an octave on: each sine takes its neighbour's place */
            if ((int32_t)K.sh_inc > 0) { for (k = 5; k; k--) V.shp[k] = V.shp[k - 1u]; V.shp[0] = 0; }
            else { for (k = 0; k < 5u; k++) V.shp[k] = V.shp[k + 1u]; V.shp[5] = 0; }
            g &= (1u << 24) - 1u; V.sh_cnt = 0;
        }
        V.sh_g = g;
        return sum * 11000 >> 15;
    }
    default: return 0;
    }
}

/* 01 the sample's loop: LOOP repeats [lp_s, lp_e) (L POS, L LEN), each pass crossfading its last lp_xf samples into
 * the ones before lp_s; SUSTAIN does so while the key is held, then plays on from there to the end (START > LOOP > STOP,
 * as a game engine plays a held sound). Both points sit on rising zero crossings (loop_points, main loop). */
static volatile int32_t lp_s, lp_e, lp_xf;
DSP int32_t smp_tick(uint32_t step)          /* 01 SAMPLE: one sample at the voice's pitch (22.05 kHz source) */
{
    const int16_t *b = smp_ptr;
    int32_t len = (int32_t)smp_len, s, i;
    if (!V.sp_on || smp_busy || len < 256) return 0;
    if (K.unity) {
        i = (int32_t)(V.spos >> 12);
        s = herm16(b, i, V.spos & 4095u, len);
        if (K.sloop && (K.sloop == 1u || V.stage != ST_R) && i < lp_e) {   /* (SUSTAIN let go: on to the end) */
            int32_t ls = lp_s, le = lp_e, span = le - ls, xf = lp_xf;
            if (xf && i >= le - xf) {
                int32_t w = (i - (le - xf)) * 32767 / xf, s2 = herm16(b, i - span, V.spos & 4095u, len);
                s = (s * (32767 - w) + s2 * w) >> 15;
            }
            V.spos += step;
            if ((int32_t)(V.spos >> 12) >= le) V.spos -= (uint32_t)span << 12;
        } else {
            V.spos += step;
            if (i >= len - 4) { V.sp_on = 0; return 0; }
            if (i > len - 260) s = s * (len - 4 - i) >> 8;
        }
        tm_play = (uint32_t)i * 32767u / (uint32_t)len;
        return s;
    }
    {                                           /* STRETCH: two Hann taps of 1024 output samples, 50 % apart */
        uint32_t k;
        int32_t end = len << 12;
        s = 0;
        for (k = 0; k < 2u; k++) {
            int32_t rd;
            if (++V.tg[k] >= 1024u) { V.tg[k] = 0; V.tb[k] = V.cpos; }
            rd = (int32_t)(V.tb[k] + V.tg[k] * step);
            if (rd < end - 8192) s += herm16(b, rd >> 12, (uint32_t)rd & 4095u, len) * (int32_t)T_HANN[V.tg[k] >> 2] >> 15;
        }
        V.cpos += K.sc_step;
        if (K.sloop && (K.sloop == 1u || V.stage != ST_R) && (int32_t)(V.cpos >> 12) < lp_e) {
            if ((int32_t)(V.cpos >> 12) >= lp_e - 2) V.cpos = (uint32_t)lp_s << 12;
        } else if ((int32_t)V.cpos >= end - 4096) { V.sp_on = 0; return 0; }
        tm_play = (V.cpos >> 12) * 32767u / (uint32_t)len;
        return s;
    }
}
DSP int32_t grain_tick(void)                 /* 07 GRAIN ENGINE on the sample */
{
    const int16_t *b = smp_ptr;
    uint32_t gl = K.g_len, gp;
    int32_t len = (int32_t)smp_len, rd, w;
    if (smp_busy || len < 256) return 0;
    if (gl > (uint32_t)len / 2u) gl = (uint32_t)len / 2u;
    V.g_phase += K.dens_q16;
    if (V.g_phase >= (gl << 16) || V.g_phase < K.dens_q16) {
        int32_t jit = (int32_t)((((int64_t)((int32_t)(xrand(&rng_isr) >> 17) - 16384)) * (int32_t)K.gspray) >> 15), pos;
        V.g_phase = 0;
        V.is_rev = (xrand(&rng_isr) & 0xFFFFu) < K.grev;
        pos = clampi((int32_t)K.gpos + jit, 655, 30801);
        V.g_start = (uint32_t)(((int64_t)pos * (len - (int32_t)gl)) >> 15);
        V.g_win = 0;
        V.g_wstep = ((K.dens_q16 << 4) / gl) << 4;
        tm_gpos[tm_gi & 15u] = (uint16_t)pos;
        tm_grev[tm_gi & 15u] = V.is_rev;
        tm_gi++;
        tm_play = (uint32_t)pos;
    }
    gp = V.g_phase >> 4;
    rd = V.is_rev ? (int32_t)(((V.g_start + gl) << 12) - gp) : (int32_t)((V.g_start << 12) + gp);
    rd = clampi(rd, 0, (len - 2) << 12);
    w = T_HANN[V.g_win >> 16 > 256u ? 256u : V.g_win >> 16];
    V.g_win += V.g_wstep;
    return herm16(b, rd >> 12, (uint32_t)rd & 4095u, len) * w >> 15;
}

DSP int32_t svf_stage(int32_t v0, int32_t *ic1, int32_t *ic2, uint32_t mode, int lin)
{
    int32_t c2 = lin ? *ic2 : tanh_q(*ic2), v3 = v0 - c2, v1, v2;   /* (ANALOG 0: a clean, linear stage) */
    v1 = (int32_t)(((int64_t)V.rf_a1 * *ic1 + (int64_t)V.rf_a2 * v3 + 32768) >> 16);   /* rounded: a plain >> floors, and */
    v2 = c2 + (int32_t)(((int64_t)V.rf_a2 * *ic1 + (int64_t)V.rf_a3 * v3 + 32768) >> 16);   /* the silence then latches a DC */
    *ic1 = clampi(2 * v1 - *ic1, -3000000, 3000000);   /* (+-4e6 would be a ROM-looking constant) */
    *ic2 = clampi(2 * v2 - c2, -3000000, 3000000);
    if (mode == 1u) return v2;
    if (mode == 2u) return v1;
    if (mode == 3u) return v0 - (int32_t)(((int64_t)V.rf_k * v1) >> 16) - v2;
    return v0 - (int32_t)(((int64_t)V.rf_k * v1) >> 16);
}
DSP int32_t rf_tick(int32_t x, int32_t env15)   /* 05 RES MOD FILTER */
{
    int32_t ain = absi(x) << 8, out;
    uint32_t old = V.rf_lfo;
    V.rfz = x ? 0u : V.rfz + 1u;
    V.rf_env += (int32_t)(((int64_t)(ain - V.rf_env) * (ain > V.rf_env ? RF_ATT_Q16 : RF_REL_Q16)) >> 16);
    V.rf_lfo += K.rf_lfo_inc;
    if (V.rf_lfo < old) V.rf_sh = (int32_t)(xrand(&rng_isr) >> 16) - 32768;
    if (--V.rf_cnt <= 0) {
        int32_t li, g, den;
        V.rf_cnt = 16;
        if (V.rfz >= 512u && absi(V.s1a) + absi(V.s1b) + absi(V.s2a) + absi(V.s2b) < 256)   /* silence in: let go of the */
            V.s1a = V.s1b = V.s2a = V.s2b = 0;  /* last few LSBs (the integrators' rounding holds them as a DC otherwise) */
        V.rf_mod = K.rfsrc == 0 ? clampi(((V.rf_env >> 8) * K.rf_envk) >> 8, 0, 32767)
                 : K.rfsrc == 1 ? isin(V.rf_lfo) : K.rfsrc == 2 ? V.rf_sh : env15;
        li = clampi(K.rf_li + ((K.rf_dep * V.rf_mod * LI_DEPTH_K) >> 20), LI_55, LI_MAX);
        tm_rf_li = (uint32_t)li;
        tm_mod = V.rf_mod;
        g = (int32_t)T_G[li];
        den = 65536 + (int32_t)(((int64_t)g * (g + K.rf_k)) >> 16);
        V.rf_a1 = (int32_t)(0xFFFFFFFFu / (uint32_t)den);
        V.rf_a2 = (int32_t)(((int64_t)g * V.rf_a1) >> 16);
        V.rf_a3 = (int32_t)(((int64_t)g * V.rf_a2) >> 16);
        V.rf_k = K.rf_k;
    }
    if (K.rf_drv1 == 256) {                     /* ANALOG 0: no saturation anywhere (4 tanh fewer a sample) */
        out = svf_stage(x, &V.s1a, &V.s1b, K.rfmode, 1);
        return K.rfpole ? svf_stage(out, &V.s2a, &V.s2b, K.rfmode, 1) : out;
    }
    out = svf_stage(tanh_q(x * K.rf_drv1 >> 8), &V.s1a, &V.s1b, K.rfmode, 0);
    if (K.rfpole) out = svf_stage(tanh_q(out * K.rf_drv2 >> 8), &V.s2a, &V.s2b, K.rfmode, 0);
    return out;
}

/* 02 RESONATOR: six two-pole resonators y = 2 r cos(w) y1 - r^2 y2 + g x (Q30 coefficients, Q25 states) */
DSP int32_t reso_tick(int32_t x)
{
    int32_t sum = 0, wet;
    uint32_t k;
    if (x) V.zq = 0;
    else if (++V.zq >= 64u) {                   /* silence in: below ~-70 dB a mode is let go (the rounding of a */
        uint32_t big = 0;                       /* two-pole loop can otherwise hum on in the last LSBs forever) */
        V.zq = 0;
        for (k = 0; k < K.zn; k++) big |= (uint32_t)(absi(V.zy1[k]) | absi(V.zy2[k]));
        if (big < (1u << 14)) { for (k = 0; k < 6u; k++) V.zy1[k] = V.zy2[k] = 0; return 0; }
    }
    for (k = 0; k < K.zn; k++) {
        int32_t y = (int32_t)((((int64_t)K.za1[k] * V.zy1[k]) >> 29) - (((int64_t)K.za2[k] * V.zy2[k]) >> 30)) + ((K.zg[k] * x) >> 5);
        y = clampi(y, -1000000000, 1000000000);
        V.zy2[k] = V.zy1[k]; V.zy1[k] = y;
        sum += y >> 10;                         /* Q25 -> Q15, the modes summed */
    }
    wet = tanh_q(sum);
    return x + (int32_t)(((int64_t)(wet - x) * K.zmix) >> 15);
}

/* 04 TRANSIENT: fast and slow followers; ATTACK scales the fast-over-slow-attack rise, SUSTAIN the slow-over-fast tail */
DSP int32_t trans_tick(int32_t x)
{
    int32_t a = absi(x) << 8;
    V.te_f += (int32_t)(((int64_t)(a - V.te_f) * (a > V.te_f ? K.t_fa : K.t_fr)) >> 16);
    V.te_s += (int32_t)(((int64_t)(a - V.te_s) * (a > V.te_s ? K.t_sa : K.t_fr)) >> 16);
    V.te_r += (int32_t)(((int64_t)(a - V.te_r) * (a > V.te_r ? K.t_fa : K.t_sr)) >> 16);
    if (--V.t_cnt <= 0) {                       /* the gain, every 4th sample */
        int32_t lf = ilog2_q8((uint32_t)V.te_f + 1u), ls = ilog2_q8((uint32_t)V.te_s + 1u), lr = ilog2_q8((uint32_t)V.te_r + 1u);
        int32_t at = lf - ls - 128, su = lr - lf - 32, db, gate;   /* (a 3 dB dead zone: the ripple of a steady sound) */
        V.t_cnt = 4;
        if (at < 0) at = 0;
        if (su < 0) su = 0;
        db = ((at * K.t_atk * 3 / 2 + su * K.t_sus) * 1541 / 100) >> 8;   /* log2 Q8 -> dB Q8 (x6.02), x amount (attack x1.5) */
        gate = clampi((lf - 10 * 256) / 4, 0, 256);   /* below ~-70 dB: no gain (the noise floor stays put) */
        db = clampi((db * gate >> 8), -30 * 256, 24 * 256);
        tm_tg = db;
        db = clampi(db + K.t_out, -72 * 256, 48 * 256);
        V.t_g += ((int32_t)T_DB2LIN[(db + 72 * 256) >> 6] - V.t_g) >> 1;
    }
    return (int32_t)(((int64_t)x * V.t_g) >> 12);
}

/* 06 DESTROY: drive > shape > bits > sample rate > ring > tone, mixed with the dry */
DSP int32_t destroy_tick(int32_t x)
{
    int32_t y = (x * K.x_drv) >> 8;
    switch (K.x_shp) {
    case 0: y = tanh_q(y); break;
    case 1: y = clampi(y, -30000, 30000); break;
    case 2: { uint32_t u = (uint32_t)(y + 32768) & 0x1FFFFu; y = u < 65536u ? (int32_t)u - 32768 : 98303 - (int32_t)u; break; }   /* fold */
    default: y = absi(tanh_q(y)) * 2; V.x_dc += (y - V.x_dc) >> 8; y -= V.x_dc; break;   /* rectify: up an octave */
    }
    if (K.x_bits < 16u) { uint32_t sh = 16u - K.x_bits; y = ((y + (1 << (sh - 1u))) >> sh) << sh; }
    if (K.x_srinc < 65535u) {
        V.x_acc += K.x_srinc;
        if (V.x_acc >= 65536u) { V.x_acc -= 65536u; V.x_hold = y; }
        y = V.x_hold;
    }
    if (K.x_rmix) { int32_t c = isin(V.x_rph += K.x_rinc); y += (int32_t)(((int64_t)((y * c >> 15) - y) * K.x_rmix) >> 15); }
    if (K.x_tc) { y = onepole(&V.x_lp1, y, K.x_tc); y = onepole(&V.x_lp2, y, K.x_tc); }
    return x + (int32_t)(((int64_t)(y - x) * K.x_mix) >> 15);
}

/* 08 OTT MULTIBAND: Linkwitz-Riley 24 dB/oct crossovers, RMS detection, upward and downward compression per band */
DSP void svf2(int32_t *st, const int32_t *c, int32_t x, int32_t *lp, int32_t *hp)   /* one Butterworth stage: LP and HP */
{
    int32_t v3 = x - st[1], v1, v2;
    v1 = (int32_t)(((int64_t)c[0] * st[0] + (int64_t)c[1] * v3) >> 16);
    v2 = st[1] + (int32_t)(((int64_t)c[1] * st[0] + (int64_t)c[2] * v3) >> 16);
    st[0] = 2 * v1 - st[0];
    st[1] = 2 * v2 - st[1];
    if (lp) *lp = v2;
    if (hp) *hp = x - (int32_t)(((int64_t)SQRT2_Q16 * v1) >> 16) - v2;
}
DSP void lr4(int32_t (*st)[2], const int32_t *c, int32_t x, int32_t *lo, int32_t *hi)
{                                               /* LR4: LP = Butterworth LP twice; and since LP^2 + HP^2 is the Butterworth
                                                   allpass (x - 2k BP), HP = allpass - LP: two stages, not three */
    int32_t v3 = x - st[0][1], v1, l1;
    v1 = (int32_t)(((int64_t)c[0] * st[0][0] + (int64_t)c[1] * v3) >> 16);
    l1 = st[0][1] + (int32_t)(((int64_t)c[1] * st[0][0] + (int64_t)c[2] * v3) >> 16);
    st[0][0] = 2 * v1 - st[0][0];
    st[0][1] = 2 * l1 - st[0][1];
    svf2(st[1], c, l1, lo, 0);
    *hi = x - (int32_t)(((int64_t)(2 * SQRT2_Q16) * v1) >> 16) - *lo;
}
DSP void ott_gains(void)                     /* every 16 samples: the gain computer, per band */
{
    uint32_t b;
    for (b = 0; b < 3u; b++) {
        int32_t db = ((ilog2_q8(V.oms[b] + 1u) - 26 * 256) * 771) >> 8;   /* RMS, dB Q8 (0 dB: full-scale square) */
        int32_t dbi = db + K.o_inG + K.o_in, t = 0, tot;
        if (dbi > K.o_dnT[b]) t = -((((dbi - K.o_dnT[b]) * K.o_dnK[b]) >> 8) * K.o_down >> 15);
        else if (dbi < K.o_upT[b]) {
            int32_t up = ((K.o_upT[b] - dbi) * K.o_upK[b]) >> 8, gate = clampi((dbi + 78 * 256) / 12, 0, 256);
            if (up > K.o_maxup) up = K.o_maxup;
            t = ((up * gate) >> 8) * K.o_up >> 15; /* (the gate: digital silence stays silent) */
        }
        V.ogdb[b] += (int32_t)(((int64_t)(t - V.ogdb[b]) * (t < V.ogdb[b] ? K.o_att[b] : K.o_rel[b])) >> 16);
        tm_gd[b] = V.ogdb[b];
        tm_benv[b] = db;
        tot = clampi(V.ogdb[b] + K.o_inG + K.o_in + K.o_outG[b] + K.o_band[b], -72 * 256, 42 * 256);
        V.og[b] = (K.osolo && K.osolo != b + 1u) ? 0 : (int32_t)T_DB2LIN[(tot + 72 * 256) >> 6];
    }
}
DSP int32_t ott_tick(int32_t x)              /* split, detect, apply, mix (mono) */
{
    int32_t bd[3], rest, wet, dry;
    uint32_t b, q, j;
    if (x == 0) {                               /* silence in: after ~6 ms let go of the crossovers' last LSBs */
        if (++V.ozero == 256u) {                /* (their rounding holds them as a DC, and the upward gain lifts it) */
            uint32_t sum = 0;
            for (q = 0; q < 2u; q++) for (j = 0; j < 2u; j++) sum += (uint32_t)absi(V.ox[q][j][0]) + (uint32_t)absi(V.ox[q][j][1]);
            if (sum < 65536u) for (q = 0; q < 2u; q++) for (j = 0; j < 2u; j++) V.ox[q][j][0] = V.ox[q][j][1] = 0;
            else V.ozero = 0;
        }
    } else V.ozero = 0;
    lr4(V.ox[0], K.ox[0], x << 6, &bd[0], &rest);   /* << 6: room for the 88 Hz filters' small steps */
    lr4(V.ox[1], K.ox[1], rest, &bd[1], &bd[2]);
    if (!(++V.odet & 3u))                        /* the level: every 4th sample is plenty for a 5 ms RMS */
        for (b = 0; b < 3u; b++) {
            int32_t lv = bd[b] >> 8;            /* Q15 / 4 */
            uint32_t al = (uint32_t)(lv < 0 ? -lv : lv), sq;
            if (al > 65535u) al = 65535u;      /* (a band driven far past full scale: the square stays in 32 bits) */
            sq = al * al;
            V.oms[b] += (uint32_t)(int32_t)(((int64_t)((int64_t)sq - V.oms[b]) * K.o_rms) >> 16);
        }
    if (--V.ocnt <= 0) { V.ocnt = 16; ott_gains(); }
    dry = K.osolo ? bd[K.osolo - 1u] : bd[0] + bd[1] + bd[2];   /* (a soloed band: the only one, dry too) */
    wet = (int32_t)(((int64_t)bd[0] * V.og[0] + (int64_t)bd[1] * V.og[1] + (int64_t)bd[2] * V.og[2]) >> 12);
    wet = dry + (int32_t)(((int64_t)(wet - dry) * K.o_dep) >> 15);   /* DEPTH: dry/wet, the dry phase-aligned */
    return (int32_t)(((int64_t)wet * K.o_outlin) >> 18);           /* OUT, and back from << 6 */
}

/* 09 DELAY + FLANGER */
DSP int32_t dly_read(void)
{
    uint32_t d = V.dcur >> 8, fr = V.dcur & 255u, a = V.dw + DLY_N - d - 1u, b;
    if (a >= DLY_N) a -= DLY_N;
    b = a == 0u ? DLY_N - 1u : a - 1u;
    return dly_buf[a] + (((dly_buf[b] - dly_buf[a]) * (int32_t)fr) >> 8);
}
DSP void dly_write(int32_t v) { dly_buf[V.dw] = sat16(v); if (++V.dw >= DLY_N) V.dw = 0; }
DSP int32_t flg_tap(uint32_t dq8)
{
    uint32_t a = (V.fw - (dq8 >> 8) - 1u) & (FLG_N - 1u), b = (a - 1u) & (FLG_N - 1u);
    return flg_buf[a] + (((flg_buf[b] - flg_buf[a]) * (int32_t)(dq8 & 255u)) >> 8);
}
DSP int32_t flanger(int32_t x)                /* the delayed (comb) signal */
{
    int32_t y;
    if (!K.fmix) { flg_buf[V.fw] = sat16(x); V.fw = (V.fw + 1u) & (FLG_N - 1u); return x; }   /* off: keep the line fed */
    V.fph += K.f_inc;
    if (!(++V.fcnt & 7u)) {                     /* the sweep, every 8 samples (it moves at most 10 Hz) */
        V.fdl = (22u << 8) + (((uint32_t)(isin(V.fph) + 32768) >> 1) * K.f_sw >> 15);
        tm_fd = (int32_t)V.fdl;
    }
    y = flg_tap(V.fdl);
    flg_buf[V.fw] = sat16(x + (int32_t)(((int64_t)y * K.fregen) >> 15));
    V.fw = (V.fw + 1u) & (FLG_N - 1u);
    return y;
}
DSP int32_t fmixf(int32_t in, int32_t y) { return in + (int32_t)(((int64_t)(((in + y) >> 1) - in) * K.fmix) >> 15); }   /* dry -> (in + comb) / 2 */
DSP int32_t dfb(int32_t v)                  /* the delay's feedback: damped, saturated, no DC */
{
    V.dlp += (v - V.dlp) >> 2;
    V.ddc += (V.dlp - V.ddc + 512) >> 10;
    return (int32_t)(((int64_t)tanh_q(V.dlp - V.ddc) * K.dfb) >> 15);
}
DSP int32_t dlyflg(int32_t x)                   /* (one flanger, its input chosen by the route: inlined once) */
{
    int32_t d, fin, f;
    V.dcur += (uint32_t)(((int32_t)K.d_tq8 - (int32_t)V.dcur) >> 12);   /* time glides like tape */
    if (!K.dmix) { dly_write(x); return fmixf(x, flanger(x)); }   /* no delay heard: its line fed with the dry */
    d = dly_read();
    fin = K.route == 2u ? x + (int32_t)(((int64_t)d * K.dmix) >> 15) : K.route == 3u ? d : x;
    f = fmixf(fin, flanger(fin));
    switch (K.route) {
    case 0: dly_write(x + dfb(d)); return f + (int32_t)(((int64_t)d * K.dmix) >> 15);   /* PARALLEL */
    case 1: dly_write(f + dfb(d)); return f + (int32_t)(((int64_t)d * K.dmix) >> 15);   /* FLG > DLY */
    case 2: dly_write(x + dfb(d)); return f;                                            /* DLY > FLG */
    default: dly_write(x + dfb(f)); return x + (int32_t)(((int64_t)f * K.dmix) >> 15);  /* FLG IN FDBK: every repeat */
    }                                                                                   /* through the flanger again */
}

/* 10 MULTIBAND REVERB: at half rate (22.05 kHz: a tail needs no more, and it halves the cost), power-of-two rings */
DSP int32_t allpass(int16_t *buf, uint32_t mask, uint32_t len, uint32_t *w, int32_t x)
{
    int32_t d = buf[(*w - len) & mask], v = x + (d * 20480 >> 15), y = d - (v * 20480 >> 15);
    buf[*w & mask] = sat16(v);
    (*w)++;
    return y;
}
DSP int32_t reverb_step(int32_t in)          /* one half-rate step of the FDN; out: the four lines summed */
{
    int32_t p, d, o[4], h[4], i;
    rv_pre[V.pw & (PRE_N - 1u)] = sat16(in);
    p = rv_pre[(V.pw - K.rv_pre) & (PRE_N - 1u)];
    V.pw++;
    d = allpass(rv_ap2, 255u, 191u, &V.aw2, allpass(rv_ap1, 127u, 73u, &V.aw1, p)) >> 1;
    if (!(V.rw & 7u)) {                         /* two lines wander +-6 samples (0.6, 0.8 Hz): no metallic ringing */
        V.rm1 += 121700u * 8u; V.rm2 += 167300u * 8u;   /* (every 8th step: it moves that slowly) */
        V.rof[0] = 1536u + (uint32_t)((isin(V.rm1) * 1535) >> 15);
        V.rof[1] = 1536u + (uint32_t)((isin(V.rm2) * 1535) >> 15);
    }
    for (i = 0; i < 4; i++) {
        if (i == 0 || i == 2) {
            uint32_t off = V.rof[i >> 1], pos = V.rw - K.rv_len[i] - (off >> 8);
            int32_t a = rv_line[i][pos & (RV_N - 1u)], b = rv_line[i][(pos - 1u) & (RV_N - 1u)];
            o[i] = a + (((b - a) * (int32_t)(off & 255u)) >> 8);
        } else o[i] = rv_line[i][(V.rw - K.rv_len[i]) & (RV_N - 1u)];
    }
    h[0] = (o[0] + o[1] + o[2] + o[3] + 1) >> 1;   /* Hadamard / 2 (rounded: see the DC trap) */
    h[1] = (o[0] - o[1] + o[2] - o[3] + 1) >> 1;
    h[2] = (o[0] + o[1] - o[2] - o[3] + 1) >> 1;
    h[3] = (o[0] - o[1] - o[2] + o[3] + 1) >> 1;
    for (i = 0; i < 4; i++) {                    /* each line: LOW / MID / HIGH decay on their own */
        int32_t y = h[i], lo, hi, fb;
        V.rdc[i] += (y - V.rdc[i] + 256) >> 9;  /* a ~7 Hz DC trap: the loop gain is near 1, integer bias would build up */
        y -= V.rdc[i];
        lo = onepole(&V.rlo[i], y, K.rv_cl);
        hi = onepole(&V.rhi[i], y, K.rv_ch);
        fb = (y * K.rv_g[i][0] + lo * K.rv_g[i][1] + hi * K.rv_g[i][2] + 4096) >> 13;   /* 32-bit (no overflow: 3 x 2^16 x 2^13) */
        rv_line[i][V.rw & (RV_N - 1u)] = sat16(fb + ((i & 1) ? -d : d));
    }
    V.rw++;
    return (o[0] + o[1] + o[2] + o[3]) >> 2;
}
DSP int32_t reverb(int32_t x)
{
    int32_t w;
    if (V.rv_off) {                             /* back on: no frozen tail from before */
        uint32_t i, j;
        for (j = 0; j < 4u; j++) for (i = 0; i < RV_N; i++) rv_line[j][i] = 0;
        for (i = 0; i < PRE_N; i++) rv_pre[i] = 0;
        V.rcl = V.rpl = 0;
        V.rv_off = 0;
    }
    if (!V.rodd) { V.racc = x; V.rodd = 1; w = V.rcl; }
    else {
        V.rpl = V.rcl;
        V.rcl = reverb_step((V.racc + x) >> 1);
        V.rodd = 0;
        w = (V.rpl + V.rcl) >> 1;               /* back to 44.1 kHz: halfway */
    }
    tm_rv = (tm_rv * 255u + (uint32_t)absi(w)) >> 8;
    return (int32_t)(((int64_t)x * K.rv_dry + (int64_t)w * K.rv_wet) >> 15);
}

static void eng_note(uint32_t start);
static void voice_events(uint32_t chg)          /* note-ons, glides and gate from the main loop */
{
    if (V.seq != v_seq) {
        int legato = V.stage <= ST_D && v_gate && K.glide_a && V.seq != 0u;
        uint32_t k, start = 0;
        V.seq = v_seq;
        V.pseq = v_pseq;
        rnd_q16 = P[P_RNDP] ? 55050u + xrand(&rng_isr) % 20972u : ONE16;
        if (!legato) {                          /* VARY: this note's nudges, and up to 1 % into the sample */
            uint32_t vs = v_var ? var_hash((uint32_t)P[P_VSEED], v_var) : 0u, *rs = v_var ? &vs : &rng_isr;
            if (v_var) {                        /* a variation: all of this note's chance from the seed, the LFOs from 0 */
                rng_isr = vs ^ 0x5BD1E995u; if (!rng_isr) rng_isr = 1u;
                l_ph[0] = l_ph[1] = 0u; l_sh[0] = l_sh[1] = l_dr[0] = l_dr[1] = 0;
            }
            if (P[P_VARY] && !vary_mute) {
                for (k = 0; k < 8u; k++) vr[k] = ((int32_t)(xrand(rs) >> 17) - 16384) * 2;
                start = (xrand(rs) >> 16) * (smp_len * (uint32_t)P[P_VARY] / 10000u) >> 16;
            } else for (k = 0; k < 8u; k++) vr[k] = 0;
            rs = v_var ? &vs : &rng_hit;        /* (its own stream: the other random draws stay as they were) */
            hit_rnd[0] = (int32_t)(xrand(rs) >> 16) - 32768; hit_rnd[1] = (int32_t)(xrand(rs) >> 16) - 32768;
        }
        k_update(chg | KG_NOTE);
        if (!legato) {
            V.stage = ST_A;
            V.lon[0] = V.lon[1] = 1; V.lsp[0] = V.lsp[1] = start << 12;
            V.sp_on = 1; V.spos = start << 12; V.cpos = start << 12; V.tg[0] = 1023; V.tg[1] = 511; V.tb[0] = V.tb[1] = V.cpos;
            V.g_phase = 0xFFFFFFFFu;
            if (!K.glide_a || V.ratio == 0u) V.ratio = K.tr_ratio;
            V.c_fr = 0; V.c_sw = -K.c_sw; V.c_n = 0; V.c_fn = 0; V.c_ai = 0; V.c_vq = 0; V.c_vm = 15; V.c_tim = 0; V.c_mul = 65536u;   /* 14: the first frame */
            V.c_lfsr = 1u;                                                                    /* now, from the note */
            if (K.eng) eng_note(start);
        }
        V.quiet = 0; V.pquiet = 0;
        if (rec_state == REC_ARMED) { rec_state = REC_ON; rec_n = 0; rec_quiet = 0; rec_odd = 0; }
    } else {
        k_update(chg);
        if (V.pseq != v_pseq) V.pseq = v_pseq;
    }
    if (!v_gate && V.stage <= ST_D) V.stage = ST_R;
}

#define BLK 64u                                 /* a block: the control rate (LFOs, coefficients, note events) */
/* The chain runs over one block at a time, module by module: each loop keeps its state in registers and tests its
 * switches once per block, not once per sample. The stages marked DSP_RAM run from RAM (no fetches through the XIP
 * flash cache) and call nothing (tools/build.py checks it): every DSP helper above is inlined into them. */
static int32_t blk_b[BLK], blk_e[BLK];          /* the block's signal, the amp envelope (05's AMP ENV source) */
/* 14 CHIP: the console's 60 Hz frame. Each frame the SWEEP moves the pitch, the ARP steps, and (STEPS) the volume takes
 * its new 4-bit level: on a NES the music driver did all of it once a frame, which is half of the 8-bit sound. */
static const uint16_t CHIP_FR[] = {           /* the driver's frame, samples: the machine's own vertical blank */
    735,                                        /* ND07: 60 Hz */
    882,                                        /* YM2149: the Atari ST's 50 Hz (PAL: its music ran on the VBL) */
    735, 735, 735,                              /* YM2612 (NTSC 59.92), SPC700, SCSP: 60 */
    738,                                        /* DMG: 59.73 Hz */
    734};                                       /* 2A03: 60.10 Hz (NTSC) */
_Static_assert(sizeof(CHIP_FR) / sizeof(CHIP_FR[0]) == NENG, "a frame a engine");
static const int8_t ARP_T[NARP][3] = {{0}, {0, 12}, {0, 7}, {0, 5}, {0, 4, 7}, {0, 3, 7}, {0, 1}, {0, -12}, {0, 5}, {0, 7}, {0, 12}};
static const uint8_t ARP_N[NARP] = {1, 2, 2, 2, 3, 3, 2, 2, 2, 2, 2};
static uint32_t arp_next(uint32_t arp, uint32_t i)   /* the next step (the UP ones stay on their last) */
{
    return arp >= 8u ? (i + 1u < ARP_N[arp] ? i + 1u : i) : (i + 1u) % ARP_N[arp];
}
static uint32_t mstep(uint32_t m)               /* the step macro m is on this frame (looped, or held on its last) */
{
    uint32_t l = K.m_len[m], f = V.c_fn;
    return l > 16u ? f % (l - 16u) : f < l ? f : l - 1u;
}
static void chip_frame(void)                    /* a frame: the SWEEP moves, each macro takes its step */
{
    int32_t off;
    V.c_sw = clampi(V.c_sw + K.c_sw, -5 * 4096, 4 * 4096);   /* (5 octaves down, 4 up: then it holds) */
    off = (V.c_sw >> 4) + (K.m_len[1] ? P[P_MP0 + mstep(1)] * 256 / 12 : 0);
    V.c_mul = off ? exp2_q16(off) : 65536u;
    V.c_vm = K.m_len[0] ? P[P_MV0 + mstep(0)] : 15;
    V.c_tim = K.m_len[2] ? P[P_MT0 + mstep(2)] : 0;
    V.c_fn++;
}
static void drv_macros(volatile int16_t *q)    /* ARP and STEPS (a session before v1.9.3, an asset that still names them)
                                                   as the macros: the ARP's notes, each ARP SPD frames, in PITCH; STEPS
                                                   as a one-step VOL (16 levels, held a frame) */
{
    uint32_t a = (uint32_t)q[P_CARP], n, sp, j, t;
    if (a && a < NARP) {
        n = ARP_N[a]; sp = (uint32_t)clampi(q[P_CARPS], 1, 12);
        if (n * sp > 16u) sp = 16u / n;
        t = n * sp;
        for (j = 0; j < 16u; j++) q[P_MP0 + j] = (int16_t)(j < t ? ARP_T[a][j / sp] : 0);
        q[P_MLP] = (int16_t)(a >= 8u ? t : 16u + t);   /* (the UP ones once, held on their last) */
    }
    if (q[P_CSTEP]) { q[P_MV0] = 15; q[P_MLV] = 1; }
    q[P_CARP] = 0; q[P_CSTEP] = 0;
}
/* 03 LAYERS: the same source again, L PITCH away (and DETUNE), and a detuned double; each with its own oscillator
 * phases and its own place in the sample (one shot or the loop: no crossfade, no stretch, no grains) */
static int32_t __attribute__((noinline)) osc_layer(uint32_t k, uint32_t inc)
{
    uint32_t sv[5], j, nph = V.c_nph, lf = V.c_lfsr;
    int32_t o;
    for (j = 0; j < 5u; j++) { sv[j] = V.oph[j]; V.oph[j] = V.lph[k][j]; }
    V.c_nph = V.l_nph[k]; V.c_lfsr = V.l_lfsr[k] ? V.l_lfsr[k] : 1u;
    o = K.wave == W_SHEP ? 0 : osc_tick(inc);   /* (SHEPARD is a chord already) */
    for (j = 0; j < 5u; j++) { V.lph[k][j] = V.oph[j]; V.oph[j] = sv[j]; }
    V.l_nph[k] = V.c_nph; V.l_lfsr[k] = V.c_lfsr; V.c_nph = nph; V.c_lfsr = lf;
    return o;
}
static int32_t __attribute__((noinline)) smp_layer(uint32_t k, uint32_t step)
{
    const int16_t *b = smp_ptr;
    int32_t len = (int32_t)smp_len, i, s;
    if (!V.lon[k] || smp_busy || len < 256) return 0;
    i = (int32_t)(V.lsp[k] >> 12);
    if (i >= len - 4) { V.lon[k] = 0; return 0; }
    s = herm16(b, i, V.lsp[k] & 4095u, len);
    V.lsp[k] += step;
    if (K.sloop && (K.sloop == 1u || V.stage != ST_R) && i < lp_e) {
        if ((int32_t)(V.lsp[k] >> 12) >= lp_e) V.lsp[k] -= (uint32_t)(lp_e - lp_s) << 12;
    } else if (i > len - 260) s = s * (len - 4 - i) >> 8;
    return s;
}
