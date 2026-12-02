/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): 01 ENGINE: the consoles' sound chips, one voice each.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* 01 ENGINE (in flash, as 01): the voice made by a console's sound chip in place of 03's oscillators and samples.
 * One voice of each chip (the engine is mono): the stereo tricks (the Game Boy's hard pans, the S-DSP's phase flips)
 * have no place here. The driver's macros of D (VOL, PITCH, TIMBRE, SWEEP: voice.c chip_frame) play any of them at
 * the machine's own frame rate, as the games' music drivers did. SPC700 and SCSP have no oscillator: they play 03's
 * SAMPLE at each key (actions.c eng_pick gives them a sample of their own to start with).
 *   YM2149   three square tones, the 17-bit noise, one envelope of 32 log steps; BUZZER: the envelope at the note's
 *            rate (the Atari bass), SYNCBUZ: restarted by the tone; SID: the volume gated near the tone (a PWM);
 *            DIGI: the sample through the volume register (the digi-drums)
 *   YM2612   four operators, eight algorithms, feedback on the first; CH3: each operator its own pitch (bells,
 *            metal, engines); SSG-EG: the modulators' envelopes looping; DAC PCM: channel 6's 8-bit sample;
 *            out through the 9-bit DAC and its ladder step at zero
 *   SPC700   the sample stored at SRC RATE, coded to BRR (4 bits, blocks of 16), Gaussian-smoothed; PMON: its
 *            pitch moved by another voice; the echo, its 8-tap FIR and feedback
 *   SCSP     the sample (16-bit PCM) phase-modulated by any wave (FM SRC), the pitch LFO and the level LFO; DSP:
 *            one of its programs (chorus, flanger, multitap, under water)
 *   DMG      two pulses (DUTY: D), the 32-step 4-bit wave, the LFSR noise (NOISE: D), the volume envelope at 64 Hz,
 *            ZOMBIE: the volume poked up and wrapping; through the output capacitor
 *   2A03     two pulses, the 32-step triangle, the 15-bit noise, DECAY at 240 Hz, SWEEP; the NES's nonlinear mixer
 *            and its output filters (or the Famicom's)
 * YM2149, DMG and 2A03 also play a chord: the other keys held, a channel each (chd_take). docs/CHIPS.md: what each
 * chip does that makes its sound, and the sources */
static const uint8_t DMG_W[8][32] = {
    {15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1, 0, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0},
    {8, 9, 10, 12, 13, 14, 14, 15, 15, 15, 14, 14, 13, 12, 10, 9, 8, 6, 5, 3, 2, 1, 1, 0, 0, 0, 1, 1, 2, 3, 5, 6},
    {15, 15, 15, 15, 15, 15, 15, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {10, 11, 12, 13, 14, 14, 15, 15, 15, 15, 15, 14, 14, 13, 12, 11, 5, 4, 3, 2, 1, 1, 0, 0, 0, 0, 0, 1, 1, 2, 3, 4},
    {10, 12, 12, 11, 10, 8, 8, 8, 10, 11, 13, 14, 14, 12, 10, 7, 5, 3, 3, 4, 5, 7, 7, 7, 5, 4, 2, 1, 1, 3, 5, 8},
    {8, 12, 10, 5, 6, 12, 14, 10, 6, 10, 14, 12, 6, 5, 10, 12, 8, 3, 5, 10, 9, 3, 1, 5, 9, 5, 1, 3, 9, 10, 5, 3},
    {10, 4, 12, 1, 2, 3, 11, 1, 6, 1, 2, 13, 13, 2, 7, 2, 13, 1, 3, 7, 1, 12, 1, 7, 1, 4, 9, 13, 4, 3, 9, 5},
};
static const int8_t SPC_FIR[5][8] = {{127, 0, 0, 0, 0, 0, 0, 0}, {-1, 8, 23, 36, 36, 23, 8, -1}, {12, 33, 43, 43, 19, -2, -13, -7},
                                     {88, -65, -37, -16, -2, 7, 12, 12}, {52, 51, 0, -39, -27, 1, -4, -21}};   /* (as games set them) */
/* the chips' pitch grids: a note becomes the nearest the chip's own divider can make (the YM2149's 12-bit tone period
 * at 2 MHz / 16, the DMG's 11-bit period at 131072 / (2048 - x)), as a phase step a 44.1 kHz sample */
static uint32_t grid_div(uint32_t c16, uint32_t inc, uint32_t top)   /* the chip's divider for this step: c16 / inc, 1 .. top */
{
    uint32_t i = inc >> 4, d;
    if (!i) return top;
    d = (c16 + (i >> 1)) / i;
    return d < 1u ? 1u : d > top ? top : d;
}
static int32_t box_hi(uint32_t a, uint32_t inc, uint32_t pw)   /* the part of the sample [a, a + inc) a pulse high below pw
                                                   spends high, Q15 (the YM2149's tone where the noise gates it; the
                                                   plain pulses go through the BLEP below) */
{
    uint32_t b = a + inc, m, s = 0;
    if (!pw) return 0;
    if (b >= a && (b <= pw || a >= pw)) return a < pw ? 32768 : 0;   /* (no edge in it: most samples) */
    m = b >= a ? (b < pw ? b : pw) - (a < pw ? a : pw) : pw - (a < pw ? a : pw) + (b < pw ? b : pw);
    while ((inc >> s) > 0xFFFFu) s++;
    return (int32_t)(((m >> s) << 15) / ((inc >> s) | 1u));
}
/* The pulses band-limited (a BLEP): each edge where it falls, as a step through a windowed sinc (BLEP, from
 * tools/gen_nd07_tables.py), so its alias stays some 50 dB down, as the console's own analog output and Furnace's take
 * of the NES have it (box_hi: some 26 dB, a hiss and a whistle on high notes). The engine's pulses add
 * into one line, EN.bl, 8 samples late: bl_pulse each channel, then bl_take the sum */
static uint32_t bl_frac(uint32_t num, uint32_t inc)   /* (where the edge falls in this sample, Q14: 64 rows of
                                                   BLEP, 256 steps between two) */
{
    uint32_t s = 0, k;
    while ((inc >> s) > 0x1FFFFu) s++;
    k = ((num >> s) << 14) / ((inc >> s) | 1u);
    return k >= 64u << 8 ? (64u << 8) - 1u : k;
}
static void bl_step(int32_t h, uint32_t k)      /* a step of h at k (bl_frac) */
{
    const int16_t *r = &BLEP[(k >> 8) * 16u];
    int32_t f = (int32_t)(k & 255u);
    uint32_t i;
    for (i = 0; i < 16u; i++)
        EN.bl[(EN.bn + i) & 15u] += (int32_t)(((int64_t)h * ((r[i] * (256 - f) + r[i + 16u] * f) >> 8)) >> 15);
}
static void bl_edge(int32_t h, uint32_t num, uint32_t inc) { bl_step(h, bl_frac(num, inc)); }   /* (num / inc in) */
static void bl_pulse(uint32_t a, uint32_t inc, uint32_t pw, int32_t amp)   /* a pulse high below pw, phase a, on by inc */
{
    uint32_t r;
    if (!pw || !inc) return;
    if (a < pw) EN.bl[(EN.bn + 8u) & 15u] += amp;
    r = 0u - a; if (r && r <= inc) bl_edge(amp, r, inc);   /* (its rise, at 0) */
    r = pw - a; if (r && r <= inc) bl_edge(-amp, r, inc);  /* (its fall, at pw) */
}
static int32_t bl_take(void)                    /* (this sample's sum, and its place cleared for 16 on) */
{
    int32_t v = EN.bl[EN.bn & 15u];
    EN.bl[EN.bn & 15u] = 0; EN.bn++;
    return v;
}
/* The chip's chord: the other keys held, a channel each, as a tracker gives a channel its note. The voice stays one
 * (one envelope, the newest key on channel 1); the keys held before it, newest first, take channels 2 and 3. On the
 * chips with tone channels to give: YM2149 (its three tones), DMG (pulse 2, then the wave), 2A03 (pulse 2, then the
 * triangle). One key: the knobs as they are. The main loop writes it (chd_set, the ratios before the count), the
 * audio reads chd_sig first */
static volatile uint32_t chd_sig, chd_mul[2];   /* (Q16: the key's pitch over the voice's) */
static volatile uint8_t chd_n;
static void chd_take(void)                      /* (the audio: the chord, when it has changed) */
{
    uint32_t s = chd_sig, n = chd_n, k;
    EN.csig = s;
    EN.nch = (uint8_t)(n ? n + 1u : 0u);
    EN.cmul[0] = 65536u;
    for (k = 0; k < 2u; k++) EN.cmul[k + 1u] = chd_mul[k];
    EN.cp2 = n >= 1u; EN.ctri = n >= 2u; EN.cwav = n >= 2u;
    EN.qin = 0;                                 /* (the channels' periods again) */
}
static void eng_note(uint32_t start)            /* a new note: each chip from the start of its note */
{
    uint32_t k;
    for (k = 0; k < 4u; k++) { EN.ph[k] = 0; EN.men[k] = 0; }
    EN.nacc = 0; EN.lfsr = 0x7FFFu; EN.eph = 0; EN.ecy = 0; EN.sph = 0; EN.mph = 0; EN.lph = 0x40000000u;
    EN.pos = start << 12; EN.mpos = start << 12; EN.dacc = 0; EN.o1 = EN.o2 = 0; EN.ecnt = EN.zcnt = 0;
    EN.vol[0] = EN.vol[1] = EN.vol[2] = 15;     /* (each channel on or off by its knobs or TIMBRE) */
    for (k = 0; k < 16u; k++) EN.bin[k] = EN.bout[k] = 0;
    for (k = 0; k < 4u; k++) EN.bh[k] = 0;
    EN.bi = 0; EN.bprev = EN.bprev2 = 0; EN.qin = 0; EN.egcnt = 0;
}
static int32_t eng_smp(uint32_t *pos, uint32_t step, int32_t off)   /* the slot at pos (+ off), then on by step */
{
    const int16_t *b = smp_ptr;
    int32_t len = (int32_t)smp_len, i, s;
    uint32_t at = *pos + (uint32_t)off;
    if (smp_busy || len < 256) return 0;
    i = (int32_t)(at >> 12);
    if (i < 0 || i >= len - 4) { if ((int32_t)(*pos >> 12) < len - 4) *pos += step; return 0; }
    s = herm16(b, i, at & 4095u, len);
    i = (int32_t)(*pos >> 12);
    *pos += step;
    if (K.sloop && (K.sloop == 1u || V.stage != ST_R) && i < lp_e) {
        if ((int32_t)(*pos >> 12) >= lp_e) *pos -= (uint32_t)(lp_e - lp_s) << 12;
    } else if (i > len - 260 && i < len - 4) s = s * (len - 4 - i) >> 8;
    return s;
}
static uint32_t dmg_noise(uint32_t inc)        /* the noise's clock nearest 32 x the note: 524288 / (r * 2^s) Hz, r one of
                                                   its eight dividers (Q16 steps a sample) */
{
    static const uint8_t RD[8] = {1, 2, 4, 6, 8, 10, 12, 14};   /* (2 r: r = 0 is a half) */
    uint32_t t = inc >> 11, best = 0, be = 0xFFFFFFFFu, k, sh;
    if (!t) t = 1;
    for (k = 0; k < 8u; k++) {
        uint32_t v0 = DMG_N24 / RD[k], v = v0 >> 8, e;   /* (shift 0: the fastest; each shift halves it) */
        for (sh = 0; sh < 13u && (v >> 1) >= t; sh++) v >>= 1;
        if (sh < 13u && v > t && (uint64_t)v * (v >> 1) > (uint64_t)t * t) v >>= 1;   /* (the nearer of the two, as ratios) */
        e = v > t ? v * 64u / t : t * 64u / (v ? v : 1u);
        if (e < be) { be = e; best = v; }
    }
    return best ? best : 1u;
}
static int32_t eng_dmg(uint32_t inc)
{
    int32_t out = 0, k, nv = K.d_nvol;
    uint32_t n, a, pw = K.d_pw, t = K.m_len[2] ? (uint32_t)V.c_tim : 0u, sh = K.d_short;
    if (t) {                                    /* TIMBRE: the duty, or the noise (its macro step overrides the knobs) */
        pw = t <= 4u ? pulse_w((int32_t)t) : t == 5u ? pulse_w(3) : 0u;
        nv = t >= 5u ? 15 : 0; sh = t == 7u;
    }
    uint32_t p2 = K.d_p2, wv = K.d_wave, wsh = K.d_wsh;
    if (EN.csig != chd_sig) chd_take();
    if (EN.cp2) p2 = 1u;                        /* (a chord: pulse 2 the second key, the wave the third) */
    if (EN.cwav) { if (!wv) wv = 2u; if (wsh > 1u) wsh = 1u; }
    if (inc != EN.qin) {                        /* a new note: the nearest the 11-bit period can play, each channel */
        EN.qin = inc;
        EN.qout[0] = DMG_CLK16 / grid_div(DMG_CLK16, inc, 2048u) << 4;
        EN.qout[1] = DMG_CLK16 / grid_div(DMG_CLK16, (uint32_t)(((uint64_t)inc * (EN.cp2 ? EN.cmul[1] : K.d_p2mul)) >> 16), 2048u) << 4;
        EN.qout[2] = (DMG_CLK16 >> 1) / grid_div(DMG_CLK16 >> 1, EN.cwav ? (uint32_t)(((uint64_t)inc * EN.cmul[2]) >> 16) : inc, 2048u) << 4;   /* (the wave: 65536 / (2048 - x)) */
        EN.qn = dmg_noise(inc);
    }
    if (K.d_eper && ++EN.ecnt >= K.d_eper) {    /* the volume envelope: a step every n / 64 s, pulses and noise */
        EN.ecnt = 0;
        for (k = 0; k < 3; k++) EN.vol[k] = clampi(EN.vol[k] + K.d_edir, 0, 15);
    }
    if (K.d_zper && ++EN.zcnt >= K.d_zper) { EN.zcnt = 0; EN.vol[0] = (EN.vol[0] + 1) & 15; EN.vol[1] = (EN.vol[1] + 1) & 15; }
    a = EN.ph[0]; EN.ph[0] = a + EN.qout[0];
    bl_pulse(a, EN.qout[0], pw, EN.vol[0] << 10);
    if (p2) { a = EN.ph[1]; EN.ph[1] = a + EN.qout[1]; bl_pulse(a, EN.qout[1], pw, EN.vol[1] << 10); }
    out += bl_take() << 5;                      /* (the two pulses, band-limited: vol x 2^15 as before) */
    if (wv && wsh < 4u) out += (DMG_W[wv - 1u][(EN.ph[2] += EN.qout[2]) >> 27] >> wsh) << 15;
    if (nv) {                                   /* the LFSR: 15 bits, or 7 (SHORT) */
        EN.nacc += EN.qn;
        for (n = EN.nacc >> 16; n > 0u; n--) {
            uint32_t bit = (EN.lfsr ^ (EN.lfsr >> 1)) & 1u;
            EN.lfsr = (EN.lfsr >> 1) | (bit << 14);
            if (sh) EN.lfsr = (EN.lfsr & ~0x40u) | (bit << 6);
        }
        EN.nacc &= 0xFFFFu;
        if (!(EN.lfsr & 1u)) out += EN.vol[2] << 15;
    }
    out = (int32_t)(((int64_t)out * 1100) >> 15);   /* 4 bits a channel, added: unipolar, as the DACs were */
    k = out - EN.hp_x + (int32_t)(((int64_t)EN.hp_y * 32640) >> 15);   /* the output capacitor */
    EN.hp_x = out; EN.hp_y = k;
    return k;
}
static int32_t eng_nes(uint32_t inc)           /* the NES's 2A03: two pulses, the triangle, the noise; its mixer */
{
    static const uint16_t NP[16] = {4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068};   /* (NTSC) */
    int32_t k, P, X, y, a, tv;
    uint32_t pw = K.n_pw, t = K.m_len[2] ? (uint32_t)V.c_tim : 0u, nz = K.n_nz, p2 = K.n_p2, tri = K.n_tri, n;
    if (t) {                                    /* TIMBRE: the duty, or one channel alone */
        pw = t <= 4u ? pulse_w((int32_t)t) : 0u;
        if (t >= 5u) { p2 = 0; tri = t == 5u ? (tri ? tri : 1u) : 0u; nz = t == 6u ? 1u : t == 7u ? 2u : 0u; }
    }
    if (EN.csig != chd_sig) chd_take();
    if (EN.cp2) p2 = 1u;                        /* (a chord: pulse 2 the second key, the triangle the third) */
    if (EN.ctri) tri = 1u;
    if (inc != EN.qin) {                        /* a new note: its periods (11 bits), the noise's nearest of sixteen */
        uint32_t d, best = 0, be = 0xFFFFFFFFu, tn = inc >> 12;   /* (the noise near 16 x the note, Q16 steps) */
        EN.qin = inc;
        EN.mpos = grid_div(NES_P16, inc, 2048u);   /* (pulse 1's period: SWEEP moves it) */
        EN.qout[0] = NES_P16 / EN.mpos << 4;
        EN.qout[1] = NES_P16 / grid_div(NES_P16, (uint32_t)(((uint64_t)inc * (EN.cp2 ? EN.cmul[1] : K.n_p2mul)) >> 16), 2048u) << 4;
        EN.qout[2] = (NES_P16 >> 1) / grid_div(NES_P16 >> 1, EN.ctri ? (uint32_t)(((uint64_t)inc * EN.cmul[2]) >> 16) : tri == 2u ? inc >> 1 : inc, 2048u) << 4;   /* (32 steps: / 32) */
        for (k = 0; k < 16; k++) { d = NES_N16 / NP[k]; d = d > tn ? d * 16u / (tn | 1u) : tn * 16u / (d | 1u); if (d < be) { be = d; best = (uint32_t)k; } }
        EN.qn = NES_N16 / NP[best];
    }
    if (++EN.ecnt >= 184) {                     /* the frame counter's quarter frame, 240 Hz: DECAY; SWEEP at half */
        EN.ecnt = 0; EN.zcnt++;
        if (K.n_dec && !(EN.zcnt % (uint32_t)(K.n_dec + 1))) for (k = 0; k < 3; k++) if (EN.vol[k]) EN.vol[k]--;
        if (K.n_sw && !(EN.zcnt & 1u) && EN.mpos >= 9u && EN.mpos <= 2048u) {   /* the sweep unit: the period +- itself >> s */
            uint32_t ch = EN.mpos >> (8 - absi(K.n_sw));   /* (down: pulse 1's ones' complement, - ch - 1; a target past
                                                   $7FF mutes the channel, nesdev) */
            EN.mpos = K.n_sw > 0 ? EN.mpos - ch - 1u : EN.mpos + ch;
            EN.qout[0] = EN.mpos >= 9u && EN.mpos <= 2048u ? NES_P16 / EN.mpos << 4 : 0u;
        }
    }
    a = EN.ph[0]; EN.ph[0] = a + EN.qout[0];
    {   /* the pulses through the mixer's curve, then band-limited: each edge a step of the curve's own height (the
           console's DAC bends them before anything filters, so the bend's harmonics fold no more than the edges') */
        uint32_t ek[4], ne = 0, i, j, r, ia[2], aa[2], nc = 0;
        int32_t ev[6], P0 = 0, Pc, ya, yb;     /* (ev: the two amplitudes, then the edges' steps) */
        if (EN.mpos >= 9u && EN.qout[0]) { aa[nc] = (uint32_t)a; ia[nc] = EN.qout[0]; ev[0] = EN.vol[0] << 10; nc++; }   /* (a
                                                   period under 9: silent) */
        if (p2) { aa[nc] = EN.ph[1]; ia[nc] = EN.qout[1]; ev[nc ? 1 : 0] = EN.vol[1] << 10; EN.ph[1] += EN.qout[1]; nc++; }
        for (i = 0; i < nc; i++) {
            int32_t v = ev[i];
            if (!pw || !ia[i]) continue;
            if (aa[i] < pw) P0 += v;
            r = 0u - aa[i]; if (r && r <= ia[i]) { ek[ne] = bl_frac(r, ia[i]); ev[2u + ne] = v; ne++; }
            r = pw - aa[i]; if (r && r <= ia[i]) { ek[ne] = bl_frac(r, ia[i]); ev[2u + ne] = -v; ne++; }
        }
        for (i = 1; i < ne; i++)                /* (in the order they fall) */
            for (j = i; j > 0u && ek[j - 1u] > ek[j]; j--) { uint32_t t = ek[j]; int32_t u = ev[2u + j]; ek[j] = ek[j - 1u]; ev[2u + j] = ev[1u + j]; ek[j - 1u] = t; ev[1u + j] = u; }
        ya = P0 * 6136 / ((8323072 + 100 * P0) >> 10);
        EN.bl[(EN.bn + 8u) & 15u] += ya;
        for (i = 0, Pc = P0; i < ne; i++) {
            Pc += ev[2u + i];
            yb = Pc * 6136 / ((8323072 + 100 * Pc) >> 10);
            bl_step(yb - ya, ek[i]); ya = yb;
        }
        P = bl_take();                          /* (the pulses' share of the mix, band-limited) */
    }
    tv = 0;
    if (tri) { uint32_t st = (EN.ph[2] += EN.qout[2]) >> 27; tv = (int32_t)(st < 16u ? 15u - st : st - 16u); }
    X = tv * 2039;
    if (nz) {                                   /* the LFSR: 15 bits, its tap at 1 or (SHORT) 6 */
        EN.nacc += EN.qn;
        for (n = EN.nacc >> 16; n > 0u; n--) { uint32_t b = (EN.lfsr ^ (EN.lfsr >> (nz == 2u ? 6u : 1u))) & 1u; EN.lfsr = (EN.lfsr >> 1) | (b << 14); }
        EN.nacc &= 0xFFFFu;
        if (!(EN.lfsr & 1u)) X += EN.vol[2] * 1371;
    }
    /* the mixer, as the NES's DACs add (nesdev): pulses 95.88 / (8128 / p + 100), the rest 159.79 / (1 / x + 100) */
    y = P + X * 2560 / ((16777216 + 100 * X) >> 12);
    y = y * 5 >> 1;                             /* (one pulse at 15: about as loud as the other engines) */
    /* its output: high-passes at 90 and 440 Hz and a low-pass at 14 kHz (the NES); the Famicom: 37 Hz and 14 kHz */
    k = y - EN.hp_x; EN.hp_x = y; EN.hp_y = (int32_t)(((int64_t)(EN.hp_y + k) * (K.n_fc ? 32596 : 32351)) >> 15); y = EN.hp_y;
    if (!K.n_fc) { k = y - EN.sz[0]; EN.sz[0] = y; EN.sz[1] = (int32_t)(((int64_t)(EN.sz[1] + k) * 30777) >> 15); y = EN.sz[1]; }
    return EN.sz[2] += (int32_t)(((int64_t)(y - EN.sz[2]) * 28310) >> 15);
}
static int32_t eng_ym(uint32_t inc, uint32_t step)
{
    uint32_t k, s, old, lvl, m = K.y_mix, n, tm = K.m_len[2] ? (uint32_t)V.c_tim : 0u;
    if (tm) m = tm <= 5u ? tm - 1u : 0u;        /* TIMBRE: the mixer, a frame at a time */
    int32_t out = 0;
    uint32_t nch;
    if (EN.csig != chd_sig) chd_take();
    nch = EN.nch ? EN.nch : K.y_nch;            /* (a chord: a tone a key, in place of CHORD) */
    if (inc != EN.qin) {                        /* a new note (or a bend): its tone periods, the noise's, the buzz's */
        EN.qin = inc;
        for (k = 0; k < nch; k++) EN.qout[k] = YM_CLK16 / grid_div(YM_CLK16, k ? (uint32_t)(((uint64_t)inc * (EN.nch ? EN.cmul[k] : K.y_mul[k])) >> 16) : inc, 4095u) << 4;
        n = grid_div((uint32_t)K.y_np * (C4_INC >> 4), inc, 31u);   /* NOISE: its period over the note, whole */
        EN.qn = YM_N16 / n;                     /* (Q16 steps a sample) */
        EN.qout[3] = YM_CLK16 / grid_div(YM_CLK16 >> 4, (uint32_t)(((uint64_t)inc * K.y_bmul) >> 16), 65535u);   /* BUZZER: EP */
    }
    EN.nacc += EN.qn;
    for (n = EN.nacc >> 16; n > 0u; n--) { uint32_t bit = (EN.lfsr ^ (EN.lfsr >> 3)) & 1u; EN.lfsr = (EN.lfsr >> 1) | (bit << 16); }
    EN.nacc &= 0xFFFFu;
    old = EN.eph;
    EN.eph += m >= 3u ? EN.qout[3] : K.y_einc;
    if (EN.eph < old) EN.ecy++;
    old = EN.ph[0];
    if (m == 4u && old + EN.qout[0] < old) { EN.eph = 0; EN.ecy = 0; }   /* SYNCBUZ: the tone restarts the envelope */
    s = EN.eph >> 27;
    switch (K.y_env) {                          /* the eight shapes of the YM's sixteen (32 steps each) */
    case 1: lvl = EN.ecy ? 0u : 31u - s; break;
    case 2: lvl = EN.ecy ? 0u : s; break;
    case 3: lvl = 31u - s; break;
    case 4: lvl = EN.ecy & 1u ? s : 31u - s; break;
    case 5: lvl = EN.ecy ? 31u : 31u - s; break;
    case 6: lvl = s; break;
    case 7: lvl = EN.ecy ? 31u : s; break;
    case 8: lvl = EN.ecy & 1u ? 31u - s : s; break;
    default: lvl = 31u;
    }
    for (k = 0; k < nch; k++) {                 /* each channel: how long its output is on this sample, its resistor */
        uint32_t a0 = EN.ph[k];
        int32_t g, t;
        EN.ph[k] = a0 + EN.qout[k];
        g = YM_G16[lvl] - YM_G16[0];
        if (!k && K.y_sid) { EN.sph += inc + (inc >> 9); if (EN.sph >> 31) g -= (int32_t)(((int64_t)g * K.y_sid) >> 15); }   /* SID: gated near the tone */
        if (!m) { bl_pulse(a0 ^ 0x80000000u, EN.qout[k], 0x80000000u, g); continue; }   /* (TONE: band-limited, the tone
                                                   high for its second half) */
        t = m >= 3u ? 32768 : box_hi(a0 ^ 0x80000000u, EN.qout[k], 0x80000000u);
        if (m == 1u || m == 2u) t = EN.lfsr & 1u ? (m == 1u ? 32768 : t) : 0;
        out += (int32_t)(((int64_t)g * t) >> 15);
    }
    out += bl_take();
    if (K.y_digi) {                             /* the sample, 4 bits, through a volume register */
        int32_t v = eng_smp(&EN.pos, step, 0);
        out += (int32_t)(((int64_t)(YM_G16[((uint32_t)(clampi(v, -32768, 32767) + 32768) >> 12) * 2u + 1u] - YM_G16[0]) * K.y_digi) >> 15);
    }
    /* the three outputs tied together, as on the Atari ST and the MSX: a resistor network, not a sum. Two channels
     * up come out 1.9 x one, not 2 x; it is why the ST's sample players needed their tables (MAME's model) */
    if (out < 0) out = (int32_t)(((out * 16306) >> 15) << 15) / (int32_t)(YM_S0 + YM_G0 + out);   /* (the band-limited
                                                   edges ring a little under 0: the same curve, signed) */
    else out = (int32_t)(((((uint32_t)out * 16306u) >> 15) << 15) / (uint32_t)(YM_S0 + YM_G0 + out));
    out = out * 1749 >> 8;                      /* (one channel at full: as loud as before) */
    EN.lv[0] = (int32_t)lvl;
    return dcblock((int32_t)(((int64_t)out * (EN.nch ? (int32_t)(51800u / nch) : K.y_g)) >> 15), &EN.hp_x, &EN.hp_y);
}
static const uint8_t LOG2F[256] = {   /* (log2(1 + i / 256), Q6: an amplitude to the chip's attenuation) */
    0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11, 12,
    12, 12, 12, 13, 13, 13, 14, 14, 14, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 19, 19, 19, 19, 20, 20,
    20, 21, 21, 21, 21, 22, 22, 22, 23, 23, 23, 23, 24, 24, 24, 25, 25, 25, 25, 26, 26, 26, 26, 27, 27, 27, 28, 28,
    28, 28, 29, 29, 29, 29, 30, 30, 30, 30, 31, 31, 31, 31, 32, 32, 32, 32, 33, 33, 33, 34, 34, 34, 34, 35, 35, 35,
    35, 35, 36, 36, 36, 36, 37, 37, 37, 37, 38, 38, 38, 38, 39, 39, 39, 39, 40, 40, 40, 40, 41, 41, 41, 41, 41, 42,
    42, 42, 42, 43, 43, 43, 43, 43, 44, 44, 44, 44, 45, 45, 45, 45, 45, 46, 46, 46, 46, 47, 47, 47, 47, 47, 48, 48,
    48, 48, 49, 49, 49, 49, 49, 50, 50, 50, 50, 50, 51, 51, 51, 51, 51, 52, 52, 52, 52, 52, 53, 53, 53, 53, 54, 54,
    54, 54, 54, 55, 55, 55, 55, 55, 56, 56, 56, 56, 56, 56, 57, 57, 57, 57, 57, 58, 58, 58, 58, 58, 59, 59, 59, 59,
    59, 60, 60, 60, 60, 60, 61, 61, 61, 61, 61, 61, 62, 62, 62, 62, 62, 63, 63, 63, 63, 63, 63, 64, 64};
static int32_t opn_att(int32_t a)              /* an amplitude (Q15) as attenuation: 64 steps an octave (0.094 dB), 0 .. 1023 */
{
    int32_t p = 14;
    if (a <= 0) return 1023;
    if (a > 32767) a = 32767;
    while (!(a >> p)) p--;
    return clampi(15 * 64 - (p * 64 + LOG2F[((uint32_t)a << (15 - p) >> 7) & 255u]), 0, 1023);
}
static int32_t opn_op(uint32_t ph, int32_t mod, int32_t att)   /* one operator: its phase's top 10 bits plus the
                                                   modulation, the quarter sine as a log, the attenuation added, back
                                                   through 2^x: 14 bits out, as the chip's */
{
    uint32_t p = ((ph >> 22) + (uint32_t)mod) & 1023u, q = p & 255u;
    int32_t lv, o;
    if (p & 256u) q ^= 255u;
    lv = (int32_t)OPN_LOGSIN[q] + (att << 2);
    if (lv >= 13 << 8) return 0;
    o = (int32_t)(((uint32_t)OPN_EXP[(lv & 255) ^ 255] | 0x400u) << 2) >> (lv >> 8);
    return p & 512u ? -o : o;
}
#define OPN_EGINC ((uint32_t)(53267ull * 4294967296ull / 3ull / 44100ull))   /* (the envelope's clock: 53267 / 3 Hz) */
#define OPN_Q20 ((uint32_t)(44100ull * 4294967296ull / 53267ull / 4096ull))  /* (our phase step to the chip's 20-bit one) */
#define OPN_QB ((uint32_t)(53267ull * 4096ull * 65536ull / 44100ull))        /* (and back, Q16) */
static int32_t eng_opn(uint32_t inc, uint32_t step)
{
    static const uint8_t EGP[8][8] = {{0, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 0, 1, 1, 1, 0, 1}, {0, 1, 1, 1, 0, 1, 1, 1}, {0, 1, 1, 1, 1, 1, 1, 1},
                                      {1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 2, 1, 1, 1, 2}, {1, 2, 1, 2, 1, 2, 1, 2}, {1, 2, 2, 2, 1, 2, 2, 2}};
    int32_t y1, y2 = 0, y3 = 0, y4 = 0, fb, out, k, lpm, lam;
    uint32_t a = K.o_alg, o;
    int32_t tl = K.m_len[2] && V.c_tim ? (4 - V.c_tim) * 32 : 0;   /* TIMBRE: the modulators' level, 3 dB a step */
    if (a == 8u) out = (eng_smp(&EN.pos, step, 0) >> 8) * 2;   /* DAC PCM: channel 6, 8 bits, as 9 */
    else {
        if (inc != EN.qin || EN.qdtv != K.o_dtv) {   /* a new note: the nearest its F-NUMBER (11 bits) and BLOCK can play; each
                                                   operator's DETUNE from the chip's DT1 table at its key code */
            static const uint8_t DT1[4][32] = {   /* (in the chip's 20-bit phase steps; YM2612 / YM2151, MAME's fm.c) */
                {0},
                {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8},
                {1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16},
                {2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22}};
            static const uint8_t FK[16] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3};   /* (F-NUMBER's top bits to the key code's) */
            static const int8_t DTS[4] = {0, 2, -2, 1};   /* (each operator's DT, in halves: 0, +DT, -DT, +DT / 2) */
            uint32_t f = (uint32_t)(((uint64_t)inc * OPN_Q20) >> 32), s = 0, b = 0, kc, d, fd, fr;
            EN.qin = inc; EN.qdtv = K.o_dtv;
            while ((f >> s) > 2047u) s++;
            f = (f + (s ? 1u << (s - 1u) : 0u)) >> s << s;
            while (b < 7u && (f << 1 >> b) > 1234u) b++;   /* (the BLOCK and F-NUMBER a driver writes: 617 .. 1234) */
            kc = b * 4u + FK[((f << 1 >> b) >> 7) & 15u];
            fd = K.o_dtv * 3u / 30u; fr = K.o_dtv * 3u % 30u;   /* (DT 10, 20, 30: the chip's DT1 1, 2, 3; between, between) */
            d = K.o_dtv ? (DT1[fd][kc] * (30u - fr) + (fd < 3u ? DT1[fd + 1u][kc] : 0u) * fr) : 0u;   /* (x 30) */
            for (k = 0; k < 4; k++)                 /* (no DETUNE: the step as ever; with it, in 60ths, no 64-bit division) */
                EN.qout[k] = !d ? (uint32_t)(((uint64_t)f * OPN_QB) >> 16)
                                : (uint32_t)(((uint64_t)(uint32_t)((int32_t)f * 60 + DTS[k] * (int32_t)d) * (OPN_QB / 60u)) >> 16);
        }
        if ((EN.egacc += OPN_EGINC) < OPN_EGINC) {   /* the envelope's clock: the modulators' DECAY (D1R), or SSG-EG */
            uint32_t r = K.o_dr, c = ++EN.egcnt, d = 0;
            if (r && r < 48u) { uint32_t sh = 11u - (r >> 2); if (!(c & ((1u << sh) - 1u))) d = EGP[r & 3u][(c >> sh) & 7u]; }
            else if (r) d = (uint32_t)EGP[4u + (r & 3u)][c & 7u] << (r >= 60u ? 3u : (r >> 2) - 12u);
            for (k = 0; k < 4; k++) {
                if (OPN_CAR[a] >> k & 1u) continue;
                if (K.o_ssg) {                  /* SSG-EG: the attenuation ramps, in dB, as the shape goes */
                    uint32_t s = EN.sph >> 17, v;
                    switch (K.o_ssg) {
                    case 1: v = 32767u - s; break;
                    case 2: v = EN.ecy ? 0u : 32767u - s; break;
                    case 3: v = EN.ecy & 1u ? s : 32767u - s; break;
                    case 4: v = EN.ecy ? 32767u : 32767u - s; break;
                    case 5: v = s; break;
                    case 6: v = EN.ecy ? 32767u : s; break;
                    case 7: v = EN.ecy & 1u ? 32767u - s : s; break;
                    default: v = EN.ecy ? 0u : s;
                    }
                    EN.men[k] = (int32_t)((32767u - v) >> 5);
                } else if ((EN.men[k] += (int32_t)d) > 1023) EN.men[k] = 1023;
            }
        }
        if (K.o_ssg) { o = EN.sph; EN.sph += K.o_sinc; if (EN.sph < o) EN.ecy++; }
        fb = K.o_fb ? (EN.o1 + EN.o2) >> (10 - K.o_fb) : 0;   /* (FEEDBACK 7: 4 pi, as the chip's) */
        {                                       /* CHIP LFO: 128 steps a turn; PM in the 32 it takes (a stepped triangle, +-8),
                                                   AM a triangle 0..126 on the carriers (inverted, as the chip's) */
            uint32_t s7;
            int32_t t;
            EN.lfa += K.o_linc;
            s7 = EN.lfa >> 25;
            t = (int32_t)(s7 >> 2 & 31u); t = t < 8 ? t : t < 16 ? 16 - t : t < 24 ? 16 - t : t - 32;
            lpm = K.o_linc ? 65536 + t * K.o_pmc : 65536;
            lam = K.o_linc && K.o_ams ? (int32_t)((s7 < 64u ? 126u - s7 * 2u : (s7 - 64u) * 2u) >> (K.o_ams - 1u)) : 0;
        }
#define OP(k, mod) opn_op(EN.ph[k] += (uint32_t)(((uint64_t)EN.qout[k] * (uint32_t)(((uint64_t)K.o_mul[k] * (uint32_t)lpm) >> 16)) >> 16), (mod), \
                          OPN_CAR[a] >> (k) & 1u ? clampi(EN.catt + lam, 0, 1023) : clampi(EN.men[k] + K.o_tl + tl, 0, 1023))
        y1 = OP(0, fb);
        switch (a) {                            /* (a modulator's 14 bits, halved, turns the phase: up to 4 turns) */
        case 0: y2 = OP(1, y1 >> 1); y3 = OP(2, y2 >> 1); out = OP(3, y3 >> 1) >> 5; break;
        case 1: y2 = OP(1, 0); y3 = OP(2, (y1 + y2) >> 1); out = OP(3, y3 >> 1) >> 5; break;
        case 2: y2 = OP(1, 0); y3 = OP(2, y2 >> 1); out = OP(3, (y1 + y3) >> 1) >> 5; break;
        case 3: y2 = OP(1, y1 >> 1); y3 = OP(2, 0); out = OP(3, (y2 + y3) >> 1) >> 5; break;
        case 4: y2 = OP(1, y1 >> 1); y3 = OP(2, 0); y4 = OP(3, y3 >> 1); out = (y2 >> 5) + (y4 >> 5); break;
        case 5: out = (OP(1, y1 >> 1) >> 5) + (OP(2, y1 >> 1) >> 5) + (OP(3, y1 >> 1) >> 5); break;
        case 6: y2 = OP(1, y1 >> 1); out = (y2 >> 5) + (OP(2, 0) >> 5) + (OP(3, 0) >> 5); break;
        default: out = (y1 >> 5) + (OP(1, 0) >> 5) + (OP(2, 0) >> 5) + (OP(3, 0) >> 5);
        }
#undef OP
        EN.o2 = EN.o1; EN.o1 = y1;
        for (k = 0; k < 4; k++) EN.lv[k] = (1023 - EN.men[k]) * 32;
    }
    out = clampi(out, -256, 255);               /* the channel's 9 bits into the discrete YM2612's DAC: +4 steps when 0 or
                                                   up, -3 when below (Genesis Plus GX's measured "ladder"): a gap of 7 at
                                                   the zero crossing, the grit of quiet notes and fades. Centred (+-3.5:
                                                   the console's output capacitor takes the half step of DC) */
    out = (out * 2 + (out >= 0 ? 7 : -7)) * 63;
    return EN.lp += (int32_t)(((int64_t)(out - EN.lp) * MD_LP) >> 15);   /* the Mega Drive's own low-pass after it (model 1) */
}
/* The S-DSP's own arithmetic (from snes_spc 0.9.0, SPC_DSP.cpp, (C) 2007 Shay Green, LGPL-2.1-or-later: the table and
 * the formulas, bit for bit): its Gaussian kernel, read from the SNES, and the BRR decoder's four filters. The encoder
 * is ours: each 16-sample block tried with the four filters, the smallest shift that fits each, the one that comes back
 * nearest kept (GRIT: coarser shifts) */
