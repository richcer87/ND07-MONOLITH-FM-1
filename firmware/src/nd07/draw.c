/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): each page drawn (draw_vis), the knobs, the footer.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
static void draw_vis(void)
{
    const theme_t *th = &TH;
    char s[40], t[16];
    int32_t i, k;
    vis_crt(th);
    fx_listen(); fx_frame(th);                  /* the page's object, under its words */
    switch (pg_view()) {
    case PG_SRC: {                              /* the oscillator | the sample, the blend underneath */
        int32_t md = P[P_MODE], px = 0, py = 0, on_o = md != 1, on_s = md != 0;
        uint16_t co = on_o ? th->acc : C_DK, cs = on_s ? th->cyan : C_DK;
        if (P[P_ENG]) {                         /* (another engine plays: this page lends it the sample, its loop) */
            s[0] = 0; cat(s, "01 "); cat(s, E_ENG[ENG_G]); cat(s, " PLAYS");
            cv_text_fit(8, 92, 226, s, th->mut, 1);
        }
        if (sub == 2u) {                        /* C: the loop on the whole sample (START > LOOP > STOP) */
            int32_t len = (int32_t)smp_len > 0 ? (int32_t)smp_len : 1, xs = 6 + lp_s * 228 / len, xe = 6 + lp_e * 228 / len;
            int32_t xx = 6 + (lp_s - lp_xf) * 228 / len, lm = P[P_SLOOP];
            vk_stems(lm ? th->cyan : C_MUTE, 6, 228, 22, 60);
            if (lm) {
                cv_rect(xs, 18, 1, 68, th->acc); cv_rect(xe, 18, 1, 68, th->acc);
                cv_rect(xs, 18, xe - xs, 1, th->acc); cv_rect(xs, 85, xe - xs, 1, th->acc);
                if (lp_xf) cv_line(xx, 83, xs, 18, th->mut);
                if (lm == 2) {
                    cv_text_fit(6, 88, xs - 6 > 30 ? xs - 6 : 30, "START", C_MUTE, 1);
                    cv_text_fit(xs, 88, xe - xs, "LOOP", th->acc, 1);
                    cv_text_fit(xe, 88, 234 - xe > 30 ? 234 - xe : 30, "STOP", C_MUTE, 1);
                }
            }
            if (on_s && tm_awake && !P[P_GMODE]) cv_rect(6 + (int32_t)tm_play * 228 / 32768, 18, 1, 68, C_TXT);
            s[0] = 0; cat(s, E_SLOOP[lm % 3]);
            if (lm) { cat(s, "  "); fmt_dec(t, (lp_e - lp_s) * 100 / 22050, 100u, 2u, 0); cat(s, t); cat(s, "s"); }
            cv_text_fit(8, 0, 226, s, lm ? th->acc : C_MUTE, 0);
            if (lm != 2) cv_text_fit(8, 92, 226, lm ? "XFADE ON ZERO CROSSINGS" : "PLAYS ONCE", C_MUTE, 1);
            break;
        }
        if (sub == 3u) {                        /* D: the voice and its layers, how loud each */
            int32_t nv = P[P_VOICES], dt = P[P_LDET];
            cv_text_fit(8, 0, 226, E_VOICES[nv % 3], nv ? th->acc : C_MUTE, 0);
            for (k = 0; k < 3; k++) {
                int32_t y = 24 + k * 24, on = k <= nv, w = k ? P[P_LLVL] * 124 / 100 : 124;
                s[0] = 0;
                if (!k) cat(s, "MAIN");
                else if (k == 1) { fmt_num(t, P[P_LPIT], 1); cat(s, t); cat(s, "st"); if (dt) { cat(s, " +"); fmt_num(t, dt, 0); cat(s, t); cat(s, "c"); } }
                else { cat(s, "-"); fmt_num(t, dt, 0); cat(s, t); cat(s, "c"); }
                cv_text_fit(8, y, 94, s, on ? C_TXT : C_DK, 0);
                {                               /* a ring a voice, in dashes turning (the layers: faster as they detune) */
                    int32_t rr = 12 + k * 15;
                    uint32_t q;
                    uint16_t rc = on ? vk_c(k ? th->cyan : th->acc, 80 + w) : C_DK;
                    for (q = 0; q < 12u; q++) vk_ell(170, 56, rr, rr * 3 / 4, fx_ang * (uint32_t)(1 + k * (dt / 8 + 1)) / 2u + q * 0x15555555u, 0x0E000000u, 3, rc);
                }
            }
            if (nv && on_s && (P[P_GMODE] || P[P_GFRZ] || P[P_STR] < 98 || P[P_STR] > 102))
                cv_text_fit(8, 96, 226, "SAMPLE: LAYERS AT 1.00x ONLY", th->haz, 1);
            break;
        }
        {   /* the oscillator as a wavetable seen from the side: the cycle in front, and behind it the same wave with less
               and less COLOR (what turning COLOR does), each further back fainter. The front is the same 109 points as
               ever (the noise waves take their dice from the patch's); behind a noise wave, those points again */
            int32_t wv[109], nz = P[P_WAVE] == 6 || P[P_WAVE] == W_CNSE, h;
            for (i = 0; i <= 108; i++) wv[i] = wave_shape((uint32_t)P[P_WAVE], (uint32_t)i * 39768216u, P[P_COLOR] * 327);
            for (h = 5; h >= 1; h--) {
                int32_t ch = clampi(P[P_COLOR] - h * 16, 0, 100), x0 = 8 + h * 3, w = 100 - h * 3, y0 = 66 - h * 8, amp = 24 - h * 2;
                uint16_t c = vk_c(co, 190 - h * 28);
                for (i = 0; i <= 108; i += 3) {
                    int32_t v = nz ? wv[(i + h * 17) % 109] : wave_shape((uint32_t)P[P_WAVE], (uint32_t)i * 39768216u, ch * 327);
                    int32_t x = x0 + i * w / 108, y = y0 - clampi(v, -36000, 36000) * amp / 32768;
                    if (i) cv_line(px, py, x, y, c);
                    px = x; py = y;
                }
            }
            vk_dash(8, 66, 23, 26, vk_c(co, 90)); vk_dash(108, 66, 120, 26, vk_c(co, 90));   /* (the table's sides) */
            for (i = 0; i <= 108; i++) {
                int32_t x = 8 + i * 100 / 108, y = 66 - clampi(wv[i], -36000, 36000) * 28 / 32768;
                if (i) cv_line(px, py, x, y, co);
                px = x; py = y;
            }
        }
        vk_stems(cs, 124, 110, 24, 68);
        if (on_s && tm_awake && !P[P_GMODE]) cv_rect(124 + (int32_t)tm_play * 110 / 32768, 18, 1, 80, C_TXT);
        cv_text_fit(8, 0, 108, E_WAVE[P[P_WAVE]], co, 0);
        slot_name(t, (uint32_t)P[P_SLOT]);
        s[0] = (char)('1' + P[P_SLOT]); s[1] = ' '; s[2] = 0; cat(s, t);
        cv_text_fit(124, 0, 110, s, cs, 0);
        cv_rect(6, 105, 228, 1, C_DK);          /* the blend: a line, where it splits */
        if (md == 2) { k = 234 - P[P_BLEND] * 228 / 100; cv_rect(6, 104, k - 6, 2, th->acc); cv_rect(k, 104, 234 - k, 2, th->cyan); vk_circ(k, 105, 3, C_TXT); }
        else cv_rect(md ? 120 : 6, 104, 114, 2, md ? th->cyan : th->acc);
        if (rec_state) {
            s[0] = 0; cat(s, rec_state == REC_ARMED ? "ARMED" : rec_state == REC_USB ? "USB " : "REC ");
            if (rec_state != REC_ARMED) { fmt_dec(t, (int32_t)(rec_n * 100u / 22050u), 100u, 1u, 0); cat(s, t); cat(s, "s"); }
            cv_rect(150, 84, 84, 16, RGB(120, 16, 30));
            cv_text_fit(152, 84, 80, s, C_TXT, 1);
        }
        break;
    }
    case PG_ENV: if (sub == 2u) {               /* C: the MOD ENV, up or down from the middle, its target */
        uint32_t am = T_ATT_MS[P[P_MATK]], dm = T_DEC_MS[P[P_MDEC]], tot = (am + dm) * 44u + 2u, tg = TGT[clampi(P[P_MTGT], 0, NTGT - 1)];
        int32_t amt = P[P_MAMT], px = 0, py = 0, mid = amt > 0 ? 96 : amt < 0 ? 28 : 62;
        cv_rect(8, mid, 224, 1, C_DK);
        for (i = 0; i <= 112; i++) {
            int32_t y = mid - menv_at((uint32_t)i * (tot / 112u), am, dm) * (amt ? (amt > 0 ? 68 : -68) : 30) / 32768 * (amt ? absi(amt) + 20 : 100) / 120;
            if (i) cv_line(8 + px, py, 8 + i * 2, y, amt ? th->mut : C_DK);
            px = i * 2; py = y;
        }
        if (amt && tm_awake && ns_t < tot) cv_rect(8 + (int32_t)(ns_t / (tot / 224u + 1u)), 20, 1, 84, C_TXT);
        fmt_num(t, (int32_t)page_no(PMOD[tg]), 0); s[0] = 0; cat(s, "MOD ENV > "); cat(s, t); cat(s, " "); cat(s, PD[tg].name);
        cv_text_fit(8, 0, 160, s, amt ? th->mut : C_MUTE, 0);
        fmt_param(tg, E[tg], t); cv_text_fit(170, 0, 64, t, amt ? C_TXT : C_MUTE, 2);
        break;
    } else {                                    /* ADSR and where the voice is on it */
        int32_t a = 6 + P[P_ATT] * 50 / 63, d = a + 6 + P[P_DEC] * 50 / 63, r0 = 170, r1 = r0 + 6 + P[P_REL] * 56 / 63;
        int32_t top = 22, bot = 104, sy = bot - P[P_SUS] * (bot - top) / 100, ey;
        {                                       /* the stage the voice is in: bright; the corners: small rings */
            int32_t st = !tm_awake ? -1 : tm_stage == ST_A ? 0 : tm_stage == ST_R ? 3 : tm_env <= P[P_SUS] * 328 + 400 ? 2 : 1;
            uint16_t cd = vk_c(th->acc, 150);
            cv_line(6, bot, a, top, st == 0 ? C_TXT : cd); cv_line(a, top, d, sy, st == 1 ? C_TXT : cd);
            cv_line(d, sy, r0, sy, st == 2 ? C_TXT : cd); cv_line(r0, sy, r1, bot, st == 3 ? C_TXT : cd);
            vk_circ(a, top, 2, th->acc); vk_circ(d, sy, 2, th->acc); vk_circ(r0, sy, 2, th->acc);
            vk_dash(6, bot + 2, 232, bot + 2, C_DK);
        }
        cv_text(8, 0, &FONT_S, "ADSR", th->acc);
        fmt_param(P_GLIDE, P[P_GLIDE], t); s[0] = 0; cat(s, "GLIDE "); cat(s, t); cv_text_fit(110, 0, 124, s, C_MUTE, 2);
        if (tm_awake) {
            ey = bot - tm_env * (bot - top) / 32768;
            k = tm_stage == ST_A ? a : tm_stage == ST_D ? d + (r0 - d) / 2 : r0 + (r1 - r0) / 2;
            vk_circ(k, ey, 3 + tm_env * 6 / 32768, th->cyan); cv_pset(k, ey, C_TXT);
        }
        break;
    }
    case PG_FLT: {                              /* the response the way a filter box draws it, sweeping: the octave grid; the
                                                   sound as columns of dots, bright where the curve lets them through and dim
                                                   where it takes them; the last places of the curve as fading ghosts (the LFO
                                                   or the envelope moving it); the peak a handle, ringing as hard as RES */
        static int16_t gh[6];                   /* (the cutoff a few frames ago, newest first) */
        static uint8_t gn, gt;
        static int16_t bx[24];
        int32_t li = P[P_RFMODE] ? (int32_t)tm_rf_li : T_RF_LI[P[P_RFFREQ]], cut = rf_cut(), mode = P[P_RFMODE], mid = 64, g, px = 0, py = 0;
        uint16_t cl = mode ? th->cyan : C_MUTE;
        vk_bg = EVA ? EV_BG : RGB(5, 5, 7);
        if (!bx[23]) for (k = 0; k < 24; k++) {   /* (each band's middle on the graph's x) */
            uint32_t hz = (uint32_t)(FX_EDGE[k] + FX_EDGE[k + 1]) * 43u;
            bx[k] = (int16_t)(((((ilog2_q8(hz) - ilog2_q8(20u)) * LI_PER_OCT_Q8) >> 16) - LI_55) * 228 / (LI_MAX - LI_55));
        }
        for (k = 0; k < 3; k++) {               /* 100 Hz, 1 kHz, 10 kHz */
            static const uint16_t GL[3] = {239, 580, 921};   /* (their li) */
            int32_t x = 6 + (GL[k] - LI_55) * 228 / (LI_MAX - LI_55);
            vk_dash(x, 20, x, 106, C_DK);
        }
        for (i = 0; i < 57; i++) {              /* under the curve a glow, bright at the edge and fading down */
            int32_t x = i * 4, y = clampi(mid - rf_resp(x + 2, cut), 18, 106), b1 = y + 6 < 106 ? y + 6 : 106, b2 = y + 18 < 106 ? y + 18 : 106;
            uint16_t c = mode ? th->cyan : C_MUTE;
            cv_rect(6 + x, y, 4, b1 - y, vk_c(c, 70)); cv_rect(6 + x, b1, 4, b2 - b1, vk_c(c, 38)); cv_rect(6 + x, b2, 4, 106 - b2, vk_c(c, 18));
        }
        for (k = 0; k < 24; k++) {              /* the sound: a column of dots a band */
            int32_t x = bx[k], h = (int32_t)fx_band[k] * 80 / 255, yc = clampi(mid - rf_resp(x, cut), 18, 106), y;
            if (x < 0 || x > 228) continue;
            for (y = 104; y > 104 - h; y -= 4) cv_rect(6 + x, y, 2, 2, mode && y < yc ? vk_c(th->mut, 90) : mode ? mix565(cl, C_TXT, 120) : vk_c(C_TXT, 110));
        }
        if (mode && ++gt >= 3u) {               /* (a ghost every 3 frames) */
            gt = 0;
            for (g = 5; g > 0; g--) gh[g] = gh[g - 1];
            gh[0] = (int16_t)cut; if (gn < 6u) gn++;
        }
        if (!mode) gn = 0;
        for (g = (int32_t)gn - 1; g >= 1; g--) {   /* the ghosts, oldest faintest; none when it holds still */
            if (absi(gh[g] - cut) < 2) continue;
            for (i = 0; i <= 57; i++) {
                int32_t x = i * 4, y = clampi(mid - rf_resp(x, gh[g]), 18, 106);
                if (i) cv_line(6 + px, py, 6 + x, y, vk_c(th->acc, 170 - g * 26));
                px = x; py = y;
            }
        }
        for (i = 0; i <= 57; i++) {             /* the curve, two pixels thick */
            int32_t x = i * 4, y = clampi(mid - rf_resp(x, cut), 18, 106);
            if (i) { cv_line(6 + px, py, 6 + x, y, cl); cv_line(6 + px, py + 1, 6 + x, y + 1, vk_c(cl, 140)); }
            px = x; py = y;
        }
        if (mode) {                             /* the handle at the peak, and its ringing: RES rings, the louder the more */
            int32_t hy = clampi(mid - rf_resp(cut, cut), 22, 104), r, n = P[P_RFRES] / 25, hx = 6 + cut;
            uint32_t ph = (uint32_t)fm1_ms * (uint32_t)(3 + P[P_RFRES] / 12);
            for (r = 0; r < n; r++) {
                int32_t rr = 4 + (int32_t)((ph / 40u + (uint32_t)r * 64u) % 256u) * 18 / 256;
                vk_ell(hx, hy, rr, rr * 2 / 3, 0x80000000u, 0x80000000u, 12, vk_c(th->acc, 230 - rr * 10 + fx_lv / 4));
            }
            cv_line(hx, hy - 4, hx + 4, hy, th->acc); cv_line(hx + 4, hy, hx, hy + 4, th->acc);
            cv_line(hx, hy + 4, hx - 4, hy, th->acc); cv_line(hx - 4, hy, hx, hy - 4, th->acc);
            cv_pset(hx, hy, C_TXT);
            vk_dash(hx, hy + 6, hx, 106, th->acc);
        }
        cv_text(8, 0, &FONT_S, P[P_RFPOLE] ? "ZDF 24dB SVF" : "ZDF 12dB SVF", th->acc);
        fmt_hz(s, T_HZ[clampi(li, 0, 1023)]); cv_text_fit(150, 0, 84, s, th->cyan, 2);
        break;
    }
    case PG_GRN:                                /* the grains (rings: the motion layer) over the sample's outline, POS,
                                                   the spray's edges */
        vk_smp(vk_c(th->mut, 120), 6, 228, 18, 88);
        k = 6 + P[P_GPOS] * 228 / 100; i = P[P_GSPRAY] * 228 / 100;
        if (i) { int32_t a = k - i / 2 < 6 ? 6 : k - i / 2, b = k + i / 2 > 234 ? 234 : k + i / 2; vk_dash(a, 18, a, 106, th->mut); vk_dash(b, 18, b, 106, th->mut); }
        cv_rect(k, 16, 1, 92, th->acc);
        cv_text(8, 0, &FONT_S, P[P_GFRZ] ? "FREEZE" : P[P_GMODE] ? "GRAIN ON" : "GRAIN OFF", P[P_GFRZ] ? th->cyan : th->acc);
        if (P[P_MODE] == 0) cv_text_fit(110, 0, 124, "(SOURCE: OSC)", C_MUTE, 2);
        break;
    case PG_OTT: {                              /* OTT: per band, the level and what the compressor does to it */
        static const char *const B[3] = {"L", "M", "H"};
        int32_t on = P[P_OSTYLE] != 0;
        s[0] = 0; cat(s, E_OSTY[P[P_OSTYLE]]);
        if (on) { cat(s, P[P_OPOS] ? " POST" : " PRE"); }
        cv_text_fit(8, 0, 110, s, on ? th->acc : C_MUTE, 0);
        fmt_hz(s, T_HZ[T_OXLO_LI[P[P_OXLO]]]); cat(s, "|"); fmt_hz(t, T_HZ[T_OXHI_LI[P[P_OXHI]]]); cat(s, t);
        cv_text_fit(110, 0, 124, s, th->cyan, 2);
        for (k = 0; k < 3; k++) {               /* a solid a band (LOW a cylinder, MID a prism, HIGH a pyramid): as tall
                                                   as the band is loud; the gain the compressor gives under it */
            static const char *const BN[3] = {"LOW", "MID", "HIGH"};
            int32_t cx = 46 + k * 74, gd = on ? tm_gd[k] : 0, lv = clampi((tm_benv[k] + 60 * 256) * 56 / (60 * 256), 2, 56);
            int32_t muted = P[P_OSOLO] && P[P_OSOLO] != k + 1;
            uint16_t c = muted ? C_DK : k == 0 ? th->cyan : k == 1 ? th->acc : C_TXT;
            solid(k, cx, 78, lv + 4, c, mix565(RGB(0, 0, 0), c, 90));
            if (absi(gd) >= 256) {              /* an arrow: up the gain it gives, down the gain it takes */
                int32_t al = clampi(absi(gd) / 128, 6, 22), ay = 74 - lv / 2, d = gd > 0 ? -1 : 1;
                cv_line(cx + 24, ay, cx + 24, ay + d * al, c);
                cv_line(cx + 21, ay + d * (al - 3), cx + 24, ay + d * al, c); cv_line(cx + 27, ay + d * (al - 3), cx + 24, ay + d * al, c);
            }
            cv_text_fit(cx - 34, 82, 68, BN[k], c, 1);
            if (absi(gd) >= 10 * 256) fmt_num(s, gd / 256, 1); else fmt_dec(s, gd * 10 / 256, 10u, 1u, 1);
            cat(s, "dB");
            cv_text_fit(cx - 34, 96, 68, muted ? "SOLO" : s, muted ? C_DK : C_MUTE, 1);
        }
        (void)B;
        break;
    }
    case PG_DLY: {                              /* the repeats over 2 s, the flanger's comb */
        int32_t tms = T_DTIME_MS[P[P_DTIME]], h = 60 * P[P_DMIX] / 100 + 6, x, comb;
        cv_text_fit(8, 0, 140, E_ROUTE[P[P_DROUTE]], th->acc, 0);
        fmt_ms(t, (uint32_t)tms); cv_text_fit(150, 0, 84, t, th->cyan, 2);
        for (x = tms, k = 0; x <= 2000 && k < 40 && h > 1; x += tms, k++) {
            int32_t px = 8 + x * 224 / 2000;
            cv_rect(px, 70 - h, 1, h, th->cyan); vk_circ(px, 70 - h, 2, th->cyan);
            h = h * P[P_DFB] / 100;
        }
        cv_rect(8, 70, 224, 1, C_DK);
        comb = (tm_fd >> 8) + 1;                /* notches every fs / delay */
        for (k = 1; k < 24; k++) {
            int32_t f = (2 * k - 1) * 22050 / comb, px;
            if (f > 20000) break;
            px = 8 + (ilog2_q8((uint32_t)f) - ilog2_q8(40u)) * 224 / (ilog2_q8(20000u) - ilog2_q8(40u));
            if (px >= 8) cv_rect(px, 78, 2, 26, P[P_FMIX] ? th->acc : C_DK);
        }
        cv_text(8, 92, &FONT_S, "FLG", P[P_FMIX] ? th->acc : C_MUTE);
        break;
    }
    case PG_REV: {                              /* LOW / MID / HIGH decay, the tail */
        uint32_t mid = T_RDEC_MS[P[P_RDEC]], tt[3];
        tt[0] = mid * (uint32_t)P[P_RLOW] / 100u; tt[1] = mid; tt[2] = mid * (uint32_t)P[P_RHIGH] / 100u;
        cv_text(8, 0, &FONT_S, "FDN x4 // 3-BAND", th->acc);
        for (k = 0; k < 3; k++) {               /* (the room: the motion layer) each band's decay */
            static const char *const BS[3] = {"LO ", "MID ", "HI "};
            s[0] = 0; cat(s, BS[k]); fmt_ms(t, tt[k]); cat(s, t);
            cv_text_fit(4 + k * 78, 92, 76, s, k == 1 ? C_TXT : k ? th->acc : th->cyan, 1);
        }
        k = meter_px(tm_rv, 220);
        cv_rect(8, 110, 224, 1, C_DK); cv_rect(8, 110, k, 1, th->cyan);
        break;
    }
    case PG_LFO: {                              /* the two LFOs, their targets */
        uint32_t l;
        for (l = 0; l < 2u; l++) {
            int32_t y0 = 6 + (int32_t)l * 52, shp = P[l ? P_L2SHP : P_L1SHP], mix = P[l ? P_L2MIX : P_L1MIX], px = 0, py = 0;
            uint32_t tg = TGT[P[l ? P_L2TGT : P_L1TGT]];
            uint16_t c = mix ? (l ? th->cyan : th->acc) : C_DK;
            for (i = 0; i <= 24; i++) {         /* its shape, small, beside its target (the pen: the motion layer) */
                uint32_t ph = (uint32_t)i * 178956970u;
                int32_t t2 = (int32_t)(ph >> 16), v;
                v = shp == 0 ? isin(ph) : shp == 1 ? (t2 < 32768 ? t2 * 2 : (65535 - t2) * 2) - 32768 : shp == 2 ? t2 - 32768
                  : shp == 3 ? 32767 - t2 : shp == 4 ? (t2 < 32768 ? 30000 : -30000) : ((i / 3) * 7919 % 60000) - 30000;
                v = y0 + 16 - v * 6 / 32768;
                if (i) cv_line(112 + px, py, 112 + i, v, c);
                px = i; py = v;
            }
            cv_rect(112 + 24 * (int32_t)(tm_lfo[l] + 32768) / 65536, y0 + 8, 1, 17, mix ? C_TXT : C_DK);
            s[0] = 'L'; s[1] = (char)('1' + l); s[2] = ' '; s[3] = 0; cat(s, PD[tg].name);
            cv_text_fit(140, y0 + 4, 94, s, c, 0);
            fmt_param(tg, E[tg], t);
            s[0] = 0; cat(s, "= "); cat(s, t);
            cv_text_fit(140, y0 + 24, 94, s, mix ? C_TXT : C_DK, 0);
        }
        break;
    }
    case PG_RES: {                              /* the modes: where they sit (log Hz), how loud, ringing now */
        uint32_t mat = (uint32_t)P[P_ZMAT], spr = 128u + (uint32_t)P[P_ZSPRD] * 256u / 100u;
        int32_t on = P[P_ZMIX] != 0, f0 = P[P_ZTRK] ? 262 : 131;
        cv_text_fit(8, 0, 100, E_ZMAT[mat], on ? th->acc : C_MUTE, 0);
        fmt_param(P_ZDEC, P[P_ZDEC], t); s[0] = 0; cat(s, P[P_ZTRK] ? "KEY " : "C3 "); cat(s, t);
        cv_text_fit(110, 0, 124, s, th->cyan, 2);
        for (i = 0; i < 6; i++) {             /* 30 Hz .. 16 kHz across */
            int32_t rq = 1024 + (((int32_t)ZRAT[mat][i] - 1024) * (int32_t)spr >> 8), f = f0 * rq / 1024, x, h, z;
            if (f > 16000) break;
            x = 10 + (ilog2_q8((uint32_t)(f < 30 ? 30 : f)) - ilog2_q8(30u)) * 216 / (ilog2_q8(16000u) - ilog2_q8(30u));
            h = (int32_t)ZAMP[mat][i] * 6 / 32768 + 1;   /* (the body: the motion layer) each mode a tick on a log axis */
            z = clampi(tm_z[i] * 8 / 6000, 0, 8);
            cv_rect(x, 110 - h, 1, h, on ? th->acc : C_DK);
            if (on && z) cv_rect(x - 1, 108 - h - z, 3, 2, th->cyan);
        }
        cv_rect(6, 110, 228, 1, C_DK);
        break;
    }
    case PG_TRN: {                              /* a hit's envelope, and the same shaped; the gain now */
        int32_t px = 0, py = 0, qy = 0, ga = P[P_TATK], gs = P[P_TSUS], gl;
        cv_text(8, 0, &FONT_S, "DRY", C_MUTE); cv_text(44, 0, &FONT_S, "SHAPED", ga || gs ? th->cyan : C_DK);
        for (i = 0; i <= 150; i++) {
            int32_t e = i < 6 ? i * 5461 : (32767 * (150 - i) / 144) * (150 - i) / 150, at = i < 18 ? (18 - i) * 32767 / 18 : 0;
            int32_t su = i > 12 ? (i - 12) * 32767 / 138 : 0, g, y0, y1;
            g = 32768 + ga * at / 140 + gs * su / 140;
            y0 = 100 - e * 76 / 32768;
            y1 = 100 - clampi((int32_t)((int64_t)e * g >> 15), 0, 40000) * 76 / 40000;
            if (i) { cv_line(6 + px, py, 6 + i, y0, C_DK); cv_line(6 + px, qy, 6 + i, y1, th->cyan); }
            px = i; py = y0; qy = y1;
        }
        gl = clampi(tm_tg * 40 / (24 * 256), -40, 40);
        vk_ell(208, 70, 22, 22, 0x80000000u, 0x80000000u, 16, C_DK);   /* a gauge: the gain now, its needle */
        { uint32_t q = 0xC0000000u + (uint32_t)(gl * 0x01000000); cv_line(208, 70, 208 + (20 * isin(q + 0x40000000u) >> 15), 70 + (20 * isin(q) >> 15), gl >= 0 ? th->acc : th->cyan); }
        vk_circ(208, 70, 2, C_TXT);
        fmt_dec(s, tm_tg * 10 / 256, 10u, 1u, 1); cv_text_fit(166, 0, 70, s, C_MUTE, 2);
        break;
    }
    case PG_DST: {                              /* the shaper's curve | a cycle through bits and rate */
        int32_t px = 0, py = 0, drv = (int32_t)T_DB2LIN[clampi(P[P_XDRV] * 2 + 288, 0, 480)] >> 4, on = P[P_XMIX] != 0;
        cv_text_fit(8, 0, 110, E_XSHP[P[P_XSHP]], on ? th->acc : C_MUTE, 0);
        for (i = 0; i <= 100; i++) {
            int32_t x = (i - 50) * 655, y = (x * drv) >> 8, u;
            switch (P[P_XSHP]) {
            case 0: y = tanh_q(y); break;
            case 1: y = clampi(y, -30000, 30000); break;
            case 2: u = (y + 32768) & 0x1FFFF; y = u < 65536 ? u - 32768 : 98303 - u; break;
            default: y = absi(tanh_q(y)) * 2 - 32767; break;
            }
            y = 60 - y * 38 / 32768;
            if (i) cv_line(8 + px, py, 8 + i, y, on ? th->acc : C_DK);
            px = i; py = y;
        }
        cv_rect(8, 60, 101, 1, C_DK); cv_rect(58, 20, 1, 80, C_DK);
        vk_crop(6, 18, 105, 85, C_MUTE);        /* (the ball through it: the motion layer) */
        s[0] = 0; fmt_param(P_XBITS, P[P_XBITS], t); cat(s, t); cat(s, " "); fmt_param(P_XSR, P[P_XSR], t); cat(s, t);
        cv_text_fit(122, 0, 112, s, th->cyan, 2);
        if (P[P_XRMIX]) { fmt_param(P_XRING, P[P_XRING], t); s[0] = 0; cat(s, "RING "); cat(s, t); cv_text_fit(122, 96, 112, s, th->mut, 2); }
        break;
    }
    case PG_EQ: {                               /* the response (each band's shape added, in dB), a handle a band */
        static const uint8_t EP[3] = {P_EQLO, P_EQMID, P_EQHI}, EF[3] = {P_EQLF, P_EQMF, P_EQHF};
        static const char *const BN[3] = {"L", "M", "H"};
        uint32_t q16 = (26214u * exp2_q16(E[P_EQQ] * 256 * 432 / 10000)) >> 16;
        int32_t on = K.eq_on, px = 0, py = 0, y0 = 58, out8 = E[P_EQOUT] * 256;
        for (k = -2; k <= 2; k++) if (k) cv_rect(8, y0 - k * 6 * 36 / 15, 224, 1, RGB(22, 22, 26));   /* (+-6, +-12 dB) */
        cv_rect(8, y0, 224, 1, C_DK);
        cv_text(8, 0, &FONT_S, "SHELF // BELL // SHELF", on ? th->acc : C_MUTE);
        {                                       /* (the curve only when a knob moved: 225 columns x 3 bands of divisions) */
            static int16_t cy[225];
            static uint32_t ck = 1;
            uint32_t key = 2166136261u;
            for (k = 0; k < 3; k++) key = ((key ^ (uint32_t)E[EP[k]]) * 16777619u ^ (uint32_t)E[EF[k]]) * 16777619u;
            key = ((key ^ (uint32_t)E[P_EQQ]) * 16777619u ^ (uint32_t)out8) * 16777619u;
            if (key != ck) for (ck = key, i = 0; i <= 224; i++) {
                int32_t li = i * 1023 / 224, db8 = out8, b;
                for (b = 0; b < 3; b++) {
                    int32_t g8 = E[EP[b]] * 256, o8 = clampi((li - E[EF[b]]) * 65536 / LI_PER_OCT_Q8, -2048, 2048);
                    uint32_t lf;
                    if (!g8) continue;
                    if (b == 1) {                   /* Q (f/f0 - f0/f), its square: the bell's width */
                        int32_t d = (int32_t)exp2_q16(o8) - (int32_t)exp2_q16(-o8), qd = clampi((int32_t)(((int64_t)q16 * d) >> 16), -1000000, 1000000);
                        lf = 0xFFFFFFFFu / (65536u + (uint32_t)(((int64_t)qd * qd) >> 16));
                    } else {
                        lf = 0xFFFFFFFFu / (65536u + exp2_q16(2 * o8));   /* 1 / (1 + (f / fc)^2) */
                        if (b == 2) lf = 65536u - lf;
                    }
                    db8 += (int32_t)(((int64_t)g8 * lf) >> 16);
                }
                cy[i] = (int16_t)clampi(y0 - db8 * 36 / (15 * 512), 18, 100);   /* (half dB: 15 dB is 36 px) */
            }
            for (i = 0; i <= 224; i++) {
                int32_t y = cy[i];
                if (y != y0) cv_rect(8 + i, y < y0 ? y : y0, 1, absi(y - y0), on ? vk_c(th->cyan, 70) : RGB(26, 26, 30));
                if (i) cv_line(8 + px, py, 8 + i, y, on ? th->cyan : C_MUTE);
                px = i; py = y;
            }
        }
        for (k = 0; k < 3; k++) {               /* the handles: where each band sits, how far it moves */
            int32_t x = 8 + E[EF[k]] * 224 / 1023, y = clampi(y0 - E[EP[k]] * 36 / 30, 18, 100), act = E[EP[k]] != 0;
            vk_circ(x, y, 4, act ? th->acc : C_MUTE);
            cv_text(x - 2, y > 40 ? y - 18 : y + 6, &FONT_S, BN[k], act ? C_TXT : C_MUTE);
        }
        if (!on) cv_text_fit(120, 0, 112, "FLAT", C_MUTE, 2);
        break;
    }
    case PG_LAB: {                              /* the slot, what the TOOL will do to it */
        static const char *const D[9] = {"PLAYS BACKWARDS", "KEEPS THE LOOP REGION", "FADES IN OVER AMOUNT", "FADES OUT OVER AMOUNT",
                                         "TWICE AS LONG, -12st", "HALF AS LONG, +12st", "PEAK TO FULL LEVEL", "BACK TO THE SAVED SLOT",
                                         "THE FACTORY SOUND BACK"};
        int32_t tool = P[P_STOOL] % 9, len = (int32_t)smp_len > 0 ? (int32_t)smp_len : 1;   /* (the ring, the sign: the motion layer) */
        slot_name(t, (uint32_t)P[P_SLOT]); s[0] = (char)('1' + P[P_SLOT]); s[1] = ' '; s[2] = 0; cat(s, t);
        cv_text_fit(8, 0, 120, s, SL[cur_slot].dirty ? th->haz : th->acc, 0);
        fmt_dec(t, len * 100 / 22050, 100u, 2u, 0); cat(t, "s"); cv_text_fit(150, 0, 84, t, C_MUTE, 2);
        cv_text_fit(8, 94, 226, D[tool], C_TXT, 1);
        break;
    }
    case PG_PHY: {                              /* the pattern: each hit when, how loud; where it is */
        uint32_t q;
        int32_t on = P[P_PMODE] != 0;
        if (!ph_on) phys_build(0);
        s[0] = 0; cat(s, E_PMODE[P[P_PMODE] % 6]);
        cv_text_fit(8, 0, 110, s, on ? th->acc : C_MUTE, 0);
        fmt_num(t, P[P_PHITS], 0); s[0] = 0; cat(s, t); cat(s, P[P_PMODE] == 5 ? " EVERY " : " IN "); fmt_param(P_PTIME, P[P_PTIME], t); cat(s, t);
        cv_text_fit(120, 0, 114, s, on ? th->cyan : C_MUTE, 2);
        cv_rect(8, 97, 224, 1, C_DK);
        for (q = 0; q < ph_n; q++) {            /* each hit a stem and a head, as loud as it is; played: the other colour */
            int32_t x = 10 + (int32_t)ph_t[q] * 220 / (int32_t)(ph_len ? ph_len : 1u), h = 6 + ph_l[q] * 54 / 255;
            uint16_t c = !on ? C_DK : ph_on && q < ph_i ? th->cyan : th->acc;
            vk_dash(x, 96, x, 97 - h, c); vk_circ(x, 97 - h, 2 + ph_l[q] / 100, c);
            if (on && ph_p[q]) cv_rect(x - 2, clampi(97 - h - 7 - ph_p[q], 17, 95), 5, 1, th->mut);   /* (its pitch, up or down) */
        }
        if (ph_on) {                            /* the ball, hopping from hit to hit; where the pattern is */
            uint32_t e = fm1_ms - ph_t0, L = ph_len ? ph_len : 1u;
            if (e < ph_len) {
                cv_rect(10 + (int32_t)(e * 220u / L), 18, 1, 78, C_DK);
                if (ph_i > 0u && ph_i < ph_n) {
                    int32_t ta = ph_t[ph_i - 1u], tb = ph_t[ph_i], f = clampi(((int32_t)e - ta) * 256 / (tb - ta > 0 ? tb - ta : 1), 0, 256);
                    int32_t xa = 10 + ta * 220 / (int32_t)L, xb = 10 + tb * 220 / (int32_t)L, hg = 12 + ph_l[ph_i] * 50 / 255;
                    vk_circ(xa + (xb - xa) * f / 256, 91 - hg * 4 * f / 256 * (256 - f) / 256, 4, C_TXT);
                }
            }
        }
        if (!on) cv_text_fit(8, 18, 226, "A KEY PLAYS ONE HIT", C_MUTE, 1);
        break;
    }
    case PG_ASSET: {                            /* A: the assets, four to a row; the one chosen, the one loaded. B: NEW SFX */
        uint32_t q, sel = (uint32_t)P[P_ASSET] % NASSET, ed = asset_cur != 255u && patch_sum() != asset_sum;
        s[0] = 0;
        if (asset_cur == 255u) cat(s, "SEL: LOAD AN ASSET");
        else { cat(s, E_ASSET[asset_cur]); cat(s, ed ? "  EDITED" : "  LOADED"); }
        if (sub == 2u) {                        /* C: the eight USER saves as a ring of cartridges seen from above, turning
                                                   so the one chosen comes to the front: an octagon each, solid where a patch
                                                   is kept (its engine on it), a dotted diamond where it is empty; the front one
                                                   larger and breathing, its name and engine underneath */
            static int32_t rot;                 /* (the ring's turn, Q16 of a step: eased to the one chosen) */
            int32_t want = -(int32_t)(P[P_USER] & 7) * 65536, cx = 120, cy = 50, rx = 86, ry = 24, ord[8], j, n;
            uint32_t q, br = (uint32_t)fm1_ms * 0x00C00000u;
            sel = (uint32_t)P[P_USER] & 7u;
            { int32_t d = want - rot; d = ((d % 524288) + 786432) % 524288 - 262144; rot += d / 5 + (d > 0) - (d < 0); }   /* (the short way round) */
            vk_ell(cx, cy, rx, ry, 0, 0xFFFFFFFFu, 48, C_DK);
            vk_ell(cx, cy + 6, rx - 10, ry - 4, 0, 0xFFFFFFFFu, 40, vk_c(th->mut, 50));
            for (q = 0; q < 8u; q++) ord[q] = (int32_t)q;
            for (q = 0; q < 8u; q++) for (j = (int32_t)q; j > 0; j--) {   /* (back to front: by depth) */
                uint32_t a0 = (uint32_t)((int32_t)ord[j] * 65536 + rot) * 8192u + 0x40000000u, a1 = (uint32_t)((int32_t)ord[j - 1] * 65536 + rot) * 8192u + 0x40000000u;
                if (isin(a0) < isin(a1)) { n = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = n; }
            }
            for (q = 0; q < 8u; q++) {
                uint32_t k = (uint32_t)ord[q], ang = (uint32_t)((int32_t)k * 65536 + rot) * 8192u + 0x40000000u;
                int32_t sn = isin(ang), cs = isin(ang + 0x40000000u), x = cx + rx * cs / 32768, y = cy + ry * sn / 32768;
                int32_t sc = 40 + (sn + 32768) * 24 / 65536, r = sc / 4, here = k == sel, full = usr_eng[k] != 255u, e;
                uint16_t c = here ? th->acc : full ? vk_c(th->cyan, 120 + sc * 2) : vk_c(C_MUTE, 100 + sc * 2);
                if (here) r += 2 + isin(br) * 2 / 32768;
                if (full) {                     /* (an octagon, its engine's initial inside) */
                    int32_t px = 0, py = 0;
                    for (e = 0; e <= 8; e++) {
                        uint32_t aa = (uint32_t)e * 0x20000000u + 0x10000000u;
                        int32_t vx = x + r * isin(aa + 0x40000000u) / 32768, vy = y + r * 2 / 3 * isin(aa) / 32768;
                        if (e) cv_line(px, py, vx, vy, c);
                        px = vx; py = vy;
                    }
                    t[0] = E_ENG[usr_eng[k]][0]; t[1] = 0;
                    cv_text(x - text_w(&FONT_S, t) / 2, y - 3, &FONT_S, t, c);
                } else {                        /* (empty: a dotted diamond) */
                    vk_dash(x - r, y, x, y - r * 2 / 3, c); vk_dash(x, y - r * 2 / 3, x + r, y, c);
                    vk_dash(x + r, y, x, y + r * 2 / 3, c); vk_dash(x, y + r * 2 / 3, x - r, y, c);
                }
                if (here) vk_dash(x, y + r, x, 84, vk_c(th->acc, 140));
            }
            s[0] = 0; cat(s, E_USER[sel]); cat(s, "  "); cat(s, usr_eng[sel] == 255u ? "EMPTY" : E_ENG[usr_eng[sel]]);
            i = text_w(&FONT_A, s);
            cv_text(120 - i / 2, 90 - FONT_A_CAP, &FONT_A, s, usr_eng[sel] == 255u ? C_MUTE : th->acc);
            cv_text_fit(8, 0, 226, usr_eng[sel] == 255u ? "SAVE: KEEP THE PATCH HERE" : "SEL: LOAD   SAVE: REPLACE", th->mut, 0);
            break;
        }
        if (sub) {                              /* B: the seven kinds of NEW SFX, the one SEL makes; on which engine */
            sel = (uint32_t)P[P_CPRE] % 7u;
            s[0] = 0; cat(s, "SEL: NEW "); cat(s, E_CPRE[sel]);
            cv_text_fit(8, 0, 226, s, th->acc, 0);
            for (q = 0; q < 7u; q++) {
                int32_t x = 4 + (int32_t)(q % 4u) * 58, y = 22 + (int32_t)(q / 4u) * 22, tw = text_w(&FONT_A, E_CPRE[q]);
                if (q == sel) cv_rect(x, y, 56, 16, th->acc); else cv_frame(x, y, 56, 16, C_DK);
                cv_text(x + (56 - tw) / 2, y + 4 - FONT_A_CAP, &FONT_A, E_CPRE[q], q == sel ? RGB(0, 0, 0) : C_TXT);
            }
            s[0] = 0; cat(s, "ON "); cat(s, E_ENG[ENG_G]); cat(s, "  "); cat(s, ENG_HOST[ENG_G]);
            cv_text_fit(8, 76, 226, s, P[P_ENG] ? th->cyan : C_MUTE, 0);
            break;
        }
        cv_text_fit(8, 0, 226, s, asset_cur == 255u ? C_MUTE : ed ? th->haz : th->cyan, 0);
        for (q = 0; q < NASSET; q++) {
            int32_t x = 4 + (int32_t)(q % 4u) * 58, y = 18 + (int32_t)(q / 4u) * 18, w = 56, tw;
            int here = q == sel, live = q == asset_cur;
            if (here) cv_rect(x, y, w, 14, th->acc);
            else if (live) cv_frame(x, y, w, 14, th->cyan);
            else cv_rect(x, y, w, 14, EVA ? EV_BG : th->box);
            tw = text_w(&FONT_A, E_ASSET[q]);
            cv_text(x + (w - tw) / 2, y + 3 - FONT_A_CAP, &FONT_A, E_ASSET[q], here ? RGB(0, 0, 0) : live ? th->cyan : C_TXT);
        }
        break;
    }
    case PG_VAR: {                              /* A: the seed, the 27 keys as its variations; B: A and B, the morph */
        uint32_t last = lvl_v[lvl_n & 15u], q;
        if (sub == 1u) {
            uint32_t nd = 0;
            int32_t x = 54 + clampi(E[P_MORPH], 0, 100) * 132 / 100;
            for (q = 0; q < NP; q++) if (!NOMORPH[q] && snapA[q] != snapB[q]) nd++;
            if (has_ab == 3u) { fmt_num(t, (int32_t)nd, 0); s[0] = 0; cat(s, t); cat(s, " PARAMS DIFFER"); }
            else { s[0] = 0; cat(s, has_ab ? "ONE MORE TO STORE" : "STORE A AND B TO MORPH"); }
            cv_text_fit(8, 0, 226, s, has_ab == 3u ? C_TXT : C_MUTE, 1);
            cv_text(2, 46, &FONT_S, "A", has_ab & 1u ? th->acc : C_MUTE);   /* (A a cube, B an octahedron, the mix
                                                   between: the motion layer) */
            cv_text(230, 46, &FONT_S, "B", has_ab & 2u ? th->cyan : C_MUTE);
            vk_dash(54, 37, 186, 37, C_DK);
            cv_rect(54, 37, x - 54, 1, morph_on ? th->mut : C_MUTE);
            cv_text_fit(8, 60, 226, has_ab == 3u ? "SEL: STORE THE NEARER ONE" : has_ab ? "SEL: STORE B" : "SEL: STORE A, THEN B",
                        has_ab == 3u ? C_MUTE : has_ab ? th->cyan : th->acc, 1);
            cv_text_fit(8, 76, 226, "TURN MORPH: A TO B", has_ab == 3u ? th->mut : C_MUTE, 1);
            if (morph_on) cv_text_fit(8, 94, 226, "MORPH ON: KNOBS SHOW THE MIX", th->mut, 1);
            break;
        }
        cv_text_fit(8, 2, 100, "SEED", C_MUTE, 0);
        fmt_num(t, P[P_VSEED], 0); if (EVA) cv_text(8, 20, &FONT_D, t, th->acc); else cv_text_x2(8, 16, t, th->acc);
        cv_text_fit(110, 2, 124, P[P_VLOCK] ? "NEW AFTER BATCH" : "SEED KEPT", P[P_VLOCK] ? th->haz : th->cyan, 2);
        s[0] = 0; cat(s, "VARY "); fmt_num(t, P[P_VARY], 0); cat(s, t); cat(s, "%");
        cv_text_fit(110, 22, 124, s, P[P_VARY] ? C_TXT : C_MUTE, 2);
        for (q = 0; q < 27u; q++) {             /* the keys: their variations (the one last played lit) */
            int32_t x = 8 + (int32_t)(q % 14u) * 16, y = 54 + (int32_t)(q / 14u) * 18;
            if ((q + 1u) == last && P[P_VKEYS]) cv_rect(x, y, 14, 14, th->mut);
            else cv_frame(x, y, 14, 14, P[P_VKEYS] ? vk_c(th->mut, 110) : C_DK);
        }
        cv_text_fit(8, 94, 226, P[P_VKEYS] ? "EACH KEY: A VARIATION" : "KEYS PLAY NOTES", P[P_VKEYS] ? th->mut : C_MUTE, 1);
        break;
    }
    case PG_BAT: {                              /* the hits so far (BATCH) or the shots (FIRE TEST), each one's level */
        uint32_t q, nh = lvl_n < 16u ? lvl_n : 16u, mx = 1, mn = 0xFFFFFFFFu;
        int32_t fs = (int32_t)sn_lg2(32768u), tq = fs + P[P_LTGT] * 128000 / 6021;
        if (P[P_LMATCH] || sub == 2u) {         /* MATCH's TARGET across the bars */
            int32_t ty = 58 - clampi((tq - fs + 1531) * 38 / 1531, 1, 38);
            for (q = 0; q < 224u; q += 4u) cv_rect(8 + (int32_t)q, ty, 2, 1, th->haz);
        }
        for (q = 0; q < nh; q++) { uint32_t h = lvl_h[(lvl_n - 1u - q) & 15u]; if (h > mx) mx = h; if (h < mn) mn = h; }
        for (q = 0; q < nh; q++) {              /* the oldest left; each bar its peak, the variation under it */
            uint32_t ix = (lvl_n - nh + q) & 15u, h = lvl_h[ix];
            int32_t bh = clampi(((int32_t)sn_lg2(h > 1u ? h : 1u) - fs + 1531) * 38 / 1531, 1, 38);   /* -36 .. 0 dBFS */
            cv_rect(14 + (int32_t)q * 14, 58 - bh, 1, bh, ft_on ? th->cyan : th->acc);   /* (a stem, a cap) */
            cv_rect(10 + (int32_t)q * 14, 58 - bh, 9, 1, ft_on ? th->cyan : th->acc);
            if (lvl_v[ix]) {                    /* (10 and up: the small font, two digits in the bar's 13 px) */
                fmt_num(t, lvl_v[ix], 0);
                if (lvl_v[ix] < 10u) cv_text_fit(8 + (int32_t)q * 14, 60, 13, t, C_MUTE, 0);
                else cv_text(8 + (int32_t)q * 14 + (13 - text_w(&FONT_A, t)) / 2, 60 + TER_BASE - FONT_A_BASE, &FONT_A, t, C_MUTE);
            }
        }
        if (nh >= 2u && mn > 0u) {              /* the spread: loudest over quietest, in dB */
            int32_t db10 = (int32_t)((sn_lg2(mx) - sn_lg2(mn)) * 60206u / 256u / 1000u);
            fmt_dec(t, db10, 10u, 1u, 0); s[0] = 0; cat(s, "SPREAD "); cat(s, t); cat(s, "dB");
            cv_text_fit(8, 0, 226, s, db10 > 30 ? th->haz : C_TXT, 1);
        } else cv_text_fit(8, 0, 226, "PEAK OF EACH HIT", C_MUTE, 1);
        for (q = nh; q < 16u; q++) cv_rect(8 + (int32_t)q * 14, 57, 12, 1, C_DK);   /* (the hits to come) */
        if (ft_on) {
            fmt_num(t, (int32_t)ft_hits, 0); s[0] = 0; cat(s, "FIRING "); cat(s, t); cat(s, "  ");
            fmt_param(P_TRATE, P[P_TRATE], t); cat(s, t);
            cv_text_fit(8, 78, 226, s, th->cyan, 1);
        } else if (batch_on) {
            fmt_num(t, (int32_t)batch_i, 0); s[0] = 0; cat(s, "BATCH "); cat(s, t); cat(s, "/"); fmt_num(t, (int32_t)batch_n, 0); cat(s, t);
            cv_text_fit(8, 78, 226, s, th->mut, 1);
        } else if (sub == 2u) {                 /* the hits' mean peak against TARGET */
            int32_t m = lvl_mean_q8();
            s[0] = 0; cat(s, "MEAN ");
            if (m < 0) cat(s, "--"); else { fmt_dec(t, (m - fs) * 602 / 256 / 10, 10u, 1u, 1); cat(s, t); cat(s, "dB"); }
            cat(s, P[P_LMATCH] ? "  MATCH ON" : "  MATCH OFF");
            cv_text_fit(8, 78, 226, s, P[P_LMATCH] ? th->haz : C_MUTE, 1);
        } else if (sub == 1u) {
            s[0] = 0; cat(s, "FIRE x"); fmt_num(t, P[P_TPOOL], 0); cat(s, t); cat(s, " "); cat(s, E_TORDER[P[P_TORDER] % 3]);
            cv_text_fit(8, 78, 226, s, C_TXT, 1);
        } else {
            s[0] = 0; cat(s, "BATCH x"); cat(s, E_BCNT[P[P_BCNT] & 3]); cat(s, " "); cat(s, E_BMODE[P[P_BMODE]]);
            cv_text_fit(8, 78, 226, s, C_TXT, 1);
        }
        fmt_num(t, P[P_VSEED], 0); s[0] = 0; cat(s, "SEED "); cat(s, t); cat(s, "  VARY "); fmt_num(t, P[P_VARY], 0); cat(s, t); cat(s, "%");
        cv_text_fit(8, 96, 226, s, C_MUTE, 1);
        break;
    }
    case PG_RTPC: {                             /* the curve, where the value is on it, the three targets */
        int32_t c = (int32_t)tm_rtpc, px = 0, py = 0, x0 = 8, y0 = 6, w = 100, h = 96;
        cv_rect(x0, y0 + h, w, 1, C_DK); cv_rect(x0, y0, 1, h, C_DK);
        for (i = 0; i <= w; i++) {              /* the curve, as rtpc_block bends it */
            int32_t r = i * 100, cc, y;
            switch (P[P_QCRV]) {
            case 1: cc = r * r / 10000; break;
            case 2: cc = 10000 - (10000 - r) * (10000 - r) / 10000; break;
            case 3: cc = r * r / 10000 * (30000 - 2 * r) / 10000; break;
            default: cc = r;
            }
            y = y0 + h - cc * h / 10000;
            if (i) cv_line(x0 + px, py, x0 + i, y, th->acc);
            px = i; py = y;
        }
        {
            int32_t r = rt_on ? (int32_t)rt_cur : E[P_QINT] * 100, cx = x0 + r * w / 10000, cy = y0 + h - c * h / 10000;
            cv_rect(cx, y0, 1, h, rt_on ? th->mut : C_DK);
            cv_rect(cx - 3, cy - 3, 7, 7, rt_on || E[P_QINT] ? C_TXT : C_MUTE);
        }
        for (k = 0; k < 3; k++) {               /* the targets and how far each one goes */
            uint32_t tp = (uint32_t)(P_Q1T + k * 2), ap = tp + 1u;
            uint32_t tg = TGT[clampi(P[tp], 0, NTGT - 1)];
            int32_t a = P[ap], y = 4 + k * 30;
            fmt_num(t, (int32_t)page_no(PMOD[tg]), 0); s[0] = 0; cat(s, t); cat(s, " "); cat(s, PD[tg].name);
            cv_text_fit(116, y, 118, s, a ? C_TXT : C_MUTE, 0);
            cv_rect(116, y + 18, 118, 4, C_DK);
            if (a) { int32_t bw = absi(a) * 59 / 100; cv_rect(a > 0 ? 175 : 175 - bw, y + 18, bw, 4, a > 0 ? th->cyan : th->haz); }
        }
        s[0] = 0; cat(s, rt_on ? "SWEEP " : "VALUE "); fmt_num(t, c / 100, 0); cat(s, t); cat(s, "%");
        cv_text_fit(116, 94, 118, s, rt_on ? th->mut : c ? C_TXT : C_MUTE, 0);
        break;
    }
    case PG_SPC: {                              /* from above: the listener, rings of distance, the source, the wall */
        int32_t lx = 60, ly = 100, d = E[P_SDIST], o = E[P_SOCCL], r = 22 + d * 62 / 100, sx = lx, sy = ly - r, db10;
        for (k = 1; k <= 3; k++) {              /* near, mid, far */
            uint32_t a;
            for (a = 0; a <= 180u; a += 6u) {
                uint32_t ph = a * 11930465u;
                int32_t x = lx - (isin(ph + 0x40000000u) * (k * 28) >> 15), y = ly - (isin(ph) * (k * 28) >> 15);
                if (x >= 4 && x <= 116 && y >= 4) cv_rect(x, y, 1, 1, C_DK);
            }
        }
        if (P[P_SPASS]) {                       /* the path across, the source on it */
            cv_rect(6, sy, 110, 1, C_MUTE);
            sx = lx + clampi(tm_px, -1024, 1024) * 54 / 1024;
        }
        if (o) cv_rect(lx - 34, ly - r / 2 - 1, 69, 2 + o / 25, th->haz);   /* (the wall between) */
        vk_circ(lx, ly, 4, C_TXT); cv_line(lx, ly - 4, lx, ly - 7, C_TXT);   /* (the listener, looking up; the source and its
                                                   wave fronts: the motion layer) */
        vk_circ(sx, sy, 4, K.sp_on ? th->cyan : C_MUTE); cv_pset(sx, sy, K.sp_on ? th->cyan : C_MUTE);
        db10 = tm_sg > 0 ? -(int32_t)((sn_lg2(32768u) - sn_lg2((uint32_t)tm_sg)) * 60206u / 256u / 1000u) : -999;
        fmt_dec(t, db10, 10u, 1u, 1); s[0] = 0; cat(s, t); cat(s, "dB");
        cv_text_fit(124, 2, 110, "LEVEL", C_MUTE, 0); cv_text_fit(124, 2, 110, s, K.sp_on ? C_TXT : C_MUTE, 2);
        fmt_hz(t, (uint32_t)tm_sfc);
        cv_text_fit(124, 22, 110, "LOW-PASS", C_MUTE, 0); cv_text_fit(124, 22, 110, t, K.sp_on ? C_TXT : C_MUTE, 2);
        fmt_num(t, clampi(d * 90 / 256 + o * 38 / 256, 0, 100), 1); cat(t, "%");
        cv_text_fit(124, 42, 110, "REVERB", C_MUTE, 0); cv_text_fit(124, 42, 110, t, d || o ? C_TXT : C_MUTE, 2);
        if (P[P_SPASS]) {
            fmt_param(P_SDOPP, P[P_SDOPP], t);
            cv_text_fit(124, 62, 110, "DOPPLER", th->acc, 0); cv_text_fit(124, 62, 110, t, th->acc, 2);
            cv_rect(124, 90, 110, 1, C_DK);     /* (the pass, where it is) */
            vk_circ(124 + (clampi(tm_px, -1024, 1024) + 1024) * 110 / 2048, 90, 3, th->cyan);
        }
        break;
    }
    case PG_CHIP: if (rsub() < 2u) { vis_engine(th); break; } if (rsub() == 2u) { vis_chips(th); break; } {   /* D: the macro K1
                                                   names, its 16 steps as bars: the length lit, the loop bracketed, the
                                                   STEP under K3 framed, the one playing in white */
        int32_t m = P[P_MSEL], l = m < 3 ? P[P_MLV + m] : 0, ln = l > 16 ? l - 16 : l, cur = P[P_MSTEP] - 1;
        int32_t play = tm_awake && V.stage != ST_OFF && m < 3 && l ? (int32_t)mstep((uint32_t)m) : -1;
        fmt_param(P_MLV, l, t); s[0] = 0; cat(s, E_MSEL[m & 3]); cat(s, "  "); cat(s, m < 3 ? t : "");
        cv_text_fit(8, 0, 180, s, th->acc, 0);
        cv_text_fit(188, 0, 46, "60 Hz", C_MUTE, 2);
        if (m >= 3) {                           /* SWEEP: the pitch over the first 48 frames (0.8 s), 1 octave = 25 px */
            int32_t sw = 0, csw = P[P_CSWEEP] * (P[P_CSWEEP] < 0 ? -P[P_CSWEEP] : P[P_CSWEEP]) * 16 / 150, prev = -1;
            cv_rect(8, 55, 224, 1, C_DK);
            for (i = 0; i < 48; i++) {
                int32_t y = clampi(55 - (sw >> 4) * 25 / 256, 14, 100);
                cv_rect(8 + i * 4 + i / 2, y - 1, 4, 3, th->acc);
                if (prev >= 0 && prev != y) cv_rect(8 + i * 4 + i / 2, prev < y ? prev : y, 1, absi(prev - y), th->cyan);
                prev = y;
                sw = clampi(sw + csw, -5 * 4096, 4 * 4096);
            }
            break;
        }
        if (m == 1) cv_rect(8, 55, 224, 1, C_DK);   /* (PITCH: the note's line) */
        for (i = 0; i < 16; i++) {
            int32_t v = P[P_MV0 + m * 16 + i], x = 8 + i * 14, on = i < ln, y0, h;
            uint16_t c = !on ? C_DK : i == play ? C_TXT : th->acc;
            if (m == 1) { h = v * 40 / 12; y0 = h > 0 ? 55 - h : 55; h = h ? absi(h) : 1; }
            else { h = m ? v * 82 / 7 : v * 82 / 15; y0 = 98 - h; if (!h) { h = 1; y0 = 97; } }
            cv_rect(x + 1, y0, 11, h, c);
            if (i == cur) cv_frame(x - 1, 12, 15, 90, th->cyan);
        }
        if (l > 16) {                           /* (the loop: a bracket under its steps) */
            cv_rect(8, 106, ln * 14 - 2, 1, th->mut); cv_rect(8, 103, 1, 4, th->mut); cv_rect(8 + ln * 14 - 3, 103, 1, 4, th->mut);
        }
        break;
    }
    case PG_PAD: {                              /* the XY field, where the finger is; the routings; the keys */
        int32_t on = pad_on || pad_held, px = 10 + pad_x * 100 / 127, py = 104 - pad_y * 100 / 127;
        vk_crop(8, 2, 104, 104, C_MUTE);        /* the field by its corners, a dot each quarter; the finger's last
                                                   places (the motion layer), its cross; SPRING: the pull back */
        for (i = 1; i < 4; i++) for (k = 1; k < 4; k++) cv_rect(9 + i * 25, 3 + k * 25, 2, 2, C_DK);
        cv_line(px, 4, px, 104, on ? vk_c(th->acc, 110) : C_DK);
        cv_line(10, py, 110, py, on ? vk_c(th->cyan, 110) : C_DK);
        if (on && P[P_PADM] == 0) vk_dash(60, 54, px, py, th->mut);
        {                                       /* the GESTURE's path, where its replay is */
            uint32_t q, gn = g_n;
            for (q = 0; q < gn; q++) cv_pset(10 + g_x[q] * 100 / 127, 103 - g_y[q] * 99 / 127, P[P_GEST] ? th->mut : C_MUTE);
            if (g_act && g_pos < gn) vk_circ(10 + g_x[g_pos] * 100 / 127, 103 - g_y[g_pos] * 99 / 127, 4, th->mut);
        }
        vk_circ(px, py, on ? 5 : 3, on ? C_TXT : C_MUTE);
        for (k = 0; k < 2; k++) {
            uint32_t a = k ? P_YAMT : P_XAMT;
            s[0] = 0; cat(s, k ? "Y " : "X "); fmt_param(a - 1u, P[a - 1u], t); cat(s, t);
            cv_text_fit(120, 1 + k * 16, 114, s, !P[a] ? C_MUTE : k ? th->cyan : th->acc, 0);
        }
        s[0] = 0; cat(s, "PAD "); cat(s, E_PADM[P[P_PADM] % 3]);
        cv_text_fit(120, 34, 114, s, on ? C_TXT : C_MUTE, 0);
        s[0] = 0;
        if (g_rec) cat(s, g_rec == 1u ? "REC ARMED" : "RECORDING");
        else if (!g_n) cat(s, "NO GESTURE");
        else { cat(s, "GEST "); fmt_dec(t, (int32_t)g_n * 2, 100u, 1u, 0); cat(s, t); cat(s, "s "); cat(s, E_GEST[P[P_GEST] % 3]); }
        cv_text_fit(120, 50, 114, s, g_rec ? th->haz : g_n && P[P_GEST] ? th->mut : C_MUTE, 0);
        s[0] = 0; cat(s, "KEY VEL "); cat(s, E_KVEL[P[P_KVEL] % 3]);
        cv_text_fit(120, 66, 114, s, P[P_KVEL] ? th->mut : C_MUTE, 0);
        k = at_keys > at_midi ? at_keys : at_midi;
        cv_text_fit(120, 84, 24, "AT", P[P_ATAMT] ? C_TXT : C_MUTE, 0);
        cv_rect(146, 89, 88, 6, C_DK);
        cv_rect(146, 89, k * 88 / 127, 6, P[P_ATAMT] ? th->haz : C_MUTE);
        break;
    }
    }
    cv_blit(0, 40);
}
static uint32_t knob_ph(int32_t norm) { return ((uint32_t)norm + 225u) * 11930465u; }   /* degrees -> phase */
static int mod_src(uint32_t p)                  /* who moves the parameter now: 0 no one, 1 an LFO, 2 the RTPC, 3 pad / aftertouch */
{
    if ((P[P_L1MIX] && TGT[P[P_L1TGT]] == p) || (P[P_L2MIX] && TGT[P[P_L2TGT]] == p)) return 1;
    if (P[P_SECRET] && (rt_on || P[P_QINT]) && ((P[P_Q1A] && TGT[P[P_Q1T]] == p) || (P[P_Q2A] && TGT[P[P_Q2T]] == p) || (P[P_Q3A] && TGT[P[P_Q3T]] == p))) return 2;
    if (!P[P_SECRET]) return P[P_MAMT] && tm_menv && TGT[P[P_MTGT]] == p ? 2 : 0;
    if ((pad_on || pad_held) && ((P[P_XAMT] && TGT[P[P_XTGT]] == p) || (P[P_YAMT] && TGT[P[P_YTGT]] == p))) return 3;
    if (P[P_ATAMT] && (at_keys || at_midi) && TGT[P[P_ATTGT]] == p) return 3;
    if (g_act && ((P[P_XAMT] && TGT[P[P_XTGT]] == p) || (P[P_YAMT] && TGT[P[P_YTGT]] == p))) return 3;
    if (P[P_MAMT] && tm_menv && TGT[P[P_MTGT]] == p) return 2;
    return 0;
}
static int mod_any(void) { return g_act || tm_menv || P[P_L1MIX] || P[P_L2MIX] || rt_on || P[P_QINT] || pad_on || pad_held || at_keys || at_midi; }
static void glyph_lock(int32_t x, int32_t y, uint16_t c) { cv_frame(x + 1, y, 5, 5, c); cv_rect(x, y + 3, 7, 5, c); }
static void glyph_undo(int32_t x, int32_t y, uint16_t c)   /* an arrow turning back */
{
    cv_rect(x + 1, y + 2, 6, 1, c); cv_rect(x + 7, y + 3, 1, 4, c); cv_rect(x + 3, y + 7, 4, 1, c);
    cv_rect(x + 1, y + 1, 1, 3, c); cv_rect(x + 2, y, 1, 5, c);
}
/* EVA-01's knob row: four cells, each its knob's colour (K1 lime, K2 green, K3 purple, K4 bone). The knob turned last
 * fills its cell for a moment, black on colour. Top left the knob (an arc of dots; a list: its positions), top right
 * K1..K4 and a bar (orange: locked, else who modulates it), the name, the value big (numbers) or medium (words) */
