/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): notes, and what the controls do: pages, assets, recipes, the sample lab, undo, locks.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== notes: a mono stack, last note wins */
static int8_t stk[16];
static uint32_t nstk;
static void chd_set(void)                       /* the chip's chord from the keys held: the newest is the voice's note; the
                                                   two before it, newest first, its other channels (as ratios, Q16) */
{
    uint32_t n = 0, i;
    int32_t top = nstk ? stk[nstk - 1u] : 0;
    for (i = nstk > 1u ? nstk - 1u : 0u; i > 0u && n < 2u; i--)
        chd_mul[n++] = exp2_q16((stk[i - 1u] - top) * 256 / 12);
    if (n != chd_n || n) { chd_n = (uint8_t)n; chd_sig++; }
}
static void note_on_var(int32_t note, int32_t vel15, uint32_t var)   /* a note; var: as variation var of the seed */
{
    uint32_t i, j;
    for (i = j = 0; i < nstk; i++) if (stk[i] != note) stk[j++] = stk[i];
    nstk = j;
    if (nstk < 16u) stk[nstk++] = (int8_t)note;
    chd_set();
    v_note = note; v_vel = vel15; v_gate = 1; v_var = (uint16_t)var;
    v_seq++;                                    /* (last: the audio picks the note up by this) */
}
static void note_on(int32_t note, int32_t vel15) { note_on_var(note, vel15, 0); }
static void note_off(int32_t note)
{
    uint32_t i, j;
    for (i = j = 0; i < nstk; i++) if (stk[i] != note) stk[j++] = stk[i];
    nstk = j;
    chd_set();
    if (!nstk) v_gate = 0;
    else if (v_note != stk[nstk - 1u]) { v_note = stk[nstk - 1u]; v_pseq++; }   /* back to the held one: legato */
}
static void all_off(void) { nstk = 0; v_gate = 0; chd_set(); }

/* ======================================================================== actions */
static uint8_t page, sub, mutant, session_dirty;
static uint32_t nsub(uint32_t m)                /* the knob sets a page shows (ENGINE on ND07: A and the driver) */
{
    return m == PG_CHIP && !P[P_ENG] ? 2u : NSUB[m];
}
static uint32_t rsub(void)                      /* the knob set shown, as PAGE_P holds it */
{
    return page == PG_CHIP && !P[P_ENG] && sub ? 3u : sub;
}
static uint32_t kparam(uint32_t k)              /* the parameter under knob k (ENGINE D: K3, K4 follow MACRO and STEP) */
{
    uint32_t m = (uint32_t)P[P_MSEL];
    if (page != PG_CHIP || rsub() != 3u || !k || (k < 2u && m < 3u)) return PAGE_P[page][rsub()][k];
    if (m >= 3u) return k == 2u ? (uint32_t)P_CSWEEP : (uint32_t)NO;   /* (SWEEP: one value, no steps) */
    return k == 2u ? P_MV0 + m * 16u + (uint32_t)clampi(P[P_MSTEP] - 1, 0, 15) : P_MLV + m;
}
static int pg_hidden(uint32_t m)                /* RTPC and the CHAOS PAD: out of sight until SEL + LFO finds them */
{
    return (m == PG_RTPC || m == PG_PAD) && !P[P_SECRET];
}
static uint32_t page_no(uint32_t m)             /* the number it shows: the pages in sight counted */
{
    uint32_t q, n = 1;
    for (q = 0; q < m; q++) if (!pg_hidden(q)) n++;
    return n;
}
static uint32_t pg_view(void)                   /* what the screen shows: the page, or the module inside it (TRANSIENT, SPACE) */
{
    return page == PG_ENV && sub == 3u ? PG_TRN : page == PG_REV && sub == 2u ? PG_SPC : page;
}
static uint32_t sel_t, help_n;                  /* SEL: when it went down, the help lines shown while held */
static uint8_t ui_dirty = 0xFF;                 /* 1 header 2 vis 4 knobs 8 footer */
static uint32_t t_toast, mutant_t;
static char toast[40];
static int16_t undo_buf[16][NP];
static uint32_t undo_n;
static int32_t oct_shift;

static void cat(char *s, const char *a);
static void say(const char *s)
{
    uint32_t i = 0;
    while (s[i] && i < sizeof toast - 1u) { toast[i] = s[i]; i++; }
    toast[i] = 0;
    t_toast = fm1_ms;
    ui_dirty |= 8;
}
static void touched(void) { ui_dirty |= 4 | 2 | 1; session_dirty = 1; }
static void push_undo(void)
{
    uint32_t i, p;
    if (undo_n == 16u) { for (i = 1; i < 16u; i++) for (p = 0; p < NP; p++) undo_buf[i - 1u][p] = undo_buf[i][p]; undo_n = 15; }
    for (p = 0; p < NP; p++) undo_buf[undo_n][p] = P[p];
    undo_n++;
}
static void set_unlocked(uint32_t p, int32_t v) { if (!lock_get(p)) P[p] = (int16_t)clampi(v, PD[p].lo, PD[p].hi); }
/* 14 CHIP: a new sound of one kind, the way sfxr (DrPetter) makes them: each kind a recipe, every value rolled in its
 * range. Played at C4 (TUNE moves it), through the source and the envelope only: the other modules stay as they are. */