static const int16_t SPC_GAUSS[512] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3,
    3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11, 12, 12, 13, 13, 14,
    14, 15, 15, 15, 16, 16, 17, 17, 18, 19, 19, 20, 20, 21, 21, 22, 23, 23, 24, 24, 25, 26, 27, 27, 28, 29, 29, 30,
    31, 32, 32, 33, 34, 35, 36, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56,
    58, 59, 60, 61, 62, 64, 65, 66, 67, 69, 70, 71, 73, 74, 76, 77, 78, 80, 81, 83, 84, 86, 87, 89, 90, 92, 94, 95,
    97, 99, 100, 102, 104, 106, 107, 109, 111, 113, 115, 117, 118, 120, 122, 124, 126, 128, 130, 132, 134, 137, 139,
    141, 143, 145, 147, 150, 152, 154, 156, 159, 161, 163, 166, 168, 171, 173, 175, 178, 180, 183, 186, 188, 191,
    193, 196, 199, 201, 204, 207, 210, 212, 215, 218, 221, 224, 227, 230, 233, 236, 239, 242, 245, 248, 251, 254,
    257, 260, 263, 267, 270, 273, 276, 280, 283, 286, 290, 293, 297, 300, 304, 307, 311, 314, 318, 321, 325, 328,
    332, 336, 339, 343, 347, 351, 354, 358, 362, 366, 370, 374, 378, 381, 385, 389, 393, 397, 401, 405, 410, 414,
    418, 422, 426, 430, 434, 439, 443, 447, 451, 456, 460, 464, 469, 473, 477, 482, 486, 491, 495, 499, 504, 508,
    513, 517, 522, 527, 531, 536, 540, 545, 550, 554, 559, 563, 568, 573, 577, 582, 587, 592, 596, 601, 606, 611,
    615, 620, 625, 630, 635, 640, 644, 649, 654, 659, 664, 669, 674, 678, 683, 688, 693, 698, 703, 708, 713, 718,
    723, 728, 732, 737, 742, 747, 752, 757, 762, 767, 772, 777, 782, 787, 792, 797, 802, 806, 811, 816, 821, 826,
    831, 836, 841, 846, 851, 855, 860, 865, 870, 875, 880, 884, 889, 894, 899, 904, 908, 913, 918, 923, 927, 932,
    937, 941, 946, 951, 955, 960, 965, 969, 974, 978, 983, 988, 992, 997, 1001, 1005, 1010, 1014, 1019, 1023, 1027,
    1032, 1036, 1040, 1045, 1049, 1053, 1057, 1061, 1066, 1070, 1074, 1078, 1082, 1086, 1090, 1094, 1098, 1102, 1106,
    1109, 1113, 1117, 1121, 1125, 1128, 1132, 1136, 1139, 1143, 1146, 1150, 1153, 1157, 1160, 1164, 1167, 1170, 1174,
    1177, 1180, 1183, 1186, 1190, 1193, 1196, 1199, 1202, 1205, 1207, 1210, 1213, 1216, 1219, 1221, 1224, 1227, 1229,
    1232, 1234, 1237, 1239, 1241, 1244, 1246, 1248, 1251, 1253, 1255, 1257, 1259, 1261, 1263, 1265, 1267, 1269, 1270,
    1272, 1274, 1275, 1277, 1279, 1280, 1282, 1283, 1284, 1286, 1287, 1288, 1290, 1291, 1292, 1293, 1294, 1295, 1296,
    1297, 1297, 1298, 1299, 1300, 1300, 1301, 1302, 1302, 1303, 1303, 1303, 1304, 1304, 1304, 1304, 1304, 1305, 1305};
