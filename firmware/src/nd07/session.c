/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the session in flash, the input, the main loop.
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== the session in flash */
typedef struct { uint32_t ver; int16_t p[NP]; uint32_t lk[NLOCKW]; int16_t a[NP], b[NP]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_t;
_Static_assert(NP <= NLOCKW * 32, "the locks: a bit a parameter");
_Static_assert(sizeof(session_t) <= SECTOR_MAX, "the session must fit the settings sector");
_Static_assert(NPAGE <= 24, "a page's change flag (1 << PMOD) must stay below KG_NOTE");
#define SESSION_VER (0x0D071500u + NP)       /* (v1.9.9.2: the USER save; v1.9.9.1 0x0D0714..: the YM2612's DT / CH3;
                                                   v1.9.3 0x0D0713..: the macros; before, NP_V19: v1.9 0x0D0712.., v1.8
                                                   0x0D0711.., v1.6 / v1.7 0x0D0710..) */
_Static_assert(sizeof(session_t) <= SECTOR_MAX, "the session: one settings sector");
_Static_assert(P_USER == NP - 1, "a new parameter goes last, and session_load learns the old layout");
static void session_pack(session_t *ss)          /* the session as it is now */
{
    uint32_t i;
    ss->ver = SESSION_VER;
    for (i = 0; i < NP; i++) { ss->p[i] = P[i]; ss->a[i] = snapA[i]; ss->b[i] = snapB[i]; }
    for (i = 0; i < NLOCKW; i++) ss->lk[i] = locks[i];
    ss->ab = has_ab; ss->mon = morph_on;
    ss->gn = (uint8_t)g_n; for (i = 0; i < GEST_MAX; i++) { ss->gx[i] = g_x[i]; ss->gy[i] = g_y[i]; }
}
static void session_save(void)
{
    session_t ss;
    session_pack(&ss);
    all_off();
    slot_flush(cur_slot);
    say(settings_save(&ss, sizeof ss) ? "SAVE FAILED" : "SESSION SAVED");
    session_dirty = 0;
}
/* the v1.0 / v1.1 session: the same parameters without P_ASSET (added last, so every index holds) */
#define NP_V11 P_ASSET
typedef struct { uint32_t ver; int16_t p[NP_V11]; uint32_t lk[NLOCKW]; int16_t a[NP_V11], b[NP_V11]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_v11_t;
/* the v1.4 / v1.5 session: without CHIP ENGINE and the secret (added last) */
typedef struct { uint32_t ver; int16_t p[NP_V15]; uint32_t lk[NLOCKW]; int16_t a[NP_V15], b[NP_V15]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_v15_t;
typedef struct { uint32_t ver; int16_t p[NP_V19]; uint32_t lk[NLOCKW]; int16_t a[NP_V19], b[NP_V19]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_v19_t;
/* the v1.9.3 .. v1.9.9.1 session: without the USER save chosen (added last) */
typedef struct { uint32_t ver; int16_t p[NP_V193]; uint32_t lk[NLOCKW]; int16_t a[NP_V193], b[NP_V193]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_v193_t;
/* the v1.2 / v1.3 session: without SOUND CHIPS (added last) */
typedef struct { uint32_t ver; int16_t p[NP_V13]; uint32_t lk[NLOCKW]; int16_t a[NP_V13], b[NP_V13]; uint8_t ab, mon, gn, gx[GEST_MAX], gy[GEST_MAX]; } session_v13_t;
static void session_load(void)
{
    static union { session_t n; session_v11_t o; session_v13_t m; session_v15_t f; session_v19_t g; session_v193_t h; } u;   /* (static:
                                                   2.5 KB off the stack) */
    uint32_t i, np = NP;
    int v17 = 0, v18 = 0, v199 = 1;            /* (v199: a session before the YM2612's DT / CH3) */
    const int16_t *pp, *pa, *pb;
    const uint32_t *lk;
    const uint8_t *tail;
    for (i = 0; i < NP; i++) P[i] = PD[i].def;
    if (!settings_load(&u.n, sizeof u.n) && u.n.ver == SESSION_VER) { pp = u.n.p; pa = u.n.a; pb = u.n.b; lk = u.n.lk; tail = &u.n.ab; v199 = 0; }
    else if (!settings_load(&u.h, sizeof u.h) && (u.h.ver == 0x0D071400u + NP_V193 || u.h.ver == 0x0D071300u + NP_V193)) {
        np = NP_V193; pp = u.h.p; pa = u.h.a; pb = u.h.b; lk = u.h.lk; tail = &u.h.ab; v199 = u.h.ver != 0x0D071400u + NP_V193;
    }
    else if (!settings_load(&u.g, sizeof u.g) && (u.g.ver == 0x0D071200u + NP_V19 || u.g.ver == 0x0D071100u + NP_V19 || u.g.ver == 0x0D071000u + NP_V19)) {
        np = NP_V19; pp = u.g.p; pa = u.g.a; pb = u.g.b; lk = u.g.lk; tail = &u.g.ab;
        v17 = u.g.ver == 0x0D071000u + NP_V19; v18 = u.g.ver != 0x0D071200u + NP_V19;
    }
    else if (!settings_load(&u.f, sizeof u.f) && u.f.ver == 0x0D071000u + NP_V15) { np = NP_V15; pp = u.f.p; pa = u.f.a; pb = u.f.b; lk = u.f.lk; tail = &u.f.ab; }
    else if (!settings_load(&u.m, sizeof u.m) && u.m.ver == 0x0D071000u + NP_V13) { np = NP_V13; pp = u.m.p; pa = u.m.a; pb = u.m.b; lk = u.m.lk; tail = &u.m.ab; }
    else if (!settings_load(&u.o, sizeof u.o) && u.o.ver == 0x0D071000u + NP_V11) { np = NP_V11; pp = u.o.p; pa = u.o.a; pb = u.o.b; lk = u.o.lk; tail = &u.o.ab; }
    else return;
    for (i = 0; i < np; i++) {
        P[i] = (int16_t)clampi(pp[i], PD[i].lo, PD[i].hi);
        snapA[i] = (int16_t)clampi(pa[i], PD[i].lo, PD[i].hi); snapB[i] = (int16_t)clampi(pb[i], PD[i].lo, PD[i].hi);
    }
    for (; i < NP; i++) snapA[i] = snapB[i] = PD[i].def;
    for (i = 0; i < NLOCKW; i++) locks[i] = lk[i];
    if (np < NP_V19)                            /* (before v1.6 these ten were VOWEL + SHIFT: the EQ starts flat, unlocked) */
        for (i = P_EQLO; i <= P_RSV2; i++) { P[i] = snapA[i] = snapB[i] = PD[i].def; locks[i >> 5] &= ~(1u << (i & 31u)); }
    if (v17) {                                  /* (v1.6 / v1.7: the DMG engine's PULSE and NOISE were levels; DUTY and NOISE
                                                   were knobs of their own) */
        volatile int16_t *q[3] = {P, snapA, snapB};
        for (i = 0; i < 3u; i++) if (q[i][P_ENG] == 5) {
            q[i][P_E1] = (int16_t)(q[i][P_E1] ? clampi(q[i][P_CDUTY] + 1, 1, 4) : 0);
            q[i][P_E5] = (int16_t)(q[i][P_E5] ? 1 + (q[i][P_CNOISE] != 0) : 0);
        }
    }
    if (v18) {                                  /* (before v1.9 PRINT chose its own chip, MIX 100 % by default: it prints
                                                   now only if a chip was chosen) */
        volatile int16_t *q[3] = {P, snapA, snapB};
        for (i = 0; i < 3u; i++) if (!q[i][P_EMU]) q[i][P_EMIX] = 0;
    }
    if (v199) {                                 /* (before v1.9.9.1 the YM2612's E6 was CH3 alone, 0 .. 100 %: it moves to
                                                   31 .. 100, the same pitches) */
        volatile int16_t *q[3] = {P, snapA, snapB};
        for (i = 0; i < 3u; i++) if (q[i][P_ENG] == 2 && q[i][P_E6] > 0) q[i][P_E6] = (int16_t)(30 + (q[i][P_E6] * 7 + 9) / 10);
    }
    if (np < NP_V193) { drv_macros(P); drv_macros(snapA); drv_macros(snapB); }   /* (before v1.9.3: ARP and STEPS as macros) */
    has_ab = tail[0] & 3u; morph_on = has_ab == 3u && tail[1];   /* ab, mon, gn, gx[], gy[]: the same in both */
    for (i = 0; i < GEST_MAX; i++) { g_x[i] = tail[3 + i] & 127u; g_y[i] = tail[3 + GEST_MAX + i] & 127u; }
    g_n = tail[2] <= GEST_MAX ? tail[2] : 0u;
}

/* ======================================================================== input */
static uint32_t idle_ok;
static void pad_touch(int on)                   /* SPRING: the offset while touched; LATCH: it stays; PLAY: and a note */
{
    if (on == (int)pad_on) return;
    pad_on = (uint8_t)on;
    pad_held = P[P_PADM] == 1 && !on;
    if (P[P_PADM] == 2) { if (on) note_on((int32_t)last_note, 25800); else note_off((int32_t)last_note); }
    if (page == PG_PAD) ui_dirty |= 2;
}
/* the keys' velocity (FM-1, rows PA7 / PA8: 20 of the 27 keys; the top row has no converter) */
static sn_key_t sn[2 * 11];
static uint8_t sn_cell[27];                     /* key -> its cell in sn[], 255 = none */
static uint32_t sn_fl = SN_FLOOR;
#ifdef FM1_ANALOG
_Static_assert(FM1_NCOL == 11u, "sn[]: 2 rows of 11 columns");
static void sense_sample(uint32_t col, uint32_t rowbit, uint32_t v, uint32_t driven)
{
    sn_sample(&sn[(rowbit - 3u) * 11u + col], v, driven, sn_fl);
}
static int sense_drive(uint32_t col, uint32_t rowbit) { return sn[(rowbit - 3u) * 11u + col].drv_next; }
static int sense_led_ok(uint32_t col, uint32_t rowbit) { return sn[(rowbit - 3u) * 11u + col].st == SN_OPEN; }
#endif
static void sense_setup(void)                   /* which key sits in which cell; the scan's sampling on or off */
{
    uint32_t i;
    for (i = 0; i < 27u; i++) sn_cell[i] = 255;
#ifdef FM1_ANALOG
    {
        uint32_t r, c;
        for (r = 3; r <= 4u; r++) for (c = 0; c < 11u; c++)
            if (FM1_KEYMAP[r][c] >= 14) sn_cell[FM1_KEYMAP[r][c] - 14] = (uint8_t)((r - 3u) * 11u + c);
    }
#endif
}
static void sense_poll(void)                    /* main loop: KEY VEL on / off, the sensitivity, the aftertouch */
{
    uint32_t i, a = 0;
    sn_fl = sn_floor((uint32_t)P[P_KSENS]);
#ifdef FM1_ANALOG
    if (P[P_KVEL] && !fm1_an.con) {             /* the pot's last value first: the scan reads it from now on */
        int32_t m = fm1_adc_read(FM1_ADC_MASTER);
        fm1_an.master = (uint16_t)(m < 0 ? 0 : m);
        fm1_an.drive = 2;                       /* strength 1: Velo's setting */
        fm1_an.con = (uint16_t)FM1_ADC_CON_SCAN;
    } else if (!P[P_KVEL] && fm1_an.con) {
        fm1_an.con = 0;
        for (i = 0; i < 22u; i++) sn[i].st = SN_OPEN;
    }
#endif
    if (P[P_KVEL] == 2) for (i = 0; i < 22u; i++) if (sn[i].at > a) a = sn[i].at;
    at_keys = (uint8_t)a;
}
static int32_t key_vel15(uint32_t k)            /* a pressed key's velocity, Q15 (no sample: the default) */
{
    uint32_t c = sn_cell[k];
    if (!P[P_KVEL] || c == 255u || !sn[c].vel) return 25800;
    sn[c].fresh = 0;
    return sn[c].vel * 258;
}
static int key_waits(uint32_t k)                /* wait (up to ~12 ms) for this key's velocity? */
{
    uint32_t c = sn_cell[k];
    return P[P_KVEL] && c != 255u && !sn[c].fresh;
}
/* SysEx from web/index.html (Web MIDI): F0 7D 'N' '7' cmd .. F7 (7D: non-commercial). A sample comes in as a recording
 * would (rec, mu-law at 22.05 kHz), packed 7 bits per byte as the updater packs (ota_unpack7), and goes the same way:
 * trimmed, normalized, into the slot (SAVE keeps it; END with save = 1 saves at once). Every message is answered:
 * F0 7D 'N' '7' (0x40 | cmd) status a0 a1 a2 F7 (status 0 ok; a = the samples so far / the most a slot holds).
 * The other way (the page's "download"): LEN answers the active slot's length (what is heard: a recording, a LAB edit,
 * a factory sound) and its name after a2; READ off (3 x 7 bit) answers 128 of its samples from off, 16-bit little
 * endian packed 7 bits per byte after a2. SLOT slot makes that slot the active one (as the SAMPLE knob would) and
 * answers its length: with SLOT, LEN and READ, a computer reads a whole bank (ND-07 // MONOLITH's FM-1 BRIDGE).
 * REMOTE 1 (again at least every 3 s) turns the FM-1 into MONOLITH's controller: the keys go out as notes (channel 1)
 * and do not play here; K1..K4 as CC 20..23, SELECT as CC 25 (relative: 64 + steps); REC as CC 24 and PLAY as CC 26
 * (127). REMOTE 0, or 3 s without REMOTE 1, gives everything back. */
/* The backup (the page's RESPALDO): item 0..7 a USER save, 8 the session as it is now. PGET item off (3 x 7 bit)
 * answers a = the record's length and 128 of its bytes from off, packed (off 0 takes it: from the flash, or the session
 * packed now); an empty USER: status 2. PPUT item len (3 x 7 bit), PDATA (packed, as DATA), PEND: checked (a USER: its
 * size and mark; the session: its size and version, as session_load knows them) and written; the session is loaded. */
enum { SX_HELLO = 1, SX_BEGIN = 2, SX_DATA = 3, SX_END = 4, SX_ABORT = 5, SX_LEN = 6, SX_READ = 7,
       SX_PGET = 8, SX_PPUT = 9, SX_PDATA = 10, SX_PEND = 11, SX_SLOT = 12, SX_REMOTE = 13, SX_PSET = 14, SX_PREAD = 15 };
/* The knobs one by one, for MONOLITH's PATCH: PSET flags, then (index 2 x 7 bit, value + 32768 3 x 7 bit) per knob;
 * flags 1: the first message of a patch (one undo step for all of it), 2: the last (it says so). Each value is clamped to
 * its range; the slot, the theme, the USER pick and the secret are left alone. a = the knobs taken. PREAD index ... (2 x 7
 * bit each, up to 64) answers their values, 3 x 7 bit each (value + 32768), unpacked. */
static int px_ok(uint32_t i) { return i < NP && i != P_SLOT && i != P_THEME && i != P_SECRET && i != P_USER; }
static uint8_t remote;                          /* REMOTE: the keys and knobs play ND-07 // MONOLITH (REAPER) over USB */
static uint32_t remote_t;                       /* (its last REMOTE 1: without one for 3 s, it ends) */
static union { session_t s; user_t u; uint8_t b[sizeof(session_t) > sizeof(user_t) ? sizeof(session_t) : sizeof(user_t)]; } sx_bk __attribute__((section(".pool")));
static uint32_t sx_bk_item = 255u, sx_bk_len, sx_bk_next;
static uint8_t sx_out[10 + 300];
static void sx_reply_data(uint32_t cmd, uint32_t st, uint32_t a, const uint8_t *d, uint32_t n, int pack)
{
    uint32_t o = 9, i, acc = 0, nb = 0;
    sx_out[0] = 0xF0; sx_out[1] = 0x7D; sx_out[2] = 'N'; sx_out[3] = '7'; sx_out[4] = (uint8_t)(0x40u | cmd); sx_out[5] = (uint8_t)st;
    sx_out[6] = (uint8_t)(a & 127u); sx_out[7] = (uint8_t)(a >> 7 & 127u); sx_out[8] = (uint8_t)(a >> 14 & 127u);
    for (i = 0; i < n && o < sizeof sx_out - 2u; i++) {
        if (!pack) { sx_out[o++] = d[i] & 127u; continue; }
        acc |= (uint32_t)d[i] << nb; nb += 8u;
        while (nb >= 7u) { sx_out[o++] = (uint8_t)(acc & 127u); acc >>= 7; nb -= 7u; }
    }
    if (pack && nb) sx_out[o++] = (uint8_t)(acc & 127u);
    sx_out[o++] = 0xF7;
    ota_wire_send(sx_out, o);
}
static uint32_t sx_len, sx_next;
static void sx_reply(uint32_t cmd, uint32_t st, uint32_t a)
{
    uint8_t m[10];
    m[0] = 0xF0; m[1] = 0x7D; m[2] = 'N'; m[3] = '7'; m[4] = (uint8_t)(0x40u | cmd); m[5] = (uint8_t)st;
    m[6] = (uint8_t)(a & 127u); m[7] = (uint8_t)(a >> 7 & 127u); m[8] = (uint8_t)(a >> 14 & 127u); m[9] = 0xF7;
    ota_wire_send(m, sizeof m);
}
static int app_sysex(const uint8_t *p, uint32_t n)   /* p: the bytes between F0 and F7. 0: not ours */
{
    uint32_t cmd, st = 0;
    if (n < 4u || p[0] != 0x7Du || p[1] != 'N' || p[2] != '7') return 0;
    cmd = p[3];
    switch (cmd) {
    case SX_HELLO: sx_reply(cmd, 0, SMP_MAX); return 1;
    case SX_BEGIN: {                            /* slot, length (3 x 7 bit) */
        uint32_t slot = n > 4u ? p[4] & 7u : 0u, len = n > 7u ? (uint32_t)p[5] | (uint32_t)p[6] << 7 | (uint32_t)p[7] << 14 : 0u;
        if (rec_state != REC_IDLE && rec_state != REC_USB) st = 1;   /* busy recording */
        else if (len < 512u || len > SMP_MAX) st = 2;
        else {
            all_off();
            P[P_SLOT] = (int16_t)slot;
            if (cur_slot != (int32_t)slot) slot_select((int32_t)slot);
            rec_state = REC_USB; sx_len = len; sx_next = 0;
            ui_dirty |= 2 | 4;
        }
        break;
    }
    case SX_DATA:
        if (rec_state != REC_USB) { st = 3; break; }
        sx_next += ota_unpack7(p + 4, n - 4u, rec.d + sx_next, sx_len - sx_next);
        if (sx_next > sx_len) sx_next = sx_len;
        rec_n = sx_next;                        /* (the screen shows the progress as a recording's) */
        break;
    case SX_END:
        if (rec_state != REC_USB || sx_next != sx_len) { st = 4; break; }
        rec_n = sx_len;
        rec_state = REC_DONE;
        rec_commit();
        if (n > 4u && p[4]) session_save();
        break;
    case SX_ABORT: if (rec_state == REC_USB) rec_state = REC_IDLE; break;
    case SX_REMOTE: {
        uint32_t on = n > 4u && p[4] ? 1u : 0u;
        if (on && !remote) { all_off(); say("REMOTE: MONOLITH"); }
        if (!on && remote) say("REMOTE OFF");
        remote = (uint8_t)on; remote_t = fm1_ms;
        break;
    }
    case SX_PSET: {
        uint32_t fl = n > 4u ? p[4] : 0u, i, k, taken = 0;
        int32_t v;
        if (fl & 1u) { push_undo(); morph_on = 0; }
        for (k = 5; k + 5u <= n; k += 5u) {
            i = (uint32_t)p[k] | (uint32_t)p[k + 1u] << 7;
            v = (int32_t)((uint32_t)p[k + 2u] | (uint32_t)p[k + 3u] << 7 | (uint32_t)p[k + 4u] << 14) - 32768;
            if (!px_ok(i)) continue;
            P[i] = (int16_t)clampi(v, PD[i].lo, PD[i].hi);
            taken++;
        }
        touched();
        if (fl & 2u) say("PATCH: MONOLITH");
        sx_reply(cmd, 0, taken);
        return 1;
    }
    case SX_PREAD: {
        static uint8_t d[3u * 64u];
        uint32_t i, k, m = 0;
        for (k = 4; k + 2u <= n && m < 64u; k += 2u) {
            i = (uint32_t)p[k] | (uint32_t)p[k + 1u] << 7;
            uint32_t v = (uint32_t)((i < NP ? P[i] : 0) + 32768);
            d[3u * m] = (uint8_t)(v & 127u); d[3u * m + 1u] = (uint8_t)(v >> 7 & 127u); d[3u * m + 2u] = (uint8_t)(v >> 14 & 127u);
            m++;
        }
        sx_reply_data(cmd, 0, m, d, 3u * m, 0);
        return 1;
    }
    case SX_SLOT: {                             /* slot: make it the active one, so LEN / READ read it (a whole bank, slot by slot) */
        uint32_t slot = n > 4u ? p[4] & 7u : 0u;
        if (smp_busy || (rec_state != REC_IDLE && rec_state != REC_DONE)) { st = 1; break; }
        all_off();
        P[P_SLOT] = (int16_t)slot;
        if (cur_slot != (int32_t)slot) slot_select((int32_t)slot);
        ui_dirty |= 2 | 4;
        sx_reply(cmd, 0, smp_len);
        return 1;
    }
    case SX_LEN: {
        char nm[16];
        uint32_t k;
        slot_name(nm, (uint32_t)cur_slot);
        if (smp_busy || rec_state == REC_USB) { st = 1; break; }
        for (k = 0; k < 11u && nm[k]; k++) {}
        sx_reply_data(cmd, 0, smp_len, (const uint8_t *)nm, k, 0);
        return 1;
    }
    case SX_READ: {
        static uint8_t d[256];
        uint32_t off = n > 6u ? (uint32_t)p[4] | (uint32_t)p[5] << 7 | (uint32_t)p[6] << 14 : 0u, k, m;
        const int16_t *b = smp_ptr;
        if (smp_busy || rec_state == REC_USB) { st = 1; break; }
        if (off >= smp_len) { st = 2; break; }
        m = smp_len - off < 128u ? smp_len - off : 128u;
        for (k = 0; k < m; k++) { uint16_t v = (uint16_t)b[off + k]; d[2u * k] = (uint8_t)v; d[2u * k + 1u] = (uint8_t)(v >> 8); }
        sx_reply_data(cmd, 0, off, d, 2u * m, 1);
        return 1;
    }
    case SX_PGET: {
        uint32_t it = n > 4u ? p[4] : 0u, off = n > 7u ? (uint32_t)p[5] | (uint32_t)p[6] << 7 | (uint32_t)p[7] << 14 : 0u, m;
        if (it > 8u) { st = 2; break; }
        if (!off || it != sx_bk_item) {         /* (the record, once) */
            sx_bk_item = 255u;
            if (it == 8u) { session_pack(&sx_bk.s); sx_bk_len = sizeof(session_t); }
            else if (usr_eng[it] == 255u || blob_load(it, &sx_bk.u, sizeof(user_t)) || sx_bk.u.magic != USER_MAGIC) { st = 2; break; }
            else sx_bk_len = sizeof(user_t);
            sx_bk_item = it;
        }
        if (off >= sx_bk_len) { st = 2; break; }
        m = sx_bk_len - off < 128u ? sx_bk_len - off : 128u;
        sx_reply_data(cmd, 0, sx_bk_len, sx_bk.b + off, m, 1);
        return 1;
    }
    case SX_PPUT: {
        uint32_t it = n > 4u ? p[4] : 0u, len = n > 7u ? (uint32_t)p[5] | (uint32_t)p[6] << 7 | (uint32_t)p[7] << 14 : 0u;
        sx_bk_item = 255u;
        if (it > 8u || !len || len > sizeof sx_bk) { st = 2; break; }
        sx_bk_item = 100u + it; sx_bk_len = len; sx_bk_next = 0;   /* (100 +: coming in) */
        break;
    }
    case SX_PDATA:
        if (sx_bk_item < 100u || sx_bk_item == 255u) { st = 3; break; }
        sx_bk_next += ota_unpack7(p + 4, n - 4u, sx_bk.b + sx_bk_next, sx_bk_len - sx_bk_next);
        if (sx_bk_next > sx_bk_len) sx_bk_next = sx_bk_len;
        sx_reply(cmd, 0, sx_bk_next);
        return 1;
    case SX_PEND: {
        uint32_t it = sx_bk_item - 100u;
        if (sx_bk_item < 100u || sx_bk_item == 255u || sx_bk_next != sx_bk_len) { st = 4; break; }
        sx_bk_item = 255u;
        if (it < 8u) {
            if (sx_bk_len != sizeof(user_t) || sx_bk.u.magic != USER_MAGIC) { st = 2; break; }
            if (blob_save(it, &sx_bk.u, sizeof(user_t))) { st = 6; break; }
            user_scan(); ui_dirty |= 2;
        } else {
            uint32_t v = sx_bk.s.ver;
            if (!((sx_bk_len == sizeof(session_t) && v == SESSION_VER) ||
                  (sx_bk_len == sizeof(session_v193_t) && (v == 0x0D071400u + NP_V193 || v == 0x0D071300u + NP_V193)))) { st = 2; break; }
            all_off();
            if (settings_save(sx_bk.b, sx_bk_len)) { st = 6; break; }
            session_load(); touched(); session_dirty = 0; ui_dirty = 0xFF;
        }
        say("BACKUP RESTORED");
        break;
    }
    default: st = 5;
    }
    sx_reply(cmd, st, sx_next);
    return 1;
}
static void midi_in(void)
{
    uint8_t st, d1, d2;
    while (midi_get(&st, &d1, &d2)) {
        uint32_t ty = st & 0xF0u;
        if (ty == 0x90u && d2) { last_note = d1; if (P[P_PMODE]) phys_start(d1, d2 * 258, 100u + d1); else note_on(d1, d2 * 258); evolve_step(); }
        else if (ty == 0x80u || ty == 0x90u) { if (ph_on && ph_key == 100u + d1 && P[P_PMODE] == 5) phys_stop(); note_off(d1); }
        else if (ty == 0xE0u) {
            int32_t sq8 = (int32_t)(((uint32_t)d2 << 7 | d1) >> 4) - 512, s = sq8 >> 8, fr = sq8 & 255;   /* +-2 semitones, Q8 (written so
                                                                   that no 0xFFC00000 constant folds out of it) */
            uint32_t r = T_SEMI[clampi(s, -48, 47) + 48];
            bend_q16 = r + (uint32_t)(((uint64_t)(T_SEMI[clampi(s, -48, 47) + 49] - r) * (uint32_t)fr) >> 8);
        } else if (ty == 0xB0u && d1 == 1u) { P[P_L1MIX] = (int16_t)(d2 * 100 / 127); ui_dirty |= 4; }
        else if (ty == 0xB0u && d1 == 74u) { P[P_RFFREQ] = (int16_t)(d2 * 63 / 127); ui_dirty |= 4; }
        else if (ty == 0xB0u && d1 == 11u) { morph_set(d2 * 100 / 127); ui_dirty |= 4; }
        else if (ty == 0xB0u && (d1 == 16u || d1 == 17u)) {   /* the pad: a move is a touch */
            if (d1 == 16u) pad_x = d2; else pad_y = d2;
            if (!pad_on) pad_touch(1);
        } else if (ty == 0xB0u && d1 == 18u) pad_touch(d2 >= 64u);
        else if (ty == 0xB0u && d1 == 19u) {   /* GESTURE REC armed from the phone (web/index.html) */
            g_rec = d2 >= 64u; say(g_rec ? "ARMED: MOVE THE PAD" : "GESTURE REC CANCELLED"); ui_dirty |= 2 | 8;
        }
        else if (ty == 0xD0u) at_midi = d1;    /* channel pressure */
        else if (ty == 0xA0u) at_midi = d2;    /* key pressure (the last one) */
        else if (ty == 0xB0u && d1 == 123u) all_off();
    }
}
static void app_idle(void) { if (idle_ok) midi_in(); }
static void turn(uint32_t knob, int32_t e, int sel_held)
{
    uint32_t p = kparam(knob);
    int32_t step;
    if (p == NO) return;
    step = PD[p].step * (absi(e) > 1 ? 3 : 1);
    if (sel_held) {
        locks[p >> 5] ^= 1u << (p & 31u);
        say(lock_get(p) ? "LOCKED" : "UNLOCKED");
        ui_dirty |= 4 | 8;
        return;
    }
    if (p == P_THEME) { P[p] = (int16_t)((P[p] + (e > 0 ? 1u : NTHEME - 1u)) % NTHEME); ui_dirty = 0xFF; return; }
    if (p == P_MORPH) {
        morph_set(P[p] + e * step);
        if (has_ab != 3u) say(has_ab ? "STORE B FIRST: SEL" : "STORE A AND B: SEL");
        touched();
        return;
    }
    hot_k = knob; hot_t = fm1_ms;
    if (!NOMORPH[p]) morph_on = 0;              /* an edit: the panel is yours again (it holds the mix) */
    if (p_list(p)) step = 1;                    /* (a list: one name a detent, however fast) */
    if (p == P_ENG) { int32_t g = clampi(P[p] + e, 0, NENG - 1); if (g != P[p]) eng_pick(g); return; }
    P[p] = (int16_t)clampi(P[p] + e * step, PD[p].lo, p_hi(p));
    touched();
}

static void app_init(void)                      /* the session, the tables, the screen, the engine (app_main, the host tests) */
{
    uint32_t i;
    session_load();
    sense_setup();
    for (i = 0; i < NP; i++) {                  /* the page of each parameter, the LFO targets */
        uint32_t m, s, k;
        for (m = NPAGE; m-- > 0;) if (m != PG_ASSET) for (s = 0; s < 4u; s++) for (k = 0; k < 4u; k++) if (PAGE_P[m][s][k] == i) PMOD[i] = (uint8_t)m;   /* (its module: ASSETS only repeats some) */
        if (i == P_CPRE || i == P_ASSET || i == P_USER || (i >= P_EECHO && i <= P_ETONE) || i == P_CDUTY || i == P_CNOISE) PMOD[i] = PG_ASSET;   /* (but
                                                   NEW SFX and the asset are its own, and the knobs retired in v1.8 rest here) */
        {                                       /* not a mod target: what no modulation could move (lists of actions, the
                                                   seed, the batch, the meters) */
            static const uint8_t NT[] = {P_SLOT, P_THEME, P_RECM, P_VSEED, P_VKEYS, P_VLOCK, P_HAAMT, P_EVOLVE, P_BMODE, P_BCNT, P_BSPC,
                                         P_BGATE, P_TRATE, P_TPOOL, P_TORDER, P_LMATCH, P_LTGT, P_QSWP, P_QCRV, P_SPASS,
                                         P_MATK, P_MDEC, P_PMODE, P_PHITS, P_PTIME, P_PFALL, P_PPIT, P_PJIT, P_STOOL, P_SAMT, P_RECIPE, P_ASSET, P_ELFO, P_RSV2, P_USER};
            int no = PD[i].fmt == F_TGT || PMOD[i] == PG_PAD || i >= P_EMU;
            for (s = 0; s < sizeof NT; s++) if (NT[s] == i) no = 1;
            if (!no) TGT[NTGT++] = (uint8_t)i;
        }
        NOMORPH[i] = i == P_SLOT || i == P_THEME || i == P_ASSET || i == P_USER || PD[i].fmt == F_TGT || PMOD[i] == PG_PAD ||
                     PMOD[i] == PG_VAR || PMOD[i] == PG_BAT || PMOD[i] == PG_LAB || i >= P_EMU;
        CONT[i] = PD[i].fmt != F_ENUM && PD[i].fmt != F_SLOT && PD[i].fmt != F_TGT && PD[i].hi - PD[i].lo >= 10;
        E[i] = P[i];
        S8[i] = P[i] * 256;
    }
    if (NTGT != NTGT_N) say("BUG: NTGT_N");    /* (a new parameter: NTGT_N must count the mod targets) */
    for (i = 0; i < NPAGE; i++) {               /* how many knob sets each page has */
        uint32_t s;
        for (s = 0; s < 4u; s++) if (PAGE_P[i][s][0] != NO) NSUB[i] = (uint8_t)(s + 1u);
    }
    _Static_assert(P_PITCH - 1 == 13 && P_RFFREQ - 1 == 15, "the LFO default targets: PITCH, FREQ (the list skips the slot)");
    for (i = 0; i < 8u; i++)                    /* which slots hold a recording */
        if (slot_load(i, &rec, sizeof rec) == 0 && rec.len >= 256u && rec.len <= SMP_MAX) { SL[i].user = 1; SL[i].len = (uint16_t)rec.len; }
    slot_select(P[P_SLOT]);
    user_scan();                                /* (which USER saves hold a patch) */
    oct_shift = 0;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    k_update(KG_ALL);
    fx_clear();
#if !defined(DINGHY_HOST) || defined(ND07_BOOT_SHOT)
    boot_end = fm1_ms + BOOT_MS;                /* (the host tests start on the pages: their timing stays the same) */
#endif
}
static uint32_t grp_first(uint32_t k) { uint32_t q = 0; while (PAGE_GRP[q] != k || pg_hidden(q)) q++; return q; }
#ifdef DINGHY_HOST
static void app_goto(uint32_t pg, uint32_t sb)  /* (the host tests: straight to a page and knob set, "page P S") */
{
    if (pg < NPAGE) { page = (uint8_t)pg; sub = (uint8_t)(sb < nsub(pg) ? sb : 0u); boot_end = 0; ui_dirty = 0xFF; }
}
#endif
static void secret_toggle(void)                 /* SEL + LFO: RTPC and the CHAOS PAD shown (and at work) or hidden again */
{
    P[P_SECRET] = (int16_t)!P[P_SECRET];
    session_dirty = 1;
    if (P[P_SECRET]) { page = PG_RTPC; sub = 0; say("SECRET: RTPC + PAD"); }
    else { if (page == PG_RTPC || page == PG_PAD) { page = PG_LFO; sub = 0; } rt_on = 0; say("RTPC + PAD HIDDEN"); }
    ui_dirty = 0xFF;
}
static void app_main(void)
{
    uint32_t prev_keys = 0, t_vis = 0, t_knob = 0, t_meter = 0, sel_used = 0, sel_down = 0, kpend = 0, act, i;
    uint32_t rst_t = 0;                         /* (the last SEL + OCT-: a second one within 1 s is CLEAN ALL) */
    uint32_t t0, fr_t = 0, fr = 0;              /* (FACTORY RESET: SEL down in the first 3 s, held 2 s; fr: 1 armed, 2 done) */
    uint32_t nav_t = 0;                         /* (the last tap that stepped a knob set: a second within 300 ms moves on) */
    uint8_t nav_k = 0;
    uint16_t kpend_t[27] = {0};
    app_init();
    t0 = fm1_ms;
    for (;;) {
        uint32_t keys, down, up, b, rel, k;
        int32_t e;
        int sel = (int)(fm1_in.buttons >> BTN_SEL & 1u);
        platform_poll();
        if (P[P_SLOT] != cur_slot) { slot_select(P[P_SLOT]); ui_dirty |= 2 | 4; }
        if (rec_state == REC_DONE) rec_commit();
        /* buttons */
        b = fm1_input_edges(&rel);
        act = b;                                /* (anything touched: the start screen ends) */
        if (b & (1u << BTN_SEL)) { sel_down = 1; sel_used = 0; sel_t = fm1_ms; help_n = 0; }
        if (!fr && sel && fm1_ms - t0 < 3000u) { fr = 1; fr_t = fm1_ms; say("HOLD SEL: FACTORY RESET"); }
        if (fr == 1u) {
            if (!sel || (b & ~(1u << BTN_SEL))) fr = 2;   /* (let go before, or another button: nothing) */
            else if (fm1_ms - fr_t >= 2000u) { fr = 2; factory_reset(); sel_used = 1; }
        }
        for (k = 0; k < NGRP; k++)
            if (b & (1u << GRP_BTN[k])) {           /* a tap: the module's next knob set, round (A B C D A); two taps
                                                   quick (300 ms): the group's next module, from A; another group's
                                                   button: its first module */
                if (sel && GRP_BTN[k] == BTN_LFO) { secret_toggle(); sel_used = 1; continue; }
                if (PAGE_GRP[page] != k) { page = (uint8_t)grp_first(k); sub = 0; nav_t = 0; }
                else if ((nav_t && fm1_ms - nav_t < 300u && nav_k == k) || nsub(page) < 2u) {   /* (the second tap, or a
                                                   module with one knob set: the next module, from A) */
                    uint32_t q = page + 1u;
                    while (q < NPAGE && PAGE_GRP[q] == k && pg_hidden(q)) q++;
                    page = (uint8_t)(q < NPAGE && PAGE_GRP[q] == k ? q : grp_first(k)); sub = 0; nav_t = 0;
                } else { sub = (uint8_t)((sub + 1u) % nsub(page)); nav_t = fm1_ms ? fm1_ms : 1u; nav_k = (uint8_t)k; }
                ui_dirty = 0xFF;
            }
        /* one rule on every page: a button alone does its job; with SEL held, its second job (the same everywhere):
           PLAY note / STOP ALL, REC HAPPY ACCIDENT / UNDO, SAVE session / unlock all, OCT- octave / RESET the module
           (twice within 1 s: CLEAN ALL, every page), OCT+ octave / RANDOMIZE the module; a tap on SEL alone is the
           page's own action (the footer says which) */
        if (remote && fm1_ms - remote_t > 3000u) { remote = 0; say("REMOTE OFF"); }   /* (MONOLITH closed, or the cable) */
        if (remote && !sel) {                   /* REMOTE: PLAY and REC play MONOLITH */
            if (b & (1u << BTN_PLAY)) midi_send(0xB0, 26, 127);
            if (b & (1u << BTN_REC)) midi_send(0xB0, 24, 127);
            b &= ~((1u << BTN_PLAY) | (1u << BTN_REC)); rel &= ~(1u << BTN_PLAY);
        }
        if (b & (1u << BTN_PLAY)) { if (sel) { stop_all(); sel_used = 1; } else note_on(60, 32767); }
        if (rel & (1u << BTN_PLAY)) note_off(60);
        if (b & (1u << BTN_REC)) { if (sel) { undo(); sel_used = 1; } else happy_accident(); }
        if (b & (1u << BTN_SAVE)) {
            if (sel) { for (i = 0; i < NLOCKW; i++) locks[i] = 0; say("ALL LOCKS CLEARED"); ui_dirty |= 4; sel_used = 1; }
            else if (page == PG_ASSET && sub == 2u) user_save((uint32_t)P[P_USER]);   /* (02 ASSETS C: into the USER save) */
            else session_save();
        }
        if (b & (1u << BTN_OCT_DOWN)) {
            if (sel) {                          /* (the escalation pushes no undo step: one SEL + REC undoes both taps) */
                if (rst_t && fm1_ms - rst_t < 1000u) { clean_all(); rst_t = 0; }
                else { reset_module(page); rst_t = fm1_ms ? fm1_ms : 1u; }
                sel_used = 1;
            }
            else if (oct_shift > -3) { oct_shift--; ui_dirty |= 8; }
        }
        if (b & (1u << BTN_OCT_UP)) {
            if (sel) { module_random(); sel_used = 1; }
            else if (oct_shift < 3) { oct_shift++; ui_dirty |= 8; }
        }
        if (rel & (1u << BTN_SEL)) {
            if (sel_down && !sel_used && fm1_ms - sel_t < 700u) page_action();   /* (a tap; held longer it was a look at the help) */
            if (help_n) { toast[0] = 0; ui_dirty |= 8; }
            sel_down = 0; help_n = 0;
        }
        if (sel && sel_down && !sel_used && fr != 1u && fm1_ms - sel_t >= 700u + help_n * 900u) {   /* (not while it may be a
                                                   FACTORY RESET) */   /* SEL held: its second jobs, in turn */
            static const char *const HELP[13] = {"SEL+K1..K4: LOCK", "SEL+REC: UNDO", "SEL+PLAY: STOP ALL", "SEL+OCT-: RESET MODULE",
                                                 "SEL+OCT- x2: CLEAN ALL", "SEL+OCT+: RANDOMIZE", "SEL+SAVE: UNLOCK ALL",
                                                 "SEL+SELECT: KNOB SET", "SEL+ALGORITHM: THEME", "SEL+PRESETS: ASSET",
                                                 "02 C: SAVE/SEL = USER", "SEL AT START: RESET", "BUTTON x2: NEXT MODULE"};
            say(HELP[help_n % 13u]); help_n++;
        }
        /* encoders: alone, as printed (SELECT the page, ALGORITHM the wave, PRESETS the sample); with SEL held, a step
           further: SELECT the knob set (A B C D), ALGORITHM the look (theme), PRESETS the asset (loaded and played) */
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) {
            act = 1;
            if (remote && !sel) midi_send(0xB0, 25, (uint32_t)clampi(64 + e, 0, 127));   /* (REMOTE: MONOLITH's knob set) */
            else if (sel) { sub = (uint8_t)((sub + (e > 0 ? 1u : nsub(page) - 1u)) % nsub(page)); sel_used = 1; }
            else { do page = (uint8_t)((page + (e > 0 ? 1u : NPAGE - 1u)) % NPAGE); while (pg_hidden(page)); sub = 0; }
            ui_dirty = 0xFF;
        }
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {
            act = 1;
            if (sel) { P[P_THEME] = (int16_t)((P[P_THEME] + (e > 0 ? 1u : NTHEME - 1u)) % NTHEME); ui_dirty = 0xFF; sel_used = 1; say(E_THEME[P[P_THEME]]); }
            else { P[P_WAVE] = (int16_t)clampi(P[P_WAVE] + e, 0, NWAVE - 1); touched(); }
        }
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
            act = 1;
            if (sel) { asset_take((uint32_t)(P[P_ASSET] + (e > 0 ? 1 : NASSET - 1))); sel_used = 1; }
            else { P[P_SLOT] = (int16_t)clampi(P[P_SLOT] + e, 0, 7); touched(); }
        }
        {
            static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
            for (k = 0; k < 4u; k++) if ((e = fm1_enc_take(KN[k])) != 0) {
                act = 1;
                if (remote && !sel) { midi_send(0xB0, 20 + k, (uint32_t)clampi(64 + e, 0, 127)); continue; }
                turn(k, e, sel); if (sel) sel_used = 1;
            }
        }
        if (aud_t && (int32_t)(fm1_ms - aud_t) >= 0) { aud_t = 0; note_off(60); }
        /* keys: F3..G5, chromatic, held = gate; with KEY VEL a press waits for its velocity (a few ms) */
        sense_poll();
        keys = fm1_in.notes;
        down = (keys & ~prev_keys) | (fm1_input_note_edges() & ~prev_keys);
        up = prev_keys & ~keys;
        prev_keys = keys;
        for (k = 0; k < 27u; k++) {
            int32_t note = 53 + (int32_t)k + oct_shift * 12;
            if (remote) {                       /* REMOTE: the key goes to MONOLITH, not to the engine here */
                if (down >> k & 1u) { int32_t v = key_vel15(k) >> 8; midi_send(0x90, (uint32_t)note, (uint32_t)(v < 1 ? 1 : v > 127 ? 127 : v)); }
                if (up >> k & 1u) midi_send(0x80, (uint32_t)note, 0);
                kpend &= ~(1u << k);
                continue;
            }
            if (up >> k & 1u) { if (kpend >> k & 1u) kpend &= ~(1u << k); else if (!P[P_VKEYS]) { if (ph_on && ph_key == k && P[P_PMODE] == 5) phys_stop(); note_off(note); } else if (!keys) note_off((int32_t)last_note); }   /* (variations: the last key up) */
            if (down >> k & 1u) { if (key_waits(k)) { kpend |= 1u << k; kpend_t[k] = (uint16_t)fm1_ms; } else play_key(k, note, key_vel15(k)); }
            if ((kpend >> k & 1u) && (!key_waits(k) || (uint16_t)((uint16_t)fm1_ms - kpend_t[k]) >= 12u)) {
                kpend &= ~(1u << k);
                play_key(k, note, key_vel15(k));
            }
        }
        batch_poll();
        fire_poll();
        loop_points();
        motion_poll();
        phys_poll();
        gest_poll();
        if (lvl_match && (int32_t)(fm1_ms - lvl_match) >= 0) { lvl_match = 0; lvl_do_match(); }
        lvl_poll();
        idle_ok = 1;
        midi_in();
        if (mutant && fm1_ms - mutant_t > 700u) { mutant = 0; ui_dirty |= 1 | 4; }
        if (hot_k < 4u && fm1_ms - hot_t >= 1200u) { hot_k = 4u; if (EVA) ui_dirty |= 4; }
        /* LEDs */
        for (k = 0; k < NGRP; k++) fm1_led_key(GRP_BTN[k], PAGE_GRP[page] == k);
        fm1_led_key(BTN_PLAY, (int)tm_awake);
        fm1_led_key(BTN_REC, mutant || rec_state == REC_ON || (rec_state == REC_ARMED && (fm1_ms & 256u)));
        fm1_led_key(BTN_SEL, sel || ((batch_on || ft_on) && (fm1_ms & 128u)));
        fm1_led_key(BTN_SAVE, session_dirty || SL[cur_slot].dirty);
        fm1_led_key(BTN_OCT_DOWN, oct_shift < 0);
        fm1_led_key(BTN_OCT_UP, oct_shift > 0);
        for (k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), (int)(keys >> k & 1u));
        /* the screen */
        if (sub >= nsub(page)) { sub = (uint8_t)(nsub(page) - 1u); ui_dirty = 0xFF; }   /* (ENGINE back on ND07: fewer sets) */
        if (boot_end) {                         /* the start, until its time is up or anything is touched or played */
            if (act || down || tm_awake || (int32_t)(fm1_ms - boot_end) >= 0) { boot_end = 0; lcd_fill(0, 0, 240, 240, C_BLACK); ui_dirty = 0xFF; }
            else if (fm1_ms - t_vis >= 33u) { boot_frame(); t_vis = fm1_ms; }
            idle_ok = 0;
            continue;
        }
        if (map_bits() != map_drawn) ui_dirty |= 1;
        if (ui_dirty & 1) { draw_header(); ui_dirty &= (uint8_t)~1u; }
        if ((ui_dirty & 2) || fm1_ms - t_vis > ((tm_awake || tm_peak || rec_state || (page == PG_LFO && (P[P_L1MIX] || P[P_L2MIX])) ||
                                                  (page == PG_PAD && (pad_on || pad_held || at_keys || at_midi))) ? 40u : 66u)) {
            draw_vis(); ui_dirty &= (uint8_t)~2u; t_vis = fm1_ms;   /* (25 frames a second while something sounds or moves, 15 at rest) */
        }
        if ((ui_dirty & 4) || (mod_any() && fm1_ms - t_knob > 80u)) { draw_knobs(); ui_dirty &= (uint8_t)~4u; t_knob = fm1_ms; }
        {                                       /* the meter: the peak since the last frame, a hold of 1 s */
            uint32_t pk = tm_peak;
            if (pk > ft_pk) ft_pk = pk;
            if (pk >= ft_hold) { ft_hold = pk; ft_hold_t = fm1_ms; } else if (fm1_ms - ft_hold_t > 1000u) ft_hold = ft_hold * 7u >> 3;
            if (fm1_ms - t_meter > 60u) {
                if ((uint32_t)meter_px(ft_pk, 36) != ft_px || ft_hold) ui_dirty |= 8;
                t_meter = fm1_ms;
            }
        }
        if (toast[0] && fm1_ms - t_toast >= 1800u) { toast[0] = 0; ui_dirty |= 8; }
        if (ui_dirty & 8) { draw_footer(); ui_dirty &= (uint8_t)~8u; ft_pk = 0; }
        idle_ok = 0;
    }
}
