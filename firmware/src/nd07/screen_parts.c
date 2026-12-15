/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the solids, the chips at work, the update and the start screens.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== the solids (OTT, REVERB) */
static void solid(int32_t kind, int32_t cx, int32_t base, int32_t h, uint16_t c, uint16_t back)   /* wireframe: 0 cylinder,
                                                   1 prism, 2 pyramid; h tall, standing on base, the hidden edges dim */
{
    int32_t rx = 16, ry = 5, k, top = base - h;
    if (h < 2) h = 2;
    if (kind == 0) {
        int32_t px = 0, py = 0, qx = 0, qy = 0;
        for (k = 0; k <= 24; k++) {
            uint32_t a = (uint32_t)k * (0xFFFFFFFFu / 24u);
            int32_t x = cx + (rx * isin(a + 0x40000000u) >> 15), y = (ry * isin(a) >> 15);
            if (k) { cv_line(px, top + py, x, top + y, c); cv_line(qx, base + qy, x, base + y, y < 0 || py < 0 ? back : c); }
            px = x; py = y; qx = x; qy = y;
        }
        cv_line(cx - rx, top, cx - rx, base, c); cv_line(cx + rx, top, cx + rx, base, c);
    } else if (kind == 1) {
        int32_t dx = 7, dy = 5, w = 12;
        cv_frame(cx - w - dx / 2, top + dy, 2 * w, h - dy + 1, c);
        cv_line(cx - w - dx / 2, top + dy, cx - w + dx / 2, top, c); cv_line(cx + w - dx / 2, top + dy, cx + w + dx / 2, top, c);
        cv_line(cx - w + dx / 2, top, cx + w + dx / 2, top, c);
        cv_line(cx + w + dx / 2, top, cx + w + dx / 2, base - dy, c); cv_line(cx + w - dx / 2, base, cx + w + dx / 2, base - dy, c);
        cv_line(cx - w + dx / 2, top, cx - w + dx / 2, base - dy, back); cv_line(cx - w + dx / 2, base - dy, cx + w + dx / 2, base - dy, back);
        cv_line(cx - w - dx / 2, base, cx - w + dx / 2, base - dy, back);
    } else {
        int32_t w = 15, dy = 5;
        cv_line(cx - w, base, cx + w - 6, base, c); cv_line(cx + w - 6, base, cx + w, base - dy, c);
        cv_line(cx - w, base, cx - w + 6, base - dy, back); cv_line(cx - w + 6, base - dy, cx + w, base - dy, back);
        cv_line(cx, top, cx - w, base, c); cv_line(cx, top, cx + w - 6, base, c); cv_line(cx, top, cx + w, base - dy, c);
        cv_line(cx, top, cx - w + 6, base - dy, back);
    }
}
static void vis_chips(const theme_t *th)       /* ENGINE C: the PRINT, the engine's own DAC as a part on a board, its
                                                   pins busy with the sound; the sound as it comes out of it (steps,
                                                   the DAC's levels as a ruler) */
{
    char s[40], t[16];
    int32_t i, k;
    static const char *const DEP[NENG] = {"", "LOG DAC", "9-BIT DAC", "BRR 4-BIT", "LINEAR PCM", "4-BIT WAVE", "7-BIT DELTA"};
    int32_t m = ENG_G, on = m && P[P_EMIX], qfp = m >= 3, np = qfp ? 8 : m == 1 ? 10 : 8, mx = 2600, px = 0, py = 0;
    uint16_t cb = on ? th->acc : C_MUTE, cl = on ? th->cyan : C_DK;
    uint32_t q;
    cv_text(8, 5 - FONT_A_CAP, &FONT_A, m ? (on ? "PRINTED THROUGH ITS DAC" : "PRINT: OFF") : "ND07: NO CHIP TO PRINT", on ? C_TXT : C_MUTE);
    if (m) { fmt_hz(t, emu_rate(m, P[P_ERATE] * 256)); cv_text_fit(160, 0, 74, t, on ? th->cyan : C_MUTE, 2); }
    if (!m) {                               /* an empty socket */
        for (k = 0; k < 8; k++) { cv_rect(26, 24 + k * 7, 5, 2, C_DK); cv_rect(65, 24 + k * 7, 5, 2, C_DK); }
        vk_dash(32, 20, 64, 20, C_MUTE); vk_dash(32, 76, 64, 76, C_MUTE); vk_dash(32, 20, 32, 76, C_MUTE); vk_dash(64, 20, 64, 76, C_MUTE);
    } else if (qfp) {                       /* a square part, pins on four sides, pin 1 marked */
        cv_frame(24, 22, 48, 48, cb);
        for (k = 0; k < np; k++) {
            int32_t o = 26 + k * 6, lit = on && fx_lv > 20 && ((k + (int32_t)(fm1_ms >> 6)) % 5) == 0;
            uint16_t c = lit ? C_TXT : cl;
            cv_rect(o, 18, 2, 4, c); cv_rect(o, 70, 2, 4, c); cv_rect(20, o - 2, 4, 2, lit ? cl : c); cv_rect(72, o - 2, 4, 2, c);
        }
        vk_circ(30, 28, 2, cb);
        cv_text(48 - text_w(&FONT_A, E_EMU[m]) / 2, 42 - FONT_A_CAP, &FONT_A, E_EMU[m], cb);
    } else {                                /* a DIP: two rows of pins, the notch */
        cv_frame(22, 18, 52, 62, cb);
        vk_ell(48, 18, 5, 5, 0, 0x80000000u, 8, cb);
        for (k = 0; k < np; k++) {
            int32_t y = 22 + k * 54 / (np - 1), lit = on && fx_lv > 20 && ((k + (int32_t)(fm1_ms >> 6)) % 4) == 0;
            cv_rect(16, y, 6, 2, lit ? C_TXT : cl); cv_rect(74, y, 6, 2, lit ? C_TXT : cl);
        }
        cv_text(48 - text_w(&FONT_A, E_EMU[m]) / 2, 45 - FONT_A_CAP, &FONT_A, E_EMU[m], cb);
    }
    s[0] = 0; cat(s, DEP[m]);
    if (m == 2 || m == 4) { fmt_num(t, K.em_bits, 0); s[0] = 0; cat(s, t); cat(s, m == 2 ? "-BIT LADDER" : "-BIT PCM"); }
    if (m == 1) { fmt_num(t, K.em_n, 0); s[0] = 0; cat(s, t); cat(s, " LOG STEPS"); }
    if (m == 5) { fmt_num(t, 16 >> K.em_sh, 0); s[0] = 0; cat(s, t); cat(s, " LEVELS"); }
    if (m) cv_text(48 - text_w(&FONT_A, s) / 2, 86 - FONT_A_CAP, &FONT_A, s, on ? C_TXT : C_MUTE);
    vk_crop(104, 18, 130, 72, C_MUTE);      /* the output, as stepped as the chip leaves it */
    for (i = 0; i < 256; i++) if (absi(fx_s[i]) > mx) mx = absi(fx_s[i]);
    if (m == 1) for (q = 0; q < K.em_n; q++) cv_rect(106, 86 - K.em_lv[q] * 66 / 65535, q & 3u ? 2 : 4, 1, th->mut);   /* (its log steps: a ruler) */
    if (m == 5) for (q = 0; q < 16u; q += 1u << K.em_sh) cv_rect(106, 86 - (int32_t)q * 66 / 15, 3, 1, th->mut);
    if (m == 3) { int32_t bl = (int32_t)(16u * 22050u / (emu_rate(3, P[P_ERATE] * 256) + 1u)); for (k = 110; k < 232 && bl > 3; k += bl) vk_dash(k, 22, k, 86, C_DK); }   /* (BRR blocks) */
    for (i = 0; i < 120; i++) {
        int32_t x = 112 + i, y = 54 - fx_s[136 + i] * 30 / mx;
        if (m == 5) { if (!(i & 1)) cv_rect(x, y & ~1, 2, 2, cl); }   /* (the Game Boy: chunky LCD pixels) */
        else if (i && (m == 1 || m == 2)) { cv_line(px, py, x, py, cl); cv_line(x, py, x, y, cl); }
        else if (i) cv_line(px, py, x, y, cl);
        px = x; py = y;
    }
    }