static uint8_t eng_intro;                       /* (the factory sample an engine chose itself, 1 + its slot; 0: none) */
static void eng_pick(int32_t g)                 /* an engine, from its own starting knobs */
{
    uint32_t k, sl = (uint32_t)clampi(P[P_SLOT], 0, 7);
    g = clampi(g, 0, NENG - 1);
    set_unlocked(P_ENG, g);
    if (P[P_ENG] != g) { say("ENGINE IS LOCKED"); return; }
    for (k = 0; k < 7u; k++) set_unlocked(P_E1 + k, EPD[g][k].def);
    if ((g == 3 || g == 4) && !SL[sl].user && (!sl || eng_intro == sl + 1u)) {   /* SPC700 and SCSP play the SAMPLE:
                                                   from PUNCH (the default, a short hit) or the one they chose, their
                                                   own to start with: SNES VOX AH held (SUSTAIN, through BRR and the
                                                   echo), Saturn BELL. A sample of yours stays */
        uint32_t want = g == 3 ? 5u : 6u;
        set_unlocked(P_SLOT, (int32_t)want);
        if (P[P_SLOT] == (int32_t)want) {
            eng_intro = (uint8_t)(want + 1u);
            set_unlocked(P_SLOOP, g == 3 ? 2 : 0);
        }
    } else if (sl + 1u != eng_intro) eng_intro = 0;
    touched();
}
static void eng_random(int noisy)               /* the engine's seven at random (a noise kind: its noise up front) */
{
    uint32_t k, g = (uint32_t)clampi(P[P_ENG], 0, NENG - 1);
    for (k = 0; k < 7u; k++) set_unlocked(P_E1 + k, rnd_range(0, EPD[g][k].hi));
    switch (g) {
    case 1: set_unlocked(P_E1, noisy ? 1 : rnd_range(0, 99) < 60 ? 0 : rnd_range(2, 4)); set_unlocked(P_E7, 0); break;
    case 2: if (P[P_E1] == 8) set_unlocked(P_E1, rnd_range(0, 7)); set_unlocked(P_E2, noisy ? 7 : rnd_range(0, 5));
            k = (uint32_t)rnd_range(0, 99); set_unlocked(P_E6, k < 50u ? 0 : k < 80u ? rnd_range(4, 30) : rnd_range(31, 100)); break;   /* (half
                                                   plain, some DETUNE, a few CH3) */
    case 3: set_unlocked(P_E4, rnd_range(0, 60)); set_unlocked(P_E6, rnd_range(0, 70)); break;
    case 4: set_unlocked(P_E5, rnd_range(0, 30)); set_unlocked(P_E6, rnd_range(0, 40)); break;
    case 5: set_unlocked(P_E1, noisy ? 0 : rnd_range(1, 4)); set_unlocked(P_E5, noisy ? rnd_range(1, 2) : rnd_range(0, 99) < 70 ? 0 : rnd_range(1, 2));
            set_unlocked(P_E7, rnd_range(0, 99) < 75 ? 0 : rnd_range(10, 80)); break;
    case 6: set_unlocked(P_E1, noisy ? 0 : rnd_range(1, 4)); set_unlocked(P_E4, noisy ? rnd_range(1, 2) : rnd_range(0, 99) < 70 ? 0 : rnd_range(1, 2));
            set_unlocked(P_E6, rnd_range(0, 99) < 60 ? 7 : rnd_range(0, 14)); set_unlocked(P_E7, 0); break;
    default: break;
    }
}
static void chip_preset(uint32_t kind)
{
    static const struct { int8_t w0, w1, t0, t1, s0, s1, a0, a1, ar0, ar1, d0, d1, st; } R[7] = {
        /* wave lo hi (11 PLS, 12 TRI, 13 NSE), TUNE, SWEEP, ARP, ARP SPD, DECAY (the release: the same time), STEPS */
        { 11,  11,  12,  24,   0,   0,   8,   9,   3,   5,  28,  36,   1}, /* COIN: a blip that jumps up a 4th / 5th */
        { 11,  11,   0,  12,  35,  60,   0,   0,   1,   1,  26,  34,   1}, /* JUMP: up */
        { 11,  12,  12,  24, -90, -55,   0,   0,   1,   1,  22,  32,   1}, /* LASER: falling fast */
        { 13,  13, -12,  12, -60, -30,   0,   0,   1,   1,   6,  18,   1}, /* HIT: a noise burst, dropping */
        { 11,  12,   0,   7,  10,  25,   1,   4,   2,   3,  32,  42,   1}, /* POWERUP: rising arpeggio */
        { 13,  13, -24,  -8, -30, -10,   0,   0,   1,   1,  34,  46,   2}, /* EXPLODE: long falling noise, 30 Hz steps */
        { 11,  12,  12,  24,   0,   0,   0,   0,   1,   1,   4,  12,   1}, /* BLIP: a menu tick */
    };
    uint32_t k = kind % 7u, i;
    int32_t d;
    i = (uint32_t)rnd_range(R[k].w0, R[k].w1);
    set_unlocked(P_MODE, 0); set_unlocked(P_WAVE, (int32_t)i);
    set_unlocked(P_COLOR, i == W_CPLS ? 12 + rnd_range(0, 2) * 25 : i != W_CNSE ? 50 : k == 3u && rnd_range(0, 1) ? rnd_range(80, 95) : rnd_range(10, 70));   /* (the
                                                   pulse: 12.5, 25 or 50 %; the noise: its clock, SHORT for some HITs) */
    set_unlocked(P_TUNE, rnd_range(R[k].t0, R[k].t1)); set_unlocked(P_CSWEEP, rnd_range(R[k].s0, R[k].s1));
    set_unlocked(P_CARP, rnd_range(R[k].a0, R[k].a1)); set_unlocked(P_CARPS, rnd_range(R[k].ar0, R[k].ar1));
    set_unlocked(P_CSTEP, R[k].st);
    set_unlocked(P_MLV, 0); set_unlocked(P_MLP, 0); set_unlocked(P_MLT, 0);   /* (the macros afresh: ARP and STEPS become them below) */
    d = rnd_range(R[k].d0, R[k].d1);              /* SUSTAIN 0: a short tap and a held key both decay the same */
    set_unlocked(P_ATT, 0); set_unlocked(P_DEC, d); set_unlocked(P_SUS, 0);
    set_unlocked(P_REL, (d * 27 >> 5) + 6); set_unlocked(P_GLIDE, 0); set_unlocked(P_PITCH, 100);
    if (P[P_ENG]) eng_random(i == W_CNSE);      /* (another engine: its own knobs for this kind) */
    drv_macros(P);
}
static uint32_t aud_t;                          /* the audition's note-off time (0: none) */
static void audition_ms(uint32_t ms)            /* a C4 held ms (the gate released at once would skip the attack) */
{
    if (v_gate) return;
    note_on(60, 32767);
    aud_t = fm1_ms + ms; if (!aud_t) aud_t = 1;
}
static void audition(void) { audition_ms(150u); }
static void rnd_module(uint32_t m)
{
    switch (m) {
    case PG_SRC: set_unlocked(P_WAVE, rnd_range(0, NWAVE - 1)); set_unlocked(P_BLEND, rnd_range(10, 90)); set_unlocked(P_COLOR, rnd_range(0, 100));
            set_unlocked(P_STR, rnd_range(50, 220)); break;
    case PG_RES: set_unlocked(P_ZMAT, rnd_range(0, 6)); set_unlocked(P_ZPITCH, rnd_range(-12, 12)); set_unlocked(P_ZDEC, rnd_range(15, 50));
            set_unlocked(P_ZMIX, rnd_range(35, 100)); set_unlocked(P_ZDAMP, rnd_range(0, 80)); set_unlocked(P_ZSPRD, rnd_range(25, 80));
            set_unlocked(P_ZHIT, rnd_range(4, 48)); break;
    case PG_ENV: set_unlocked(P_ATT, rnd_range(0, 40)); set_unlocked(P_DEC, rnd_range(15, 55)); set_unlocked(P_SUS, rnd_range(0, 100));
            set_unlocked(P_REL, rnd_range(10, 55)); set_unlocked(P_GLIDE, rnd_range(0, 99) > 70 ? rnd_range(10, 40) : 0); break;
    case PG_TRN: set_unlocked(P_TATK, rnd_range(-40, 100)); set_unlocked(P_TSUS, rnd_range(-100, 60)); set_unlocked(P_TTIME, rnd_range(25, 75));
            set_unlocked(P_TOUT, 0); break;
    case PG_FLT: set_unlocked(P_RFMODE, rnd_range(1, 4)); set_unlocked(P_RFPOLE, rnd_range(0, 1)); set_unlocked(P_RFSRC, rnd_range(0, 3));
            set_unlocked(P_RFFREQ, rnd_range(8, 55)); set_unlocked(P_RFRES, rnd_range(20, 92)); set_unlocked(P_RFDEP, rnd_range(-85, 85));
            set_unlocked(P_RFRATE, rnd_range(13, 58)); set_unlocked(P_RFDRV, rnd_range(0, 75)); break;
    case PG_DST: set_unlocked(P_XDRV, rnd_range(0, 48)); set_unlocked(P_XSHP, rnd_range(0, 3)); set_unlocked(P_XBITS, rnd_range(0, 99) > 50 ? rnd_range(4, 12) : 16);
            set_unlocked(P_XSR, rnd_range(0, 99) > 50 ? rnd_range(10, 50) : 0); set_unlocked(P_XRING, rnd_range(5, 60));
            set_unlocked(P_XRMIX, rnd_range(0, 99) > 60 ? rnd_range(20, 100) : 0); set_unlocked(P_XTONE, rnd_range(25, 63));
            set_unlocked(P_XMIX, rnd_range(40, 100)); break;
    case PG_EQ: set_unlocked(P_EQLO, rnd_range(-16, 20)); set_unlocked(P_EQMID, rnd_range(-24, 24)); set_unlocked(P_EQHI, rnd_range(-20, 16));
            set_unlocked(P_EQMF, rnd_range(30, 100) * 8); set_unlocked(P_EQQ, rnd_range(10, 80)); break;
    case PG_GRN: set_unlocked(P_GPOS, rnd_range(8, 86)); set_unlocked(P_GSIZE, rnd_range(24, 195)); set_unlocked(P_GDENS, rnd_range(7, 40));
            set_unlocked(P_GSPRAY, rnd_range(0, 46)); set_unlocked(P_GREV, rnd_range(0, 85)); break;
    case PG_OTT: set_unlocked(P_OSTYLE, rnd_range(0, 99) > 30 ? 1 : rnd_range(2, 4)); set_unlocked(P_ODEPTH, rnd_range(20, 100));
            set_unlocked(P_OTIME, rnd_range(15, 85)); set_unlocked(P_OUP, rnd_range(20, 100)); set_unlocked(P_ODOWN, rnd_range(20, 100));
            set_unlocked(P_OIN, rnd_range(-12, 18)); set_unlocked(P_OTHR, rnd_range(-16, 16)); set_unlocked(P_OPOS, rnd_range(0, 99) > 70);
            set_unlocked(P_OLOW, rnd_range(-12, 8)); set_unlocked(P_OMID, rnd_range(-10, 8)); set_unlocked(P_OHIGH, rnd_range(-12, 8));
            set_unlocked(P_OOUT, rnd_range(-16, 0)); break;
    case PG_DLY: set_unlocked(P_DTIME, rnd_range(20, 60)); set_unlocked(P_DFB, rnd_range(10, 80)); set_unlocked(P_DMIX, rnd_range(0, 60));
            set_unlocked(P_DROUTE, rnd_range(0, 3)); set_unlocked(P_FRATE, rnd_range(5, 50)); set_unlocked(P_FDEPTH, rnd_range(20, 100));
            set_unlocked(P_FREGEN, rnd_range(-85, 85)); set_unlocked(P_FMIX, rnd_range(0, 80)); break;
    case PG_REV: set_unlocked(P_RSIZE, rnd_range(10, 100)); set_unlocked(P_RDEC, rnd_range(10, 55)); set_unlocked(P_RPRE, rnd_range(0, 80));
            set_unlocked(P_RMIX, rnd_range(5, 55)); set_unlocked(P_RLOW, rnd_range(10, 40) * 5); set_unlocked(P_RHIGH, rnd_range(5, 30) * 5);
            set_unlocked(P_RXLO, rnd_range(0, 31)); set_unlocked(P_RXHI, rnd_range(0, 31)); break;
    case PG_LFO: set_unlocked(P_L1SHP, rnd_range(0, 6)); set_unlocked(P_L1RATE, rnd_range(10, 55)); set_unlocked(P_L1MIX, rnd_range(5, 45));
            set_unlocked(P_L1TGT, rnd_range(0, NTGT - 1)); set_unlocked(P_L2SHP, rnd_range(0, 6)); set_unlocked(P_L2RATE, rnd_range(5, 50));
            set_unlocked(P_L2MIX, rnd_range(5, 45)); set_unlocked(P_L2TGT, rnd_range(0, NTGT - 1)); break;
    case PG_CHIP:                               /* the engine's own knobs; the print, if it is on */
        if (P[P_ENG]) eng_random(0);
        if (P[P_EMIX]) { set_unlocked(P_ERATE, rnd_range(10, 90)); set_unlocked(P_EGRIT, rnd_range(0, 100)); }
        break;
    case PG_ASSET: chip_preset((uint32_t)rnd_range(0, 6)); break;
    case PG_SPC: set_unlocked(P_SDIST, rnd_range(0, 80)); set_unlocked(P_SOCCL, rnd_range(0, 99) > 60 ? rnd_range(20, 90) : 0); break;
    case PG_PAD: set_unlocked(P_XTGT, rnd_range(0, NTGT - 1)); set_unlocked(P_YTGT, rnd_range(0, NTGT - 1));
            set_unlocked(P_XAMT, rnd_range(-100, 100)); set_unlocked(P_YAMT, rnd_range(-100, 100)); break;
    default: set_unlocked(P_VARY, rnd_range(10, 70)); break;   /* MORPH: only the variation */
    }
}
/* HA KIND (13 B): the HAPPY ACCIDENT inside a recipe, as 02 CHIP's presets are: the chain from its defaults, then each
 * kind's own ranges. Locks are respected; the sample slot stays. */
