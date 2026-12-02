/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the DSP helpers, the sample bank, the coefficients (k_update, from E).
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== DSP helpers */
DSP int32_t isin(uint32_t ph)
{
    uint32_t i = ph >> 22, fr = (ph >> 6) & 0xFFFFu;
    int32_t a = T_SIN[i], b = T_SIN[i + 1u];
    return a + (((b - a) * (int32_t)fr) >> 16);
}
DSP int32_t tab_odd(const uint16_t *t, int32_t x, uint32_t shift)
{
    uint32_t ax = (uint32_t)absi(x), i = ax >> shift, fr;
    int32_t y;
    if (i >= 1024u) y = t[1024];
    else { fr = ax & ((1u << shift) - 1u); y = t[i] + (int32_t)((((int32_t)t[i + 1u] - (int32_t)t[i]) * (int32_t)fr) >> shift); }
    return x < 0 ? -y : y;
}
DSP int32_t tanh_q(int32_t x) { return tab_odd(T_TANH, x, 7); }
DSP int32_t softk_q(int32_t x) { return tab_odd(T_SOFTK, x, 7); }
DSP int32_t herm16(const int16_t *b, int32_t i1, uint32_t fr, int32_t len)   /* 4-point Hermite, frac Q12 */
{
    int32_t i0, i2, i3, y0, y1, y2, y3, c1, c2, c3, f = (int32_t)fr;
    if (i1 < 0) i1 = 0;
    if (i1 > len - 1) i1 = len - 1;         /* (first: a read past the end, as a loop wraps, stays in the sample) */
    i0 = i1 > 0 ? i1 - 1 : 0; i2 = i1 + 1 < len ? i1 + 1 : len - 1; i3 = i1 + 2 < len ? i1 + 2 : len - 1;
    y0 = b[i0]; y1 = b[i1]; y2 = b[i2]; y3 = b[i3];
    c1 = (y2 - y0) >> 1;
    c2 = y0 - ((5 * y1) >> 1) + 2 * y2 - (y3 >> 1);
    c3 = ((y3 - y0) >> 1) + ((3 * (y1 - y2)) >> 1);
    return ((((((c3 * f) >> 12) + c2) * f >> 12) + c1) * f >> 12) + y1;
}
DSP int32_t ilog2_q8(uint32_t v)              /* log2, Q8 (a binary search: no loop of 31) */
{
    int32_t n = 0;
    uint32_t m, x = v;
    if (!v) return 0;
    if (x >> 16) { x >>= 16; n += 16; }
    if (x >> 8) { x >>= 8; n += 8; }
    if (x >> 4) { x >>= 4; n += 4; }
    if (x >> 2) { x >>= 2; n += 2; }
    if (x >> 1) n += 1;
    m = n >= 8 ? (v >> (n - 8)) & 255u : (v << (8 - n)) & 255u;
    return n * 256 + T_LOG2F[m];
}
static uint32_t isqrt32(uint32_t v)             /* floor(sqrt v), bit by bit */
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return r;
}
static int32_t sin_q30(uint32_t ph)             /* sin, Q30, for 0 <= ph < 2^31; small angles exact (the resonator's lows) */
{
    if (ph < 0x08000000u) {                     /* < pi/16: x - x^3/6 */
        int32_t x = (int32_t)(((uint64_t)ph * 1686629713u) >> 30), x3 = (int32_t)(((int64_t)(((int64_t)x * x) >> 30) * x) >> 30);
        return x - x3 / 6;
    }
    return isin(ph) << 15;
}
DSP int32_t onepole(int32_t *st, int32_t x, uint32_t c16) { *st += (int32_t)(((int64_t)c16 * (x - *st)) >> 16); return *st; }
DSP int32_t dcblock(int32_t x, int32_t *x1, int32_t *y8)   /* 18 Hz high-pass, its state in Q8 and rounded: a plain
                                                                 >> floors, and the state then sticks at a negative value */
{
    int32_t y = ((x - *x1) << 8) + (int32_t)(((int64_t)*y8 * DC_C_Q15) >> 15);
    *x1 = x;
    *y8 = y;
    return (y + 128) >> 8;
}
static uint32_t alpha_ms_x10(uint32_t t)        /* t in 0.1 ms -> one-pole alpha Q16 */
{
    int32_t i;
    if (t < 5u) t = 5u;
    i = ((ilog2_q8(t) - ilog2_q8(5u)) * 16) >> 8;
    return T_ALPHA[clampi(i, 0, 255)];
}
DSP uint8_t ulaw_enc(int32_t v)
{
    uint32_t sign = v < 0 ? 0x80u : 0u, u, ex = 7u, mask = 0x4000u;
    u = (uint32_t)(v < 0 ? -v : v);
    if (u > 32635u) u = 32635u;
    u += 0x84u;
    while (ex > 0u && !(u & mask)) { ex--; mask >>= 1; }
    return (uint8_t)~(sign | ex << 4 | ((u >> (ex + 3u)) & 15u));
}

/* ======================================================================== the sample bank */
typedef struct { uint8_t user, dirty; uint16_t len; } slotinfo_t;
static slotinfo_t SL[8];
static const int16_t *volatile smp_ptr = smp16;
static volatile uint32_t smp_len = 256u;
static volatile uint8_t smp_busy;
static uint8_t smp_view[228];                   /* the active sample as peak columns */
static int32_t cur_slot = -1;