static void vis_engine(const theme_t *th)      /* 01 ENGINE A, B: the chip at work, drawn as its manual drew it */
{
    char s[40], t[16];
    int32_t g = ENG_G, i, k, play = tm_awake;
    uint16_t ca = th->acc, cc = th->cyan, cm = th->mut;
    cv_text(8, 5 - FONT_A_CAP, &FONT_A, ENG_HOST[g], C_MUTE);   /* (the chip itself: K1's value) */
    switch (g) {
    case 1: {                                   /* YM2149: A B C, each tone / noise and its level; the envelope's shape */
        static const char *const MX[5] = {"T", "N", "T+N", "BZ", "SYNC"};
        int32_t env = K.y_env, lv = env ? clampi(EN.lv[0], 0, 31) : 31, px = 0, py = 0, cy = 0;
        for (k = 0; k < 3; k++) {
            int32_t on = k < (int32_t)(EN.nch ? EN.nch : K.y_nch), h = on && play ? (int32_t)YM_LOG[lv] * 50 / 32767 : 0, x = 10 + k * 30;
            cv_frame(x, 30, 22, 54, on ? cc : C_DK);
            if (h) cv_rect(x + 3, 81 - h, 16, h, k ? cc : ca);
            s[0] = (char)('A' + k); s[1] = 0;
            cv_text(x + 8, 18 - FONT_A_CAP, &FONT_A, s, on ? C_TXT : C_MUTE);
            cv_text(x + 11 - text_w(&FONT_A, on ? MX[K.y_mix % 5] : "-") / 2, 92 - FONT_A_CAP, &FONT_A, on ? MX[K.y_mix % 5] : "-", on ? cm : C_DK);
        }
        for (i = 0; i < 64; i++) {              /* two cycles of the 32 steps */
            uint32_t st = (uint32_t)i & 31u, c = (uint32_t)i >> 5, l;
            switch (env) {
            case 1: l = c ? 0u : 31u - st; break;   case 2: l = c ? 0u : st; break;
            case 3: l = 31u - st; break;            case 4: l = c & 1u ? st : 31u - st; break;
            case 5: l = c ? 31u : 31u - st; break;  case 6: l = st; break;
            case 7: l = c ? 31u : st; break;        case 8: l = c & 1u ? 31u - st : st; break;
            default: l = 31u;
            }
            cy = 84 - (int32_t)l * 50 / 31;
            if (i) { cv_line(px, py, 112 + i * 2, py, env ? ca : C_DK); cv_line(112 + i * 2, py, 112 + i * 2, cy, env ? ca : C_DK); }
            px = 112 + i * 2; py = cy;
        }
        cv_text_fit(112, 92, 120, env ? EN_YENV[env] : "NO ENVELOPE", env ? C_TXT : C_MUTE, 2);
        break;
    }
    case 2: {                                   /* YM2612: the algorithm, as Yamaha drew it: four operators, who modulates
                                                   whom, the carriers down to the output; each lit by its envelope */
        static const uint8_t POS[8][4] = {{4, 5, 6, 7}, {0, 8, 5, 6}, {1, 8, 9, 6}, {0, 1, 9, 6}, {0, 1, 8, 9}, {4, 1, 5, 9}, {0, 1, 5, 9}, {4, 5, 6, 7}};
        static const uint8_t EDG[8][3] = {{0x12, 0x23, 0x34}, {0x13, 0x23, 0x34}, {0x14, 0x23, 0x34}, {0x12, 0x24, 0x34}, {0x12, 0x34, 0},
                                          {0x12, 0x13, 0x14}, {0x12, 0, 0}, {0, 0, 0}};
        int32_t a = K.o_alg, bx[4], by[4];
        if (a == 8) {                           /* DAC PCM: channel 6 plays the sample */
            vk_stems(cc, 8, 224, 24, 56);
            cv_text_fit(8, 92, 224, "CH6: 8-BIT PCM, THE SAMPLE", C_TXT, 1);
            break;
        }
        for (k = 0; k < 4; k++) { bx[k] = 14 + (POS[a][k] & 3) * 56; by[k] = 22 + (POS[a][k] >> 2) * 24; }
        for (k = 0; k < 3; k++) if (EDG[a][k]) {
            int32_t f = (EDG[a][k] >> 4) - 1, o = (EDG[a][k] & 15) - 1;
            cv_line(bx[f] + 30, by[f] + 8, bx[o], by[o] + 8, cm);
        }
        for (k = 0; k < 4; k++) {
            int32_t car = OPN_CAR[a] >> k & 1, lv = car ? (play ? 30 : 0) : EN.lv[k] * 30 / 32767;
            uint16_t c = car ? ca : cc;
            if (car) cv_line(bx[k] + 15, by[k] + 16, bx[k] + 15, 86, vk_c(ca, 120));
            cv_frame(bx[k], by[k], 30, 16, c);
            if (lv) cv_rect(bx[k] + 1, by[k] + 1, lv * 28 / 30, 14, vk_c(c, 70));
            s[0] = (char)('1' + k); s[1] = 0;
            cv_text(bx[k] + 12, by[k] + 8 - FONT_A_CAP / 2 - 1, &FONT_A, s, C_TXT);
        }
        if (K.o_fb) {                           /* FEEDBACK: op 1 into itself */
            cv_rect(bx[0] + 6, by[0] - 6, 19, 1, cm); cv_rect(bx[0] + 6, by[0] - 6, 1, 6, cm); cv_rect(bx[0] + 24, by[0] - 6, 1, 6, cm);
        }
        cv_rect(10, 86, 220, 1, vk_c(ca, 120));
        s[0] = 0; cat(s, EN_ALG[a]); cat(s, "  FB "); fmt_num(t, K.o_fb, 0); cat(s, t);
        if (K.o_ssg) { cat(s, "  SSG "); cat(s, EN_SSG[K.o_ssg]); }
        cv_text_fit(8, 92, 224, s, C_TXT, 1);
        break;
    }
    case 3: {                                   /* SPC700: the BRR block being played (16 nibbles), the echo's FIR */
        int32_t m = 1;
        for (k = 0; k < 16; k++) if (absi(EN.bout[k]) > m) m = absi(EN.bout[k]);
        cv_rect(8, 52, 100, 1, C_DK);
        for (k = 0; k < 16; k++) {
            int32_t v = EN.bout[k] * 7 / m * 4;   /* (as 4-bit steps) */
            cv_rect(8 + k * 6, v > 0 ? 52 - v : 52, 5, v ? absi(v) : 1, (uint32_t)k == EN.bi ? C_TXT : cc);
        }
        s[0] = 0; cat(s, "BRR "); cat(s, EN_SRC[clampi(P[P_E1], 0, 4)]);
        cv_text_fit(8, 92, 104, s, C_TXT, 0);
        cv_rect(120, 52, 112, 1, C_DK);
        for (k = 0; k < 8; k++) {
            int32_t v = SPC_FIR[K.s_fir][k] * 30 / 128, x = 124 + k * 14;
            cv_rect(x, v > 0 ? 52 - v : 52, 2, v ? absi(v) : 1, K.s_ev ? ca : C_MUTE);
            vk_circ(x + 1, 52 - v, 2, K.s_ev ? ca : C_MUTE);
        }
        s[0] = 0; cat(s, K.s_ev ? "ECHO " : "FIR "); cat(s, K.s_ev ? "" : EN_FIR[K.s_fir]);
        if (K.s_ev) { fmt_num(t, clampi(P[P_E5], 0, 15) * 16, 0); cat(s, t); cat(s, "ms"); }
        cv_text_fit(116, 92, 118, s, K.s_ev ? C_TXT : C_MUTE, 2);
        break;
    }
    case 4: {                                   /* SCSP: the slot's PCM, the wave that moves its phase, the DSP program */
        int32_t px = 0, py = 0;
        vk_stems(cc, 8, 100, 40, 40);
        if (K.sc_fms) for (i = 0; i <= 100; i++) {   /* the modulator, two cycles */
            uint32_t ph = (uint32_t)i * 85899345u;
            int32_t v = K.sc_fms == 1 ? isin(ph) : K.sc_fms == 2 ? (int32_t)(ph >> 16) - 32768 : K.sc_fms == 3 ? (ph >> 31 ? 32767 : -32767) :
                        K.sc_fms == 4 ? (int32_t)((ph * 2654435761u) >> 16) - 32768 : isin(ph * 3u) / 2 + isin(ph) / 2, y = 26 - v * 8 / 32768;
            if (i) cv_line(8 + px, py, 8 + i, y, ca);
            px = i; py = y;
        }
        s[0] = 0; cat(s, "FM "); cat(s, EN_FMS[K.sc_fms]); if (K.sc_fms) { cat(s, " "); cat(s, EN_FMR[clampi(P[P_E3], 0, 7)]); }
        cv_text_fit(8, 92, 104, s, K.sc_fms ? C_TXT : C_MUTE, 0);
        cv_frame(124, 24, 106, 56, K.sc_dsp ? ca : C_DK);
        cv_text_fit(124, 26, 106, "DSP", C_MUTE, 1);
        switch (K.sc_dsp) {                     /* the program, as a glyph */
        case 1: for (k = 0; k < 2; k++) for (i = 0; i < 80; i++) cv_pset(138 + i, 54 + k * 8 + (isin((uint32_t)i * 53687091u + (uint32_t)k * 0x40000000u + EN.dph) >> 13), cc); break;
        case 2: for (k = 0; k < 10; k++) cv_rect(136 + k * 8 + (isin(EN.dph) >> 13), 42, 1, 30 - k * 2, cc); break;
        case 3: for (k = 0; k < 4; k++) cv_rect(140 + k * 22, 70 - (30 >> k), 3, 30 >> k, cc); break;
        case 4: for (k = 0; k < 6; k++) vk_circ(140 + k * 14, 70 - (int32_t)((fm1_ms / 30u + (uint32_t)k * 37u) % 34u), 2 + k % 3, cc); break;
        default: cv_text_fit(124, 52, 106, "OFF", C_MUTE, 1);
        }
        if (K.sc_dsp) cv_text_fit(124, 92, 108, EN_DSP[K.sc_dsp], C_TXT, 2);
        break;
    }
    case 5: {                                   /* DMG: the four channels' volumes (LCD segments), the wave RAM */
        static const char *const CN[4] = {"P1", "P2", "WV", "NS"};
        for (k = 0; k < 4; k++) {
            int32_t on = k == 0 ? 1 : k == 1 ? K.d_p2 || EN.cp2 : k == 2 ? (K.d_wave && K.d_wsh < 4u) || EN.cwav : K.d_nvol != 0;
            int32_t v = !play || !on ? 0 : k == 3 ? EN.vol[2] : k == 2 ? 15 >> K.d_wsh : EN.vol[k], x = 8 + k * 24;
            for (i = 0; i < 15; i++) cv_rect(x, 82 - i * 4, 16, 3, i < v ? (k == 3 ? cm : cc) : on ? RGB(24, 30, 24) : RGB(16, 16, 18));
            cv_text(x + 8 - text_w(&FONT_A, CN[k]) / 2, 92 - FONT_A_CAP, &FONT_A, CN[k], on ? C_TXT : C_MUTE);
        }
        if (K.d_wave) for (i = 0; i < 32; i++) {   /* 32 nibbles */
            int32_t v = DMG_W[K.d_wave - 1u][i], x = 108 + i * 4;
            cv_rect(x, 82 - v * 4, 3, v * 4 + 1, (uint32_t)i == (EN.ph[2] >> 27) && play ? C_TXT : ca);
        } else for (i = 0; i < 32; i++) {       /* no wave: the pulse's duty */
            int32_t hi = (uint32_t)i * 0x08000000u < K.d_pw;
            cv_rect(108 + i * 4, hi ? 34 : 80, 4, 2, ca);
            if (i && hi != ((uint32_t)(i - 1) * 0x08000000u < K.d_pw)) cv_rect(108 + i * 4, 34, 1, 48, ca);
        }
        cv_text_fit(108, 92, 126, K.d_wave ? EN_DWAV[K.d_wave] : EN_DUTY[K.d_vol ? clampi(P[P_E1], 0, 4) : 0], C_TXT, 2);
        break;
    }
    case 6: {                                   /* 2A03: its four channels as level bars; the triangle's 32 steps and the
                                                   pulse's duty, each in its own line */
        static const char *const CN[4] = {"P1", "P2", "TRI", "NS"};
        for (k = 0; k < 4; k++) {
            int32_t on = k == 0 ? K.n_pw != 0 : k == 1 ? (K.n_p2 || EN.cp2) && K.n_pw : k == 2 ? K.n_tri || EN.ctri : K.n_nz != 0;
            int32_t v = !play || !on ? 0 : k == 2 ? 15 : EN.vol[k == 3 ? 2 : k], x = 8 + k * 24;
            for (i = 0; i < 15; i++) cv_rect(x, 82 - i * 4, 16, 3, i < v ? (k == 3 ? cm : k == 2 ? ca : cc) : on ? RGB(30, 22, 22) : RGB(16, 16, 18));
            cv_text(x + 8 - text_w(&FONT_A, CN[k]) / 2, 92 - FONT_A_CAP, &FONT_A, CN[k], on ? C_TXT : C_MUTE);
        }
        for (i = 0; i < 32; i++) {              /* the triangle: 15 .. 0 .. 15, four bits */
            int32_t v = i < 16 ? 15 - i : i - 16;
            cv_rect(108 + i * 4, 58 - v * 2, 3, 2, K.n_tri ? ((uint32_t)i == (EN.ph[2] >> 27) && play ? C_TXT : ca) : C_DK);
        }
        for (i = 0; i < 32; i++) {              /* the pulse's duty */
            int32_t hi = (uint32_t)i * 0x08000000u < K.n_pw;
            cv_rect(108 + i * 4, hi ? 66 : 80, 4, 2, K.n_pw ? cc : C_DK);
            if (i && hi != ((uint32_t)(i - 1) * 0x08000000u < K.n_pw)) cv_rect(108 + i * 4, 66, 1, 16, K.n_pw ? cc : C_DK);
        }
        cv_text_fit(108, 92, 126, K.n_fc ? "FAMICOM 37 Hz" : "NES 90 + 440 Hz", C_MUTE, 2);
        break;
    }
    default: {                                  /* ND07: no chip; 03 makes the sound: its wave (or its sample), as it is */
        int32_t md = P[P_MODE], px = 0, py = 0;
        if (md != 1) for (i = 0; i <= 112; i++) {
            int32_t y = 56 - wave_shape((uint32_t)P[P_WAVE], (uint32_t)i * 76056990u, P[P_COLOR] * 327) * 26 / 32767;
            if (i) cv_line(8 + px * 2, py, 8 + i * 2, y, ca);
            px = i; py = y;
        }
        s[0] = 0; cat(s, E_MODE[clampi(md, 0, 2)]); cat(s, "  ");
        if (md != 1) cat(s, E_WAVE[clampi(P[P_WAVE], 0, NWAVE - 1)]);
        if (md == 2) cat(s, " + ");
        if (md != 0) { slot_name(t, (uint32_t)P[P_SLOT]); cat(s, t); }
        cv_text_fit(8, 92, 224, s, md == 1 ? cc : C_TXT, 1);
        break;
    }
    }
}
/* ---- the update (platform.c's ota_show, while the installer reads the package and before the loader takes over):
 * the monolith filling step by step, the five steps listed, what not to do; a failure in orange with its code */