static int32_t tgt_of(uint32_t p) { uint32_t i; for (i = 0; i < NTGT; i++) if (TGT[i] == p) return (int32_t)i; return 0; }
static int32_t pick(int32_t a, int32_t b, int32_t c, int32_t d) { int32_t v[4]; v[0] = a; v[1] = b; v[2] = c; v[3] = d; return v[rnd_range(0, 3)]; }
#define RU(p, lo, hi) set_unlocked(p, rnd_range(lo, hi))
#define RS(p, v) set_unlocked(p, v)
static int eng_kept(uint32_t i)                 /* the ENGINE's choice and its print: an asset or a recipe plays on them */
{
    return (i >= P_ENG && i <= P_E7) || (i >= P_EMU && i <= P_ETONE);
}
static void eng_noisy(void)                     /* a noise asset on a chip: its noise up front (deterministic) */
{
    switch (P[P_ENG]) {
    case 1: set_unlocked(P_E1, 1); break;       /* YM2149: the mixer to NOISE */
    case 2: set_unlocked(P_E2, 7); break;       /* YM2612: the feedback all the way */
    case 4: set_unlocked(P_E1, 4); set_unlocked(P_E2, 60); break;   /* SCSP: FM from the noise */
    case 5: set_unlocked(P_E1, 0); set_unlocked(P_E5, 1); break;    /* DMG: the pulses off, the 15-bit noise */
    case 6: set_unlocked(P_E1, 0); set_unlocked(P_E4, 1); set_unlocked(P_E5, 3); break;   /* 2A03: the noise, decaying */
    default: break;
    }
}
static void recipe(uint32_t kind)
{
    uint32_t i;
    for (i = 0; i < NP; i++) {
        uint32_t m = PMOD[i];
        if (m == PG_LAB || m == PG_VAR || m == PG_BAT || m == PG_PHY || m == PG_PAD || m == PG_RTPC || m == PG_ASSET) continue;
        if (i == P_SLOT || i == P_THEME || i == P_RECM || i == P_VOL || eng_kept(i)) continue;
        set_unlocked(i, PD[i].def);
    }
    switch (kind) {
    case 1:                                     /* IMPACT: a hit, its pitch dropping, a body ringing */
        RS(P_MODE, pick(0, 0, 2, 2)); RS(P_WAVE, pick(6, 0, 7, 9)); RU(P_COLOR, 20, 80); RU(P_TUNE, -19, -5);
        RS(P_ATT, 0); RU(P_DEC, 18, 34); RS(P_SUS, 0); RU(P_REL, 18, 32);
        RS(P_MATK, 0); RU(P_MDEC, 12, 26); RU(P_MAMT, 20, 60); RS(P_MTGT, tgt_of(P_TUNE));
        RU(P_TATK, 30, 80);
        if (rnd_range(0, 99) < 70) { RU(P_ZMIX, 30, 85); RU(P_ZMAT, 0, 6); RU(P_ZDEC, 18, 40); RU(P_ZPITCH, -12, 5); }
        RU(P_XDRV, 8, 36); RU(P_XSHP, 0, 1);
        RS(P_RFMODE, 1); RU(P_RFFREQ, 34, 50); RU(P_RFRES, 10, 40);
        RU(P_RMIX, 8, 28); RU(P_RDEC, 20, 40); RS(P_DMIX, 0);
        break;
    case 2:                                     /* WHOOSH: noise swelling through a filter that opens; sometimes passing by */
        RS(P_MODE, 0); RS(P_WAVE, 6); RU(P_COLOR, 45, 95);
        RU(P_ATT, 34, 48); RU(P_DEC, 38, 52); RS(P_SUS, 0); RU(P_REL, 30, 45);
        RS(P_RFMODE, pick(1, 2, 2, 2)); RU(P_RFFREQ, 28, 40); RU(P_RFRES, 25, 55); RS(P_RFDEP, 0);
        RU(P_MATK, 30, 46); RU(P_MDEC, 34, 50); RU(P_MAMT, 35, 75); RS(P_MTGT, tgt_of(P_RFFREQ));
        RU(P_FMIX, 20, 60); RU(P_FDEPTH, 40, 90); RU(P_DMIX, 0, 15); RU(P_RMIX, 12, 32);
        RU(P_ODEPTH, 55, 85); RU(P_OIN, 20, 30);   /* (a band of noise is quiet: the OTT brings it up) */
        if (rnd_range(0, 99) < 50) {            /* passing by: closest when the swell peaks */
            RS(P_SPASS, clampi((2 * T_ATT_MS[P[P_ATT]] + T_DEC_MS[P[P_DEC]] / 3) / 100, 5, 30)); RU(P_SDOPP, 3, 9); RU(P_SDIST, 0, 12);
        }
        break;
    case 3:                                     /* UI: short, high, clean; a chirp or a little arpeggio */
        RS(P_MODE, 0); RS(P_WAVE, pick(0, 1, W_CPLS, 8)); RU(P_TUNE, 7, 24);
        RU(P_ATT, 0, 3); RU(P_DEC, 12, 26); RS(P_SUS, 0); RU(P_REL, 12, 24);
        RS(P_RFMODE, 0); RS(P_OSTYLE, 0);
        RU(P_MDEC, 8, 20); RS(P_MAMT, rnd_range(10, 30) * (rnd_range(0, 1) ? 1 : -1)); RS(P_MTGT, tgt_of(P_PITCH));
        if (rnd_range(0, 99) < 40) { RU(P_CARP, 8, 10); RU(P_CARPS, 2, 5); }
        RU(P_DMIX, 0, 18); RU(P_DTIME, 20, 40); RU(P_DFB, 10, 35); RU(P_RMIX, 0, 14);
        break;
    case 4:                                     /* MAGIC: bright layers, glass or bells, long echoes */
        RS(P_MODE, 0); RS(P_WAVE, pick(8, 9, W_SHEP, W_PADSCAN)); RU(P_COLOR, 55, 95); RU(P_TUNE, 0, 19);
        RU(P_VOICES, 1, 2); RS(P_LPIT, pick(12, 7, -12, 12)); RU(P_LDET, 5, 25); RU(P_LLVL, 40, 80);
        RU(P_ATT, 4, 28); RU(P_DEC, 40, 54); RU(P_SUS, 20, 55); RU(P_REL, 40, 55);
        RU(P_ZMIX, 25, 70); RS(P_ZMAT, pick(1, 4, 1, 4)); RU(P_ZDEC, 34, 50);
        RS(P_L1SHP, pick(0, 5, 0, 5)); RU(P_L1RATE, 40, 58); RU(P_L1MIX, 5, 22); RS(P_L1TGT, tgt_of(P_PITCH));
        RU(P_DMIX, 20, 45); RU(P_DFB, 40, 72); RU(P_DTIME, 30, 55); RU(P_RMIX, 28, 50); RU(P_RSIZE, 70, 100); RU(P_RDEC, 38, 52);
        RS(P_RFMODE, pick(0, 3, 0, 3)); RU(P_RFFREQ, 20, 36);
        break;
    case 5:                                     /* CREATURE: low, a throat (a band-pass wandering), a growl */
        RS(P_MODE, pick(0, 0, 2, 0)); RS(P_WAVE, pick(7, 8, 2, 8)); RU(P_COLOR, 30, 90); RU(P_TUNE, -24, -7);
        RU(P_ATT, 8, 28); RU(P_DEC, 44, 54); RU(P_SUS, 45, 75); RU(P_REL, 34, 48);
        RS(P_RFMODE, 2); RU(P_RFFREQ, 26, 40); RU(P_RFRES, 50, 82);
        RS(P_L2SHP, 6); RU(P_L2RATE, 30, 50); RU(P_L2MIX, 30, 60); RS(P_L2TGT, tgt_of(P_RFFREQ));
        RS(P_L1SHP, pick(4, 2, 4, 3)); RU(P_L1RATE, 52, 63); RU(P_L1MIX, 15, 45); RS(P_L1TGT, tgt_of(P_VOL));
        RU(P_MDEC, 30, 46); RS(P_MAMT, rnd_range(20, 45) * (rnd_range(0, 1) ? 1 : -1)); RS(P_MTGT, tgt_of(P_PITCH));
        RU(P_XDRV, 12, 34); RS(P_XSHP, pick(0, 2, 0, 2)); RU(P_RMIX, 10, 25);
        break;
    case 6:                                     /* WEAPON: a shot, its pitch falling fast, driven and squashed */
        RS(P_MODE, 0); RS(P_WAVE, pick(2, 3, W_CNSE, 4)); RU(P_TUNE, 0, 12);
        RS(P_ATT, 0); RU(P_DEC, 20, 34); RS(P_SUS, 0); RU(P_REL, 16, 30);
        RS(P_MATK, 0); RU(P_MDEC, 14, 30); RU(P_MAMT, 35, 90); RS(P_MTGT, tgt_of(P_TUNE));
        RU(P_XDRV, 16, 44); RU(P_XSHP, 0, 2); RU(P_TATK, 30, 70);
        RS(P_OSTYLE, pick(1, 3, 4, 1)); RU(P_ODEPTH, 40, 85);
        RS(P_RFMODE, 1); RU(P_RFFREQ, 44, 58); RU(P_RFRES, 15, 45);
        RU(P_DMIX, 0, 12); RU(P_RMIX, 8, 22);
        break;
    default:                                    /* AMBIENT: grains of the sample, slow, far, looping */
        RS(P_MODE, pick(1, 2, 1, 2)); RS(P_WAVE, pick(6, 8, 0, 8)); RU(P_COLOR, 10, 50);
        RS(P_GMODE, 1); RU(P_GSIZE, 120, 220); RU(P_GDENS, 10, 24); RU(P_GSPRAY, 20, 50); RU(P_GREV, 20, 60);
        RU(P_ATT, 44, 58); RU(P_SUS, 85, 100); RU(P_REL, 50, 60); RS(P_SLOOP, 1);
        RS(P_L2SHP, 6); RU(P_L2RATE, 8, 25); RU(P_L2MIX, 15, 40); RS(P_L2TGT, tgt_of(P_RFFREQ));
        RS(P_RFMODE, 1); RU(P_RFFREQ, 30, 46); RU(P_RFRES, 15, 40);
        RU(P_RMIX, 35, 55); RU(P_RSIZE, 80, 100); RU(P_RDEC, 44, 58); RU(P_DMIX, 10, 30); RU(P_DFB, 45, 75);
    }
    drv_macros(P);                              /* (its ARP and STEPS, as macros) */
}
/* 15 ASSETS: a base sound for each common game asset, as a starting point (not a variation: the same every time).
 * Built from the defaults: the chain from scratch, then the asset's own values; locks are respected, the sample slot,
 * the theme and the VARIATION page stay. Each sets HA KIND to its family, so HAPPY ACCIDENT then mutates inside it,
 * and a VARY for BATCH. Only the oscillator: an asset sounds the same whatever is in the sample slots. */