static void smp_overview(void)
{
    uint32_t col, i, len = smp_len;
    for (col = 0; col < 228u; col++) {
        uint32_t a = col * len / 228u, b = (col + 1u) * len / 228u, pk = 0;
        for (i = a; i < b; i++) { uint32_t v = (uint32_t)absi(smp_ptr[i]); if (v > pk) pk = v; }
        smp_view[col] = (uint8_t)(pk >> 8);
    }
}
static void say(const char *s);
static void fmt_num(char *s, int32_t v, int sign);
static int rec_state_busy(void);
static void slot_flush(int32_t i)               /* a recording into its flash slot, as mu-law (the sound pauses ~0.4 s) */
{
    uint32_t k;
    if (i < 0 || !SL[i].dirty || rec_state_busy()) return;
    for (k = 0; k < SL[i].len; k++) rec.d[k] = ulaw_enc(smp16[k]);
    rec.len = SL[i].len;
    say(slot_save((uint32_t)i, &rec, sizeof rec) ? "SAMPLE SAVE FAILED" : "SAMPLE SAVED TO FLASH");
    SL[i].dirty = 0;
}
static void fsmp_unpack(uint32_t i)            /* factory sound i into smp16, exactly as it was made (tools/gen_samples.py:
                                                   per 128 samples a predictor and a Rice code of what it misses) */
{
    const uint8_t *d = FSMP[i];
    uint32_t n = FSMP_LEN[i], pos = 0, j = 0;
    int32_t a = 0, b = 0;
#define FS_BIT() ((uint32_t)(d[pos >> 3] >> (7u - (pos & 7u))) & 1u)
    while (j < n) {
        uint32_t order = 0, k = 0, m, c;
        for (c = 0; c < 2u; c++, pos++) order = order << 1 | FS_BIT();
        for (c = 0; c < 5u; c++, pos++) k = k << 1 | FS_BIT();
        for (m = n - j < 128u ? n - j : 128u; m; m--) {
            uint32_t q = 0, u = 0, nb;
            int32_t e, x;
            while (q < 24u && FS_BIT()) { q++; pos++; }
            if (q < 24u) pos++;                 /* (the 0 that ends the count) */
            nb = q < 24u ? k : 18u;
            for (c = 0; c < nb; c++, pos++) u = u << 1 | FS_BIT();
            if (q < 24u) u |= q << k;
            e = (int32_t)(u >> 1) ^ -(int32_t)(u & 1u);
            x = (order == 0u ? 0 : order == 1u ? a : 2 * a - b) + e;
            b = a; a = x;
            smp16[j++] = (int16_t)x;
        }
    }
#undef FS_BIT
}
static void slot_select(int32_t i)
{
    uint32_t k;
    slot_flush(cur_slot);
    smp_busy = 1;
    if (SL[i].user && !rec_state_busy() && slot_load((uint32_t)i, &rec, sizeof rec) == 0 && rec.len >= 256u && rec.len <= SMP_MAX) {
        for (k = 0; k < rec.len; k++) smp16[k] = T_ULAW[rec.d[k]];
        smp_ptr = smp16; smp_len = rec.len; SL[i].len = (uint16_t)rec.len;
    } else {
        if (!rec_state_busy()) SL[i].user = 0;
        fsmp_unpack((uint32_t)i);
        smp_ptr = smp16; smp_len = FSMP_LEN[i];
    }
    smp_busy = 0;
    cur_slot = i;
    smp_overview();
}

/* ======================================================================== coefficients (k_update, from E) */
static struct {
    uint8_t mode, wave, sloop, unity, gmode, gfrz, rfmode, rfpole, rfsrc, mbcrv, route;
    uint8_t c_on, m_len[3], c_short, c_nsh;  /* 14 CHIP: the frame clock runs; ARP; frames a step; frames a volume step */
    uint8_t ly_n;                               /* 03 LAYERS: how many more voices; their pitches (Q16), level, the sum's trim */
    uint32_t ly_mul[2];
    int32_t ly_g, ly_norm;
    int32_t sh_inc;                             /* 01 SHEPARD: the glide, octaves (Q24) a sample */
    uint8_t sp_on;                              /* 12 SPACE: at work (lfo_block sets sp_g, sp_a, pass_mul each block) */
    int32_t sp_g, sp_a;                         /* its gain and low-pass coefficient, Q15 */
    uint32_t pass_mul;                          /* the PASS-BY Doppler, a pitch factor (Q16) */
    int32_t c_sw;                               /* SWEEP: 1/4096 octave a frame */
    uint32_t c_pw;                              /* the pulse's duty */
    int32_t wo, ws, color;                      /* blend weights, COLOR Q15 */
    uint32_t tr_ratio, glide_a, sc_step;
    int32_t a_inc, sus23, velg;
    uint32_t d_a, r_a;
    uint32_t g_len, dens_q16, gspray, grev, gpos;
    int32_t rf_li, rf_k, rf_dep, rf_drv1, rf_drv2, rf_envk;
    uint32_t rf_lfo_inc;
    uint8_t ott, opost, osolo;
    int32_t ox[2][3];                           /* the two crossovers: a1 a2 a3 (Butterworth, LR4 by two in a row) */
    int32_t o_dep, o_up, o_down, o_in, o_thr, o_band[3], o_outlin, o_dnT[3], o_upT[3], o_dnK[3], o_upK[3], o_inG, o_outG[3], o_maxup;
    uint32_t o_att[3], o_rel[3], o_rms;
    uint32_t d_tq8, f_inc, f_sw;
    int32_t dfb, dmix, fregen, fmix;
    uint32_t rv_len[4], rv_pre, rv_cl, rv_ch;
    int32_t rv_g[4][3], rv_wet, rv_dry, gain;
    uint8_t zn, t_on, x_on, x_shp, x_bits;   /* 02 resonator: active modes; 04, 06 on; 06 shape, bits */
    int32_t za1[6], za2[6], zg[6], zmix;         /* 02: r cos w, r^2 (Q30), input gain (Q15) */
    uint32_t z_ratio;                           /* (the pitch the modes were tuned for) */
    int32_t t_atk, t_sus, t_out;                /* 04 */
    uint32_t t_fa, t_fr, t_sa, t_sr;
    int32_t x_drv, x_rmix, x_mix;               /* 06 */
    uint32_t x_srinc, x_rinc, x_tc;
    uint8_t eq_on, eq_b;                        /* 09 EQ: at work; its bands at work (bits: LOW MID HIGH) */
    int32_t eq_a1[3], eq_a2[3], eq_a3[3];       /* each band's SVF: a1 (Q16), a2 a3 (Q30) */
    int32_t eq_m[3][3], eq_out, eq_li[3];       /* its mix of in, band, low (Q16); OUT (Q12); where (for the screen) */
    uint8_t em, em_n, em_bits;                  /* PRINT: which chip (0 off); YM2149 levels; bits */
    uint32_t em_inc;                            /* its sample clock (a phase step a sample) */
    int32_t em_lv[32], em_sh, em_mix, em_lp;   /* YM2149's log DAC; BRR's extra shift / DMG's
                                                   volume shift; mix; the console's low-pass after it (Q15) */
    uint8_t eng, n_p2, n_tri, n_nz, n_dec, n_fc, d_p2, d_wave, d_wsh, d_short, y_np, y_mix, y_env, y_nch, o_alg, o_fb, o_ssg, o_dr, s_brr, s_fir, sc_fms, sc_dsp;   /* 01 ENGINE */
    int32_t d_vol, d_nvol, d_edir, y_sid, y_digi, y_g, o_tl, o_ctl, s_pm, s_ev, s_fb, sc_fmd, sc_pl, sc_al;
    uint32_t n_pw, n_p2mul, d_pw, d_eper, d_zper, d_p2mul;
    int32_t n_sw;
    uint32_t y_einc, y_bmul, y_mul[3], o_mul[4], o_sinc, o_dtv, o_linc, s_d, s_rinv, s_ed, sc_linc, sc_fmr, sc_dinc;
    int32_t o_pmc;                              /* (the YM2612's LFO: its step, Q32; PM: 1/8 of its depth a step, Q16) */
    uint8_t o_ams;                              /* (and AM: 0 off, else the shift of its 0 .. 126) */
} K;
static volatile int32_t v_note = 60, v_gate, v_vel = 25800;
static volatile uint32_t v_seq, v_pseq;
static volatile uint32_t rnd_q16 = ONE16, bend_q16 = ONE16;
static const uint16_t RV_BASE[4] = {797, 1039, 1343, 1709};   /* half-rate samples */

