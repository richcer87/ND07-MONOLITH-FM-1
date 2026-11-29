/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the screen: the header, the CRT, the motion layer and its kit.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== the screen */
typedef struct { uint16_t acc, cyan, mut, haz, panel, box, border; } theme_t;
#define NTHEME 5u
static const theme_t THEMES[NTHEME] = {
    {RGB(189, 112, 255), RGB(82, 250, 133), RGB(158, 255, 51), RGB(255, 138, 41), RGB(17, 17, 20), RGB(26, 26, 31), RGB(50, 48, 60)},
    {RGB(250, 71, 66), RGB(255, 199, 51), RGB(250, 97, 209), RGB(255, 214, 61), RGB(20, 16, 17), RGB(30, 24, 26), RGB(60, 43, 46)},
    {RGB(255, 173, 41), RGB(77, 209, 255), RGB(140, 250, 255), RGB(255, 122, 46), RGB(19, 18, 18), RGB(28, 28, 27), RGB(54, 51, 48)},
    {RGB(230, 125, 201), RGB(89, 224, 245), RGB(140, 255, 56), RGB(255, 194, 26), RGB(18, 18, 21), RGB(27, 27, 32), RGB(47, 47, 57)},
    {RGB(158, 255, 51), RGB(82, 250, 133), RGB(189, 112, 255), RGB(255, 138, 41), RGB(11, 10, 16), RGB(20, 19, 27), RGB(46, 44, 58)},
};
#define TH (THEMES[(uint32_t)P[P_THEME] % NTHEME])
/* EVA-01 (Acid Eva-01): the 01 TEST colours as acid graphics. Purple is the structure (the page, the rules, the
 * messages), lime what you touch, green the signal, orange a lock or a warning; flat blocks, crop marks, no frames */
#include "eva_font.h"
#define EVA (P[P_THEME] == 4)
#define EV_BG RGB(11, 10, 16)
#define EV_LN RGB(46, 44, 58)
#define EV_HATCH RGB(28, 26, 36)
#define EV_PUR RGB(189, 112, 255)
#define EV_GRN RGB(82, 250, 133)
#define EV_LIM RGB(158, 255, 51)
#define EV_ORG RGB(255, 138, 41)
#define EV_TXT RGB(236, 234, 242)
#define EV_MUT RGB(140, 145, 165)
#define EV_INK RGB(0, 0, 0)
#define TER_BASE 12                             /* Terminus 8x16: the baseline row */
static const uint16_t EV_KC[4] = {EV_LIM, EV_GRN, EV_PUR, EV_TXT};   /* (the knobs' colours, EVA-01) */
static uint32_t hot_k = 4u, hot_t;              /* the knob turned last, when (EVA: its cell lights up a moment) */
#define C_TXT RGB(232, 236, 245)
#define C_MUTE RGB(140, 145, 165)
#define C_DK RGB(46, 46, 56)