static const uint8_t ASSET_VOL[NASSET] = {45, 68, 36, 77, 79, 86, 80, 100, 42, 100, 100, 100, 100, 75, 36, 56, 36, 53, 37};   /* (each asset about as loud as the others: tests/assets_test.c) */
static uint8_t asset_cur = 255;                 /* the one loaded (255: none) and the patch it left, to show EDITED */
static uint32_t asset_sum;
static uint32_t patch_sum(void) { uint32_t i, h = 2166136261u; for (i = 0; i < NP; i++) if (i != P_ASSET && i != P_THEME && i != P_VSEED && i != P_SECRET) { h ^= (uint16_t)P[i]; h *= 16777619u; } return h; }
static uint16_t asset_hold_ms(uint32_t k)       /* how long its audition holds the key */
{
    static const uint16_t H[NASSET] = {150, 150, 150, 0, 150, 150, 400, 700, 1600, 150, 150, 150, 150, 150, 400, 900, 1200, 1200, 900};
    return H[k % NASSET];
}
static void asset_load(uint32_t k)
{
    uint32_t i;
    k %= NASSET;
    for (i = 0; i < NP; i++) {
        uint32_t m = PMOD[i];
        if (m == PG_LAB || m == PG_VAR || m == PG_BAT || m == PG_PAD || m == PG_ASSET) continue;
        if (i == P_SLOT || i == P_THEME || i == P_RECM || eng_kept(i)) continue;
        set_unlocked(i, PD[i].def);
    }
    RS(P_MODE, 0); RS(P_RFMODE, 0); RS(P_RFDEP, 0); RS(P_OSTYLE, 0); RS(P_DMIX, 0); RS(P_RMIX, 0);
    switch (k) {
    case 0:                                     /* EXPLODE: noise through a closing low-pass, a drum body far down, a room */
        RS(P_WAVE, 6); RS(P_COLOR, 60); RS(P_ATT, 0); RS(P_DEC, 48); RS(P_SUS, 0); RS(P_REL, 46);
        RS(P_RFMODE, 1); RS(P_RFFREQ, 30); RS(P_RFRES, 12);
        RS(P_MTGT, tgt_of(P_RFFREQ)); RS(P_MATK, 0); RS(P_MDEC, 42); RS(P_MAMT, 46);
        RS(P_ZMIX, 45); RS(P_ZMAT, 5); RS(P_ZPITCH, -12); RS(P_ZDEC, 33); RS(P_ZTRK, 0); RS(P_ZDAMP, 40);
        RS(P_TATK, 60); RS(P_XDRV, 24); RS(P_XSHP, 0);
        RS(P_OSTYLE, 3); RS(P_ODEPTH, 50); RS(P_RMIX, 24); RS(P_RSIZE, 90); RS(P_RDEC, 27); RS(P_RPRE, 10);
        RS(P_RECIPE, 1); RS(P_VARY, 25); break;
    case 1:                                     /* IMPACT: a metal body struck, its pitch dropping */
        RS(P_WAVE, 6); RS(P_COLOR, 50); RS(P_TUNE, -12); RS(P_ATT, 0); RS(P_DEC, 27); RS(P_SUS, 0); RS(P_REL, 27);
        RS(P_MTGT, tgt_of(P_TUNE)); RS(P_MATK, 0); RS(P_MDEC, 20); RS(P_MAMT, 40);
        RS(P_ZMIX, 65); RS(P_ZMAT, 0); RS(P_ZDEC, 32); RS(P_ZPITCH, -5); RS(P_ZTRK, 1); RS(P_ZDAMP, 35);
        RS(P_TATK, 60); RS(P_XDRV, 20); RS(P_RFMODE, 1); RS(P_RFFREQ, 44); RS(P_RFRES, 25);
        RS(P_OSTYLE, 3); RS(P_ODEPTH, 40); RS(P_RMIX, 15); RS(P_RSIZE, 70); RS(P_RDEC, 30);
        RS(P_RECIPE, 1); RS(P_VARY, 25); break;
    case 2:                                     /* HIT: a punch, a sine kick dropping fast, driven */
        RS(P_WAVE, 0); RS(P_TUNE, -17); RS(P_ATT, 0); RS(P_DEC, 21); RS(P_SUS, 0); RS(P_REL, 18);
        RS(P_MTGT, tgt_of(P_TUNE)); RS(P_MATK, 0); RS(P_MDEC, 12); RS(P_MAMT, 55);
        RS(P_TATK, 70); RS(P_XDRV, 30); RS(P_OSTYLE, 3); RS(P_ODEPTH, 60); RS(P_RMIX, 6); RS(P_RDEC, 12);
        RS(P_RECIPE, 1); RS(P_VARY, 20); break;
    case 3:                                     /* DEBRIS: PHYSICS DEBRIS on short wooden knocks, each hit a variation */
        RS(P_WAVE, 6); RS(P_COLOR, 55); RS(P_ATT, 0); RS(P_DEC, 15); RS(P_SUS, 0); RS(P_REL, 15);
        RS(P_ZMIX, 55); RS(P_ZMAT, 2); RS(P_ZPITCH, 5); RS(P_ZDEC, 20); RS(P_ZTRK, 0);
        RS(P_TATK, 40); RS(P_RFMODE, 1); RS(P_RFFREQ, 48); RS(P_RMIX, 12); RS(P_RDEC, 20);
        RS(P_PMODE, 2); RS(P_PHITS, 14); RS(P_PTIME, 18); RS(P_PFALL, 70); RS(P_PPIT, -3); RS(P_PJIT, 50);
        RS(P_RECIPE, 1); RS(P_VARY, 40); break;
    case 4:                                     /* GUNSHOT: a bright noise crack, clipped and squashed, a slap back */
        RS(P_WAVE, 6); RS(P_COLOR, 85); RS(P_ATT, 0); RS(P_DEC, 21); RS(P_SUS, 0); RS(P_REL, 30);
        RS(P_TATK, 90); RS(P_XDRV, 40); RS(P_XSHP, 1);
        RS(P_ZMIX, 25); RS(P_ZMAT, 0); RS(P_ZDEC, 18); RS(P_ZTRK, 0);
        RS(P_RFMODE, 1); RS(P_RFFREQ, 52); RS(P_OSTYLE, 4); RS(P_ODEPTH, 70);
        RS(P_DMIX, 18); RS(P_DTIME, 30); RS(P_DFB, 15); RS(P_RMIX, 20); RS(P_RSIZE, 80); RS(P_RDEC, 24);
        RS(P_RECIPE, 6); RS(P_VARY, 25); break;
    case 5:                                     /* LASER: a saw falling two octaves, flanged, echoing */
        RS(P_WAVE, 2); RS(P_TUNE, 12); RS(P_ATT, 0); RS(P_DEC, 30); RS(P_SUS, 0); RS(P_REL, 24);
        RS(P_MTGT, tgt_of(P_TUNE)); RS(P_MATK, 0); RS(P_MDEC, 24); RS(P_MAMT, 60);
        RS(P_FMIX, 40); RS(P_FDEPTH, 70); RS(P_FRATE, 40); RS(P_XDRV, 10);
        RS(P_DMIX, 20); RS(P_DTIME, 27); RS(P_DFB, 35); RS(P_RMIX, 10);
        RS(P_RECIPE, 6); RS(P_VARY, 30); break;
    case 6:                                     /* ZAP: noise folded, crushed and ring-modulated, a band-pass jumping */
        RS(P_WAVE, 6); RS(P_COLOR, 95); RS(P_ATT, 0); RS(P_DEC, 36); RS(P_SUS, 40); RS(P_REL, 30);
        RS(P_XDRV, 30); RS(P_XSHP, 2); RS(P_XSR, 30); RS(P_XRING, 45); RS(P_XRMIX, 60); RS(P_XBITS, 8);
        RS(P_RFMODE, 2); RS(P_RFFREQ, 40); RS(P_RFRES, 60); RS(P_RFSRC, 2); RS(P_RFRATE, 54); RS(P_RFDEP, 80);
        RS(P_RMIX, 10); RS(P_RECIPE, 6); RS(P_VARY, 35); break;
    case 7:                                     /* WHOOSH: noise swelling through a band-pass that opens and closes */
        RS(P_WAVE, 6); RS(P_COLOR, 60); RS(P_ATT, 44); RS(P_DEC, 44); RS(P_SUS, 0); RS(P_REL, 38);
        RS(P_RFMODE, 2); RS(P_RFFREQ, 30); RS(P_RFRES, 40);
        RS(P_MTGT, tgt_of(P_RFFREQ)); RS(P_MATK, 42); RS(P_MDEC, 44); RS(P_MAMT, 45);
        RS(P_FMIX, 35); RS(P_FDEPTH, 60); RS(P_OSTYLE, 1); RS(P_ODEPTH, 70); RS(P_OIN, 36); RS(P_RMIX, 18);
        RS(P_RECIPE, 2); RS(P_VARY, 30); break;
    case 8:                                     /* RISER: the endless SHEPARD climb, a low-pass opening over it */
        RS(P_WAVE, W_SHEP); RS(P_COLOR, 80); RS(P_TUNE, -12); RS(P_ATT, 57); RS(P_DEC, 63); RS(P_SUS, 100); RS(P_REL, 45);
        RS(P_RFMODE, 1); RS(P_RFFREQ, 22); RS(P_RFRES, 35);
        RS(P_MTGT, tgt_of(P_RFFREQ)); RS(P_MATK, 57); RS(P_MDEC, 48); RS(P_MAMT, 60);
        RS(P_FMIX, 30); RS(P_FDEPTH, 50); RS(P_RMIX, 30); RS(P_RSIZE, 90); RS(P_RDEC, 33);
        RS(P_RECIPE, 2); RS(P_VARY, 15); break;
    case 9:                                     /* UI OK: a soft rise, up a fifth */
        RS(P_WAVE, 1); RS(P_TUNE, 12); RS(P_ATT, 0); RS(P_DEC, 30); RS(P_SUS, 0); RS(P_REL, 27);
        RS(P_CARP, 9); RS(P_CARPS, 4); RS(P_DMIX, 15); RS(P_DTIME, 24); RS(P_DFB, 20); RS(P_RMIX, 10);
        RS(P_RECIPE, 3); RS(P_VARY, 10); break;
    case 10:                                    /* UI ERR: low, buzzing (a square LFO on OUT), falling a little */
        RS(P_WAVE, 3); RS(P_TUNE, -7); RS(P_ATT, 0); RS(P_DEC, 33); RS(P_SUS, 0); RS(P_REL, 27);
        RS(P_MTGT, tgt_of(P_TUNE)); RS(P_MATK, 0); RS(P_MDEC, 33); RS(P_MAMT, 12);
        RS(P_L1SHP, 4); RS(P_L1RATE, 60); RS(P_L1MIX, 30); RS(P_L1TGT, tgt_of(P_VOL)); RS(P_EQMID, 16); RS(P_EQMF, 520);
        RS(P_RFMODE, 1); RS(P_RFFREQ, 36); RS(P_RFRES, 10); RS(P_RMIX, 8);
        RS(P_RECIPE, 3); RS(P_VARY, 10); break;
    case 11:                                    /* UI TICK: a short high sine */
        RS(P_WAVE, 0); RS(P_TUNE, 19); RS(P_ATT, 0); RS(P_DEC, 6); RS(P_SUS, 0); RS(P_REL, 6); RS(P_RMIX, 4);
        RS(P_RECIPE, 3); RS(P_VARY, 15); break;
    case 12:                                    /* PICKUP: the coin: a 25 % pulse jumping up a fourth */
        RS(P_WAVE, W_CPLS); RS(P_COLOR, 37); RS(P_TUNE, 19); RS(P_CARP, 8); RS(P_CARPS, 4); RS(P_CSTEP, 1);
        RS(P_ATT, 0); RS(P_DEC, 32); RS(P_SUS, 0); RS(P_REL, 33); RS(P_RMIX, 6);
        RS(P_RECIPE, 3); RS(P_VARY, 10); break;
    case 13:                                    /* POWERUP: a rising major arpeggio on the console pulse */
        RS(P_WAVE, W_CPLS); RS(P_CSWEEP, 18); RS(P_CARP, 4); RS(P_CARPS, 2); RS(P_CSTEP, 1);
        RS(P_ATT, 0); RS(P_DEC, 40); RS(P_SUS, 0); RS(P_REL, 38); RS(P_DMIX, 12); RS(P_DTIME, 30); RS(P_DFB, 25); RS(P_RMIX, 8);
        RS(P_RECIPE, 3); RS(P_VARY, 10); break;
    case 14:                                    /* MAGIC: metallic FM in three voices, glass ringing, long echoes */
        RS(P_WAVE, 9); RS(P_COLOR, 75); RS(P_TUNE, 7);
        RS(P_VOICES, 2); RS(P_LPIT, 12); RS(P_LDET, 15); RS(P_LLVL, 60);
        RS(P_ATT, 18); RS(P_DEC, 48); RS(P_SUS, 35); RS(P_REL, 48);
        RS(P_ZMIX, 45); RS(P_ZMAT, 1); RS(P_ZDEC, 42); RS(P_ZTRK, 1);
        RS(P_L1SHP, 0); RS(P_L1RATE, 50); RS(P_L1MIX, 8); RS(P_L1TGT, tgt_of(P_PITCH));
        RS(P_DMIX, 32); RS(P_DFB, 55); RS(P_DTIME, 45); RS(P_RMIX, 38); RS(P_RSIZE, 90); RS(P_RDEC, 45);
        RS(P_RECIPE, 4); RS(P_VARY, 20); break;
    case 15:                                    /* MONSTER: a low formant voice through one narrow peak (a throat) that
                                                   wanders, growling (a saw LFO on OUT) */
        RS(P_WAVE, 8); RS(P_COLOR, 60); RS(P_TUNE, -17); RS(P_ATT, 21); RS(P_DEC, 50); RS(P_SUS, 60); RS(P_REL, 42);
        RS(P_EQMID, 18); RS(P_EQMF, 440); RS(P_EQQ, 60); RS(P_EQHI, -20); RS(P_EQLO, 8); RS(P_EQOUT, -24);   /* (a throat: one narrow peak) */
        RS(P_L2SHP, 6); RS(P_L2RATE, 40); RS(P_L2MIX, 30); RS(P_L2TGT, tgt_of(P_EQMF));
        RS(P_L1SHP, 3); RS(P_L1RATE, 61); RS(P_L1MIX, 30); RS(P_L1TGT, tgt_of(P_VOL));
        RS(P_XDRV, 20); RS(P_OSTYLE, 1); RS(P_ODEPTH, 40); RS(P_RMIX, 15);
        RS(P_RECIPE, 5); RS(P_VARY, 25); break;
    case 16:                                    /* ALARM: a two-tone square, for as long as the key is held */
        RS(P_WAVE, 3); RS(P_TUNE, 7); RS(P_ATT, 3); RS(P_DEC, 63); RS(P_SUS, 100); RS(P_REL, 18);
        RS(P_L1SHP, 4); RS(P_L1RATE, 44); RS(P_L1MIX, 25); RS(P_L1TGT, tgt_of(P_PITCH));
        RS(P_RFMODE, 1); RS(P_RFFREQ, 45); RS(P_RFRES, 20); RS(P_RMIX, 10);
        RS(P_RECIPE, 3); RS(P_VARY, 0); break;
    case 18:                                    /* SYNTH: a plain saw, open, a little vibrato, dry: the best way to hear
                                                   what a SOUND CHIP (ASSETS B) does to a sound */
        RS(P_WAVE, 2); RS(P_COLOR, 50); RS(P_ATT, 2); RS(P_DEC, 40); RS(P_SUS, 75); RS(P_REL, 30); RS(P_GLIDE, 8);
        RS(P_L1SHP, 0); RS(P_L1RATE, 30); RS(P_L1MIX, 4); RS(P_L1TGT, tgt_of(P_PITCH));
        RS(P_RECIPE, 0); RS(P_VARY, 0); break;
    default:                                    /* ENGINE: a sub-saw firing (a saw LFO on OUT), drifting; RTPC revs it */
        RS(P_WAVE, 7); RS(P_COLOR, 40); RS(P_TUNE, -24); RS(P_ATT, 9); RS(P_DEC, 63); RS(P_SUS, 100); RS(P_REL, 27);
        RS(P_L2SHP, 6); RS(P_L2RATE, 30); RS(P_L2MIX, 10); RS(P_L2TGT, tgt_of(P_PITCH));
        RS(P_L1SHP, 3); RS(P_L1RATE, 63); RS(P_L1MIX, 40); RS(P_L1TGT, tgt_of(P_VOL)); RS(P_EQLO, 12); RS(P_EQLF, 330);
        RS(P_XDRV, 24); RS(P_RFMODE, 1); RS(P_RFFREQ, 33); RS(P_RFRES, 30); RS(P_RMIX, 6);
        RS(P_Q1T, tgt_of(P_PITCH)); RS(P_Q1A, 60); RS(P_Q2T, tgt_of(P_RFFREQ)); RS(P_Q2A, 40); RS(P_Q3A, 0);
        RS(P_RECIPE, 0); RS(P_VARY, 10);
    }
    RS(P_VOL, ASSET_VOL[k]);
    if (P[P_WAVE] == 6 || P[P_WAVE] == W_CNSE) eng_noisy();
    drv_macros(P);                              /* (its ARP and STEPS, as macros) */
}
static const uint8_t HA_ORDER[NPAGE + 2] = {PG_SRC, PG_CHIP, PG_RES, PG_GRN, PG_LAB, PG_ENV, PG_TRN, PG_DST, PG_EQ, PG_FLT, PG_OTT, PG_DLY,
                                         PG_REV, PG_SPC, PG_ASSET, PG_VAR, PG_BAT, PG_PHY, PG_LFO, PG_RTPC, PG_PAD};