static int32_t rv_gain(uint32_t len, uint32_t t60ms)   /* the per-pass gain of a line for a T60: 2^(-3 log2(10) len / (fs T60)) */
{
    uint32_t x = 40820u * len / (t60ms * 441u / 10u + 1u), n = x >> 12, g;
    if (n >= 15u) return 0;
    g = (0x80000000u / T_EXP2[(x & 4095u) >> 4]) >> n;
    return (int32_t)(g > 32440u ? 32440u : g);
}
static uint32_t exp2_q16(int32_t e)             /* 2^(e / 256), Q16 */
{
    int32_t n = e >> 8;
    uint32_t r = T_EXP2[e & 255];
    return n >= 0 ? r << (n > 14 ? 14 : n) : r >> (-n > 31 ? 31 : -n);
}
static uint32_t db_lin(int32_t q)               /* 10^(q / 80): a gain in quarter dB, Q12 (-72 .. +48 dB) */
{
    return T_DB2LIN[clampi(288 + q, 0, 480)];
}
static uint32_t emu_rate(int32_t chip, int32_t v8)   /* PRINT: RATE (Q8 %) as the chip's sample clock, Hz, on a log scale
                                                   over what its games used */
{
    static const uint16_t LO[7] = {0, 4000, 4000, 8000, 11025, 2048, 4181}, HI[7] = {0, 22050, 26000, 32000, 44100, 16384, 33144};
    int32_t c = clampi(chip, 1, 6), oct = ilog2_q8(HI[c]) - ilog2_q8(LO[c]);
    return (uint32_t)(((uint64_t)LO[c] * exp2_q16(v8 / 100 * oct / 256)) >> 16);
}
static int32_t ei(uint32_t p) { return S8[p] >> 8; }   /* the parameter, whole */
static int32_t e8(uint32_t p) { return S8[p]; }        /* the parameter, Q8 */
static int32_t tab8(const uint16_t *t, uint32_t p)    /* a table at a fractional index (the parameter, 0..hi) */
{
    int32_t v = S8[p] < 0 ? 0 : S8[p], i = v >> 8, f = v & 255;
    if (i >= PD[p].hi) return t[PD[p].hi];
    return t[i] + ((((int32_t)t[i + 1] - (int32_t)t[i]) * f) >> 8);
}
static void bw_coef(int32_t *c, uint32_t li)   /* a Butterworth (k = sqrt 2) ZDF SVF at a log-frequency index */
{
    int32_t g = (int32_t)T_G[li], den = 65536 + (int32_t)(((int64_t)g * (g + SQRT2_Q16)) >> 16);
    c[0] = (int32_t)(0xFFFFFFFFu / (uint32_t)den);
    c[1] = (int32_t)(((int64_t)g * c[0]) >> 16);
    c[2] = (int32_t)(((int64_t)g * c[1]) >> 16);
}
typedef struct { int16_t dnT[3], upT[3]; uint16_t dnK[3], upK[3]; int16_t inG, outG[3], maxup; uint16_t att[3], rel[3]; } ostyle_t;
static const ostyle_t OSTY[4] = {               /* dB Q8, (1 - 1/ratio) Q8, times in 0.1 ms; bands L M H */
    /* OTT: Ableton's preset (Xfer OTT): RMS, 66.7:1 / inf:1 down, 1:4.17 up, in +5.2 dB, out +10.3 / +5.7 / +10.3 dB */
    {{-8653, -7757, -9088}, {-10445, -10701, -10445}, {252, 252, 256}, {195, 195, 195}, 1331, {2637, 1459, 2637}, 7680, {478, 224, 135}, {2820, 2820, 1320}},
    /* SMOOTH, PUNCH, AGGR: the ND-07 JSFX's own curves */
    {{-3584, -3840, -4096}, {-9216, -9472, -9728}, {183, 183, 189}, {140, 145, 152}, 0, {348, 410, 471}, 2816, {140, 90, 40}, {1300, 850, 450}},
    {{-3584, -3840, -4096}, {-8704, -8960, -9216}, {209, 209, 214}, {181, 184, 189}, 0, {609, 717, 824}, 3968, {140, 90, 40}, {1300, 850, 450}},
    {{-3584, -3840, -4096}, {-8064, -8320, -8576}, {226, 226, 229}, {203, 205, 208}, 0, {870, 1024, 1178}, 5120, {140, 90, 40}, {1300, 850, 450}},
};
/* 02 RESONATOR: the materials, 6 modes each: frequency ratio (Q10), level (Q15); and how much faster their highs die */
static const uint16_t ZRAT[7][6] = {
    {1024, 2822, 5534, 9147, 13660, 19087},     /* METAL: a free bar */
    {1024, 2376, 4352, 6789, 9605, 12718},      /* GLASS */
    {1024, 2632, 4106, 5591, 7188, 8888},       /* WOOD */
    {1024, 2048, 3072, 4096, 5120, 6144},       /* STRING: harmonic */
    {512, 1024, 1211, 1542, 2048, 2574},        /* BELL: hum, prime, minor third, fifth, nominal, ... */
    {1024, 1632, 2187, 2351, 2717, 2988},       /* DRUM: a circular membrane */
    {1024, 3072, 5120, 7168, 9216, 11264},      /* TUBE: odd harmonics */
};
static const uint16_t ZAMP[7][6] = {
    {32767, 22938, 16384, 11469, 8192, 5898}, {32767, 26214, 19661, 14746, 9830, 6554}, {32767, 18022, 13107, 8192, 4915, 3277},
    {32767, 16384, 10813, 8192, 6554, 5571}, {19661, 32767, 26214, 19661, 16384, 11469}, {32767, 19661, 14746, 13107, 9830, 8192},
    {32767, 16384, 11469, 8192, 6554, 4915},
};
static const uint8_t ZDMP[7] = {77, 38, 255, 51, 64, 154, 102};   /* Q8 */
static uint32_t zdec_ms(int32_t v8) { return (20u * exp2_q16((v8 * 35127) >> 18)) >> 16; }   /* 0..63 -> 20 ms .. 8 s */
static void reso_coef(void)
{
    uint32_t mat = (uint32_t)clampi(ei(P_ZMAT), 0, 6), k, base, inc0, spr, q, d;
    int32_t pz8 = e8(P_ZPITCH), si = clampi(pz8 >> 8, -48, 47), sf = pz8 & 255, hit = e8(P_ZHIT);
    uint32_t semi = T_SEMI[si + 48] + (((T_SEMI[si + 49] - T_SEMI[si + 48]) * (uint32_t)sf) >> 8);
    base = ei(P_ZTRK) ? (uint32_t)(((uint64_t)C4_INC * K.tr_ratio) >> 16) : C4_INC >> 1;   /* the note, or C3 */
    inc0 = (uint32_t)(((uint64_t)base * semi) >> 16);
    spr = 128u + (uint32_t)e8(P_ZSPRD) / 100u;  /* SPREAD: the distance from 1, x0.5 .. x1.5 (Q8) */
    d = 168190000u / (zdec_ms(e8(P_ZDEC)) + 1u);   /* 1 - r, Q30: 6.908 / (fs T60) */
    q = (uint32_t)e8(P_ZDAMP) * ZDMP[mat] / 25600u;   /* Q8 */
    K.z_ratio = K.tr_ratio;
    K.zn = 0;
    for (k = 0; k < 6u; k++) {
        int32_t rq = 1024 + (((int32_t)ZRAT[mat][k] - 1024) * (int32_t)spr >> 8), s, s2, cw;
        uint64_t inc = (uint64_t)inc0 * (uint32_t)(rq < 64 ? 64 : rq) >> 10;
        uint32_t dk, r, sq, sw, amp, hw;
        if (inc >= 1750000000u) break;          /* above ~18 kHz: no more modes */
        dk = d + (uint32_t)(((uint64_t)d * q * (uint32_t)(rq > 1024 ? rq - 1024 : 0)) >> 18);   /* DAMP: the highs die sooner */
        if (dk > (1u << 27)) dk = 1u << 27;
        r = (1u << 30) - dk;
        s = sin_q30((uint32_t)inc >> 1);        /* cos w = 1 - 2 sin^2(w/2): exact for the low modes */
        s2 = (int32_t)(((int64_t)s * s) >> 30);
        cw = (int32_t)(1u << 30) - 2 * s2;
        K.za1[k] = (int32_t)(((int64_t)r * cw) >> 30);
        K.za2[k] = (int32_t)(((uint64_t)r * r) >> 30);
        sq = isqrt32(dk);                       /* sqrt(1 - r), Q15: the same loudness for any decay (noise in) */
        sw = (uint32_t)isin((uint32_t)inc);
        hw = (uint32_t)absi(isin((k + 1u) * (uint32_t)hit * 83886u));   /* HIT POS: sin(pi (k+1) pos) (hit: % Q8) */
        amp = (uint32_t)ZAMP[mat][k] * (9830u + (hw * 22937u >> 15)) >> 15;
        K.zg[k] = (int32_t)((((sq * sw) >> 15) * amp) >> 14);
        K.zn = (uint8_t)(k + 1u);
    }
}
enum { KG_SRC = 1u << PG_SRC, KG_ENV = 1u << PG_ENV, KG_RES = 1u << PG_RES, KG_TRN = 1u << PG_ENV, KG_FLT = 1u << PG_FLT,
       KG_DST = 1u << PG_DST, KG_EQ = 1u << PG_EQ, KG_GRN = 1u << PG_GRN, KG_OTT = 1u << PG_OTT, KG_DLY = 1u << PG_DLY, KG_REV = 1u << PG_REV,
       KG_CHIP = 1u << PG_CHIP, KG_EMU = 1u << PG_CHIP, KG_NOTE = 1u << 24, KG_ALL = 0xFFFFFFFFu };