static void fmt_num(char *s, int32_t v, int sign)
{
    char t[12];
    uint32_t i = 0, j = 0, u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0) s[j++] = '-'; else if (sign) s[j++] = '+';
    do { t[i++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (i) s[j++] = t[--i];
    s[j] = 0;
}
static void cat(char *s, const char *a) { while (*s) s++; while (*a) *s++ = *a++; *s = 0; }
static void fmt_dec(char *s, int32_t v, uint32_t div, uint32_t places, int sign)
{
    int32_t whole = absi(v) / (int32_t)div, fr = absi(v) % (int32_t)div;
    char f[8];
    uint32_t k;
    fmt_num(s, v < 0 ? -whole : whole, sign);
    if (v < 0 && whole == 0) { s[0] = '-'; s[1] = '0'; s[2] = 0; }
    if (!places) return;
    cat(s, ".");
    for (k = 0; k < places; k++) { fr *= 10; f[k] = (char)('0' + fr / (int32_t)div); fr %= (int32_t)div; }
    f[places] = 0;
    cat(s, f);
}
static void fmt_hz(char *s, uint32_t hz)
{
    if (hz >= 1000u) { fmt_dec(s, (int32_t)hz, 1000u, hz >= 10000u ? 1u : 2u, 0); cat(s, "k"); }
    else { fmt_num(s, (int32_t)hz, 0); cat(s, "Hz"); }
}
static void fmt_ms(char *s, uint32_t ms)
{
    if (ms >= 1000u) { fmt_dec(s, (int32_t)ms, 1000u, ms >= 10000u ? 0u : 1u, 0); cat(s, "s"); }
    else { fmt_num(s, (int32_t)ms, 0); cat(s, "ms"); }
}
static void fmt_chz(char *s, uint32_t chz) { fmt_dec(s, (int32_t)chz, 100u, chz < 100u ? 2u : chz < 1000u ? 1u : 0u, 0); cat(s, "Hz"); }
static void slot_name(char *s, uint32_t i)
{
    s[0] = 0;
    if (SL[i].user) { cat(s, "USER "); s[5] = (char)('1' + i); s[6] = 0; }
    else cat(s, FSMP_NAME[i]);
}
static void fmt_param(uint32_t p, int32_t v, char *s)
{
    s[0] = 0;
    switch (PD[p].fmt) {
    case F_ENUM: cat(s, PD[p].en[clampi(v, PD[p].lo, PD[p].hi)]); break;
    case F_PCT: fmt_num(s, v, 0); cat(s, "%"); break;
    case F_MLEN: if (!v) cat(s, "OFF"); else { fmt_num(s, v > 16 ? v - 16 : v, 0); cat(s, v > 16 ? " LOOP" : " ONCE"); } break;
    case F_TIM: {                               /* TIMBRE: what the step sets, the engine's own (0: its knobs) */
        static const char *const TN[5][8] = {{"KNOBS", "12.5%", "25%", "50%", "75%", "N SHORT", "N LONG", "KNOBS"},
                                             {"KNOBS", "TONE", "NOISE", "TONE+NS", "BUZZER", "SYNCBUZ", "TONE", "TONE"},
                                             {"KNOBS", "-9dB", "-6dB", "-3dB", "0dB", "+3dB", "+6dB", "+9dB"},
                                             {"KNOBS", "12.5%", "25%", "50%", "75%", "50%+NS", "NOISE", "SHORT"},
                                             {"KNOBS", "12.5%", "25%", "50%", "75%", "TRI", "NOISE", "SHORT"}};
        int32_t g = P[P_ENG];
        cat(s, g == 3 || g == 4 ? (v ? "-" : "KNOBS") : TN[g == 1 ? 1 : g == 2 ? 2 : g == 5 ? 3 : g == 6 ? 4 : 0][clampi(v, 0, 7)]);
        break;
    }
    case F_CENT: fmt_num(s, v, 0); cat(s, "c"); break;
    case F_LI: fmt_hz(s, T_HZ[clampi(v, 0, 1023)]); break;
    case F_SEC10: if (!v) cat(s, "OFF"); else { fmt_dec(s, v, 10u, 1u, 0); cat(s, "s"); } break;
    case F_RPM: fmt_num(s, v, 0); cat(s, "rpm"); break;
    case F_SPR: fmt_num(s, v * 2, 0); cat(s, "%"); break;
    case F_PM: fmt_num(s, v, 1); cat(s, "%"); break;
    case F_X100: fmt_dec(s, v, 100u, 2u, 0); cat(s, "x"); break;
    case F_ATT: fmt_ms(s, T_ATT_MS[v]); break;
    case F_DEC: fmt_ms(s, T_DEC_MS[v]); break;
    case F_REL: fmt_ms(s, T_REL_MS[v]); break;
    case F_GLIDE: if (v) fmt_ms(s, T_GLIDE_MS[v]); else cat(s, "OFF"); break;
    case F_DTIME: fmt_ms(s, T_DTIME_MS[v]); break;
    case F_RDEC: fmt_ms(s, T_RDEC_MS[v]); break;
    case F_MS: fmt_num(s, v, 0); cat(s, "ms"); break;
    case F_DENS: fmt_num(s, v, 0); cat(s, "/s"); break;
    case F_RFHZ: fmt_hz(s, T_HZ[T_RF_LI[v]]); break;
    case F_XLO: fmt_hz(s, T_HZ[T_XLO_LI[v]]); break;
    case F_XHI: fmt_hz(s, T_HZ[T_XHI_LI[v]]); break;
    case F_RATE: fmt_chz(s, T_RATE_CHZ[v]); break;
    case F_FRATE: fmt_chz(s, T_FRATE_CHZ[v]); break;
    case F_LRATE: fmt_chz(s, T_LRATE_CHZ[v]); break;
    case F_DBH: fmt_dec(s, v * 5, 10u, 1u, 1); cat(s, "dB"); break;
    case F_SEMI: fmt_num(s, v, 1); cat(s, "st"); break;
    case F_SLOT: slot_name(s, (uint32_t)v); break;
    case F_OXLO: fmt_hz(s, T_HZ[T_OXLO_LI[v]]); break;
    case F_OXHI: fmt_hz(s, T_HZ[T_OXHI_LI[v]]); break;
    case F_TSC: fmt_dec(s, (int32_t)((100u * exp2_q16(((v - 50) * 256 * 17) >> 8)) >> 16), 100u, 2u, 0); cat(s, "x"); break;
    case F_BLEND: cat(s, "S"); fmt_num(s + 1, v, 0); cat(s, "%"); break;
    case F_TGT: { uint32_t t = TGT[clampi(v, 0, NTGT - 1)]; fmt_num(s, (int32_t)page_no(PMOD[t]), 0); cat(s, " "); cat(s, PD[t].name); break; }
    case F_ZDEC: fmt_ms(s, zdec_ms(v * 256)); break;
    case F_BITS: if (v >= 16) cat(s, "OFF"); else { fmt_num(s, v, 0); cat(s, "bit"); } break;
    case F_XSR: if (!v) cat(s, "OFF"); else fmt_hz(s, (uint32_t)((44100u * exp2_q16(-(v * 31)) + 32768u) >> 16)); break;
    case F_XRHZ: fmt_hz(s, (20u * exp2_q16(v * 32)) >> 16); break;
    case F_BSPC: if (!v) cat(s, "AUTO"); else fmt_ms(s, (uint32_t)v * 500u); break;
    case F_ERATE: if (!P[P_ENG]) cat(s, "--"); else fmt_hz(s, emu_rate(P[P_ENG], v * 256)); break;
    case F_ETIME: fmt_num(s, v * 16, 0); cat(s, "ms"); break;
    case F_ETONE: fmt_hz(s, (1500u * exp2_q16(v * 957 / 100)) >> 16); break;
    case F_ENG: {                               /* ENGINE's seven: as the engine reads them */
        const eparam_t *ep = &EPD[ENG_G][clampi((int32_t)p - P_E1, 0, 6)];
        v = clampi(v, 0, ep->hi);
        switch (ep->fmt) {
        case EF_PCT: fmt_num(s, v, 0); cat(s, "%"); break;
        case EF_EN: cat(s, ep->en[v]); break;
        case EF_ENV7: if (v == 7) cat(s, "OFF"); else { char t[4]; cat(s, v < 7 ? "DOWN " : "UP "); fmt_num(t, absi(v - 7), 0); cat(s, t); } break;
        case EF_ZHZ: if (!v) cat(s, "OFF"); else { fmt_num(s, 2 + v * 58 / 100, 0); cat(s, "Hz"); } break;
        case EF_NP: fmt_hz(s, 125000u / (uint32_t)(v ? v : 1)); break;
        case EF_YRATE:
            if (P[P_E1] >= 3) { static const char *const BM[5] = {"NOTE/4", "NOTE/2", "NOTE", "NOTEx2", "NOTEx4"}; cat(s, BM[v * 5 / 101]); }
            else {                              /* (as its period EP makes it: 2 MHz / 256 / EP) */
                uint32_t c = (25u * exp2_q16(v * 256 / 10)) >> 16, ep = (781250u + (c >> 1)) / (c ? c : 1u);
                fmt_chz(s, 781250u / (ep < 1u ? 1u : ep > 65535u ? 65535u : ep));
            }
            break;
        case EF_DEC: if (!v) cat(s, "HOLD"); else fmt_ms(s, (3000u * exp2_q16(-v * 2099 / 100)) >> 16); break;
        case EF_MS16: fmt_num(s, v * 16, 0); cat(s, "ms"); break;
        case EF_LHZ: fmt_chz(s, SCSP_LFOF[(v * 31 + 50) / 100]); break;
        case EF_CH3: if (!v) cat(s, "OFF"); else if (v <= 30) { fmt_num(s, v, 0); cat(s, "DT"); } else { fmt_num(s, (v - 30) * 10 / 7, 0); cat(s, "%"); } break;   /* (1..30 the DETUNE, then CH3 %) */
        default: if (!ep->hi) cat(s, "-"); else fmt_num(s, v, 0);
        }
        break;
    }
    default: fmt_num(s, v, 0); break;
    }
}
/* FONT_S at twice its size (the seed): the 32 px font without its 24 KB table */
static void cv_text_x2(int32_t x, int32_t y, const char *s, uint16_t c)
{
    const felucca_font_t *f = &FONT_S;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                if ((gx & 1u) ? (v & 15u) : (v >> 4))
                    cv_rect(x + 2 * ((int32_t)gx - f->pad), y + 2 * (int32_t)gy, 2, 2, c);
            }
        x += 2 * f->adv[gi];
    }
}
static void cv_text_fit(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c, int align)
{
    char t[40];
    uint32_t n = 0;
    while (s[n] && n < sizeof t - 1u) { t[n] = s[n]; n++; }
    t[n] = 0;
    while (n > 1u && text_w(&FONT_S, t) > w) t[--n] = 0;
    if (align == 1) x += (w - text_w(&FONT_S, t)) / 2;
    else if (align == 2) x += w - text_w(&FONT_S, t);
    cv_text(x, y, &FONT_S, t, c);
}
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c); cv_rect(x, y + h - 1, w, 1, c); cv_rect(x, y, 1, h, c); cv_rect(x + w - 1, y, 1, h, c);
}

/* the screen, top to bottom: the chain map (every module a tick: lit = at work, underlined = the page), the page and
 * its knob sets; the module's display; the four knobs; SEL's action here, the locks, UNDO, the octave, the level */
static int page_on(uint32_t m)                  /* is the module doing something to the sound? */
{
    switch (m) {
    case PG_SRC: case PG_ENV: return 1;
    case PG_CHIP: return P[P_ENG] || K.c_on || K.em || (P[P_WAVE] >= W_CPLS && P[P_WAVE] <= W_CNSE && P[P_MODE] != 1);
    case PG_RES: return P[P_ZMIX] != 0;
    case PG_GRN: return (P[P_GMODE] || P[P_GFRZ]) && P[P_MODE] != 0;
    case PG_DST: return K.x_on;
    case PG_EQ: return K.eq_on;
    case PG_FLT: return P[P_RFMODE] != 0;
    case PG_OTT: return K.ott;
    case PG_DLY: return P[P_DMIX] || P[P_FMIX];
    case PG_REV: return P[P_RMIX] || P[P_SDIST] || P[P_SOCCL] || P[P_SPASS];
    case PG_VAR: return P[P_VARY] || P[P_VKEYS] || morph_on;
    case PG_BAT: return batch_on || ft_on;
    case PG_PHY: return P[P_PMODE] != 0;
    case PG_LAB: return SL[cur_slot].dirty != 0;
    case PG_ASSET: return asset_cur != 255u;
    case PG_LFO: return P[P_L1MIX] || P[P_L2MIX];
    case PG_RTPC: return (rt_on || P[P_QINT]) && (P[P_Q1A] || P[P_Q2A] || P[P_Q3A]);
    default: return pad_on || pad_held || g_act || (P[P_ATAMT] && (at_keys || at_midi));
    }
}
static uint32_t map_bits(void) { uint32_t m, b = 0; for (m = 0; m < NPAGE; m++) b |= (uint32_t)page_on(m) << m; return b; }
static uint32_t map_drawn;
/* EVA-01's header: the page number on a purple block, the name big; under it the chain (a tick a module, lime: here)
 * and the knob sets (A B C D) */