static void happy_accident(void)
{
    uint32_t m, i;
    int16_t was[NP];
    push_undo();
    for (i = 0; i < NP; i++) was[i] = P[i];
    morph_on = 0;
    if (P[P_RECIPE]) recipe((uint32_t)P[P_RECIPE]);
    else for (i = 0; i < NPAGE + 2u; i++) {
        m = HA_ORDER[i];                        /* (a fixed order: the same accident from the same state, release after release) */
        if (m == PG_PAD || m == PG_LAB || m == PG_PHY || m == PG_CHIP || m == PG_VAR || m == PG_BAT || m == PG_RTPC || m == PG_SPC || m == PG_ASSET ||
            (m == PG_LFO && rnd_range(0, 99) < 50)) continue;
        if (m == PG_RES && rnd_range(0, 99) < 65) { set_unlocked(P_ZMIX, 0); continue; }   /* the extra modules: sometimes */
        if (m == PG_DST && rnd_range(0, 99) < 60) { set_unlocked(P_XMIX, 0); continue; }
        if (m == PG_EQ && rnd_range(0, 99) < 70) { set_unlocked(P_EQLO, 0); set_unlocked(P_EQMID, 0); set_unlocked(P_EQHI, 0); continue; }
        if (m == PG_TRN && rnd_range(0, 99) < 50) { set_unlocked(P_TATK, 0); set_unlocked(P_TSUS, 0); continue; }
        rnd_module(m);
    }
    if (!P[P_RECIPE]) {
        set_unlocked(P_MODE, rnd_range(0, 2));
        set_unlocked(P_GMODE, rnd_range(0, 99) > 70); set_unlocked(P_GFRZ, 0);
        set_unlocked(P_PITCH, rnd_range(70, 130)); set_unlocked(P_RNDP, rnd_range(0, 99) > 70);
    }
    if (P[P_HAAMT] < 100)                       /* HA AMT: only part of the way (a list: kept with that chance) */
        for (i = 0; i < NP; i++) {
            if (P[i] == was[i]) continue;
            if (CONT[i]) P[i] = (int16_t)(was[i] + (P[i] - was[i]) * P[P_HAAMT] / 100);
            else if (rnd_range(0, 99) >= P[P_HAAMT]) P[i] = was[i];
        }
    mutant = 1; mutant_t = fm1_ms;
    touched();
    { char t[32] = "ACCIDENT: "; if (P[P_RECIPE]) { cat(t, E_RECIPE[P[P_RECIPE] & 7]); say(t); } else say("HAPPY ACCIDENT"); }
    audition();
}
static void undo(void)
{
    uint32_t i;
    if (!undo_n) { say("NOTHING TO UNDO"); return; }
    undo_n--;
    morph_on = 0;
    for (i = 0; i < NP; i++) if (i != P_SLOT && i != P_THEME && i != P_SECRET) P[i] = undo_buf[undo_n][i];
    touched();
    say("UNDO");
    audition();
}
static void reset_module(uint32_t m)
{
    uint32_t s, k, kept = 0;
    char t[32] = "RESET ", n[4];
    push_undo();
    morph_on = 0;
    for (s = 0; s < 4u; s++) for (k = 0; k < 4u; k++) {
        uint32_t p = PAGE_P[m][s][k];
        if (p == NO || p == P_SLOT || p == P_USER) continue;   /* (the slot and the USER save chosen: where you are) */
        if (lock_get(p)) kept++; else P[p] = PD[p].def;
    }
    n[0] = (char)('0' + page_no(m) / 10u); n[1] = (char)('0' + page_no(m) % 10u); n[2] = 0;
    cat(t, n);
    if (kept) { cat(t, " L"); n[0] = (char)('0' + kept % 10u); n[1] = 0; cat(t, n); }
    cat(t, ", AGAIN: ALL");                     /* (a second SEL + OCT- within 1 s: clean_all) */
    touched();
    say(t);
}
/* 12 MORPH: store A / B; BATCH: N hits, SPACE apart, each with its own VARY (and, A>B, a step from A to B) */
static void morph_set(int32_t v)                /* the MORPH knob: the panel shows the mix (unlocked parameters) */
{
    uint32_t i;
    P[P_MORPH] = (int16_t)clampi(v, 0, 100);
    if (has_ab != 3u) return;
    for (i = 0; i < NP; i++) {
        int32_t a = snapA[i], b = snapB[i];
        if (NOMORPH[i] || lock_get(i)) continue;
        P[i] = (int16_t)(CONT[i] ? a + ((b - a) * P[P_MORPH] + (b > a ? 50 : -50)) / 100 : P[P_MORPH] >= 50 ? b : a);
    }
    morph_on = 1;
}
static uint32_t var_store_b(void) { return !(has_ab & 1u) ? 0u : !(has_ab & 2u) ? 1u : P[P_MORPH] > 50; }
static void morph_store(uint32_t which)
{
    uint32_t i;
    int16_t *d = which ? snapB : snapA;
    morph_on = 0;
    for (i = 0; i < NP; i++) d[i] = P[i];
    has_ab |= (uint8_t)(1u << which);
    session_dirty = 1;
    say(which ? (has_ab == 3u ? "STORED B: TURN MORPH" : "STORED B (NOW STORE A)") : (has_ab == 3u ? "STORED A: TURN MORPH" : "STORED A (NOW STORE B)"));
    ui_dirty |= 2 | 4 | 8;
}
static uint32_t batch_n, batch_i, batch_t0, batch_on, batch_ph, batch_qt, last_note = 60;
/* the levels of the last 16 hits (BATCH, the FIRE TEST): each hit's peak, to see how far the variations spread */
static uint16_t lvl_h[16], lvl_v[16];           /* peak (tm_peak), the variation */
static uint32_t lvl_n, lvl_cur, lvl_live;
static void lvl_hit(uint32_t var)               /* a new hit: the last one's peak goes into the list */
{
    if (lvl_live) { lvl_h[lvl_n & 15u] = (uint16_t)(lvl_cur > 65535u ? 65535u : lvl_cur); lvl_n++; }
    lvl_v[lvl_n & 15u] = (uint16_t)var; lvl_cur = 0; lvl_live = 1;
}
static void lvl_poll(void) { if (lvl_live && tm_peak > lvl_cur) lvl_cur = tm_peak; }
static void lvl_clear(void) { lvl_n = 0; lvl_cur = 0; lvl_live = 0; }
static uint32_t lvl_match;
static int32_t lvl_mean_q8(void)                /* the hits' mean peak, log2 Q8 (a geometric mean: dB averaged) */
{
    uint32_t i, k = lvl_n < 16u ? lvl_n : 16u, c = 0;
    int32_t sum = 0;
    for (i = 0; i < k; i++) if (lvl_h[i] > 33u) { sum += (int32_t)sn_lg2(lvl_h[i]); c++; }
    return c ? sum / (int32_t)c : -1;
}
static void lvl_do_match(void)                  /* MATCH: OUT so the hits' mean peak lands on TARGET */
{
    int32_t m, d, v;
    lvl_hit(0); lvl_live = 0;                   /* (the last hit in) */
    m = lvl_mean_q8();
    if (m < 0 || lock_get(P_VOL)) { say(m < 0 ? "MATCH: TOO QUIET" : "MATCH: OUT IS LOCKED"); return; }
    d = (int32_t)sn_lg2(32768u) + P[P_LTGT] * 128000 / 6021 - m;   /* (TARGET in half dB) */
    v = (int32_t)(((uint32_t)P[P_VOL] * exp2_q16(clampi(d, -2048, 1024)) + 32768u) >> 16);
    push_undo();
    P[P_VOL] = (int16_t)clampi(v, 1, 100);
    touched();
    say(v > 100 ? "MATCHED: OUT AT 100 %" : "LEVEL MATCHED");
}
static const uint8_t BCNT[4] = {4, 8, 12, 16};
static void batch_start(void)
{
    if (batch_on) { batch_on = 0; vary_mute = 0; all_off(); say("BATCH STOPPED"); ui_dirty |= 2; return; }
    if (P[P_BMODE] && has_ab != 3u) { say("MORPH: STORE A AND B"); return; }
    if (!P[P_BMODE] && !P[P_VARY]) say("BATCH: VARY 0, ALL SAME");
    else say("BATCH: RECORD IN A DAW");
    batch_n = BCNT[P[P_BCNT] & 3]; batch_i = 0; batch_t0 = fm1_ms + 300u; batch_on = 1; batch_ph = 0;
    lvl_clear();
    vary_mute = P[P_BMODE] == 1;
    ui_dirty |= 2;
}
static void batch_poll(void)                    /* from the main loop: hit, hold for GATE, then wait for SPACE (AUTO: */
{                                               /* until the tails are under -60 dB for 0.3 s), next */
    uint32_t sp = (uint32_t)P[P_BSPC] * 500u, gate = (sp ? sp : 2000u) * (uint32_t)P[P_BGATE] / 100u, t;
    if (!batch_on || (int32_t)(fm1_ms - batch_t0) < 0) return;
    t = fm1_ms - batch_t0;
    switch (batch_ph) {
    case 0:                                     /* the hit */
        if (batch_i >= batch_n) {
            lvl_hit(0); lvl_live = 0;
            batch_on = 0; vary_mute = 0; ui_dirty |= 2;
            if (P[P_VLOCK]) { P[P_VSEED] = (int16_t)rnd_range(1, 999); ui_dirty |= 4; }
            say(P[P_VLOCK] ? "BATCH DONE: NEW SEED" : "BATCH DONE");
            if (P[P_LMATCH]) lvl_match = fm1_ms + 400u;   /* (then OUT to TARGET) */
            return;
        }
        if (P[P_BMODE]) morph_set((int32_t)(batch_n > 1u ? batch_i * 100u / (batch_n - 1u) : 0u));
        lvl_hit(batch_i + 1u);
        note_on_var((int32_t)last_note, 32767, P[P_BMODE] == 1 ? 0u : batch_i + 1u);   /* variation n of the seed: the same
                                                                                    batch again, sound for sound */
        batch_i++; batch_ph = 1; batch_t0 = fm1_ms; batch_qt = 0;
        ui_dirty |= 2 | 4;
        break;
    case 1:                                     /* held */
        if (t >= gate) { note_off((int32_t)last_note); batch_ph = 2; }
        break;
    default:                                    /* the space */
        if (sp) { if (t >= sp) batch_ph = 0; break; }
        if (tm_peak > 33u) batch_qt = 0;        /* (-60 dBFS) */
        else if (!batch_qt) batch_qt = fm1_ms;
        else if (fm1_ms - batch_qt >= 300u) batch_ph = 0;
        if (t > 20000u) batch_ph = 0;           /* (a tail that never ends: 20 s and on) */
        break;
    }
}
/* the FIRE TEST: the sound fired on its own at RATE, each shot one of POOL variations, picked as a game's random
 * container picks: RANDOM, NO REPEAT (never the same twice in a row), SHUFFLE (all of them before any again) */