static uint8_t eva_big[NP];                     /* (the knob row: a knob's value size, worked out once: see eva_big_ok) */
static struct {
    uint32_t ph[4], nacc, lfsr, eph, ecy, sph, mph, lph, dph, pos, mpos, dacc, w, sw, bi;   /* (w: the echo's line, sw: the DSP's) */
    int32_t vol[3], ecnt, zcnt, o1, o2, men[4], bin[16], bout[16], bprev, bprev2, bh[4], fir[8], hp_x, hp_y, lp, lv[4];
    uint32_t qin, qout[4], qn, egacc, egcnt, tk, qdtv, lfa;   /* the chip's own pitch grid: the note it was given, what it plays */
    int32_t held, sz[4], catt;                  /* (the S-DSP: its last 32 kHz sample, its output filter; the YM2612's
                                                   carriers: the envelope as their attenuation) */
    uint32_t csig, cmul[3];                     /* the chord it plays (chd_sig when it was read): each channel's ratio, Q16 */
    uint8_t nch, cp2, ctri, cwav;               /* (and which channels the chord turns on) */
    int32_t bl[16];                             /* (the pulses, band-limited: the next 16 samples, chips.c bl_pulse) */
    uint8_t bn;
} EN;
#define YM_CLK16 ((uint32_t)(125000ull * 4294967296ull / 44100ull >> 4))   /* (125 kHz as a phase step, / 16) */
#define YM_N16 ((uint32_t)(125000ull * 65536ull / 44100ull))   /* (125 kHz as steps a sample, Q16) */
#define DMG_CLK16 ((uint32_t)(131072ull * 4294967296ull / 44100ull >> 4))
#define DMG_N24 ((uint32_t)(524288ull * 65536ull * 256ull / 44100ull))   /* (the DMG's noise clock, steps a sample: Q24) */
static const uint16_t YM_LOG[32] = {0, 0, 152, 253, 359, 457, 557, 656, 798, 973, 1149, 1323, 1590, 1911, 2230, 2548, 3031,
                                    3640, 4251, 4865, 5789, 6932, 8073, 9211, 10935, 13121, 15315, 17512, 20813, 24838, 28833, 32767};   /* (the
                                                   YM2149's DAC as measured, ayumi's table: a fixed volume v is step 2v + 1) */
static const uint16_t YM_G16[32] = {155, 217, 304, 426, 498, 583, 659, 746, 867, 1009, 1142, 1293, 1523, 1793, 2055, 2354, 2812,
                                    3359, 3907, 4544, 5500, 6658, 7832, 9211, 11453, 14248, 17297, 20997, 27682, 36530, 48193, 63745};   /* (the
                                                   YM2149's 32 output resistors as conductances, 16 / R: MAME's measured
                                                   ym2149_param_env, from fpgaarcade) */
#define MD_LP 19027                             /* (the model 1's analog low-pass: one pole, ~6.1 kHz: Genesis Plus GX's
                                                   45 % at 48 kHz, the setting measured to follow a model 1 (JAP VA1) up to
                                                   12 kHz; its default 60 % is a later, darker board) */