static void eva_header(void)
{
    char s[4];
    uint32_t m, k, n = nsub(page);
    int32_t x = 42, w;
    cv_begin(240, 40, EV_BG);
    cv_rect(0, 0, 36, 38, mutant ? EV_LIM : EV_PUR);
    s[0] = (char)('0' + page_no(page) / 10u); s[1] = (char)('0' + page_no(page) % 10u); s[2] = 0;
    w = text_w(&FONT_D, s);
    cv_text(18 - w / 2, 12 - FONT_D_CAP, &FONT_D, s, EV_INK);
    if (text_w(&FONT_D, PAGE_NAME[page]) <= 194) cv_text(43, 5 - FONT_D_CAP, &FONT_D, PAGE_NAME[page], EV_TXT);
    else cv_text(43, 18 - FONT_M_BASE, &FONT_M, PAGE_NAME[page], EV_TXT);
    map_drawn = map_bits();
    for (m = 0; m < NPAGE; m++) {               /* a tick a page, a gap between the buttons' groups */
        int on = (int)(map_drawn >> m & 1u);
        if (pg_hidden(m)) continue;
        uint16_t c = m == page ? (on ? EV_LIM : EV_TXT) : m == PG_VAR && morph_on ? EV_PUR : on ? EV_GRN : EV_LN;
        if (m && PAGE_GRP[m] != PAGE_GRP[m - 1u]) x += 3;   /* (19 ticks end at 158: clear of A B C D at 173) */
        cv_rect(x, on || m == page ? 27 : 32, 4, on || m == page ? 8 : 3, c);
        if (m == page) cv_rect(x - 1, 36, 6, 1, EV_LIM);
        x += 5;
    }
    for (k = 0; k < n && n > 1u; k++) {         /* the knob sets */
        int32_t tx = 237 - (int32_t)(n - k) * 16;
        char l[2];
        l[0] = (char)('A' + k); l[1] = 0;
        if (sub == k) cv_rect(tx, 25, 14, 12, EV_TXT);
        cv_text(tx + 7 - text_w(&FONT_A, l) / 2, 27 - FONT_A_CAP, &FONT_A, l, sub == k ? EV_INK : EV_MUT);
    }
    cv_rect(0, 38, 240, 2, EV_PUR);
    cv_blit(0, 0);
}
static void draw_header(void)
{
    const theme_t *th = &TH;
    char s[8];
    uint32_t m, k;
    int32_t x = 66;
    if (EVA) { eva_header(); return; }
    cv_begin(240, 40, th->panel);
    cv_rect(4, 3, 7, 14, RGB(8, 8, 10)); cv_rect(5, 5, 2, 10, th->acc); cv_rect(8, 8, 2, 7, th->cyan);
    cv_text(15, 1, &FONT_S, "ND-07", mutant ? th->mut : C_TXT);
    map_drawn = map_bits();
    for (m = 0; m < NPAGE; m++) {               /* the chain: a tick a module, a gap between the buttons' groups */
        int on = (int)(map_drawn >> m & 1u);
        if (pg_hidden(m)) continue;
        if (m && PAGE_GRP[m] != PAGE_GRP[m - 1u]) x += 4;
        cv_rect(x, on ? 4 : 8, 4, on ? 10 : 6, m == PG_VAR && morph_on ? th->mut : on ? th->cyan : C_DK);
        if (m == page) cv_rect(x - 1, 16, 6, 2, th->acc);
        x += 6;                                 /* (19 ticks: 66 .. 208) */
    }
    cv_rect(0, 19, 240, 1, th->border);
    s[0] = (char)('0' + page_no(page) / 10u); s[1] = (char)('0' + page_no(page) % 10u); s[2] = 0;
    cv_rect(3, 23, 20, 14, mutant ? th->mut : th->acc);
    cv_text(5, 21, &FONT_S, s, RGB(10, 10, 12));
    cv_text_fit(28, 21, 236 - 18 * (int32_t)nsub(page) - 30, PAGE_NAME[page], C_TXT, 0);
    for (k = 0; k < nsub(page) && nsub(page) > 1u; k++) {   /* A B (C D): which knob set */
        int32_t tx = 240 - (int32_t)(nsub(page) - k) * 18;
        char l[2];
        l[0] = (char)('A' + k); l[1] = 0;
        if (sub == k) cv_rect(tx, 23, 16, 14, C_TXT); else cv_frame(tx, 23, 16, 14, C_DK);
        cv_text(tx + 4, 21, &FONT_S, l, sub == k ? RGB(10, 10, 12) : C_MUTE);
    }
    cv_rect(0, 39, 240, 1, th->border);
    cv_blit(0, 0);
}
static void vis_crt(const theme_t *th)
{
    int32_t y;
    if (EVA) {                                  /* flat black, crop marks at the corners */
        cv_begin(240, 112, EV_BG);
        cv_rect(0, 0, 6, 1, EV_MUT); cv_rect(0, 0, 1, 6, EV_MUT); cv_rect(234, 0, 6, 1, EV_MUT); cv_rect(239, 0, 1, 6, EV_MUT);
        cv_rect(0, 111, 6, 1, EV_MUT); cv_rect(0, 106, 1, 6, EV_MUT); cv_rect(234, 111, 6, 1, EV_MUT); cv_rect(239, 106, 1, 6, EV_MUT);
        return;
    }
    cv_begin(240, 112, RGB(5, 5, 7));
    for (y = 6; y < 110; y += 4) cv_rect(3, y, 234, 1, RGB(10, 10, 13));
    cv_frame(1, 1, 238, 110, RGB(12, 12, 14));
    cv_frame(0, 0, 240, 112, th->border);
}
static int32_t meter_px(uint32_t v, int32_t h)
{
    int32_t db = v ? ((ilog2_q8(v) - 15 * 256) * 1541) >> 8 : -48 * 256;
    return clampi((db + 48 * 256) * h / (48 * 256), 0, h);
}
static int32_t wave_shape(uint32_t w, uint32_t ph, int32_t m)   /* the oscillator drawn (no band limiting) */
{
    int32_t t = (int32_t)(ph >> 16);
    switch (w) {
    case 0: return isin(ph);
    case 1: return (t < 32768 ? t * 2 : (65535 - t) * 2) - 32768;
    case 2: case 5: return t - 32768;
    case 3: return t < 32768 ? 30000 : -30000;
    case 4: return ph < 0x0CCCCCCCu + (uint32_t)m * 108000u ? 30000 : -30000;
    case 6: return (int32_t)(xrand(&rng_main) >> 16) - 32768;
    case 7: return (((t - 32768) * (11469 + (m * 14746 >> 15))) >> 15) + (isin(ph) * 18022 >> 15) + ((isin(ph << 1) * m >> 15) * 11469 >> 15);
    case 8: return (isin((uint32_t)(((uint64_t)ph * (98304u + (uint32_t)m * 13u)) >> 16)) * (int32_t)T_HANN[ph >> 24] >> 15) + (isin(ph) >> 1);
    case 9: return isin(ph + (uint32_t)(int32_t)(((int64_t)isin(ph * (2u + (uint32_t)(m * 6 >> 15))) * (273426110u + (uint32_t)m * 75098u)) >> 15));
    case W_CPLS: return ph < pulse_w(P[P_COLOR] * 4 / 101 + 1) ? 30000 : -30000;
    case W_CTRI: { int32_t st = (int32_t)(ph >> 27); return ((st < 16 ? 15 - st : st - 16) * 2 - 15) * 2184; }
    case W_CNSE: return (xrand(&rng_main) >> 31) ? 26000 : -26000;
    case W_SHEP: return (isin(ph) + (isin(ph << 1) >> 1) + (isin(ph << 2) >> 2)) * 3 >> 3;
    default: return isin(ph) >> 1;
    }
}
/* ======================================================================== the motion layer
 * Each page has an object drawn in thin lines (grains, a struck body, a ball through a shaper, a room as a tunnel...)
 * that moves with the sound, the knobs and the notes, and keeps breathing when it is quiet. Each frame reads the output
 * (stage_out keeps its last 1024 samples): a 256-point FFT into 24 log bands (60 Hz .. 11 kHz), the level, the onsets,
 * and the last second of both. The object is drawn first and the page's words over it. It all runs in the main loop;
 * the audio only writes its samples. It has its own random numbers, so the patch's never change. */