static uint32_t ft_on, ft_t, ft_off, ft_prev, ft_bag, ft_hits;
static uint32_t fire_pick(void)
{
    uint32_t n = (uint32_t)P[P_TPOOL], v, all = (1u << n) - 1u, tries = 0;
    switch (P[P_TORDER]) {
    case 0: return 1u + (uint32_t)rnd_range(0, (int32_t)n - 1);
    case 1: do v = 1u + (uint32_t)rnd_range(0, (int32_t)n - 1); while (v == ft_prev && ++tries < 32u); return v;
    default:                                    /* (a new round never opens with the last one played) */
        if ((ft_bag & all) == all) ft_bag = 0;
        do v = 1u + (uint32_t)rnd_range(0, (int32_t)n - 1);
        while (((ft_bag >> (v - 1u) & 1u) || (!ft_bag && v == ft_prev)) && ++tries < 64u);
        if (ft_bag >> (v - 1u) & 1u) for (v = 1u; v < n && (ft_bag >> (v - 1u) & 1u); v++) {}
        ft_bag |= 1u << (v - 1u);
        return v;
    }
}
static void fire_start(void)
{
    if (ft_on) { ft_on = 0; note_off((int32_t)last_note); lvl_hit(0); lvl_live = 0; say("FIRE TEST STOPPED"); ui_dirty |= 2; return; }
    if (batch_on) batch_start();
    if (!P[P_VARY]) say("FIRE: VARY 0, ALL SAME"); else say("FIRE TEST");
    ft_on = 1; ft_t = fm1_ms + 200u; ft_off = 0; ft_prev = 0; ft_bag = 0; ft_hits = 0; lvl_clear();
    ui_dirty |= 2;
}
static void fire_poll(void)
{
    uint32_t iv;
    if (!ft_on) return;
    iv = 60000u / (uint32_t)P[P_TRATE];
    if (ft_off && (int32_t)(fm1_ms - ft_off) >= 0) { note_off((int32_t)last_note); ft_off = 0; }
    if ((int32_t)(fm1_ms - ft_t) < 0) return;
    ft_prev = fire_pick();
    lvl_hit(ft_prev);
    note_on_var((int32_t)last_note, 32767, ft_prev);
    ft_off = fm1_ms + (iv / 2u < 120u ? iv / 2u : 120u);   /* held half a shot, 120 ms at most */
    ft_t += iv;
    if ((int32_t)(fm1_ms - ft_t) > 0) ft_t = fm1_ms + iv;   /* (late: no burst to catch up) */
    ft_hits++;
    ui_dirty |= 2;
}
/* 13 VARIATION: EVOLVE nudges a few parameters at every note played, so a sound drifts as you play it */
static int32_t zc_near(const int16_t *b, int32_t len, int32_t at)   /* the rising zero crossing nearest to at */
{
    int32_t r;
    for (r = 0; r < 600; r++) {
        int32_t i = at + r, j = at - r;
        if (i > 0 && i < len && b[i - 1] < 0 && b[i] >= 0) return i;
        if (j > 0 && j < len && b[j - 1] < 0 && b[j] >= 0) return j;
    }
    return at;
}
static const int16_t *lp_pb;                    /* (0: the sample changed under the same pointer: find the points again) */
static void loop_points(void)                   /* main loop: where the loop sits, when the sample or L POS / LEN / XFADE move */
{
    static int32_t pl, pp, pn, px;
    const int16_t *b = smp_ptr;
    int32_t len = (int32_t)smp_len, s, e, xf;
    if (b == lp_pb && len == pl && P[P_LPOS] == pp && P[P_LLEN] == pn && P[P_LXF] == px) return;
    lp_pb = b; pl = len; pp = P[P_LPOS]; pn = P[P_LLEN]; px = P[P_LXF];
    if (len < 1024) { lp_s = 0; lp_e = len; lp_xf = 0; return; }
    s = len * pp / 100; e = s + len * pn / 100;
    if (e > len - 64) e = len - 64;
    if (s > e - 256) s = e - 256;
    if (s < 0) s = 0;
    s = zc_near(b, len, s); e = zc_near(b, len - 64, e);
    if (e - s < 256) e = s + 256;
    xf = (e - s) * px / 100;
    if (xf > s) xf = s;                         /* (the crossfade reads before the loop start) */
    lp_xf = 0; lp_s = s; lp_e = e; lp_xf = xf;  /* (xf 0 while the two points move) */
    ui_dirty |= 2;
}
static uint32_t rt_t0, rt_dur, sp_off;
static void rtpc_sweep(void)                    /* SEL on 16 RTPC: 0 -> 100 % over SWEEP, the last note held */
{
    if (rt_on) { rt_on = 0; note_off((int32_t)last_note); say("SWEEP STOPPED"); ui_dirty |= 2; return; }
    rt_dur = (uint32_t)P[P_QSWP] * 100u; rt_t0 = fm1_ms; rt_cur = 0; rt_on = 1;
    note_on((int32_t)last_note, 32767);
    say("RTPC SWEEP");
}
static void motion_poll(void)                   /* the sweep's value; the end of a SPACE audition */
{
    if (rt_on) {
        uint32_t t = fm1_ms - rt_t0;
        if (t >= rt_dur) { rt_on = 0; note_off((int32_t)last_note); ui_dirty |= 2; }
        else rt_cur = t * 10000u / rt_dur;
    }
    if (sp_off && (int32_t)(fm1_ms - sp_off) >= 0) { sp_off = 0; note_off((int32_t)last_note); }
}
/* 16 PHYSICS TRIGGER: a key plays a pattern of hits, not one. BOUNCE: closer and closer, falling (a ball, a coin);
 * DEBRIS: thick at first, then stragglers, each its own level; ROLL: even and restless; STUTTER: a machine gun;
 * SCATTER: for as long as the key is held, at random (drips, sparks, an ambience). The pattern comes from the SEED:
 * the same seed, the same pattern. Each hit is a variation of the seed (VARY), FALL quieter and PITCH away by the end. */