static int32_t spc_gauss(const int32_t *h, int32_t t)   /* the four last samples (h[3] the oldest), between h[2] and h[1] at t (Q15) */
{
    int32_t d = t >> 7, o;
    o = (SPC_GAUSS[255 - d] * h[3]) >> 11;
    o += (SPC_GAUSS[511 - d] * h[2]) >> 11;
    o += (SPC_GAUSS[256 + d] * h[1]) >> 11;
    o = (int16_t)o;
    o += (SPC_GAUSS[d] * h[0]) >> 11;
    return clampi(o, -32768, 32767) & ~1;
}
static int32_t brr_pred(int32_t f, int32_t p1, int32_t p2)   /* the filter's part, from the last two (p2 already halved) */
{
    int32_t s = 0;
    if (f >= 2) { s = p1 - p2; s += f == 2 ? (p2 >> 4) + ((p1 * -3) >> 6) : ((p1 * -13) >> 7) + ((p2 * 3) >> 4); }
    else if (f) s = (p1 >> 1) + ((-p1) >> 5);
    return s;
}
static void brr_block(const int32_t *in, int32_t *out, int32_t *q1, int32_t *q2, int32_t grit)   /* 16 samples coded and
                                                   decoded as the S-DSP would play them; q1, q2: the last two out */
{
    int32_t f, k, best = 0x7FFFFFFF, bf = 0, bsh = 0;
    for (f = 0; f < 4; f++) {                   /* each filter: its shift from the open-loop residue, then the error */
        int32_t m = 0, sh = 0, p1 = *q1, p2 = *q2, e = 0;
        for (k = 0; k < 16; k++) { int32_t r = absi((in[k] >> 1) - brr_pred(f, p1, p2 >> 1)); if (r > m) m = r; p2 = p1; p1 = in[k]; }
        while (sh < 12 && (m * 2 >> sh) > 7) sh++;
        sh = clampi(sh + grit, 0, 12);
        p1 = *q1; p2 = *q2;
        for (k = 0; k < 16 && e < best; k++) {
            int32_t pr = brr_pred(f, p1, p2 >> 1), n = clampi((((in[k] >> 1) - pr) * 2 + (sh ? 1 << (sh - 1) : 0)) >> sh, -8, 7);
            int32_t v = (int16_t)(clampi(((n * (1 << sh)) >> 1) + pr, -32768, 32767) * 2);
            e += absi(in[k] - v) >> 4;
            p2 = p1; p1 = v;
        }
        if (e < best) { best = e; bf = f; bsh = sh; }
    }
    for (k = 0; k < 16; k++) {                  /* the one kept, decoded */
        int32_t pr = brr_pred(bf, *q1, *q2 >> 1), n = clampi((((in[k] >> 1) - pr) * 2 + (bsh ? 1 << (bsh - 1) : 0)) >> bsh, -8, 7);
        out[k] = (int16_t)(clampi(((n * (1 << bsh)) >> 1) + pr, -32768, 32767) * 2);
        *q2 = *q1; *q1 = out[k];
    }
}
static int32_t eng_spc(uint32_t inc, uint32_t step)
{
    int32_t y, t, k;
    if (K.s_pm) { EN.mph += inc >> 1; step += (uint32_t)(int32_t)(((int64_t)step * isin(EN.mph) * K.s_pm) >> 31); }   /* PMON */
    EN.dacc += step;
    while (EN.dacc >= K.s_d) {                  /* each stored sample (SRC RATE) through the BRR coder, 16 at a time */
        int32_t x = eng_smp(&EN.pos, K.s_d, 0);
        EN.dacc -= K.s_d;
        EN.bh[3] = EN.bh[2]; EN.bh[2] = EN.bh[1]; EN.bh[1] = EN.bh[0]; EN.bh[0] = EN.bout[EN.bi];
        EN.bin[EN.bi] = x;
        if (++EN.bi >= 16u) { brr_block(EN.bin, EN.bout, &EN.bprev, &EN.bprev2, (int32_t)K.s_brr); EN.bi = 0; }   /* (BRR:
                                                   the best of the four filters, GRIT coarser) */
    }
    if ((EN.tk += SNES_TICK) < SNES_TICK) {     /* the DSP's own clock, 32 kHz: a sample read, the echo turned, held */
        t = (int32_t)(((uint64_t)EN.dacc * K.s_rinv) >> 16);   /* (between two stored samples, Q15) */
        y = spc_gauss(EN.bh, t);                /* the S-DSP's Gaussian, its own table */
        if (K.s_ev) {                           /* the echo: its line (16 ms a step), its FIR on what comes back, the
                                                   feedback, rounded as the DSP rounds */
            int32_t e = 0;
            const int8_t *c = SPC_FIR[K.s_fir];
            for (k = 7; k > 0; k--) EN.fir[k] = EN.fir[k - 1];
            EN.fir[0] = em_buf[(EN.w - K.s_ed) & (EM_N - 1u)];
            for (k = 7; k > 0; k--) e += (EN.fir[k] * c[7 - k]) >> 7;   /* (FIR 0 the oldest; seven taps that wrap at 16
                                                   bits, the last one clamped) */
            e = (int16_t)e;
            e = clampi(e + ((EN.fir[0] * c[7]) >> 7), -32768, 32767) & ~1;
            em_buf[EN.w] = clampi(y + (int32_t)(((int64_t)e * K.s_fb) >> 15), -32768, 32767) & ~1;
            EN.w = (EN.w + 1u) & (EM_N - 1u);
            y = clampi(y + (int32_t)(((int64_t)e * K.s_ev) >> 15), -32768, 32767);
        }
        EN.held = y;
    }
    return snes_lp(EN.sz, EN.held);
}
static int32_t eng_scsp(uint32_t inc, uint32_t step)
{
    int32_t tri, m = 0, y, d;
    uint32_t mi;
    EN.lph += K.sc_linc;                         /* the LFO, a triangle: PLFO the pitch, ALFO the level */
    tri = (int32_t)((EN.lph >> 31 ? ~EN.lph : EN.lph) >> 15) - 32768;
    if (K.sc_pl) { int32_t dv = (tri * K.sc_pl) >> 15; step += (uint32_t)(int32_t)(((int64_t)step * dv) >> 16); inc += (uint32_t)(int32_t)(((int64_t)inc * dv) >> 16); }
    mi = (uint32_t)(((uint64_t)inc * K.sc_fmr) >> 16);
    switch (K.sc_fms) {                          /* the modulator: any wave (FM SRC) */
    case 1: m = isin(EN.mph += mi); break;
    case 2: m = (int32_t)((EN.mph += mi) >> 16) - 32768; break;
    case 3: m = (EN.mph += mi) >> 31 ? 32767 : -32767; break;
    case 4: m = (int32_t)(xrand(&rng_isr) >> 17) - 16384; break;
    case 5: m = eng_smp(&EN.mpos, (uint32_t)(((uint64_t)step * K.sc_fmr) >> 16), 0); break;
    default: break;
    }
    if (smp_len >= 256u && !smp_busy) y = eng_smp(&EN.pos, step, (m * K.sc_fmd) >> 3);   /* (16-bit PCM; FM DEPTH: samples) */
    else y = isin((EN.ph[0] += inc) + ((uint32_t)((m * K.sc_fmd) >> 15) << 26));
    if (K.sc_al) y = (int32_t)(((int64_t)y * (32768 - (int32_t)(((int64_t)(tri + 32768) * K.sc_al) >> 16))) >> 15);
    switch (K.sc_dsp) {                          /* the DSP's program, on its own short line */
    case 1: case 2: case 4: {                   /* CHORUS, FLANGER, UNDER WATER: a moving tap */
        static const int16_t D0[5] = {0, 660, 150, 0, 320}, DD[5] = {0, 220, 120, 0, 140};
        uint32_t dp, i0;
        int32_t a, b, fr, wet;
        EN.dph += K.sc_dinc;
        dp = (uint32_t)(D0[K.sc_dsp] * 256 + ((isin(EN.dph) * DD[K.sc_dsp]) >> 7));
        i0 = (EN.sw - (dp >> 8)) & (DSP_N - 1u); fr = (int32_t)(dp & 255u);
        a = dsp_buf[i0]; b = dsp_buf[(i0 - 1u) & (DSP_N - 1u)];
        wet = a + (((b - a) * fr) >> 8);
        if (K.sc_dsp == 4) { EN.lp += (int32_t)(((int64_t)(y - EN.lp) * 2400) >> 15); y = EN.lp; }   /* (under water: ~600 Hz) */
        dsp_buf[EN.sw] = sat16(y + (K.sc_dsp == 2 ? wet * 5 >> 3 : 0));
        y = (y + wet) * 5 >> 3;
        break;
    }
    case 3:                                     /* MULTITAP: 47, 71, 89 ms, the last fed back */
        d = dsp_buf[(EN.sw - 3925u) & (DSP_N - 1u)];
        dsp_buf[EN.sw] = sat16(y + (d * 11 >> 5));
        y += (dsp_buf[(EN.sw - 2073u) & (DSP_N - 1u)] >> 1) + (dsp_buf[(EN.sw - 3131u) & (DSP_N - 1u)] * 11 >> 5) + (d >> 2);
        break;
    default: break;
    }
    EN.sw = (EN.sw + 1u) & (DSP_N - 1u);
    return y;
}
static int32_t __attribute__((noinline)) eng_tick(uint32_t ratio)
{
    uint32_t inc = (uint32_t)(((uint64_t)C4_INC * ratio) >> 16), step = ratio >> 5;
    switch (K.eng) {
    case 1: return eng_ym(inc, step);
    case 2: return eng_opn(inc, step);
    case 3: return eng_spc(inc, step);
    case 4: return eng_scsp(inc, step);
    case 6: return eng_nes(inc);
    default: return eng_dmg(inc);
    }
}