static uint8_t fx_band[24], fx_lv;              /* the spectrum (0..255 a band), the level (0..255) */
static int16_t fx_s[256];                       /* the last 256 samples (every 2nd: 22 kHz), for the figures */
static int32_t fx_flux;
static uint32_t fx_ang, fx_onset, fx_rng = 0x51F15EEDu, fx_pg = 255u, fx_n, fx_was_on;
static uint8_t fx_hlv[16];                       /* the level's last 16 snapshots (~8 a second) */
typedef struct { int16_t x, y, vx, vy; uint8_t life, a; } fx_part_t;
static fx_part_t fx_pt[24];                     /* grains, wave fronts: whatever the page throws */
static int16_t fx_tx[32], fx_ty[32];            /* a trail: the last 32 places (the finger, the LFOs' pen) */
static uint32_t fx_tn;
static uint16_t fx_glast[16];                   /* (the grains seen: a new one each time a slot changes) */
static const uint8_t FX_EDGE[25] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 17, 21, 25, 31, 38, 47, 57, 70, 85, 105, 128};
static uint32_t fx_rand(void) { uint32_t x = fx_rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return fx_rng = x; }
static uint16_t mix565(uint16_t a, uint16_t b, int32_t t)   /* a .. b, t 0..256 */
{
    int32_t ra = a >> 11, ga = a >> 5 & 63, ba = a & 31, rb = b >> 11, gb = b >> 5 & 63, bb = b & 31;
    return (uint16_t)((ra + ((rb - ra) * t >> 8)) << 11 | (ga + ((gb - ga) * t >> 8)) << 5 | (ba + ((bb - ba) * t >> 8)));
}
static void fx_fft(int32_t *re, int32_t *im)    /* 256 points, in place, halved each stage (no overflow) */
{
    uint32_t i, j, len, k;
    for (i = 0; i < 256u; i++) {                /* bit reversed order */
        j = (i >> 7 & 1u) | (i >> 5 & 2u) | (i >> 3 & 4u) | (i >> 1 & 8u) | (i << 1 & 16u) | (i << 3 & 32u) | (i << 5 & 64u) | (i << 7 & 128u);
        if (j > i) { int32_t t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (len = 2; len <= 256u; len <<= 1) {
        uint32_t half = len >> 1, step = 256u / len;
        for (i = 0; i < 256u; i += len)
            for (k = 0; k < half; k++) {
                uint32_t ph = k * step << 24;
                int32_t wr = isin(ph + 0x40000000u), wi = -isin(ph);
                int32_t *ar = &re[i + k], *ai = &im[i + k], *br = &re[i + k + half], *bi = &im[i + k + half];
                int32_t tr = (*br * wr - *bi * wi) >> 15, ti = (*br * wi + *bi * wr) >> 15;
                *br = (*ar - tr) >> 1; *bi = (*ai - ti) >> 1;
                *ar = (*ar + tr) >> 1; *ai = (*ai + ti) >> 1;
            }
    }
}
static void fx_listen(void)                     /* the spectrum, the level, an onset */
{
    static int32_t re[256], im[256];
    uint32_t w = tm_sc_w, i, k, live = tm_peak > 16u;
    int32_t flux = 0;
    for (i = 0; i < 256u; i++) {
        int32_t v = live ? tm_scope[(w - 512u + 2u * i) & 1023u] : 0;
        fx_s[i] = (int16_t)v;
        re[i] = v * (int32_t)T_HANN[i] >> 16; im[i] = 0;
    }
    fx_fft(re, im);
    for (k = 0; k < 24u; k++) {
        int32_t m = 0, v, o = fx_band[k];
        for (i = FX_EDGE[k]; i < FX_EDGE[k + 1u]; i++) {
            int32_t a = absi(re[i]), b = absi(im[i]), mm = a > b ? a + (b >> 1) : b + (a >> 1);
            if (mm > m) m = mm;
        }
        v = m ? clampi((ilog2_q8((uint32_t)m * 64u) - 5 * 256) * 255 / (11 * 256), 0, 255) : 0;
        if (v > o) flux += v - o;
        fx_band[k] = (uint8_t)(v > o ? o + ((v - o) * 3 >> 2) : o - ((o - v + 5) / 6));
    }
    fx_lv = (uint8_t)clampi(meter_px(tm_peak, 255), 0, 255);
    if (!(fx_n % 3u)) {                         /* (a snapshot every 3rd frame: the echoes' levels) */
        uint32_t h;                             /* (moved back one by hand: the firmware has no memmove) */
        for (h = 15; h > 0; h--) fx_hlv[h] = fx_hlv[h - 1];
        fx_hlv[0] = fx_lv;
    }
    fx_flux = flux;
    if (flux > 420 || (tm_awake && !fx_was_on)) fx_onset++;
    fx_was_on = tm_awake;
}
/* ---- the kit: thin lines, a level each (0 the background .. 128 the line's colour .. 255 its accent), a small 3D
 * view (turned about the vertical, tilted toward the eye: the far edges dimmer) */
static uint16_t vk_bg, vk_lo, vk_hi;
static uint16_t vk_c(uint16_t c, int32_t lv) { return mix565(vk_bg, c, clampi(lv, 0, 256)); }
static uint16_t vk_lv(int32_t lv) { lv = clampi(lv, 0, 255); return lv < 128 ? mix565(vk_bg, vk_lo, lv * 2) : mix565(vk_lo, vk_hi, (lv - 128) * 2); }
static void fx_vline(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t lv) { if (lv > 0) cv_line(x0, y0, x1, y1, vk_lv(lv)); }
static int32_t vk_x0, vk_y0, vk_yc = 32767, vk_ys, vk_tc = 32767, vk_ts;
static void vk_view(int32_t cx, int32_t cy, uint32_t yaw, uint32_t tilt)
{
    vk_x0 = cx; vk_y0 = cy; vk_yc = isin(yaw + 0x40000000u); vk_ys = isin(yaw); vk_tc = isin(tilt + 0x40000000u); vk_ts = isin(tilt);
}
static int32_t vk_pt(int32_t x, int32_t y, int32_t z, int32_t *sx, int32_t *sy)   /* to the screen; returns the depth (+: near) */
{
    int32_t X = (x * vk_yc - z * vk_ys) >> 15, Z = (x * vk_ys + z * vk_yc) >> 15;
    *sx = vk_x0 + X; *sy = vk_y0 - ((y * vk_tc - Z * vk_ts) >> 15);
    return (Z * vk_tc + y * vk_ts) >> 15;
}
static void vk_l3(int32_t ax, int32_t ay, int32_t az, int32_t bx, int32_t by, int32_t bz, uint16_t c, uint16_t cb)
{
    int32_t x0, y0, x1, y1, d = vk_pt(ax, ay, az, &x0, &y0) + vk_pt(bx, by, bz, &x1, &y1);
    cv_line(x0, y0, x1, y1, d >= 0 ? c : cb);
}
static void vk_ring3(int32_t y, int32_t r, int32_t n, uint32_t rot, int32_t wob, uint16_t c, uint16_t cb)
{   /* a ring lying flat at height y, n sides (2: a bar, 4: a square, 24: round), turned by rot; wob: its edge shaken */
    int32_t k, px = 0, pz = 0;
    uint32_t st = 0xFFFFFFFFu / (uint32_t)n;
    for (k = 0; k <= n; k++) {
        uint32_t a = rot + st * (uint32_t)(k % n);
        int32_t rr = r + (wob ? isin(a * 3u + fx_ang * 9u) * wob >> 15 : 0), x = rr * isin(a + 0x40000000u) >> 15, z = rr * isin(a) >> 15;
        if (k) vk_l3(px, y, pz, x, y, z, c, cb);
        px = x; pz = z;
    }
}
static void vk_ell(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t a0, uint32_t span, int32_t n, uint16_t c)
{   /* an ellipse (span 0) or an arc of one, from a0, in n pieces */
    int32_t k, px = 0, py = 0;
    uint32_t st = (span ? span : 0xFFFFFFFFu) / (uint32_t)n;
    for (k = 0; k <= n; k++) {
        uint32_t a = a0 + st * (uint32_t)(span ? k : k % n);
        int32_t x = cx + (rx * isin(a + 0x40000000u) >> 15), y = cy + (ry * isin(a) >> 15);
        if (k) cv_line(px, py, x, y, c);
        px = x; py = y;
    }
}
static void vk_circ(int32_t x, int32_t y, int32_t r, uint16_t c) { if (r < 1) cv_pset(x, y, c); else vk_ell(x, y, r, r, 0, 0, r < 5 ? 8 : r < 16 ? 16 : 28, c); }
static void vk_dash(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* a dotted line: a pixel in three */
{
    int32_t n = absi(x1 - x0) > absi(y1 - y0) ? absi(x1 - x0) : absi(y1 - y0), i;
    for (i = 0; i <= n; i += 3) cv_pset(x0 + (n ? (x1 - x0) * i / n : 0), y0 + (n ? (y1 - y0) * i / n : 0), c);
}
static void vk_crop(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* a frame by its corners only */
{
    cv_rect(x, y, 5, 1, c); cv_rect(x, y, 1, 5, c); cv_rect(x + w - 5, y, 5, 1, c); cv_rect(x + w - 1, y, 1, 5, c);
    cv_rect(x, y + h - 1, 5, 1, c); cv_rect(x, y + h - 5, 1, 5, c); cv_rect(x + w - 5, y + h - 1, 5, 1, c); cv_rect(x + w - 1, y + h - 5, 1, 5, c);
}
static void vk_smp(uint16_t c, int32_t x0, int32_t w, int32_t y0, int32_t h)   /* the sample as its outline (top and bottom), a
                                                   stroke every 4th column inside */
{
    int32_t i, mid = y0 + h / 2, pa = 0;
    uint16_t d = mix565(vk_bg, c, 70);
    for (i = 0; i < w; i += 2) {
        int32_t a = smp_view[i * 228 / w] * h / 2 / 128;
        if (!(i & 3) && a > 1) cv_rect(x0 + i, mid - a + 1, 1, 2 * a - 1, d);
        if (i) { cv_line(x0 + i - 2, mid - pa, x0 + i, mid - a, c); cv_line(x0 + i - 2, mid + pa, x0 + i, mid + a, c); }
        pa = a;
    }
}
static void vk_stems(uint16_t c, int32_t x0, int32_t w, int32_t y0, int32_t h)   /* the sample as stems every 3 px:
                                                   a faint line up and down, a bright point at each end */
{
    int32_t i, mid = y0 + h / 2;
    uint16_t d = mix565(vk_bg, c, 80);
    for (i = 0; i < w; i += 3) {
        int32_t a = smp_view[i * 228 / w] * h / 2 / 128;
        if (a > 1) { cv_rect(x0 + i, mid - a, 1, 2 * a, d); cv_pset(x0 + i, mid - a, c); cv_pset(x0 + i, mid + a, c); }
        else cv_pset(x0 + i, mid, d);
    }
}
static void fx_slabs(int32_t vx, int32_t vy, int32_t n, uint32_t turn, int32_t fall)   /* the echoes as slabs going back to a
                                                   vanishing point: the nearest the sound now, each further one smaller,
                                                   turned a bit more, as loud as the level was that many snapshots ago */
{
    int32_t k;
    for (k = n - 1; k >= 0; k--) {
        int32_t sc = 256 - k * 200 / (n + 1), cx = vx + (40 * sc >> 8), cy = vy + (18 * sc >> 8), hw = 13 * sc >> 8, hh = 26 * sc >> 8;
        int32_t lv = fx_hlv[k < 16 ? k : 15] + 40, i, c = isin(turn * (uint32_t)k + 0x40000000u), si = isin(turn * (uint32_t)k), px[4], py[4];
        static const int8_t SX[4] = {-1, 1, 1, -1}, SY[4] = {-1, -1, 1, 1};
        for (i = 0; i < k; i++) lv = lv * fall >> 8;
        for (i = 0; i < 4; i++) { int32_t u = SX[i] * hw, v = SY[i] * hh; px[i] = cx + ((u * c - v * si) >> 15); py[i] = cy + ((u * si + v * c) >> 15); }
        for (i = 0; i < 4; i++) fx_vline(px[i], py[i], px[(i + 1) & 3], py[(i + 1) & 3], lv);
    }
    vk_dash(vx, vy, vx + 52, vy + 24, vk_lv(70));   /* (the axis they sit on) */
}
static void fx_spawn(int32_t x, int32_t y, int32_t vx, int32_t vy, uint32_t life)
{
    uint32_t i, best = 0;
    for (i = 0; i < 24u; i++) if (fx_pt[i].life < fx_pt[best].life) best = i;
    fx_pt[best].x = (int16_t)x; fx_pt[best].y = (int16_t)y; fx_pt[best].vx = (int16_t)vx; fx_pt[best].vy = (int16_t)vy;
    fx_pt[best].life = (uint8_t)life; fx_pt[best].a = (uint8_t)life;
}
static void fx_trail(int32_t x, int32_t y) { fx_tx[fx_tn & 31u] = (int16_t)x; fx_ty[fx_tn & 31u] = (int16_t)y; fx_tn++; }
static void fx_trail_draw(uint16_t c)           /* the trail, the oldest faintest */
{
    uint32_t i, n = fx_tn < 32u ? fx_tn : 32u;
    for (i = 1; i < n; i++) {
        uint32_t a = (fx_tn - n + i - 1u) & 31u, b = (fx_tn - n + i) & 31u;
        cv_line(fx_tx[a], fx_ty[a], fx_tx[b], fx_ty[b], vk_c(c, 40 + (int32_t)i * 216 / (int32_t)n));
    }
}
static const int8_t VK_CUBE[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}};
static const int8_t VK_OCTA[8][3] = {{0, -1, 0}, {1, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};
static const uint8_t VK_EDGE[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
static void vk_morph(int32_t s, int32_t m, uint16_t c, uint16_t cb)   /* a cube (m 0) .. an octahedron (m 256), size s */
{
    int32_t e, v[8][3], i, j;
    for (i = 0; i < 8; i++) for (j = 0; j < 3; j++) v[i][j] = s * (VK_CUBE[i][j] * (256 - m) + VK_OCTA[i][j] * m * 3 / 2) >> 8;
    for (e = 0; e < 12; e++) { const int32_t *a = v[VK_EDGE[e][0]], *b = v[VK_EDGE[e][1]]; vk_l3(a[0], a[1], a[2], b[0], b[1], b[2], c, cb); }
}
static void vk_tool(int32_t cx, int32_t cy, int32_t tool, uint16_t c)   /* SAMPLE LAB's tool, as a sign */
{
    int32_t k;
    switch (tool) {
    case 0: for (k = 0; k < 2; k++) { cv_line(cx + 2 + k * 8, cy - 7, cx - 5 + k * 8, cy, c); cv_line(cx - 5 + k * 8, cy, cx + 2 + k * 8, cy + 7, c); } break;   /* << */
    case 1: cv_line(cx - 8, cy - 8, cx - 8, cy + 8, c); cv_line(cx - 8, cy - 8, cx - 4, cy - 8, c); cv_line(cx - 8, cy + 8, cx - 4, cy + 8, c);   /* [ ] */
            cv_line(cx + 8, cy - 8, cx + 8, cy + 8, c); cv_line(cx + 8, cy - 8, cx + 4, cy - 8, c); cv_line(cx + 8, cy + 8, cx + 4, cy + 8, c); break;
    case 2: cv_line(cx - 10, cy + 6, cx + 10, cy - 6, c); cv_line(cx - 10, cy + 6, cx + 10, cy + 6, c); cv_line(cx + 10, cy - 6, cx + 10, cy + 6, c); break;
    case 3: cv_line(cx - 10, cy - 6, cx + 10, cy + 6, c); cv_line(cx - 10, cy + 6, cx + 10, cy + 6, c); cv_line(cx - 10, cy - 6, cx - 10, cy + 6, c); break;
    case 4: case 5: {                           /* a spring: stretched (half speed) or squeezed */
        int32_t n = tool == 4 ? 3 : 7, w = 22, px = cx - w / 2, py = cy;
        for (k = 1; k <= n * 2; k++) { int32_t x = cx - w / 2 + k * w / (n * 2), y = cy + (k & 1 ? -6 : 6); if (k == n * 2) y = cy; cv_line(px, py, x, y, c); px = x; py = y; }
        break;
    }
    case 6: cv_line(cx - 10, cy - 8, cx + 10, cy - 8, c); for (k = -6; k <= 6; k += 6) { cv_line(cx + k, cy + 8, cx + k, cy - 5, c); cv_line(cx + k - 2, cy - 3, cx + k, cy - 5, c); cv_line(cx + k + 2, cy - 3, cx + k, cy - 5, c); } break;
    case 7: vk_ell(cx, cy, 8, 8, 0x40000000u, 0xC0000000u, 18, c); cv_line(cx + 8, cy, cx + 5, cy - 4, c); cv_line(cx + 8, cy, cx + 11, cy - 4, c); break;   /* back */
    default: cv_line(cx - 4, cy - 10, cx + 4, cy - 10, c); cv_line(cx - 4, cy - 10, cx - 4, cy + 10, c); cv_line(cx + 4, cy - 10, cx + 4, cy + 10, c);   /* the slab */
             cv_line(cx - 4, cy + 10, cx + 4, cy + 10, c); cv_line(cx + 4, cy - 10, cx + 7, cy - 13, c); cv_line(cx - 4, cy - 10, cx - 1, cy - 13, c); cv_line(cx - 1, cy - 13, cx + 7, cy - 13, c); cv_line(cx + 7, cy - 13, cx + 7, cy + 7, c); break;
    }
}
static uint8_t fx_rip[4];                       /* ripples: their age (0: none) */
static void fx_ripples(int32_t x, int32_t y, int32_t hit, uint16_t c)
{
    uint32_t i;
    if (hit) for (i = 0; i < 4u; i++) if (!fx_rip[i]) { fx_rip[i] = 1; break; }
    for (i = 0; i < 4u; i++) if (fx_rip[i]) {
        int32_t a = fx_rip[i];
        vk_circ(x, y, a, vk_c(c, 256 - a * 6));
        fx_rip[i] = (uint8_t)(a + 2 > 40 ? 0 : a + 2);
    }
}
static int32_t vk_shape(int32_t x, int32_t rc, int32_t kind)   /* DESTROY's shaper on a coordinate: rc the edge */
{
    switch (kind) {
    case 0: return x * 2 * rc / (rc + absi(x) + 1);
    case 1: return clampi(x, -rc, rc);
    case 2: while (x > rc || x < -rc) x = x > 0 ? 2 * rc - x : -2 * rc - x; return x;
    default: return absi(x) - rc / 2;           /* (RECTIFY: on the height only, the rest as SOFT) */
    }
}
static int32_t rf_resp(int32_t x, int32_t cut)  /* RES MOD FILTER's response at x (0..228, 55 Hz .. 20 kHz) with the
                                                   cutoff at cut: pixels up from the pass band (the peak's bump in it) */
{
    int32_t d = x - cut, dd = d * d, mode = P[P_RFMODE], steep = P[P_RFPOLE] ? 14 : 8, bump = 0, r;
    if (dd < 900) bump = P[P_RFRES] * (900 - dd) / 900 * 34 / 96;
    r = mode == 1 ? (d <= 0 ? 0 : -d * steep / 20) : mode == 2 ? -absi(d) * steep * 23 / 400 : mode == 3 ? (d >= 0 ? 0 : d * steep / 20)
      : mode == 4 ? -(dd < 400 ? (400 - dd) * 60 / 400 : 0) : 0;
    return mode && mode != 4 ? r + bump : r;
}
static int32_t rf_cut(void)                     /* the cutoff on the graph's x, where it is now */
{
    int32_t li = P[P_RFMODE] ? (int32_t)tm_rf_li : T_RF_LI[P[P_RFFREQ]];
    return (li - LI_55) * 228 / (LI_MAX - LI_55);
}
static void fx_frame(const theme_t *th)         /* the page's object: one frame, under the page's words */
{
    uint32_t t = fm1_ms, br = (uint32_t)(isin(t * 0x00030000u) + 32768) >> 8;   /* (a slow breath, 0..255: ~2.4 s) */
    int32_t lv = fx_lv, live = tm_peak > 16u, k, sp = mutant ? 4 : 1;   /* (HAPPY ACCIDENT: everything spins faster) */
    uint16_t c1 = EVA ? EV_GRN : th->cyan, c2 = th->acc, c3 = th->mut;
    uint32_t ons = fx_onset;
    static uint32_t on_seen;
    int32_t hit = ons != on_seen;
    on_seen = ons;
    vk_bg = EVA ? EV_BG : RGB(5, 5, 7); vk_lo = c1; vk_hi = c2;
    if (pg_view() != fx_pg) { memset(fx_pt, 0, sizeof fx_pt); memset(fx_rip, 0, sizeof fx_rip); fx_tn = 0; fx_pg = pg_view(); }
    fx_n++;
    fx_ang += (uint32_t)sp * (0x00400000u + ((uint32_t)lv << 16));   /* (louder: faster) */
    switch (pg_view()) {
    case PG_ASSET:                              /* a small spectrometer at the right of the status line (A) */
        if (sub) break;
        for (k = 0; k < 18; k++) {
            int32_t h = live ? fx_band[k + 3] * 12 / 255 : (int32_t)((uint32_t)(isin(t * (1u << 18) + (uint32_t)k * 0x0A000000u) + 32768) >> 13), j;
            for (j = 0; j <= h; j += 2) cv_rect(182 + k * 3, 13 - j, 2, 1, vk_c(c3, 110 + j * 12));
        }
        break;
    case PG_CHIP:                               /* (D: the macros' bars take the whole screen) */
    if (rsub() < 4u) break;
    {
        int32_t m = 2600;
        for (k = 0; k < 256; k++) if (absi(fx_s[k]) > m) m = absi(fx_s[k]);
        for (k = 0; k < 28; k++) {
            int32_t v = live ? fx_s[k * 8] * 12 / m : ((((int32_t)(t >> 6) + k) & 7) < 4 ? 8 : -8);
            v = clampi(v, -12, 12) & ~3;
            cv_rect(118 + k * 4, 76 - v, 3, 3, vk_c(c3, 150 + absi(v) * 8));
        }
        break;
    }
    case PG_GRN: {                              /* the grains: a ring each, born where it reads, rising and shrinking */
        int32_t r = 2 + P[P_GSIZE] / 24;
        for (k = 0; k < 16; k++) {
            uint16_t gp = tm_gpos[k];
            if (gp && gp != fx_glast[k] && P[P_GMODE] && P[P_MODE]) fx_spawn(6 + (int32_t)gp * 228 / 32768, 30 + (int32_t)(fx_rand() % 70u), r, tm_grev[k], 36);
            fx_glast[k] = gp;
        }
        for (k = 0; k < 24; k++) {
            fx_part_t *p = &fx_pt[k];
            if (!p->life) continue;
            vk_circ(p->x, p->y, 1 + p->vx * p->life / 36, vk_c(p->vy ? C_TXT : c1, 60 + p->life * 6));
            if (!(fx_n & 1u)) p->y--;
            p->life--;
        }
        if (!live || !P[P_GMODE]) {             /* at rest: three rings breathing at POS */
            int32_t x = 6 + P[P_GPOS] * 228 / 100;
            for (k = 0; k < 3; k++) vk_circ(x, 60 + (isin(fx_ang * (uint32_t)(k + 1) + (uint32_t)k * 0x55555555u) * 24 >> 15), 3 + k * 2 + (int32_t)(br >> 6), vk_c(c1, 90 + k * 30));
        }
        break;
    }
    case PG_LAB: {                              /* the specimen: the slot laid out as a strip, and the TOOL doing its work on
                                                   it, over and over (as it is, then it changes, then as it will be): REVERSE
                                                   turns it over like a card, LOOP squeezes out what is past the region, the
                                                   fades draw their slope, the speeds stretch or squeeze it, NORMALIZE lifts it,
                                                   REVERT and FACTORY wind it back; the tool's sign on the left */
        int32_t x0 = 36, W = 194, cx = x0 + W / 2, cy = 56, H = 28, tool = P[P_STOOL] % 9, len = (int32_t)smp_len > 0 ? (int32_t)smp_len : 1;
        int32_t cyc = (int32_t)(t % 2600u), m = cyc < 500 ? 0 : cyc < 1300 ? (cyc - 500) * 256 / 800 : 256, i, pk = 1, la, lb, sw = 32767, sn = 0, w2;
        uint16_t cs = vk_c(mix565(c1, c2, m), 230), cd = vk_c(mix565(c1, c2, m), 80);
        m = m * m * (768 - 2 * m) >> 16;   /* (eased: slow out, slow in) */
        for (i = 0; i < 228; i++) if (smp_view[i] > pk) pk = smp_view[i];
        la = lp_s * W / len; lb = lp_e * W / len; if (lb <= la) { la = 0; lb = W; }
        if (tool == 0) { sw = isin((uint32_t)m * 0x00800000u + 0x40000000u); sn = isin((uint32_t)m * 0x00800000u); }   /* (half a turn) */
        w2 = tool == 4 ? W / 2 + W / 2 * m / 256 : tool == 5 ? W - W / 2 * m / 256 : W;   /* (the speeds: its length) */
        for (i = 0; i < W; i += 2) {
            int32_t u = i, g = 256, x = x0 + i, h = H, a;
            switch (tool) {
            case 0: x = cx + (i - W / 2) * sw / 32768; h = H + (i - W / 2) * sn / 32768 * H / W; break;   /* (the near edge taller) */
            case 1: u = i + (la + i * (lb - la) / W - i) * m / 256; if (u < la || u >= lb) g = 256 - m; break;
            case 2: { int32_t L = W * clampi(P[P_SAMT], 1, 100) / 100; g = 256 - (256 - (i < L ? i * 256 / L : 256)) * m / 256; break; }
            case 3: { int32_t L = W * clampi(P[P_SAMT], 1, 100) / 100; g = 256 - (256 - (W - i < L ? (W - i) * 256 / L : 256)) * m / 256; break; }
            case 4: case 5: if (i >= w2) continue; u = i * W / w2; break;
            case 6: g = 256 + (256 * 127 / pk - 256) * m / 256; break;
            default: if (m > 0 && m < 256) u = (i + (256 - m) * W * 3 / 256) % W; break;   /* (wound back, fast, then still) */
            }
            a = clampi((int32_t)smp_view[u * 228 / W] * h * g / (128 * 256), 0, H + 8);
            if (a > 1) cv_rect(x, cy - a, 1, 2 * a, cd);
            cv_pset(x, cy - a, cs); cv_pset(x, cy + a, cs);
        }
        if (tool == 0) {                        /* (the card's edges) */
            int32_t xl = cx - W / 2 * sw / 32768, xr = cx + W / 2 * sw / 32768, hl = H + 4 - sn * H / 2 / 32768, hr = H + 4 + sn * H / 2 / 32768;
            cv_line(xl, cy - hl, xr, cy - hr, cd); cv_line(xl, cy + hl, xr, cy + hr, cd);
            cv_line(xl, cy - hl, xl, cy + hl, cs); cv_line(xr, cy - hr, xr, cy + hr, cs);
        } else if (tool == 1) {                 /* (the region's brackets, opening to the ends) */
            int32_t xa = x0 + la - la * m / 256, xb = x0 + lb + (W - lb) * m / 256;
            cv_line(xa, cy - H - 6, xa, cy + H + 6, c2); cv_line(xa, cy - H - 6, xa + 4, cy - H - 6, c2); cv_line(xa, cy + H + 6, xa + 4, cy + H + 6, c2);
            cv_line(xb, cy - H - 6, xb, cy + H + 6, c2); cv_line(xb, cy - H - 6, xb - 4, cy - H - 6, c2); cv_line(xb, cy + H + 6, xb - 4, cy + H + 6, c2);
        } else if (tool == 2 || tool == 3) {    /* (the slope) */
            int32_t L = W * clampi(P[P_SAMT], 1, 100) / 100, e = H + 6, f = e * (256 - m) / 256;   /* (a wedge: flat, then closing) */
            int32_t xa = tool == 2 ? x0 : x0 + W, xb = tool == 2 ? x0 + L : x0 + W - L;
            vk_dash(xa, cy - f, xb, cy - e, c2); vk_dash(xa, cy + f, xb, cy + e, c2);
        } else if (tool >= 7 && m > 0 && m < 256) {   /* (the head running back) */
            int32_t xh = x0 + W - W * m / 256;
            cv_rect(xh, cy - H - 6, 1, 2 * H + 12, c2);
        } else if (tool == 6) {                 /* (full scale, where it lifts to) */
            vk_dash(x0, cy - H, x0 + W, cy - H, vk_c(c2, 120)); vk_dash(x0, cy + H, x0 + W, cy + H, vk_c(c2, 120));
        }
        if (tm_awake && P[P_MODE]) {            /* where it plays (the sample, not the oscillator) */
            int32_t xp = x0 + (int32_t)(tm_play * (uint32_t)W / 32768u);
            cv_rect(xp, cy - H - 8, 1, 2 * H + 16, C_TXT);
        }
        vk_tool(16, cy, tool, SL[cur_slot].dirty ? th->haz : c2);
        break;
    }
    case PG_TRN: fx_ripples(12, 26, hit, c1); break;   /* (each hit a ripple from the attack) */
    case PG_RES: {                              /* the body struck, seen from above at an angle: a ring a mode, stacked as the
                                                   material is built (a bell, a glass, planks, strings, a drum, a tube);
                                                   each ring shakes as its mode rings */
        static const int8_t SIDES[7] = {6, 24, 4, 2, 24, 24, 24}, R0[7] = {44, 16, 40, 50, 44, 46, 18}, DR[7] = {-6, 5, -4, 0, -7, 0, 0}, SP[7] = {10, 11, 9, 11, 11, 3, 13};
        int32_t mat = P[P_ZMAT] % 7, on = P[P_ZMIX] != 0, gap = SP[mat] * (128 + P[P_ZSPRD] * 2) >> 8;
        vk_view(120, 84, fx_ang / 3u, 0x12000000u);
        for (k = 0; k < 6; k++) {
            int32_t z = clampi(tm_z[k] * 8 / 6000, 0, 8), a = on ? 110 + (int32_t)ZAMP[mat][k] * 100 / 32768 + z * 6 : 60;
            vk_ring3(k * gap, R0[mat] + DR[mat] * k, SIDES[mat], (uint32_t)k * 0x0A000000u, on ? z : 0, vk_c(z > 1 ? c2 : c1, a), vk_c(c1, a / 3));
        }
        break;
    }
    case PG_DST: {                              /* a ball through the shaper: HARD squares it, FOLD folds it, BITS snap its
                                                   points to a grid, RATE holds them; it swells with the sound */
        int32_t drv = (int32_t)T_DB2LIN[clampi(P[P_XDRV] * 2 + 288, 0, 480)] >> 4, rc = 30, rr = clampi(rc * drv / 256 * (256 + lv / 2) / 256, 8, 46);
        int32_t step = 1 << clampi((16 - P[P_XBITS]) / 3, 0, 4), hold = 1 + P[P_XSR] / 12, shp = P[P_XSHP], on = P[P_XMIX] != 0, la, lo2, px = 0, py = 0;
        uint16_t cf = vk_c(on ? c2 : C_MUTE, 230), cb = vk_c(on ? c1 : C_MUTE, 90);
        vk_view(178, 58, fx_ang, 0x10000000u);
        for (la = -2; la <= 2; la++)            /* rings of latitude, then the meridians */
            for (lo2 = 0; lo2 <= 16; lo2++) {
                uint32_t a = (uint32_t)(lo2 / hold * hold % 16) * 0x10000000u, b = (uint32_t)la * 0x13000000u;
                int32_t cr = isin(b + 0x40000000u), x = rr * cr >> 15, y = rr * isin(b) >> 15, z, sx, sy, d;
                z = x * isin(a) >> 15; x = x * isin(a + 0x40000000u) >> 15;
                x = vk_shape(x, rc, shp == 3 ? 0 : shp); y = vk_shape(y, rc, shp); z = vk_shape(z, rc, shp == 3 ? 0 : shp);
                d = vk_pt(x, y, z, &sx, &sy);
                sx = sx / step * step; sy = sy / step * step;
                if (lo2) cv_line(px, py, sx, sy, d >= 0 ? cf : cb);
                px = sx; py = sy;
            }
        for (lo2 = 0; lo2 < 8; lo2++)
            for (la = -4; la <= 4; la++) {
                uint32_t a = (uint32_t)lo2 * 0x20000000u, b = (uint32_t)(la / hold * hold) * 0x0F000000u;
                int32_t x = rr * isin(b + 0x40000000u) >> 15, y = rr * isin(b) >> 15, z, sx, sy, d;
                z = x * isin(a) >> 15; x = x * isin(a + 0x40000000u) >> 15;
                x = vk_shape(x, rc, shp == 3 ? 0 : shp); y = vk_shape(y, rc, shp); z = vk_shape(z, rc, shp == 3 ? 0 : shp);
                d = vk_pt(x, y, z, &sx, &sy);
                sx = sx / step * step; sy = sy / step * step;
                if (la > -4) cv_line(px, py, sx, sy, d >= 0 ? cf : cb);
                px = sx; py = sy;
            }
        break;
    }
    case PG_EQ: {                               /* the spectrum live, on the response's log scale: the EQ heard at work */
        static int16_t bx[24];
        if (!bx[23]) for (k = 0; k < 24; k++) {
            uint32_t hz = (uint32_t)(FX_EDGE[k] + FX_EDGE[k + 1]) * 43u;   /* (a bin: 86 Hz; the band's middle) */
            bx[k] = (int16_t)(8 + ((((ilog2_q8(hz) - ilog2_q8(20u)) * LI_PER_OCT_Q8) >> 16) * 224 / 1023));
        }
        for (k = 0; k < 24; k++) {
            int32_t h = live ? fx_band[k] * 70 / 255 : (int32_t)(br >> 6);
            cv_rect(bx[k], 102 - h, 2, h, vk_c(c1, 60 + h * 2));
        }
        break;
    }
    case PG_FLT: break;                         /* (the sweep is the page's own: its curve has to be drawn over it) */
    case PG_DLY: fx_slabs(118, 14, 3 + P[P_DFB] / 12, 0x01800000u + (uint32_t)P[P_DTIME] * 0x00060000u, 150 + P[P_DFB]); break;
    case PG_REV: {                              /* the room as a tunnel: SIZE spaces its frames, DECAY how far they stay lit;
                                                   the top edges HIGH's decay, the floor LOW's; the sound goes in frame by frame */
        int32_t n = 9, s = 170 + P[P_RSIZE] * 60 / 100, w = 92 + (int32_t)(br >> 5), dk = 150 + P[P_RDEC] * 100 / 63, a = 255, pw = 0, ph = 0;
        for (k = 0; k < n; k++) {
            int32_t h = w * 38 / 100, l = (a * (90 + fx_hlv[k]) >> 8) + 20, lt = l * clampi(P[P_RHIGH], 20, 200) / 100, lb = l * clampi(P[P_RLOW], 20, 200) / 100;
            uint16_t cs = vk_c(c1, l), ct = vk_c(c2, lt), cb = vk_c(c1, lb);
            cv_line(120 - w, 54 - h, 120 + w, 54 - h, ct); cv_line(120 - w, 54 + h, 120 + w, 54 + h, cb);
            cv_line(120 - w, 54 - h, 120 - w, 54 + h, cs); cv_line(120 + w, 54 - h, 120 + w, 54 + h, cs);
            if (k) { uint16_t cd = vk_c(c1, l / 3); cv_line(120 - pw, 54 - ph, 120 - w, 54 - h, cd); cv_line(120 + pw, 54 - ph, 120 + w, 54 - h, cd);
                     cv_line(120 - pw, 54 + ph, 120 - w, 54 + h, cd); cv_line(120 + pw, 54 + ph, 120 + w, 54 + h, cd); }
            pw = w; ph = h;
            w = w * s >> 8; a = a * dk >> 8;
        }
        break;
    }
    case PG_SPC: {                              /* wave fronts from the source: ahead of it they bunch (the Doppler) */
        int32_t lx = 60, ly = 100, r = 22 + E[P_SDIST] * 62 / 100, sx = P[P_SPASS] ? lx + clampi(tm_px, -1024, 1024) * 54 / 1024 : lx;
        if ((live || P[P_SPASS]) && !(fx_n % 6u)) fx_spawn(sx, ly - r, 0, 0, 30);
        for (k = 0; k < 24; k++) {
            fx_part_t *p = &fx_pt[k];
            int32_t rr = 31 - p->life;   /* (30 px at most: the words on the right stay clear) */
            if (!p->life) continue;
            vk_ell(p->x, p->y, rr, rr, 0, 0, 20, vk_c(c1, p->life * 7));
            p->life--;
        }
        break;
    }
    case PG_LFO: {                              /* a harmonograph: LFO 1 left-right, LFO 2 up-down, the pen's last places */
        int32_t a1 = P[P_L1MIX] ? tm_lfo[0] : isin(t * 0x00110000u), a2 = P[P_L2MIX] ? tm_lfo[1] : isin(t * 0x000B0000u);
        fx_trail(56 + a1 * 44 / 32768, 56 - a2 * 44 / 32768);
        cv_rect(56, 10, 1, 92, vk_c(c3, 60)); cv_rect(10, 56, 92, 1, vk_c(c3, 60));
        vk_crop(8, 8, 97, 97, vk_c(c3, 120));
        fx_trail_draw(P[P_L1MIX] || P[P_L2MIX] ? c2 : C_MUTE);
        vk_circ(fx_tx[(fx_tn - 1u) & 31u], fx_ty[(fx_tn - 1u) & 31u], 3, C_TXT);
        break;
    }
    case PG_PAD:                                /* the finger's last places */
        if (pad_on || pad_held) fx_trail(10 + pad_x * 100 / 127, 104 - pad_y * 100 / 127);
        else if (fx_tn) fx_trail(fx_tx[(fx_tn - 1u) & 31u], fx_ty[(fx_tn - 1u) & 31u]);
        fx_trail_draw(c2);
        break;
    case PG_VAR:                                /* A: the seed as a constellation; B: A (a cube) turning into B */
        if (sub) {
            int32_t m = clampi(E[P_MORPH], 0, 100);
            vk_view(28, 37, fx_ang, 0x12000000u); vk_morph(11, 0, has_ab & 1u ? c2 : C_DK, vk_c(c2, 60));
            vk_view(212, 37, fx_ang, 0x12000000u); vk_morph(11, 256, has_ab & 2u ? c1 : C_DK, vk_c(c1, 60));
            vk_view(54 + m * 132 / 100, 37, fx_ang * 2u, 0x12000000u);
            vk_morph(9 + lv / 40, m * 256 / 100, morph_on ? c3 : C_MUTE, vk_c(c3, 60));
        } else {
            uint32_t sd = (uint32_t)P[P_VSEED] * 2654435761u + 1u;
            int32_t px = 0, py = 0;
            for (k = 0; k < 12; k++) {
                int32_t x, y;
                sd ^= sd << 13; sd ^= sd >> 17; sd ^= sd << 5;
                x = 62 + (int32_t)(sd % 96u) + (isin(fx_ang + (uint32_t)k * 0x15000000u) * 2 >> 15); y = 20 + (int32_t)((sd >> 9) % 26u);
                if (k) vk_dash(px, py, x, y, vk_c(c3, 140));
                vk_circ(x, y, hit && (k & 3) == (int32_t)(ons & 3u) ? 3 : 1, vk_c(c2, 120 + (int32_t)((br * (uint32_t)(k + 3)) & 127u)));
                px = x; py = y;
            }
        }
        break;
    case PG_BAT: {                              /* each new hit a ripple from its bar */
        static uint32_t seen;
        uint32_t nh = lvl_n < 16u ? lvl_n : 16u;
        fx_ripples(14 + (int32_t)(nh ? nh - 1u : 0u) * 14, 40, lvl_n != seen, ft_on ? c1 : c2);
        seen = lvl_n;
        break;
    }
    case PG_PHY: break;                         /* (its ball is drawn with the hits, page code) */
    default: break;
    }
}