static void ota_paint(int32_t oy, uint32_t step, int32_t code)
{
    static const char *const ST[5] = {"PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "RESTART"};
    int32_t k, fail = step >= 9u && code != 1, ok = step >= 9u && code == 1, done = step >= 9u ? (ok ? 5 : 0) : (int32_t)step - 1;
    cv_begin(240, 80, EV_BG);
    cv_oy = -oy;
    cv_rect(0, 0, 240, 38, fail ? EV_ORG : EV_PUR);
    cv_text(10, 8 - FONT_D_CAP, &FONT_D, fail ? "UPDATE FAILED" : ok ? "DRY RUN OK" : "UPDATE", EV_INK);
    cv_text(230 - text_w(&FONT_A, APP_NAME), 14 - FONT_A_CAP, &FONT_A, APP_NAME, EV_INK);
    vk_bg = EV_BG;
    vk_view(58, 132, 0x18000000u, 0x0A000000u);
    {                                           /* the slab, lime up to where the update is */
        int32_t lvl = -50 + done * 20;
        static const int8_t V[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}};
        static const uint8_t ED[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
        for (k = -50; k < lvl; k += 3) vk_l3(-22, k, -6, 22, k, -6, vk_c(EV_LIM, 160), vk_c(EV_LIM, 160));
        for (k = 0; k < 12; k++) {
            const int8_t *a = V[ED[k][0]], *b = V[ED[k][1]];
            vk_l3(a[0] * 22, a[1] * 50, a[2] * 6, b[0] * 22, b[1] * 50, b[2] * 6, fail ? EV_ORG : EV_PUR, vk_c(fail ? EV_ORG : EV_PUR, 110));
        }
    }
    for (k = 0; k < 5; k++) {                   /* the steps: done, now, still to come */
        int32_t y = 72 + k * 24, now = !fail && !ok && k == done;
        char n[3] = {'0', (char)('1' + k), 0};
        cv_text(112, y - FONT_A_CAP, &FONT_A, n, k < done ? EV_LIM : now ? EV_TXT : EV_LN);
        cv_text(134, y - FONT_A_CAP, &FONT_A, ST[k], k < done ? EV_LIM : now ? EV_TXT : EV_MUT);
        if (now) cv_rect(104, y - 1, 3, 12, EV_LIM);
    }
    if (fail) {
        char t[16] = "CODE ";
        fmt_num(t + 5, code, 0);
        cv_text(10, 200 - FONT_M_CAP, &FONT_M, "INSTALL AGAIN", EV_ORG);
        cv_text(10, 220 - FONT_A_CAP, &FONT_A, t, EV_MUT);
    } else if (!ok) {
        cv_text(10, 200 - FONT_M_CAP, &FONT_M, "DO NOT UNPLUG", EV_ORG);
        cv_text(10, 220 - FONT_A_CAP, &FONT_A, step >= 5u ? "THE LOADER WRITES IT NOW" : "READING THE PACKAGE", EV_MUT);
    }
    cv_rect(0, 236, done * 48, 4, fail ? EV_ORG : EV_LIM);
    cv_oy = 0;
    cv_blit(0, (uint32_t)oy);
}
static void app_ota_show(uint32_t step, int32_t code)
{
    ota_paint(0, step, code);
    ota_paint(80, step, code);
    ota_paint(160, step, code);
}
/* ---- the start (1.8 s; a key, a knob or a note ends it): the monolith drawn edge by edge, turning once, two orbits
 * opening round it and the dust falling in; the name written under it; the scan and the progress line of the start */
#define ND07_VER "1.0.1"                       /* (the public number; internally 2.0, after 1.9.9.12) */
#define BOOT_MS 1800u
static uint32_t boot_end;                       /* fm1_ms the start ends (0: over) */
static void boot_paint(int32_t oy, uint32_t t)  /* one 240 x 80 strip, from y = oy (the canvas: 240 x 112 at most) */
{
    static const int8_t V[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}};
    static const uint8_t ED[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    int32_t k, r, w, x, e = (int32_t)(t * 12u / 760u), fr = (int32_t)(t * 12u % 760u) * 256 / 760;
    uint32_t in = t < 900u ? t : 900u;
    cv_begin(240, 80, EV_BG);
    cv_oy = -oy;
    vk_bg = EV_BG; vk_lo = EV_LN; vk_hi = EV_GRN;
    vk_view(120, 92, t * 2386093u + 0x20000000u, 0x0A000000u);   /* (one turn over the start, tilted to the eye) */
    for (k = 0; k < 2; k++) {                   /* the orbits, opening */
        r = (int32_t)in * (78 - k * 18) / 900;
        if (r > 3) vk_ring3(k ? 30 : -34, r, 40, t * 1193046u * (k ? 3u : 1u), 0, vk_c(EV_GRN, 150), vk_c(EV_GRN, 60));
    }
    for (k = 0; k < 28; k++) {                  /* the dust: from far out, in to its orbit */
        uint32_t a = (uint32_t)k * 2654435761u + t * 900000u * (uint32_t)(1 + k % 3);
        int32_t rr = 44 + (k * 7) % 30 + (int32_t)(900u - in) * 120 / 900, y = (k * 37) % 90 - 45, sx, sy;
        int32_t d = vk_pt(rr * isin(a + 0x40000000u) >> 15, y, rr * isin(a) >> 15, &sx, &sy);
        cv_rect(sx, sy, 2, 2, d >= 0 ? EV_LIM : vk_c(EV_LIM, 90));
    }
    for (k = 0; k < 12 && k <= e; k++) {        /* the slab (4 x 10 x 1), edge by edge, the last one still being drawn */
        const int8_t *a = V[ED[k][0]], *b = V[ED[k][1]];
        int32_t ax = a[0] * 22, ay = a[1] * 50, az = a[2] * 6, bx = b[0] * 22, by = b[1] * 50, bz = b[2] * 6;
        if (k == e) { bx = ax + ((bx - ax) * fr >> 8); by = ay + ((by - ay) * fr >> 8); bz = az + ((bz - az) * fr >> 8); }
        vk_l3(ax, ay, az, bx, by, bz, EV_PUR, vk_c(EV_PUR, 110));
    }
    if (t > 380u) {                             /* the name in strokes, written left to right (no 24 KB font for 5 letters) */
        static const uint8_t SEG[][4] = {{0, 0, 0, 32}, {20, 0, 20, 32}, {0, 0, 20, 32},   /* N */
            {0, 0, 0, 32}, {0, 0, 13, 0}, {0, 32, 13, 32}, {13, 0, 20, 7}, {13, 32, 20, 25}, {20, 7, 20, 25},   /* D */
            {2, 16, 13, 16},                    /* - */
            {7, 0, 13, 0}, {13, 0, 20, 7}, {20, 7, 20, 25}, {20, 25, 13, 32}, {13, 32, 7, 32}, {7, 32, 0, 25}, {0, 25, 0, 7},
            {0, 7, 7, 0}, {5, 24, 15, 8},       /* 0 */
            {0, 0, 20, 0}, {20, 0, 7, 32}};     /* 7 */
        static const uint8_t G0[6] = {0, 3, 9, 10, 19, 21}, GX[5] = {0, 32, 64, 88, 120};
        int32_t g, j;
        w = 144; x = 120 - w / 2;
        for (g = 0; g < 5; g++) for (j = G0[g]; j < G0[g + 1]; j++) {
            const uint8_t *q = SEG[j];
            int32_t o, hz = q[1] == q[3];
            for (o = 0; o < 4; o++)
                cv_line(x + GX[g] + q[0] + (hz ? 0 : o), 152 + q[1] + (hz ? o : 0), x + GX[g] + q[2] + (hz ? 0 : o), 152 + q[3] + (hz ? o : 0), EV_TXT);
        }
        k = (int32_t)(t - 380u) * w / 420;
        if (k < w) cv_rect(x + k, 150, w - k + 4, 40, EV_BG), cv_rect(x + k, 152, 2, 32, EV_LIM);
    }
    if (t > 700u) {
        static const char SUB[] = "// MONOLITH";
        char b[sizeof SUB];
        uint32_t n = (t - 700u) / 45u;
        for (k = 0; k < (int32_t)sizeof SUB - 1 && k < (int32_t)n; k++) b[k] = SUB[k];
        b[k] = 0;
        cv_text(120 - text_w(&FONT_M, SUB) / 2, 192, &FONT_M, b, EV_PUR);
    }
    cv_text(10, 220 - FONT_A_CAP, &FONT_A, "FM-1  SFX STATION", EV_MUT);
    cv_text(230 - text_w(&FONT_A, "v" ND07_VER), 220 - FONT_A_CAP, &FONT_A, "v" ND07_VER, EV_MUT);
    for (k = 0; k < 4; k++) {                   /* crop marks */
        int32_t cx = k & 1 ? 229 : 4, cy = k & 2 ? 229 : 4;
        cv_rect(cx, cy + (k & 2 ? 6 : 0), 7, 1, EV_LN); cv_rect(cx + (k & 1 ? 6 : 0), cy, 1, 7, EV_LN);
    }
    k = (int32_t)(t * 240u / BOOT_MS);
    cv_rect(0, k, 240, 1, vk_c(EV_LIM, 70));    /* the scan */
    cv_rect(0, 238, k, 2, EV_PUR);              /* how far the start is */
    cv_oy = 0;
    cv_blit(0, (uint32_t)oy);
}
static void boot_frame(void)
{
    uint32_t t = BOOT_MS - (boot_end - fm1_ms);
    boot_paint(0, t);
    boot_paint(80, t);
    boot_paint(160, t);
}