static uint16_t ph_t[32];                       /* each hit: when (ms), */
static uint8_t ph_l[32];                        /* how loud (0..255), */
static int8_t ph_p[32];                         /* semitones away */
static uint32_t ph_n, ph_len, ph_on, ph_i, ph_t0, ph_cyc, ph_off, ph_vel, ph_key;
static int32_t ph_note, ph_cur;
static void phys_build(uint32_t cyc)            /* the pattern as the knobs say (also for the screen) */
{
    uint32_t mode = (uint32_t)P[P_PMODE], n = (uint32_t)clampi(P[P_PHITS], 2, 32), T = (uint32_t)P[P_PTIME] * 100u, i, sum = 0, w = 256;
    uint32_t rs = var_hash((uint32_t)P[P_VSEED], 7000u + cyc), jit = (uint32_t)P[P_PJIT], cum[33];
    int32_t fall = P[P_PFALL], pit = P[P_PPIT];
    if (mode == 2u || mode == 5u) jit = 50u + jit / 2u;   /* (these two are random by nature) */
    for (i = 0; i < n; i++) {
        uint32_t r = 100u - jit + xrand(&rs) % (2u * jit + 1u), ww, lv;
        cum[i] = sum;
        ww = mode == 1u ? w : mode == 2u ? 256u + 768u * i / n : 256u;
        sum += ww * (r ? r : 1u) / 100u + 1u;
        w = w * 200u >> 8;                      /* BOUNCE: each gap 0.78 of the last */
        if (w < 8u) w = 8u;
        r = xrand(&rs) % 256u;
        lv = mode == 1u || mode == 4u ? 255u - (uint32_t)fall * 255u / 100u * i / (n - 1u)
           : mode == 2u ? (255u - (uint32_t)fall * 200u / 100u * i / (n - 1u)) * (128u + r / 2u) >> 8
           : 255u - (uint32_t)fall * r / 100u;
        ph_l[i] = (uint8_t)(lv < 12u ? 12u : lv);
        ph_p[i] = (int8_t)(mode == 5u || mode == 3u ? pit * ((int32_t)(xrand(&rs) % 201u) - 100) / 100 : pit * (int32_t)i / (int32_t)(n - 1u));
    }
    cum[n] = sum;
    if (mode != 5u) sum = cum[n - 1u] ? cum[n - 1u] : 1u;   /* (the last hit at TIME; SCATTER: the round is TIME long) */
    for (i = 0; i < n; i++) ph_t[i] = (uint16_t)(cum[i] * T / sum);
    ph_n = n; ph_len = T;
}
static void phys_stop(void) { if (ph_on) { ph_on = 0; if (ph_off) note_off(ph_cur); ph_off = 0; ui_dirty |= 2; } }
static void phys_start(int32_t note, int32_t vel15, uint32_t key)
{
    phys_stop();
    ph_cyc = 0; phys_build(0);
    ph_note = note; ph_vel = (uint32_t)vel15; ph_key = key; ph_i = 0; ph_t0 = fm1_ms; ph_on = 1;
    lvl_clear();
}
static void phys_poll(void)
{
    uint32_t t, gap;
    if (!ph_on) return;
    t = fm1_ms - ph_t0;
    if (ph_off && (int32_t)(fm1_ms - ph_off) >= 0) { note_off(ph_cur); ph_off = 0; }
    if (ph_i >= ph_n) {
        if (P[P_PMODE] != 5) { if (!ph_off) { ph_on = 0; lvl_hit(0); lvl_live = 0; ui_dirty |= 2; } return; }
        if (t < ph_len) return;
        ph_t0 += ph_len; ph_i = 0; phys_build(++ph_cyc);   /* SCATTER: round after round, each a new pattern */
        return;
    }
    if (t < ph_t[ph_i]) return;
    if (ph_off) { note_off(ph_cur); ph_off = 0; }
    ph_cur = clampi(ph_note + ph_p[ph_i], 0, 127);
    lvl_hit(ph_i + 1u);
    note_on_var(ph_cur, (int32_t)(ph_vel * ph_l[ph_i] / 255u), P[P_VARY] ? ph_cyc * 32u + ph_i + 1u : 0u);
    gap = (ph_i + 1u < ph_n ? ph_t[ph_i + 1u] : ph_len + (P[P_PMODE] == 5 ? 0u : 300u)) - ph_t[ph_i];
    gap = gap * 6u / 10u;
    ph_off = fm1_ms + (gap < 15u ? 15u : gap > 150u ? 150u : gap); if (!ph_off) ph_off = 1;
    ph_i++;
    ui_dirty |= 2;
}
/* 05 SAMPLE LAB: the active slot worked on in place (no CPU while playing): REVERSE, CROP to 01's loop, FADE IN / OUT
 * over AMOUNT, HALF SPD (an octave down, twice as long), DOUBLE, NORMALIZE; REVERT: the slot as it is in flash */
static void slot_select(int32_t i);
static void slot_factory(void);
static void lab_apply(void)
{
    uint32_t tool = (uint32_t)P[P_STOOL], n = smp_len, i, k;
    char t[32] = "LAB: ";
    if (rec_state != REC_IDLE) { say("LAB: BUSY RECORDING"); return; }
    if (tool == 8u) { slot_factory(); return; }  /* FACTORY: the slot's factory sound back (it was SEL + PLAY) */
    if (tool == 7u) {                           /* REVERT */
        SL[cur_slot].dirty = 0;
        slot_select(cur_slot);
        lp_pb = 0;
        say("LAB: SLOT AS SAVED"); ui_dirty |= 2 | 4;
        return;
    }
    if (n > SMP_MAX) n = SMP_MAX;
    smp_busy = 1;
    switch (tool) {
    case 0: for (i = 0; i < n / 2u; i++) { int16_t a = smp16[i]; smp16[i] = smp16[n - 1u - i]; smp16[n - 1u - i] = a; } break;
    case 1: {                                   /* CROP: what 01's loop marks */
        uint32_t a = (uint32_t)clampi(lp_s, 0, (int32_t)n), b = (uint32_t)clampi(lp_e, 0, (int32_t)n);
        if (b >= a + 256u) { for (i = 0; i < b - a; i++) smp16[i] = smp16[a + i]; n = b - a; }
        break;
    }
    case 2: case 3:                             /* FADE IN / OUT over AMOUNT of it */
        k = n * (uint32_t)P[P_SAMT] / 100u; if (k < 2u) k = 2u;
        for (i = 0; i < k; i++) { uint32_t j = tool == 2u ? i : n - 1u - i; smp16[j] = (int16_t)((int32_t)smp16[j] * (int32_t)i / (int32_t)k); }
        break;
    case 4:                                     /* HALF SPD (from the end: in place) */
        k = n * 2u > SMP_MAX ? SMP_MAX : n * 2u;
        if (k < n * 2u) cat(t, "CUT AT 1.48s, ");
        for (i = k; i-- > 0u;) { uint32_t a = i >> 1, b = a + 1u < n ? a + 1u : a; smp16[i] = (int16_t)(i & 1u ? (smp16[a] + smp16[b]) / 2 : smp16[a]); }
        n = k;
        break;
    case 5:                                     /* DOUBLE */
        if (n >= 512u) { for (i = 0; i < n / 2u; i++) smp16[i] = (int16_t)((smp16[2u * i] + smp16[2u * i + 1u]) / 2); n /= 2u; }
        break;
    default: {                                  /* NORMALIZE */
        uint32_t pk = 1;
        for (i = 0; i < n; i++) { uint32_t v = (uint32_t)absi(smp16[i]); if (v > pk) pk = v; }
        for (i = 0; i < n; i++) smp16[i] = sat16((int32_t)smp16[i] * 31000 / (int32_t)pk);
    }
    }
    if (tool == 1u || tool == 4u || tool == 5u) {   /* (new ends: no click) */
        for (i = 0; i < 32u && i < n; i++) { smp16[i] = (int16_t)(smp16[i] * (int32_t)i / 32); smp16[n - 1u - i] = (int16_t)(smp16[n - 1u - i] * (int32_t)i / 32); }
    }
    SL[cur_slot].user = 1; SL[cur_slot].dirty = 1; SL[cur_slot].len = (uint16_t)n;
    smp_ptr = smp16; smp_len = n;
    smp_busy = 0;
    lp_pb = 0;
    smp_overview();
    cat(t, E_STOOL[tool % 9u]); cat(t, " DONE");
    say(t);
    ui_dirty |= 2 | 4 | 8;
}
/* 19 GESTURE REC (SEL on the pad's page): armed, the next touch of the pad is recorded until the finger lifts */
static uint32_t g_rec, g_rt;
static void gest_poll(void)
{
    if (g_rec == 1u && pad_on) { g_rec = 2; g_n = 0; g_rt = fm1_ms; }
    if (g_rec != 2u) return;
    if (!pad_on || g_n >= GEST_MAX) {
        g_rec = 0; session_dirty = 1;
        if (g_n < 5u) { g_n = 0; say("GESTURE: TOO SHORT"); }
        else { if (!P[P_GEST]) P[P_GEST] = 1; say("GESTURE RECORDED"); }
        ui_dirty |= 2 | 4 | 8;
        return;
    }
    while ((int32_t)(fm1_ms - g_rt) >= 0 && g_n < GEST_MAX) { g_x[g_n] = pad_x; g_y[g_n] = pad_y; g_n = g_n + 1u; g_rt += 20u; }
}
static void evolve_step(void);
static void play_key(uint32_t k, int32_t note, int32_t vel15)   /* a key: its note, or (KEYS VARIANT) variation k + 1 */
{                                                                 /* of the seed at the last note played */
    if (P[P_VKEYS]) {
        char t[16] = "VARIATION ", n[8];
        note_on_var((int32_t)last_note, vel15, k + 1u);
        fmt_num(n, (int32_t)k + 1, 0); cat(t, n); say(t);
        lvl_hit(k + 1u);
        ui_dirty |= 2;
        return;
    }
    last_note = (uint32_t)note;
    if (P[P_PMODE]) phys_start(note, vel15, k); else note_on(note, vel15);
    evolve_step();
}
static void evolve_step(void)
{
    uint32_t k, tries;
    if (!P[P_EVOLVE]) return;
    push_undo();
    for (k = 0; k < 3u; k++)
        for (tries = 0; tries < 16u; tries++) {
            uint32_t p = (uint32_t)rnd_range(0, NP_V13 - 1), m = PMOD[p];
            int32_t r, d;
            if (!CONT[p] || lock_get(p) || p == P_SLOT || p == P_VOL || m >= PG_LFO || m == PG_LAB || (p >= P_SDIST && p <= P_SDOPP)) continue;
            r = PD[p].hi - PD[p].lo;
            d = r * P[P_EVOLVE] / 800;          /* 100 %: up to 1/8 of the range a step */
            P[p] = (int16_t)clampi(P[p] + rnd_range(-d - 1, d + 1), PD[p].lo, PD[p].hi);
            break;
        }
    ui_dirty |= 4;
}
static void asset_take(uint32_t k)              /* an asset loaded (with an undo step) and played */
{
    char t[24] = "ASSET: ";
    k %= NASSET;
    push_undo();
    morph_on = 0;
    phys_stop();
    asset_load(k);
    P[P_ASSET] = (int16_t)k;
    touched();
    asset_cur = (uint8_t)k; asset_sum = patch_sum();
    cat(t, E_ASSET[k]); say(t);
    if (P[P_PMODE]) phys_start(60, 32767, 999u); else audition_ms(asset_hold_ms(k));
}
static void stop_all(void)                      /* SEL + PLAY: everything that plays on its own stops, every note */
{
    if (batch_on) batch_start();
    if (ft_on) fire_start();
    phys_stop();
    rt_on = 0;
    sp_off = 0;
    aud_t = 0;
    all_off();
    say("ALL STOPPED");
    ui_dirty |= 2 | 8;
}
static void clean_all(void)                     /* SEL + OCT- twice: every parameter to its default, locked or not, on
                                                   every page; what SEL + REC brings back (the first tap's undo step), so
                                                   the sample slot, the theme, the hidden pages, locks and A / B stay */
{
    uint32_t i;
    stop_all();
    morph_on = 0;
    for (i = 0; i < NP; i++) if (i != P_SLOT && i != P_THEME && i != P_SECRET && i != P_USER) P[i] = PD[i].def;
    touched();
    say("CLEAN ALL: SEL+REC UNDO");               /* (23 characters: the toast's width) */
    ui_dirty = 0xFF;
}
/* FACTORY RESET: SEL held while it starts (the start screen). As installed: every parameter at its default (the theme,
 * the slot, the hidden pages too), no locks, no A / B, no gesture, page 01, the undo emptied, and that saved as the
 * session. The recorded samples and the USER saves stay (05 LAB FACTORY: a slot's own sound back) */