#define SNES_TICK 3116529557u                  /* (the S-DSP's 32 kHz as a phase step a 44.1 kHz sample) */
static int32_t snes_lp(int32_t *z, int32_t x)   /* the SNES's output filter after its DAC: two poles at 16 kHz (z: x1 x2 y1 y2) */
{
    int32_t y = (int32_t)(((int64_t)8800 * (x + 2 * z[0] + z[1]) - (int64_t)13880 * z[2] - (int64_t)4938 * z[3]) >> 14);
    z[1] = z[0]; z[0] = x; z[3] = z[2]; z[2] = y;
    return y;
}
#define NES_P16 680893420u                      /* (the 2A03's pulse clock, 1789773 / 16 Hz, as a phase step a sample, / 16) */
#define NES_N16 2659739u                        /* (its CPU clock in noise steps a sample, Q16: / the period) */
#define YM_S0 76655                             /* (the three pull-ups at 630 ohm and three channels at level 0, 16 / R) */
#define YM_G0 75925                             /* (the pull-downs at 801 ohm and the 1 k load the ST ties them into) */
static uint32_t pulse_w(int32_t d)               /* a pulse's duty: off, 12.5, 25, 50, 75 % (75: the 25 upside down) */
{
    return d <= 0 ? 0u : d >= 4 ? 0xC0000000u : 0x10000000u << d;
}
static void eng_coef(void)                      /* 01 ENGINE: the seven knobs, as the engine reads them */
{
    static const uint32_t P2[5] = {0, 65839, 131072, 98193, 32768}, YB[7][2] = {{65800, 65273}, {131072, 32768}, {98193, 131072},
        {82570, 98193}, {77935, 98193}, {87480, 98193}, {77935, 92682}};   /* (CHORD: B and C over A; UNISON: +-7 cents) */
    static const uint16_t SR[5] = {22050, 16000, 11025, 8000, 4000};
    static const uint8_t RAT2[8][4] = {{2, 2, 2, 2}, {2, 4, 2, 4}, {2, 6, 2, 2}, {2, 2, 8, 2}, {4, 2, 14, 2}, {2, 28, 2, 6}, {2, 10, 18, 26}, {1, 2, 4, 8}};
    static const uint16_t IRR[4] = {0, 95, 182, 289};   /* CH3: each operator this far off (Q8 octaves at 100 %) */
    static const uint8_t DLFO[5] = {0, 80, 25, 0, 40};   /* the DSP programs' own LFOs, cHz */
    int32_t e[7], k, g = clampi(P[P_ENG], 0, NENG - 1), a;
    uint32_t ms;
    for (k = 0; k < 7; k++) e[k] = clampi(P[P_E1 + k], 0, EPD[g][k].hi);
    if (g != K.eng) {                           /* another chip: its filters from rest (each keeps its state its own way) */
        for (k = 0; k < 7; k++) eva_big[P_E1 + k] = 0;   /* (new names, new values: their sizes again) */
        EN.hp_x = EN.hp_y = EN.lp = 0; EN.lv[0] = EN.lv[1] = EN.lv[2] = EN.lv[3] = 0;
        EN.qin = 0; EN.held = 0; EN.sz[0] = EN.sz[1] = EN.sz[2] = EN.sz[3] = 0;
        for (k = 0; k < 16; k++) EN.bl[k] = 0;
    }
    K.eng = (uint8_t)g;
    switch (g) {
    case 1:                                     /* YM2149 */
        K.y_mix = (uint8_t)e[0];
        K.y_np = (uint8_t)(e[1] ? e[1] : 1);  /* NOISE: the period NP at C4 (125 kHz / NP), over the note */
        K.y_nch = e[2] ? 3u : 1u;
        if (e[2]) { K.y_mul[1] = YB[e[2] - 1][0]; K.y_mul[2] = YB[e[2] - 1][1]; }
        K.y_env = (uint8_t)e[3];
        if (K.y_mix >= 3u && (e[3] == 0 || e[3] == 1 || e[3] == 2 || e[3] == 5 || e[3] == 7)) K.y_env = 3u;   /* (a buzz loops) */
        ms = (25u * exp2_q16(e[4] * 256 / 10)) >> 16;   /* E RATE: 0.25 .. 256 Hz (cHz), as the period EP makes it: */
        ms = (781250u + (ms >> 1)) / (ms ? ms : 1u);   /* 2 MHz / 256 / EP a ramp */
        K.y_einc = YM_CLK16 / (ms < 1u ? 1u : ms > 65535u ? 65535u : ms);
        K.y_bmul = 16384u << (e[4] * 5 / 101);  /* BUZZER: the note x 1/4 .. 4 */
        EN.qin = 0;
        K.y_sid = e[5] * 327; K.y_digi = e[6] * 327;
        K.y_g = 51800 / (int32_t)K.y_nch;
        break;
    case 2:                                     /* YM2612 */
        K.o_alg = (uint8_t)e[0]; K.o_fb = (uint8_t)e[1];
        {                                       /* CHIP LFO: the chip's eight rates (3.98 .. 72.2 Hz), PMS (cents) and AMS,
                                                   set as a driver would; the triangle steps as the chip's (eng_opn) */
            static const uint16_t LFHZ[8] = {398, 556, 602, 637, 688, 963, 4810, 7220};   /* (cHz) */
            static const uint8_t PMC[8] = {0, 3, 7, 10, 14, 20, 40, 80};   /* (PMS 0..7: its depth in cents) */
            static const uint8_t OLFO[9][3] = {{0, 0, 0}, {1, 2, 0}, {1, 3, 0}, {3, 5, 0}, {1, 0, 2}, {2, 3, 1}, {0, 6, 0}, {6, 4, 0}, {7, 7, 3}};   /* (FREQ, PMS, AMS) */
            const uint8_t *o = OLFO[P[P_ELFO] < 0 ? 0 : P[P_ELFO] > 8 ? 8 : P[P_ELFO]];
            K.o_linc = (uint32_t)(((uint64_t)LFHZ[o[0]] * 4294967296ull / 4410000ull));
            K.o_pmc = PMC[o[1]] * 38 / 8;        /* (1 cent: 37.8 / 65536; a step of the 8 a quarter) */
            K.o_ams = (uint8_t)(o[2] ? (o[2] == 1 ? 4u : o[2] == 2 ? 2u : 1u) : 0u);   /* (AMS 1, 2, 3: 1.4, 5.9, 11.8 dB) */
            if (!P[P_ELFO]) K.o_linc = 0;
        }
        K.o_dtv = e[5] <= 30 ? (uint32_t)e[5] : 0u;   /* DT / CH3: 1..30 the DETUNE (the chip's DT1 table, eng_opn); 31..100
                                                   CH3 (each operator its own pitch, 0 .. 100 % of IRR) */
        for (k = 0; k < 4; k++) {
            uint32_t m = (uint32_t)RAT2[e[2]][k] * 32768u;
            if (e[5] > 30) m = (uint32_t)(((uint64_t)m * exp2_q16((e[5] - 30) * 10 / 7 * IRR[k] / 100)) >> 16);
            K.o_mul[k] = m;
        }
        K.o_tl = e[3] ? clampi((ilog2_q8(100u) - ilog2_q8((uint32_t)e[3])) * 1027 >> 15, 0, 127) << 3 : 1016;   /* MOD LVL as
                                                   the modulators' TOTAL LEVEL: 0.75 dB steps */
        ms = (3000u * exp2_q16(-e[4] * 2099 / 100)) >> 16;   /* MOD DEC: 3 s .. 10 ms, as the DECAY rate (2 R + KS) */
        K.o_dr = (uint8_t)(e[4] ? 10 + e[4] * 33 / 100 : 0);   /* (3 s .. 10 ms a 8.7 dB, as before) */
        K.o_ssg = (uint8_t)e[6];
        K.o_sinc = 97391u * 1000u / (ms ? ms : 1u) * 1u;   /* (an SSG-EG cycle: the decay's time) */
        for (a = 0, k = 0; k < 4; k++) a += OPN_CAR[K.o_alg] >> k & 1;
        K.o_ctl = a >= 4 ? 128 : a == 3 ? 104 : a == 2 ? 64 : 0;   /* (the carriers' TL, as a game sets it: the sum fits the 9 bits) */
        EN.qin = 0;
        break;
    case 3:                                     /* SPC700 */
        K.s_d = 4096u * 22050u / SR[e[0]];
        K.s_rinv = 0x80000000u / K.s_d;
        K.s_brr = (uint8_t)e[1]; K.s_pm = e[2] * 327; K.s_ev = e[3] * 327; K.s_fb = e[5] * 327; K.s_fir = (uint8_t)e[6];
        K.s_ed = (uint32_t)(e[4] ? e[4] * 512 : 16);   /* (EDL: 16 ms, 512 of its samples, a step) */
        break;
    case 4: {                                   /* SCSP */
        static const uint32_t FMR[8] = {32768, 65536, 98304, 131072, 196608, 262144, 327680, 458752};
        K.sc_fms = (uint8_t)e[0]; K.sc_fmd = e[1] * 64 / 100; K.sc_fmr = FMR[e[2]];
        K.sc_linc = SCSP_LFOF[(e[3] * 31 + 50) / 100] * 974u;   /* LFOF: one of its 32 rates, 0.17 .. 172 Hz */
        K.sc_pl = (e[4] * 7 + 50) / 100 * 7864 / 7; K.sc_al = (e[5] * 7 + 50) / 100 * 32767 / 7;   /* PLFOS, ALFOS: 8 depths each */ K.sc_dsp = (uint8_t)e[6]; K.sc_dinc = DLFO[e[6]] * 974u;
        break;
    }
    case 5:                                     /* DMG */
        K.d_vol = e[0] ? 15 : 0; K.d_pw = pulse_w(e[0]); K.d_p2 = (uint8_t)e[1]; K.d_p2mul = P2[e[1]];
        K.d_wave = (uint8_t)e[2]; K.d_wsh = (uint8_t)(3 - e[3] + (e[3] == 0));   /* (0 %: 4, silent) */
        K.d_nvol = e[4] ? 15 : 0; K.d_short = (uint8_t)(e[4] == 2);
        EN.qin = 0;
        k = e[5] - 7; K.d_edir = k < 0 ? -1 : k > 0;   /* ENV: down or up a step every (8 - n) / 64 s */
        K.d_eper = k ? (uint32_t)(8 - absi(k)) * 689u : 0u;
        K.d_zper = e[6] ? 44100u / (2u + (uint32_t)e[6] * 58u / 100u) : 0u;   /* ZOMBIE: 2 .. 60 pokes a second */
        break;
    case 6:                                     /* 2A03 */
        K.n_pw = pulse_w(e[0]); K.n_p2 = (uint8_t)e[1]; K.n_p2mul = P2[e[1]]; K.n_tri = (uint8_t)e[2]; K.n_nz = (uint8_t)e[3];
        K.n_dec = (uint8_t)e[4]; K.n_sw = e[5] - 7; K.n_fc = (uint8_t)e[6];
        EN.qin = 0;
        break;
    default: break;
    }
}
static void k_update(uint32_t chg)              /* the coefficients; the costly groups only when their knobs moved */
{
    uint32_t str = (uint32_t)ei(P_STR), i, gl, mid, sc, old_ratio = K.tr_ratio;
    int32_t semi8 = (v_note - 60) * 256 + e8(P_TUNE), si = clampi(semi8 >> 8, -48, 47), sf = semi8 & 255;
    uint64_t r;
    if (chg & KG_CHIP) {
        int32_t sw = ei(P_CSWEEP);
        K.c_sw = sw * (sw < 0 ? -sw : sw) * 16 / 150;   /* squared: fine near 0, up to 2/3 octave a frame (Q4) */
        for (i = 0; i < 3u; i++) K.m_len[i] = (uint8_t)P[P_MLV + i];   /* the macros: 0 off, 1 .. 16 once, 17 .. 32 looped */
        K.c_on = K.c_sw || K.m_len[0] || K.m_len[1] || K.m_len[2];
        eng_coef();
    }
    if (chg & KG_SRC) {
        K.mode = (uint8_t)ei(P_MODE); K.wave = (uint8_t)ei(P_WAVE); K.sloop = (uint8_t)ei(P_SLOOP);
        K.color = e8(P_COLOR) * 327 >> 8;
        {                                       /* 02's chip waves: COLOR is the pulse's duty, the noise's clock and length */
            int32_t c = ei(P_COLOR);
            K.c_pw = pulse_w(c * 4 / 101 + 1);
            K.c_short = (uint8_t)(c >= 75);
            K.c_nsh = (uint8_t)(c < 75 ? c * 4 / 75 : (c - 75) * 4 / 26);   /* 8, 16, 32, 64 x the note */
        }
        K.ws = K.mode == 0 ? 0 : K.mode == 1 ? 32767 : e8(P_BLEND) * 327 >> 8;
        K.wo = K.mode == 1 ? 0 : 32767 - (K.mode == 2 ? K.ws : 0);
        K.unity = str >= 98u && str <= 102u;
        K.sc_step = 204800u * 256u / (uint32_t)(e8(P_STR) < 40 * 256 ? 40 * 256 : e8(P_STR));
    }
    {                                           /* 03 LAYERS, 01 SHEPARD */
        int32_t dt = ei(P_LDET), lv = ei(P_LLVL);
        K.ly_n = (uint8_t)ei(P_VOICES);
        K.ly_mul[0] = exp2_q16((ei(P_LPIT) * 100 + dt) * 256 / 1200);
        K.ly_mul[1] = exp2_q16(-dt * 256 / 1200);
        K.ly_g = lv * 327;
        K.ly_norm = (int32_t)(32767u * 1000u / (1000u + (uint32_t)(K.ly_n * lv * 5)));
        K.sh_inc = (K.color - 16384) * 190 / 16384;   /* COLOR 50 %: still; up: rising for ever, down: falling */
    }
    r = T_SEMI[si + 48] + (((T_SEMI[si + 49] - T_SEMI[si + 48]) * (uint32_t)sf) >> 8);   /* tune: fractional semitones */
    r = r * ((uint32_t)e8(P_PITCH) * 256u / 100u) >> 16;                                  /* pitch, Q8 % */
    r = (r * rnd_q16 >> 16) * bend_q16 >> 16;
    K.tr_ratio = (uint32_t)(r > 0x7FFFFFu ? 0x7FFFFFu : r);
    if (K.tr_ratio != old_ratio) chg |= KG_NOTE;
    if (chg & (KG_ENV | KG_NOTE)) K.velg = 32767 - ((e8(P_VELO) >> 8) * (32767 - v_vel)) / 100;
    if (chg & KG_ENV) {
        gl = (uint32_t)tab8(T_GLIDE_MS, P_GLIDE);
        K.glide_a = gl ? alpha_ms_x10(gl * 10u / 3u) : 0u;
        K.a_inc = ENV_MAX / (int32_t)((uint32_t)tab8(T_ATT_MS, P_ATT) * 441u / 10u + 1u);
        if (K.a_inc < 1) K.a_inc = 1;
        K.d_a = alpha_ms_x10((uint32_t)tab8(T_DEC_MS, P_DEC) * 10u / 4u);
        K.r_a = alpha_ms_x10((uint32_t)tab8(T_REL_MS, P_REL) * 10u / 4u);
        K.sus23 = e8(P_SUS) * 327;
        K.gain = e8(P_VOL) * 327 >> 8;
    }
    i = (uint32_t)K.zmix;
    K.zmix = e8(P_ZMIX) * 327 >> 8;
    if (K.zmix && ((chg & (KG_RES | KG_NOTE)) || !i)) reso_coef();   /* (off: nothing to tune) */
    /* 04 TRANSIENT */
    if (chg & KG_TRN) {
        K.t_atk = ei(P_TATK); K.t_sus = ei(P_TSUS);
        K.t_out = e8(P_TOUT) >> 1;
        K.t_on = K.t_atk || K.t_sus || K.t_out;
        sc = exp2_q16(((e8(P_TTIME) - 50 * 256) * 17) >> 8);   /* TIME: 0.1x .. 10x */
        K.t_fa = alpha_ms_x10(3u);              /* 0.3 ms: the fast attack */
        K.t_sa = alpha_ms_x10((uint32_t)((200u * sc) >> 16));   /* 20 ms */
        K.t_fr = alpha_ms_x10((uint32_t)((400u * sc) >> 16));   /* 40 ms */
        K.t_sr = alpha_ms_x10((uint32_t)((3000u * sc) >> 16));  /* 300 ms */
    }
    /* 06 DESTROY */
    if (chg & KG_DST) {
        K.x_drv = (int32_t)T_DB2LIN[clampi(((e8(P_XDRV) >> 1) + 72 * 256) >> 6, 0, 480)] >> 4;   /* Q8 */
        K.x_shp = (uint8_t)ei(P_XSHP);
        K.x_bits = (uint8_t)clampi(ei(P_XBITS), 2, 16);
        K.x_srinc = exp2_q16(-((e8(P_XSR) * 31) >> 8));   /* 1 .. 1/190: 44.1 kHz .. 230 Hz */
        K.x_rinc = (uint32_t)(((uint64_t)(20u * exp2_q16((e8(P_XRING) * 32) >> 8)) * PH_PER_HZ) >> 16);   /* 20 Hz .. 4.7 kHz */
        K.x_rmix = e8(P_XRMIX) * 327 >> 8;
        K.x_tc = ei(P_XTONE) >= 63 ? 0u : T_CUT[tab8(T_RF_LI, P_XTONE)];
        K.x_mix = e8(P_XMIX) * 327 >> 8;
        K.x_on = K.x_mix && (e8(P_XDRV) > 0 || K.x_shp == 3u || K.x_bits < 16u || K.x_srinc < 65535u || K.x_rmix || K.x_tc);
    }
    /* 09 3-BAND EQ: Andrew Simper's SVF shelves and bell (Cytomic, 2013), A = 10^(dB / 40) */
    if (chg & KG_EQ) {
        static const uint8_t EP[3] = {P_EQLO, P_EQMID, P_EQHI}, EF[3] = {P_EQLF, P_EQMF, P_EQHF};
        uint32_t b;
        K.eq_b = 0;
        for (b = 0; b < 3u; b++) {
            int32_t x8 = e8(EP[b]), a = (int32_t)db_lin(x8 / 256), ra = (int32_t)db_lin(x8 / 512), a2 = (int32_t)db_lin(x8 / 128);
            int32_t li = clampi(e8(EF[b]) >> 8, 1, 1000), g = (int32_t)T_G[li], k = 92682, den, a1;   /* (shelves: Q 0.707) */
            if (x8 > -64 && x8 < 64) continue;   /* (0 dB: the band does nothing) */
            K.eq_b |= (uint8_t)(1u << b);
            K.eq_li[b] = li;
            if (b == 0u) g = (int32_t)(((uint32_t)g << 12) / (uint32_t)ra);
            else if (b == 2u) g = (int32_t)(((int64_t)g * ra) >> 12);
            else {                              /* the bell: Q 0.4 .. 8, narrower as it boosts (k = 1 / (Q A)) */
                uint32_t q16 = (26214u * exp2_q16(e8(P_EQQ) * 432 / 10000)) >> 16, qa = (uint32_t)(((uint64_t)q16 * (uint32_t)a) >> 12);
                k = (int32_t)(0xFFFFFFFFu / (qa ? qa : 1u));
            }
            den = 65536 + (int32_t)(((int64_t)g * (g + k)) >> 16);
            a1 = (int32_t)(0xFFFFFFFFu / (uint32_t)den);
            K.eq_a1[b] = a1;
            K.eq_a2[b] = (int32_t)(((int64_t)g * a1) >> 2);
            K.eq_a3[b] = (int32_t)(((int64_t)g * K.eq_a2[b]) >> 16);
            if (b == 0u) { K.eq_m[0][0] = 65536; K.eq_m[0][1] = (int32_t)(((int64_t)k * (a - 4096)) >> 12); K.eq_m[0][2] = (a2 - 4096) << 4; }
            else if (b == 1u) { K.eq_m[1][0] = 65536; K.eq_m[1][1] = (int32_t)(((int64_t)k * (a2 - 4096)) >> 12); K.eq_m[1][2] = 0; }
            else { K.eq_m[2][0] = a2 << 4; K.eq_m[2][1] = (int32_t)(((((int64_t)k * (4096 - a)) >> 12) * a) >> 12); K.eq_m[2][2] = (4096 - a2) << 4; }
        }
        K.eq_out = (int32_t)db_lin(e8(P_EQOUT) / 128);
        K.eq_on = K.eq_b || K.eq_out != 4096;
    }
    /* 07 GRAIN */
    if (chg & (KG_GRN | KG_NOTE)) {
        K.gmode = (uint8_t)ei(P_GMODE); K.gfrz = (uint8_t)ei(P_GFRZ);
        K.g_len = (uint32_t)e8(P_GSIZE) * 2205u / 25600u; if (K.g_len < 200u) K.g_len = 200u;
        K.dens_q16 = (uint32_t)((uint64_t)(K.tr_ratio >> 1) * (36044u + (uint32_t)e8(P_GDENS) * 58982u / 10752u) >> 16);
        K.gspray = (uint32_t)e8(P_GSPRAY) * 327u >> 8;
        K.grev = (uint32_t)e8(P_GREV) * 655u >> 8;
        K.gpos = (uint32_t)e8(P_GPOS) * 327u >> 8;
    }
    /* 05 FILTER */
    if (chg & KG_FLT) {
        K.rfmode = (uint8_t)ei(P_RFMODE); K.rfpole = (uint8_t)ei(P_RFPOLE); K.rfsrc = (uint8_t)ei(P_RFSRC);
        K.rf_li = tab8(T_RF_LI, P_RFFREQ);
        K.rf_k = 131072 - (e8(P_RFRES) * 1271 >> 8);
        K.rf_dep = ei(P_RFDEP);
        K.rf_drv1 = 256 + (e8(P_RFDRV) * 1152 / 100 >> 8);
        K.rf_drv2 = 256 + (e8(P_RFDRV) * 384 / 100 >> 8);
        K.rf_lfo_inc = (uint32_t)tab8(T_RATE_CHZ, P_RFRATE) * LFO_PH_PER_CHZ;
        K.rf_envk = 640 + tab8(T_RATE_CHZ, P_RFRATE) * 90 / 100;
    }
    /* 08 OTT */
    i = (uint32_t)ei(P_OSTYLE);
    sc = K.ott;
    K.ott = i != 0u && e8(P_ODEPTH) > 0;        /* (DEPTH 0: only the dry: nothing to compute) */
    if (K.ott && ((chg & KG_OTT) || !sc)) {
        const ostyle_t *st = &OSTY[i - 1u];
        uint32_t b;
        int32_t e = ((e8(P_OTIME) - 50 * 256) * 17) >> 8;   /* TIME: 0.1x .. 10x, 50 % = the preset's times */
        sc = exp2_q16(e);
        K.opost = (uint8_t)ei(P_OPOS); K.osolo = (uint8_t)ei(P_OSOLO);
        bw_coef(K.ox[0], (uint32_t)tab8(T_OXLO_LI, P_OXLO));
        bw_coef(K.ox[1], (uint32_t)tab8(T_OXHI_LI, P_OXHI));
        K.o_dep = e8(P_ODEPTH) * 327 >> 8;
        K.o_up = e8(P_OUP) * 327 >> 8;
        K.o_down = e8(P_ODOWN) * 327 >> 8;
        K.o_in = e8(P_OIN) >> 1;                /* half dB, Q8 -> dB Q8 */
        K.o_thr = e8(P_OTHR) >> 1;
        K.o_band[0] = e8(P_OLOW) >> 1; K.o_band[1] = e8(P_OMID) >> 1; K.o_band[2] = e8(P_OHIGH) >> 1;
        K.o_outlin = (int32_t)T_DB2LIN[clampi(((e8(P_OOUT) >> 1) + 72 * 256) >> 6, 0, 480)];
        K.o_inG = st->inG; K.o_maxup = st->maxup;
        for (b = 0; b < 3u; b++) {
            K.o_dnT[b] = st->dnT[b] + K.o_thr; K.o_upT[b] = st->upT[b] + K.o_thr;
            K.o_dnK[b] = st->dnK[b]; K.o_upK[b] = st->upK[b]; K.o_outG[b] = st->outG[b];
            K.o_att[b] = alpha_ms_x10((uint32_t)(((uint64_t)st->att[b] * sc) >> 16) / 16u);   /* per 16-sample block */
            K.o_rel[b] = alpha_ms_x10((uint32_t)(((uint64_t)st->rel[b] * sc) >> 16) / 16u);
        }
        K.o_rms = alpha_ms_x10(12u);            /* RMS over ~5 ms, updated every 4th sample */
    }
    /* PRINT (ENGINE C) */
    if (chg & KG_EMU) {
        int32_t g = ei(P_EGRIT), m = clampi(ei(P_ENG), 0, NENG - 1);   /* (the engine's own console) */
        uint32_t j;
        K.em = (uint8_t)(ei(P_EMIX) ? m : 0);
        K.em_inc = emu_rate(m, e8(P_ERATE)) * 97391u;   /* (2^32 / 44100 a Hz) */
        K.em_n = (uint8_t)(g < 50 ? 32 : 16);   /* YM2149: the 32 steps of its envelope DAC; from half way the 16 of its
                                                   volume register (as measured: YM_LOG) */
        for (j = 0; j < K.em_n; j++) K.em_lv[j] = (int32_t)YM_LOG[K.em_n == 32u ? j : j * 2u + 1u] * 2;
        K.em_bits = (uint8_t)(m == 2 ? 9 - g * 3 / 100 : 16 - g * 8 / 100);   /* YM2612: 9 .. 6 bits; SCSP: 16 .. 8 */
        K.em_sh = m == 5 ? g * 3 / 101 : g / 40;   /* DMG: wave volume 100 / 50 / 25 %; S-DSP: BRR 0 .. 2 shifts coarser */
        K.em_mix = e8(P_EMIX) * 327 >> 8;
        K.em_lp = m == 2 ? MD_LP : m == 6 ? 28310 : 32768;      /* the console's own low-pass after its DAC: the Mega Drive (model 1),
                                                   ~3.9 kHz; the SNES: its 16 kHz pair of poles (below); the others: none */
    }
    /* 09 DELAY + FLANGER */
    if (chg & KG_DLY) {
        K.d_tq8 = (uint32_t)tab8(T_DTIME_MS, P_DTIME) * 441u / 10u << 8;
        if (K.d_tq8 > (DLY_N - 4u) << 8) K.d_tq8 = (DLY_N - 4u) << 8;
        K.dfb = e8(P_DFB) * 327 >> 8; K.dmix = e8(P_DMIX) * 327 >> 8; K.route = (uint8_t)ei(P_DROUTE);
        K.f_inc = (uint32_t)tab8(T_FRATE_CHZ, P_FRATE) * LFO_PH_PER_CHZ;
        K.f_sw = (uint32_t)e8(P_FDEPTH) * 3u;
        K.fregen = e8(P_FREGEN) * 327 >> 8; K.fmix = e8(P_FMIX) * 327 >> 8;
    }
    /* 10 REVERB */
    if (chg & KG_REV) {
        mid = (uint32_t)tab8(T_RDEC_MS, P_RDEC);
        for (i = 0; i < 4u; i++) {
            uint32_t len = (uint32_t)RV_BASE[i] * (102u + (uint32_t)e8(P_RSIZE) / 100u) >> 8;
            K.rv_len[i] = len;
            int32_t g0 = rv_gain(2u * len, mid * (uint32_t)ei(P_RLOW) / 100u) >> 2;   /* (2x: in samples at 44.1 kHz) */
            int32_t g1 = rv_gain(2u * len, mid) >> 2, g2 = rv_gain(2u * len, mid * (uint32_t)ei(P_RHIGH) / 100u) >> 2;
            K.rv_g[i][0] = g2; K.rv_g[i][1] = g0 - g1; K.rv_g[i][2] = g1 - g2;   /* Q13, as y g2 + lo (g0-g1) + hi (g1-g2) */
        }
        K.rv_pre = (uint32_t)e8(P_RPRE) * 441u / 5120u + 1u;
        K.rv_cl = T_CUT[tab8(T_XLO_LI, P_RXLO) + 103];   /* one octave up the table: the same Hz at half the rate */
        K.rv_ch = T_CUT[tab8(T_XHI_LI, P_RXHI) + 103];
        i = (uint32_t)e8(P_RMIX);               /* Q8 % */
        K.rv_wet = i >= 50u * 256u ? 32767 : (int32_t)(i * 655u >> 8);
        K.rv_dry = i <= 50u * 256u ? 32767 : (int32_t)((100u * 256u - i) * 655u >> 8);
    }
}