static int eva_numlike(uint32_t p, const char *s)   /* a number with a unit: digits big, the unit small */
{
    uint32_t n = 0;
    int lc = 0;
    if (PD[p].fmt == F_TGT || PD[p].fmt == F_SLOT || PD[p].fmt == F_BLEND) return 0;
    if (*s == '+' || *s == '-') s++;
    if (*s < '0' || *s > '9') return 0;
    if (PD[p].fmt != F_ENUM) return 1;
    while ((*s >= '0' && *s <= '9') || *s == '.') s++;   /* a list: only "24dB", "60 Hz" (a unit after the number) */
    for (; s[n]; n++) if (s[n] >= 'a' && s[n] <= 'z') lc = 1;
    return lc && n <= 3u;
}
/* how a value fits a cell w px wide: 0 the number in D and the unit small (A, capitals: MS, HZ, DB), 1 the same with the number in M,
 * 2 a word in M (7: short enough for D), 3 a target: its page in Terminus and its name in M, 4 the name alone in M, 5 Terminus, 6 Terminus cut.
 * nb gets the number (or the target's page), *u the unit (or the target's name) */
static int eva_fits_d(uint32_t p, const char *s, int32_t w)   /* this value, all in D (a number and its unit, or a word) */
{
    uint32_t n = 0;
    char nb[16];
    if (eva_numlike(p, s)) {
        while (s[n] && n < 15u && ((s[n] >= '0' && s[n] <= '9') || s[n] == '.' || s[n] == '+' || s[n] == '-')) { nb[n] = s[n]; n++; }
        nb[n] = 0;
        return text_w(&FONT_D, nb) + 2 + text_w(&FONT_A, s + n) <= w;
    }
    return PD[p].fmt != F_TGT && text_w(&FONT_D, s) <= w;
}
/* a knob keeps one size: D only if every one of its values fits in D (no jumping between sizes while it turns).
 * Worked out the first time the knob is drawn (a few hundred values at most) */