static void session_save(void);
static void factory_reset(void)
{
    uint32_t i;
    stop_all();
    for (i = 0; i < NP; i++) P[i] = snapA[i] = snapB[i] = PD[i].def;
    for (i = 0; i < NLOCKW; i++) locks[i] = 0;
    has_ab = 0; morph_on = 0; g_n = 0; undo_n = 0;
    page = PG_CHIP; sub = 0;
    slot_select(0);
    session_save();
    touched(); session_dirty = 0;
    say("FACTORY RESET");
    ui_dirty = 0xFF;
}

/* USER: eight saves of the whole patch (02 ASSETS, C), a 4 KiB blob each. SAVE keeps the patch in the one chosen; SEL
 * loads it (as an asset: locked knobs stay, undo first, and it plays). The record keeps room for 256 parameters, so a
 * later version still reads it (the ones it does not know: their defaults) */
#define USER_MAGIC 0x31525355u                  /* "USR1" */
typedef struct { uint32_t magic; uint16_t np, eng; int16_t p[256]; } user_t;
_Static_assert(NP <= 256, "a USER save: room for 256");
static user_t usr;                              /* (static: off the stack) */
static uint8_t usr_eng[8];                      /* each save's engine; 255: empty */
static void user_scan(void)
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        usr_eng[i] = (uint8_t)(blob_load(i, &usr, sizeof usr) == 0 && usr.magic == USER_MAGIC && usr.np ? (usr.eng < NENG ? usr.eng : 0u) : 255u);
}
static void user_save(uint32_t k)
{
    uint32_t i;
    char t[24];
    k &= 7u;
    usr.magic = USER_MAGIC; usr.np = NP; usr.eng = (uint16_t)P[P_ENG];
    for (i = 0; i < 256u; i++) usr.p[i] = i < NP ? P[i] : 0;
    all_off();
    if (blob_save(k, &usr, sizeof usr)) { say("SAVE FAILED"); return; }
    usr_eng[k] = (uint8_t)P[P_ENG];
    t[0] = 0; cat(t, "SAVED TO "); cat(t, E_USER[k]);
    say(t);
    ui_dirty |= 2;
}
static void user_load(uint32_t k)
{
    uint32_t i;
    char t[24];
    k &= 7u;
    if (usr_eng[k] == 255u || blob_load(k, &usr, sizeof usr) || usr.magic != USER_MAGIC) { t[0] = 0; cat(t, E_USER[k]); cat(t, " IS EMPTY"); say(t); return; }
    push_undo();
    for (i = 0; i < NP; i++) {
        if (i == P_THEME || i == P_SECRET || i == P_USER) continue;
        set_unlocked(i, i < usr.np ? usr.p[i] : PD[i].def);
    }
    slot_select(P[P_SLOT]);
    asset_cur = 255u;
    touched();
    t[0] = 0; cat(t, E_USER[k]); cat(t, " LOADED");
    say(t);
    audition();
}
static void module_random(void)                 /* SEL + OCT+: this page's module at random (ASSETS: an asset at random) */
{
    if (page == PG_ASSET && !sub) { asset_take((uint32_t)rnd_range(0, NASSET - 1)); return; }
    if (page == PG_LAB || page == PG_BAT) { say("NOTHING TO RANDOMIZE HERE"); return; }
    push_undo();
    rnd_module(pg_view());
    touched();
    say(page == PG_LFO ? "RND LFOs" : page == PG_PAD ? "RND PAD TARGETS" : "RANDOMIZED MODULE");
    audition();
}
static void page_action(void)
{
    if (page == PG_SRC) {                       /* REC ARM / STOP */
        if (rec_state == REC_IDLE) { rec_state = REC_ARMED; say("REC ARMED: PLAY A NOTE"); }
        else if (rec_state == REC_ARMED) { rec_state = REC_IDLE; say("REC CANCELLED"); }
        else if (rec_state == REC_ON) rec_state = REC_STOP;
        ui_dirty |= 2 | 8;
        return;
    }
    if (page == PG_BAT) { if (sub == 1u) fire_start(); else batch_start(); return; }
    if (page == PG_RTPC) { rtpc_sweep(); return; }
    if (page == PG_LAB) { lab_apply(); return; }
    if (page == PG_PHY) {                       /* the pattern on the last note */
        if (ph_on) { phys_stop(); return; }
        if (!P[P_PMODE]) { say("TRIGGER IS OFF"); return; }
        phys_start((int32_t)last_note, 32767, 999u);
        return;
    }
    if (page == PG_PAD) {
        if (g_rec) { g_rec = 0; say("GESTURE REC CANCELLED"); }
        else { g_rec = 1; say("ARMED: MOVE THE PAD"); }
        ui_dirty |= 2 | 8;
        return;
    }
    if (pg_view() == PG_SPC) {                  /* a note held through one whole PASS-BY (or a second) */
        note_on((int32_t)last_note, 32767);
        sp_off = fm1_ms + (P[P_SPASS] ? (uint32_t)P[P_SPASS] * 100u : 1000u);
        return;
    }
    if (page == PG_ASSET && !sub) { asset_take((uint32_t)P[P_ASSET] % NASSET); return; }   /* load the asset, play it */
    if (page == PG_ASSET && sub == 2u) { user_load((uint32_t)P[P_USER]); return; }   /* C: the USER save */
    if (page == PG_VAR && sub == 1u) { morph_store(var_store_b()); return; }   /* B: STORE A, then B (both kept: the side MORPH is nearer) */
    if (page == PG_VAR) { P[P_VSEED] = (int16_t)rnd_range(1, 999); say("NEW SEED"); ui_dirty |= 2 | 4; audition(); return; }
    if (page == PG_ASSET) {                     /* B: a new sound of the PRESET's kind, on the engine */
        char t[24] = "NEW ";
        push_undo();
        chip_preset((uint32_t)P[P_CPRE]);
        touched();
        cat(t, E_CPRE[P[P_CPRE] % 7]);
        say(t);
        audition();
        return;
    }
    push_undo();
    rnd_module(pg_view());
    touched();
    say(page == PG_LFO ? "RND LFOs" : page == PG_PAD ? "RND PAD TARGETS" : "RANDOMIZED MODULE");
    audition();
}
static void rec_commit(void)                    /* the recording, trimmed and normalized, into the active slot (16-bit) */
{
    uint32_t n = rec_n, i, pk = 1, g;
    char t[32] = "SLOT x RECORDED";
    while (n > 256u && absi(T_ULAW[rec.d[n - 1u]]) < 200) n--;
    if (n < 512u) { say("REC: NOTHING HEARD"); rec_state = REC_IDLE; return; }
    for (i = 0; i < n; i++) { uint32_t v = (uint32_t)absi(T_ULAW[rec.d[i]]); if (v > pk) pk = v; }
    g = 31000u * 4096u / pk;
    if (P[P_RECM] == 1 && smp_len >= 256u) {    /* OVERDUB: the new take over the slot, both at the same level */
        const int16_t *o = smp_ptr;
        uint32_t on = smp_len, m = n > on ? n : on, opk = 1, mpk = 1, go;
        if (m > SMP_MAX) m = SMP_MAX;
        for (i = 0; i < on; i++) { uint32_t v = (uint32_t)absi(o[i]); if (v > opk) opk = v; }
        go = 31000u * 4096u / opk;
        for (i = 0; i < m; i++) {               /* (twice: the sum's peak first, then the sum, normalized) */
            int32_t v = (i < on ? (int32_t)(((int64_t)o[i] * go) >> 13) : 0) + (i < n ? (int32_t)(((int64_t)T_ULAW[rec.d[i]] * g) >> 13) : 0);
            if ((uint32_t)absi(v) > mpk) mpk = (uint32_t)absi(v);
        }
        g = 31000u * 4096u / mpk;
        smp_busy = 1;
        for (i = 0; i < m; i++) {
            int32_t v = (i < on ? (int32_t)(((int64_t)o[i] * go) >> 13) : 0) + (i < n ? (int32_t)(((int64_t)T_ULAW[rec.d[i]] * (int32_t)(31000u * 4096u / pk)) >> 13) : 0);
            smp16[i] = sat16((int32_t)(((int64_t)v * g) >> 12));
        }
        n = m;
    } else {
        smp_busy = 1;
        for (i = 0; i < n; i++) smp16[i] = sat16((int32_t)(((int64_t)T_ULAW[rec.d[i]] * g) >> 12));
    }
    for (i = n - 64u; i < n; i++) smp16[i] = (int16_t)(smp16[i] * (int32_t)(n - i) / 64);
    SL[cur_slot].user = 1; SL[cur_slot].dirty = 1; SL[cur_slot].len = (uint16_t)n;
    smp_ptr = smp16; smp_len = n;
    smp_busy = 0;
    lp_pb = 0;
    smp_overview();
    rec_state = REC_IDLE;
    t[5] = (char)('1' + cur_slot);
    say(P[P_RECM] == 1 ? "OVERDUBBED (SAVE KEEPS)" : t);
    if (P[P_RECM] == 2) {                       /* BOUNCE: the sound is the sample now; the chain back to dry */
        static const uint8_t DRY[] = {P_ZMIX, P_TATK, P_TSUS, P_TOUT, P_XMIX, P_ODEPTH, P_DMIX, P_FMIX, P_RMIX, P_L1MIX, P_L2MIX,
                                      P_SDIST, P_SOCCL, P_SPASS, P_QINT, P_GMODE, P_GFRZ, P_TUNE, P_SLOOP, P_ATT, P_VOICES, P_VARY,
                                      P_EQLO, P_EQMID, P_EQHI, P_EQOUT, P_ENG};
        push_undo();
        for (i = 0; i < sizeof DRY; i++) P[DRY[i]] = 0;
        P[P_MODE] = 1; P[P_SLOT] = (int16_t)cur_slot; P[P_STR] = 100; P[P_PITCH] = 100; P[P_SUS] = 100; P[P_REL] = 10;
        if (!lock_get(P_VOL)) P[P_VOL] = (int16_t)clampi((int32_t)(pk * 100u / 31000u), 1, 100);   /* as loud as it was recorded */
        P[P_RFMODE] = 0;
        touched();
        say("BOUNCED: THE CHAIN IS DRY");
    }
    ui_dirty |= 2 | 4;
}
static void slot_factory(void)                  /* LAB TOOL FACTORY: the factory sound back */
{
    if (!SL[cur_slot].user) { say("ALREADY FACTORY"); return; }
    smp_busy = 1;
    fsmp_unpack((uint32_t)cur_slot);
    smp_ptr = smp16; smp_len = FSMP_LEN[cur_slot];
    smp_busy = 0;
    rec.len = 0;
    slot_save((uint32_t)cur_slot, &rec, sizeof rec);
    SL[cur_slot].user = 0; SL[cur_slot].dirty = 0;
    smp_overview();
    say("FACTORY SAMPLE RESTORED");
    ui_dirty |= 2 | 4;
}