static int eva_big_ok(uint32_t p, int32_t w)
{
    if (!eva_big[p]) {
        int32_t v;
        char t[40];
        eva_big[p] = 1;
        for (v = PD[p].lo; v <= p_hi(p) && eva_big[p] == 1; v++) { fmt_param(p, v, t); if (!eva_fits_d(p, t, w)) eva_big[p] = 2; }
    }
    return eva_big[p] == 1;
}
static int eva_plan(uint32_t p, const char *s, int32_t w, char *nb, const char **u)
{
    uint32_t n = 0;
    int big = eva_big_ok(p, w);
    *u = s; nb[0] = 0;
    if (PD[p].fmt == F_TGT) {
        while (s[n] && s[n] != ' ' && n < 7u) { nb[n] = s[n]; n++; }
        nb[n] = 0;
        *u = s[n] ? s + n + 1 : s + n;
        if (text_w(&FONT_S, nb) + 3 + text_w(&FONT_M, *u) <= w) return 3;
        if (text_w(&FONT_M, *u) <= w) return 4;
    } else if (eva_numlike(p, s)) {
        while (s[n] && n < 15u && ((s[n] >= '0' && s[n] <= '9') || s[n] == '.' || s[n] == '+' || s[n] == '-')) { nb[n] = s[n]; n++; }
        nb[n] = 0;
        *u = s + n;
        if (big && text_w(&FONT_D, nb) + 2 + text_w(&FONT_A, *u) <= w) return 0;
        if (text_w(&FONT_M, nb) + 2 + text_w(&FONT_A, *u) <= w) return 1;
    } else if (big && text_w(&FONT_D, s) <= w) return 7;   /* a short word: big, as the numbers */
    else if (text_w(&FONT_M, s) <= w) return 2;
    *u = s;
    return text_w(&FONT_S, s) <= w ? 5 : 6;
}
static void eva_value(int32_t x, int32_t yb, int32_t w, uint32_t p, const char *s, uint16_t fg, uint16_t fu)
{
    char nb[16];
    const char *u;
    int32_t e;
    switch (eva_plan(p, s, w, nb, &u)) {
    case 0: e = cv_text(x, yb - FONT_D_BASE, &FONT_D, nb, fg); cv_text(e + 2, yb - FONT_A_BASE, &FONT_A, u, fu); break;
    case 1: e = cv_text(x, yb - FONT_M_BASE, &FONT_M, nb, fg); cv_text(e + 2, yb - FONT_A_BASE, &FONT_A, u, fu); break;
    case 2: cv_text(x, yb - FONT_M_BASE, &FONT_M, s, fg); break;
    case 7: cv_text(x, yb - FONT_D_BASE, &FONT_D, s, fg); break;
    case 3: e = cv_text(x, yb - TER_BASE, &FONT_S, nb, fu); cv_text(e + 3, yb - FONT_M_BASE, &FONT_M, u, fg); break;
    case 4: cv_text(x, yb - FONT_M_BASE, &FONT_M, u, fg); break;
    default: cv_text_fit(x, yb - TER_BASE, w, s, fg, 0); break;
    }
}
/* the other themes' knob text, centred: Terminus; what is wider, in M on Terminus' baseline (no cut "TARGET") */
static void fit_text(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c)
{
    int32_t tw = text_w(&FONT_S, s);
    if (tw > w && text_w(&FONT_M, s) > w && *s >= '0' && *s <= '9') {   /* a target too long: its name without the page */
        const char *q = s;
        while (*q && *q != ' ') q++;
        if (*q) s = q + 1;
        tw = text_w(&FONT_S, s);
    }
    if (tw > w && text_w(&FONT_M, s) <= w) { tw = text_w(&FONT_M, s); cv_text(x + (w - tw) / 2, y + TER_BASE - FONT_M_BASE, &FONT_M, s, c); }
    else cv_text_fit(x, y, w, s, c, 1);
}
static void eva_knobs(void)
{
    uint32_t k;
    char s[24];
    cv_begin(240, 64, EV_BG);
    cv_rect(0, 0, 240, 1, EV_MUT);
    for (k = 0; k < 4u; k++) {
        uint32_t p = kparam(k), a;
        int32_t x = (int32_t)k * 60, cx = x + 12, cy = 14, lo, rng, norm, en, nopt, xx, yy;
        if (p != NO && !p_hi(p) && p >= P_E1 && p <= P_E7) p = NO;   /* (ND07's engine: no knob there) */
        int src, locked, list, act, off = 0;
        uint16_t kc, fg, sb, cell;
        char kn[3];
        if (k) cv_rect(x, 1, 1, 63, EV_LN);
        if (p == NO) {                          /* nothing here: hatched */
            for (yy = 2; yy < 64; yy++)
                for (xx = x + 2; xx < x + 60; xx++)
                    if (((xx + yy) % 7) == 0) cv_pset(xx, yy, EV_HATCH);
            continue;
        }
        lo = PD[p].lo; rng = p_hi(p) - lo ? p_hi(p) - lo : 1;
        norm = ((clampi(P[p], lo, p_hi(p)) - lo) * 270) / rng; en = ((clampi(E[p], lo, p_hi(p)) - lo) * 270) / rng;
        src = mod_src(p); locked = lock_get(p);
        nopt = rng + 1;
        list = p_list(p) && nopt <= 8;
        act = k == hot_k && fm1_ms - hot_t < 1200u;
        cell = locked ? EV_ORG : EV_KC[k];
        if (act) cv_rect(x + 1, 1, 59, 63, cell);
        fg = act ? EV_INK : locked ? EV_ORG : src ? EV_GRN : EV_TXT;
        sb = act ? EV_INK : EV_MUT;
        kc = act ? EV_INK : mutant ? EV_PUR : cell;
        if (list) {                             /* its positions, the one it is on (OFF / BYPASS: grey) */
            const char *e0 = PD[p].en ? PD[p].en[0] : "";
            int32_t q, x0 = x + 5, pitch = nopt * 6 <= 37 ? 6 : 37 / nopt;   /* (clear of K1..K4: 37 px at most) */
            off = P[p] == lo && !locked && ((e0[0] == 'O' && e0[1] == 'F') || (e0[0] == 'B' && e0[1] == 'Y'));
            for (q = 0; q < nopt; q++) {
                int32_t qx = x0 + q * pitch;
                if (q == P[p] - lo) cv_rect(qx, cy - 3, pitch - 1, 6, off && !act ? EV_MUT : kc);
                else { cv_rect(qx, cy + 2, pitch - 1, 1, act ? EV_INK : EV_LN); }
            }
        } else {                                /* an arc of dots from 7 o'clock (+-: from 12), the pointer */
            int32_t z = lo < 0 && p_hi(p) > 0 ? (-lo * 270) / rng : 0, from = norm < z ? norm : z, to = norm < z ? z : norm;
            for (a = 0; a <= 270u; a += 15u) {
                uint32_t ph = knob_ph((int32_t)a);
                int lit = (int32_t)a + 7 >= from && (int32_t)a - 7 <= to && (z || (int32_t)a <= norm);
                cv_rect(cx + (isin(ph) * 9 >> 15) - 1, cy - (isin(ph + 0x40000000u) * 9 >> 15) - 1, 2, 2, lit ? kc : act ? EV_INK : EV_LN);
            }
            { uint32_t ph = knob_ph(norm); cv_line(cx, cy, cx + (isin(ph) * 5 >> 15), cy - (isin(ph + 0x40000000u) * 5 >> 15), kc); }
            if (src && en != norm) { uint32_t ph = knob_ph(en); cv_rect(cx + (isin(ph) * 9 >> 15) - 2, cy - (isin(ph + 0x40000000u) * 9 >> 15) - 2, 4, 4, act ? EV_INK : EV_GRN); }
        }
        kn[0] = 'K'; kn[1] = (char)('1' + k); kn[2] = 0;
        cv_text(x + 57 - text_w(&FONT_A, kn), 6 - FONT_A_CAP, &FONT_A, kn, sb);
        if (locked || src) cv_rect(x + 34, 18, 23, 2, act ? EV_INK : locked ? EV_ORG : src == 1 ? EV_GRN : src == 2 ? EV_PUR : EV_TXT);
        if (text_w(&FONT_A, pname(p)) <= 55) cv_text(x + 3, 30 - FONT_A_CAP, &FONT_A, pname(p), locked && !act ? EV_ORG : sb);
        else cv_text_fit(x + 3, 38 - TER_BASE, 55, pname(p), locked && !act ? EV_ORG : sb, 0);
        fmt_param(p, src && !list ? clampi(E[p], lo, p_hi(p)) : P[p], s);   /* (modulated: where it is now) */
        eva_value(x + 3, 57, 56, p, s, off && !act ? EV_MUT : fg, sb);
    }
    cv_blit(0, 152);
}
/* a knob by what it is: a list as its positions in a row (two: a switch), a +- one as an arc from 12 o'clock, the rest as
 * an arc from the left. Orange with a padlock: locked. A dot and a ring marker: something modulates it (where it is now) */
static void draw_knobs(void)
{
    const theme_t *th = &TH;
    uint32_t k;
    char s[24];
    if (EVA) { eva_knobs(); return; }
    cv_begin(240, 64, th->panel);
    for (k = 0; k < 4u; k++) {
        uint32_t p = kparam(k), a;
        int32_t x = 2 + (int32_t)k * 60, cx = x + 28, cy = 16, lo, rng, norm, en, nopt;
        if (p != NO && !p_hi(p) && p >= P_E1 && p <= P_E7) p = NO;   /* (ND07's engine: no knob there) */
        int src, locked, list;
        uint16_t c;
        if (p == NO) { for (a = 0; a < 56u; a += 4u) cv_rect(x + (int32_t)a, 31, 2, 1, C_DK); continue; }
        lo = PD[p].lo; rng = p_hi(p) - lo ? p_hi(p) - lo : 1;
        norm = ((clampi(P[p], lo, p_hi(p)) - lo) * 270) / rng; en = ((clampi(E[p], lo, p_hi(p)) - lo) * 270) / rng;
        src = mod_src(p); locked = lock_get(p);
        nopt = rng + 1;
        list = p_list(p) && nopt <= 8;
        c = locked ? th->haz : mutant ? th->mut : th->acc;
        cv_rect(x, 0, 56, 63, th->box);
        if (list && nopt == 2) {                /* a switch */
            int on = P[p] != lo;
            cv_rect(cx - 13, cy - 6, 26, 12, on ? c : C_DK);
            cv_rect(on ? cx + 2 : cx - 11, cy - 4, 9, 8, on ? RGB(10, 10, 12) : C_MUTE);
        } else if (list) {                      /* its positions, the one it is on */
            int32_t w = (48 - (nopt - 1) * 2) / nopt, x0 = cx - (nopt * w + (nopt - 1) * 2) / 2, q;
            const char *e0 = PD[p].en ? PD[p].en[0] : "";
            int off = P[p] == lo && !locked && ((e0[0] == 'O' && e0[1] == 'F') || (e0[0] == 'B' && e0[1] == 'Y'));   /* on OFF / BYPASS */
            for (q = 0; q < nopt; q++) {
                int here = q == P[p] - lo;
                cv_rect(x0 + q * (w + 2), here ? cy - 6 : cy - 2, w, here ? 12 : 4, here ? (off ? C_MUTE : c) : C_DK);
            }
        } else {
            int32_t z = lo < 0 && p_hi(p) > 0 ? (-lo * 270) / rng : 0, from = norm < z ? norm : z, to = norm < z ? z : norm;
            for (a = 0; a <= 270u; a += 10u) {
                uint32_t ph = knob_ph((int32_t)a);
                int lit = (int32_t)a + 5 >= from && (int32_t)a - 5 <= to && (z || (int32_t)a <= norm);
                cv_rect(cx + (isin(ph) * 13 >> 15) - 1, cy - (isin(ph + 0x40000000u) * 13 >> 15) - 1, 2, 2, lit ? c : C_DK);
            }
            { uint32_t ph = knob_ph(norm); cv_line(cx, cy, cx + (isin(ph) * 9 >> 15), cy - (isin(ph + 0x40000000u) * 9 >> 15), locked ? th->haz : C_TXT); }
            if (src && en != norm) { uint32_t ph = knob_ph(en); cv_rect(cx + (isin(ph) * 13 >> 15) - 2, cy - (isin(ph + 0x40000000u) * 13 >> 15) - 2, 4, 4, th->cyan); }
        }
        if (src) cv_rect(x + 3, 3, 5, 5, src == 1 ? th->cyan : src == 2 ? th->mut : C_TXT);
        if (locked) glyph_lock(x + 46, 3, th->haz);
        fit_text(x - 1, 30, 58, pname(p), locked ? th->haz : C_MUTE);   /* 7 characters (8: narrower) */
        fmt_param(p, src && !list ? clampi(E[p], lo, p_hi(p)) : P[p], s);       /* (modulated: where it is now) */
        fit_text(x - 1, 45, 58, s, locked ? th->haz : src ? th->cyan : C_TXT);
    }
    cv_blit(0, 152);
}
static const char *sel_hint(void)               /* what a tap on SEL does on this page */
{
    switch (pg_view()) {
    case PG_SRC: return rec_state == REC_IDLE ? "REC ARM" : rec_state == REC_ARMED ? "CANCEL" : "REC STOP";
    case PG_SPC: return P[P_SPASS] ? "PLAY PASS" : "PLAY";
    case PG_VAR: return sub == 1u ? (var_store_b() ? "STORE B" : "STORE A") : "NEW SEED";
    case PG_BAT: return batch_on || ft_on ? "STOP" : sub == 1u ? "FIRE" : "BATCH";
    case PG_RTPC: return rt_on ? "STOP" : "SWEEP";
    case PG_LAB: return "APPLY";
    case PG_PHY: return ph_on ? "STOP" : "PLAY";
    case PG_PAD: return g_rec ? "CANCEL" : "REC GEST";
    case PG_ASSET: return sub == 2u ? "LOAD USER" : sub ? "NEW SFX" : "LOAD";
    default: return "RANDOMIZE";
    }
}
static uint32_t ft_pk, ft_px = 0xFFFFu, ft_hold, ft_hold_t;   /* the footer's meter: the peak, drawn at, held */
static void eva_footer(void)                    /* SEL's job here on lime; messages on a purple bar; the meter */
{
    char t[12];
    uint32_t nl = 0, p;
    int32_t x = 118, px, hx;
    cv_begin(240, 24, EV_BG);
    cv_rect(0, 0, 240, 1, EV_LN);
    if (toast[0]) { cv_rect(0, 1, 194, 23, EV_PUR); cv_text_fit(5, 18 - TER_BASE, 184, toast, EV_INK, 0); }
    else {
        cv_rect(3, 5, 29, 15, EV_LIM);
        cv_text(6, 17 - TER_BASE, &FONT_S, "SEL", EV_INK);
        cv_text_fit(37, 17 - TER_BASE, 78, sel_hint(), EV_TXT, 0);
        for (p = 0; p < NP; p++) nl += (uint32_t)lock_get(p);
#ifndef DINGHY_HOST
        fmt_num(t, (int32_t)tm_cpu, 0); cat(t, "%");
        cv_text(x, 17 - TER_BASE, &FONT_S, t, tm_cpu > 85u ? EV_ORG : EV_MUT); x += text_w(&FONT_S, t) + 5;
#endif
        if (nl) { fmt_num(t, (int32_t)nl, 0); glyph_lock(x, 8, EV_ORG); cv_text(x + 9, 17 - TER_BASE, &FONT_S, t, EV_ORG); x += 9 + text_w(&FONT_S, t) + 5; }
        if (oct_shift) { fmt_num(t, oct_shift, 1); cv_text(x, 17 - TER_BASE, &FONT_S, t, EV_GRN); x += text_w(&FONT_S, t) + 5; }
        if (undo_n && x < 172) { fmt_num(t, (int32_t)undo_n, 0); glyph_undo(x, 8, EV_MUT); cv_text(x + 10, 17 - TER_BASE, &FONT_S, t, EV_MUT); x += 10 + text_w(&FONT_S, t) + 5; }
        if (SL[cur_slot].dirty && x < 188) cv_rect(x, 9, 6, 6, EV_ORG);
    }
    px = meter_px(ft_pk, 36); hx = meter_px(ft_hold, 36);
    cv_rect(200, 9, 36, 7, EV_LN);
    cv_rect(200, 9, px, 7, EV_LIM);
    if (px > 30) cv_rect(230, 9, px - 30, 7, EV_ORG);
    if (hx > 1) cv_rect(199 + hx, 6, 1, 13, hx > 30 ? EV_ORG : EV_TXT);
    ft_px = (uint32_t)px;
    cv_blit(0, 216);
}
static void draw_footer(void)
{
    const theme_t *th = &TH;
    char t[12];
    uint32_t nl = 0, p;
    int32_t x = 118, px, hx;
    if (EVA) { eva_footer(); return; }
    cv_begin(240, 24, RGB(10, 10, 12));
    cv_rect(0, 0, 240, 1, th->border);
    if (toast[0]) cv_text_fit(4, 4, 190, toast, th->mut, 0);
    else {
        cv_rect(4, 6, 27, 13, C_DK);
        cv_text(6, 4, &FONT_S, "SEL", th->acc);
        cv_text_fit(35, 4, 80, sel_hint(), C_MUTE, 0);
        for (p = 0; p < NP; p++) nl += (uint32_t)lock_get(p);
#ifndef DINGHY_HOST
        fmt_num(t, (int32_t)tm_cpu, 0); cat(t, "%");
        cv_text(x, 4, &FONT_S, t, tm_cpu > 85u ? th->haz : C_MUTE); x += text_w(&FONT_S, t) + 5;
#endif
        if (nl) { fmt_num(t, (int32_t)nl, 0); glyph_lock(x, 8, th->haz); cv_text(x + 9, 4, &FONT_S, t, th->haz); x += 9 + text_w(&FONT_S, t) + 5; }
        if (oct_shift) { fmt_num(t, oct_shift, 1); cv_text(x, 4, &FONT_S, t, th->cyan); x += text_w(&FONT_S, t) + 5; }
        if (undo_n && x < 172) { fmt_num(t, (int32_t)undo_n, 0); glyph_undo(x, 8, C_MUTE); cv_text(x + 10, 4, &FONT_S, t, C_MUTE); x += 10 + text_w(&FONT_S, t) + 5; }
        if (SL[cur_slot].dirty && x < 188) cv_rect(x, 9, 6, 6, th->haz);   /* (a recording not in flash yet: SAVE) */
    }
    px = meter_px(ft_pk, 36); hx = meter_px(ft_hold, 36);   /* -48 .. 0 dBFS; the last 3 dB hot */
    cv_rect(200, 8, 36, 8, RGB(22, 22, 27));
    cv_rect(200, 8, px, 8, th->cyan);
    if (px > 30) cv_rect(230, 8, px - 30, 8, th->haz);
    if (hx > 1) cv_rect(199 + hx, 6, 1, 12, hx > 30 ? th->haz : C_TXT);
    ft_px = (uint32_t)px;
    cv_blit(0, 216);
}
