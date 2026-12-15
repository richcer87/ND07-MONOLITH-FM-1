/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH (firmware/src/nd07.c): the parameters: their ranges, labels and pages; the engine's view of them (Q8).
 * Not built on its own: nd07.c includes it, in this order (one translation unit: everything stays static). */
/* ======================================================================== parameters */
enum { P_MODE, P_WAVE, P_SLOT, P_BLEND, P_TUNE, P_COLOR, P_STR, P_SLOOP,
       P_ATT, P_DEC, P_SUS, P_REL, P_GLIDE, P_VELO, P_PITCH, P_VOL,
       P_RFFREQ, P_RFRES, P_RFMODE, P_RFPOLE, P_RFDEP, P_RFRATE, P_RFSRC, P_RFDRV,
       P_GPOS, P_GSIZE, P_GDENS, P_GSPRAY, P_GREV, P_GMODE, P_GFRZ, P_RNDP,
       P_ODEPTH, P_OTIME, P_OUP, P_ODOWN, P_OIN, P_OOUT, P_OSTYLE, P_OPOS, P_OLOW, P_OMID, P_OHIGH, P_OTHR, P_OXLO, P_OXHI, P_OSOLO,
       P_DTIME, P_DFB, P_DMIX, P_DROUTE, P_FRATE, P_FDEPTH, P_FREGEN, P_FMIX,
       P_RSIZE, P_RDEC, P_RPRE, P_RMIX, P_RLOW, P_RHIGH, P_RXLO, P_RXHI,
       P_L1SHP, P_L1RATE, P_L1MIX, P_L1TGT, P_L2SHP, P_L2RATE, P_L2MIX, P_L2TGT,
       P_ZMAT, P_ZPITCH, P_ZDEC, P_ZMIX, P_ZDAMP, P_ZSPRD, P_ZHIT, P_ZTRK,
       P_TATK, P_TSUS, P_TTIME, P_TOUT,
       P_XDRV, P_XSHP, P_XBITS, P_XSR, P_XRING, P_XRMIX, P_XTONE, P_XMIX,
       P_MORPH, P_VARY, P_BMODE, P_BCNT, P_BSPC, P_BGATE,
       P_XTGT, P_XAMT, P_YTGT, P_YAMT, P_PADM, P_KVEL, P_KSENS, P_ATTGT, P_ATAMT,
       P_CDUTY, P_CSWEEP, P_CARP, P_CARPS, P_CSTEP, P_CNOISE, P_CPRE,
       P_RECM, P_LPOS, P_LLEN, P_LXF, P_VOICES, P_LPIT, P_LDET, P_LLVL, P_LMATCH, P_LTGT,
       P_SDIST, P_SOCCL, P_SPASS, P_SDOPP,
       P_VSEED, P_VKEYS, P_VLOCK, P_HAAMT, P_EVOLVE,
       P_TRATE, P_TPOOL, P_TORDER,
       P_QINT, P_QSWP, P_QCRV, P_Q1T, P_Q1A, P_Q2T, P_Q2A, P_Q3T, P_Q3A,
       P_MATK, P_MDEC, P_MAMT, P_MTGT,
       P_PMODE, P_PHITS, P_PTIME, P_PFALL, P_PPIT, P_PJIT,
       P_STOOL, P_SAMT, P_RECIPE, P_GEST,
       P_EQLO, P_EQMID, P_EQHI, P_EQMF, P_EQLF, P_EQHF, P_EQQ, P_EQOUT, P_ELFO, P_RSV2,
       P_THEME, P_ASSET,
       P_EMU, P_ERATE, P_EGRIT, P_EMIX, P_EECHO, P_ETIME, P_ETONE,
       P_ENG, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_SECRET,
       P_MSEL, P_MSTEP, P_MLV, P_MLP, P_MLT, P_MV0, P_MP0 = P_MV0 + 16, P_MT0 = P_MP0 + 16, P_USER = P_MT0 + 16, NP };   /* (v1.9.3:
                                                   the driver's three macros, 16 steps each; v1.9.9.2: the USER save chosen) */
#define NP_V193 (P_MT0 + 16)                    /* the parameters of a v1.9.3 .. v1.9.9.1 session */
#define NP_V19 (P_SECRET + 1)                   /* the parameters of a v1.6 .. v1.9.2 session */
#define NP_V15 (P_ETONE + 1)                    /* the parameters of a v1.4 / v1.5 session */
#define NP_V13 (P_ASSET + 1)                    /* the parameters of a v1.2 / v1.3 session */
#define NTGT_N (NP_V13 - 50)                    /* the mod targets: all but the slot, the theme, the asset, the target pickers, the PAD page,
                                                   two retired, SOUND CHIPS and what came after */
enum { F_LI, F_CENT, F_SEC10, F_RPM, F_INT, F_PCT, F_X100, F_ENUM, F_ATT, F_DEC, F_REL, F_GLIDE, F_RFHZ, F_RATE, F_DBH, F_XLO, F_XHI, F_PM, F_MS, F_DENS,
       F_SPR, F_SLOT, F_SEMI, F_BLEND, F_DTIME, F_FRATE, F_LRATE, F_RDEC, F_TGT, F_OXLO, F_OXHI, F_TSC,
       F_ZDEC, F_BITS, F_XSR, F_XRHZ, F_BSPC, F_ERATE, F_ETIME, F_ETONE, F_ENG, F_MLEN, F_TIM };
typedef struct { const char *name; int16_t lo, hi, def; uint8_t step, fmt; const char *const *en; } pdesc_t;
static const char *const E_ONOFF[] = {"OFF", "ON"};
static const char *const E_MODE[] = {"OSC", "SAMPLE", "MIX"};
static const char *const E_WAVE[] = {"SINE", "TRI", "SAW", "SQUARE", "PULSE", "SUPRSAW", "NOISE", "SUB-SAW", "FORMANT", "METALFM", "PADSCAN", "CHIP PLS", "CHIP TRI", "CHIP NSE", "SHEPARD"};
#define NWAVE 15
enum { W_PADSCAN = 10, W_CPLS, W_CTRI, W_CNSE, W_SHEP };
static const char *const E_SLOOP[] = {"1-SHOT", "LOOP", "SUSTAIN"};
static const char *const E_RECM[] = {"NEW", "OVERDUB", "BOUNCE"};
static const char *const E_VOICES[] = {"MONO", "LAYER 2", "LAYER 3"};
static const char *const E_VKEYS[] = {"NOTES", "VARIANT"};
static const char *const E_VLOCK[] = {"NEVER", "BATCH"};
static const char *const E_TORDER[] = {"RANDOM", "NO REPT", "SHUFFLE"};
static const char *const E_QCRV[] = {"LINEAR", "EXP", "LOG", "S-CURVE"};
static const char *const E_RFMODE[] = {"BYPASS", "LP", "BP", "HP", "NOTCH"};
static const char *const E_POLE[] = {"12dB", "24dB"};
static const char *const E_RFSRC[] = {"ENV FOL", "LFO", "S&H", "AMP ENV"};
static const char *const E_OSTY[] = {"BYPASS", "SMASH", "SMOOTH", "PUNCH", "AGGR"};   /* SMASH: deep upward and downward on all three bands; the rest: the ND-07 JSFX curves */
static const char *const E_OPOS[] = {"PRE FX", "POST FX"};
static const char *const E_OSOLO[] = {"OFF", "LOW", "MID", "HIGH"};
static const char *const E_ROUTE[] = {"PARALL.", "FLG>DLY", "DLY>FLG", "IN FDBK"};
static const char *const E_LSHP[] = {"SINE", "TRI", "SAW UP", "SAW DN", "SQUARE", "S&H", "DRIFT", "HIT RND", "AMP ENV"};
static const char *const E_THEME[] = {"01 TEST", "02 PROD", "00PROTO", "MONO OG", "07 ACID"};
static const char *const E_ZMAT[] = {"METAL", "GLASS", "WOOD", "STRING", "BELL", "DRUM", "TUBE"};
static const char *const E_XSHP[] = {"SOFT", "HARD", "FOLD", "RECTIFY"};
static const char *const E_BMODE[] = {"RANDOM", "A>B", "A>B+RND"};
static const char *const E_PADM[] = {"SPRING", "LATCH", "PLAY"};
static const char *const E_PMODE[] = {"OFF", "BOUNCE", "DEBRIS", "ROLL", "STUTTER", "SCATTER"};
static const char *const E_STOOL[] = {"REVERSE", "CROP", "FADE IN", "FADEOUT", "1/2 SPD", "2x SPD", "MAX LVL", "REVERT", "FACTORY"};
static const char *const E_RECIPE[] = {"FREE", "IMPACT", "WHOOSH", "UI", "MAGIC", "MONSTER", "WEAPON", "AMBIENT"};
static const char *const E_GEST[] = {"OFF", "1-SHOT", "LOOP"};
static const char *const E_KVEL[] = {"OFF", "VEL", "VEL+AT"};
static const char *const E_CDUTY[] = {"12.5%", "25%", "50%", "75%"};
static const char *const E_CARP[] = {"OFF", "OCT", "5TH", "4TH", "MAJOR", "MINOR", "TRILL", "OCT DN", "UP 4TH", "UP 5TH", "UP OCT"};
#define NARP 11                                 /* (the last three step once and stay: the coin's jump) */
static const char *const E_MSEL[] = {"VOL", "PITCH", "TIMBRE", "SWEEP"};
static const char *const E_CSTEP[] = {"OFF", "60 Hz", "30 Hz", "15 Hz"};
static const char *const E_CNOISE[] = {"LONG", "SHORT 93"};
static const char *const E_CPRE[] = {"COIN", "JUMP", "LASER", "HIT", "POWERUP", "EXPLODE", "BLIP"};
static const char *const E_OLFO[] = {"OFF", "VIB S", "VIB", "VIB DEEP", "TREM", "VIB+TREM", "SLOW WOW", "BUZZ 48", "GROWL 72"};   /* (the
                                                   YM2612's LFO, as a driver set it: OLFO in coef) */
static const char *const E_USER[] = {"USER 1", "USER 2", "USER 3", "USER 4", "USER 5", "USER 6", "USER 7", "USER 8"};
static const char *const E_BCNT[] = {"4", "8", "12", "16"};
/* PRINT (ENGINE C): the sound printed through a console's chip; each with the machines it sounds like */
static const char *const E_EMU[] = {"OFF", "YM2149", "YM2612", "S-DSP", "SCSP", "DMG", "DMC"};
/* 01 ENGINE: the voice itself made by a console's chip (ND07: the oscillators and samples of 02, as they are) */
static const char *const E_ENG[] = {"ND07", "YM2149", "YM2612", "SPC700", "SCSP", "DMG", "2A03"};
#define NENG 7
/* 15 ASSETS: base sounds for game audio, three to a row (the screen's grid): hits, weapons, motion, UI, rewards, beings */
static const char *const E_ASSET[] = {"EXPLODE", "IMPACT", "HIT", "DEBRIS", "GUNSHOT", "LASER", "ZAP", "WHOOSH", "RISER",
                                      "UI OK", "UI ERR", "UI TICK", "PICKUP", "POWERUP", "MAGIC", "MONSTER", "ALARM", "ENGINE", "SYNTH"};
#define NASSET 19
static const pdesc_t PD[NP] = {
    [P_MODE] = {"SOURCE", 0, 2, 0, 1, F_ENUM, E_MODE},     [P_WAVE] = {"WAVE", 0, NWAVE - 1, 2, 1, F_ENUM, E_WAVE},
    [P_SLOT] = {"SAMPLE", 0, 7, 0, 1, F_SLOT, 0},          [P_BLEND] = {"BLEND", 0, 100, 50, 2, F_BLEND, 0},
    [P_TUNE] = {"TUNE", -24, 24, 0, 1, F_SEMI, 0},         [P_COLOR] = {"COLOR", 0, 100, 50, 1, F_PCT, 0},
    [P_STR] = {"STRETCH", 40, 250, 100, 2, F_X100, 0},     [P_SLOOP] = {"LOOP", 0, 2, 0, 1, F_ENUM, E_SLOOP},
    [P_ATT] = {"ATTACK", 0, 63, 9, 1, F_ATT, 0},           [P_DEC] = {"DECAY", 0, 63, 41, 1, F_DEC, 0},
    [P_SUS] = {"SUSTAIN", 0, 100, 70, 1, F_PCT, 0},        [P_REL] = {"RELEASE", 0, 63, 35, 1, F_REL, 0},
    [P_GLIDE] = {"GLIDE", 0, 63, 0, 1, F_GLIDE, 0},        [P_VELO] = {"VELO", 0, 100, 50, 1, F_PCT, 0},
    [P_PITCH] = {"PITCH", 50, 150, 100, 1, F_X100, 0},     [P_VOL] = {"OUT", 0, 100, 80, 1, F_PCT, 0},
    [P_RFFREQ] = {"FREQ", 0, 63, 45, 1, F_RFHZ, 0},        [P_RFRES] = {"RES", 0, 96, 30, 1, F_PCT, 0},
    [P_RFMODE] = {"MODE", 0, 4, 0, 1, F_ENUM, E_RFMODE},   [P_RFPOLE] = {"SLOPE", 0, 1, 1, 1, F_ENUM, E_POLE},
    [P_RFDEP] = {"DEPTH", -100, 100, 0, 2, F_PM, 0},      [P_RFRATE] = {"RATE", 0, 63, 39, 1, F_RATE, 0},
    [P_RFSRC] = {"MOD SRC", 0, 3, 3, 1, F_ENUM, E_RFSRC},  [P_RFDRV] = {"ANALOG", 0, 100, 20, 1, F_PCT, 0},
    [P_GPOS] = {"POS", 5, 90, 30, 1, F_PCT, 0},            [P_GSIZE] = {"SIZE", 20, 220, 80, 2, F_MS, 0},
    [P_GDENS] = {"DENS", 5, 42, 18, 1, F_DENS, 0},         [P_GSPRAY] = {"SPRAY", 0, 50, 12, 1, F_SPR, 0},
    [P_GREV] = {"REVERSE", 0, 100, 25, 1, F_PCT, 0},         [P_GMODE] = {"GRAIN", 0, 1, 0, 1, F_ENUM, E_ONOFF},
    [P_GFRZ] = {"FREEZE", 0, 1, 0, 1, F_ENUM, E_ONOFF},    [P_RNDP] = {"RND PIT", 0, 1, 0, 1, F_ENUM, E_ONOFF},
    [P_ODEPTH] = {"DEPTH", 0, 100, 30, 1, F_PCT, 0},       [P_OTIME] = {"TIME", 0, 100, 50, 1, F_TSC, 0},
    [P_OUP] = {"UP", 0, 100, 100, 1, F_PCT, 0},          [P_ODOWN] = {"DOWN", 0, 100, 100, 1, F_PCT, 0},
    [P_OIN] = {"IN", -48, 48, 0, 1, F_DBH, 0},             [P_OOUT] = {"OUT", -48, 48, 0, 1, F_DBH, 0},
    [P_OSTYLE] = {"STYLE", 0, 4, 0, 1, F_ENUM, E_OSTY},    [P_OPOS] = {"PLACE", 0, 1, 0, 1, F_ENUM, E_OPOS},
    [P_OLOW] = {"LOW", -24, 24, 0, 1, F_DBH, 0},           [P_OMID] = {"MID", -24, 24, 0, 1, F_DBH, 0},
    [P_OHIGH] = {"HIGH", -24, 24, 0, 1, F_DBH, 0},         [P_OTHR] = {"THRESH", -48, 48, 0, 1, F_DBH, 0},
    [P_OXLO] = {"X-LO", 0, 31, 10, 1, F_OXLO, 0},          [P_OXHI] = {"X-HI", 0, 31, 12, 1, F_OXHI, 0},
    [P_OSOLO] = {"SOLO", 0, 3, 0, 1, F_ENUM, E_OSOLO},
    [P_DTIME] = {"TIME", 0, 63, 50, 1, F_DTIME, 0},        [P_DFB] = {"FDBK", 0, 95, 35, 1, F_PCT, 0},
    [P_DMIX] = {"DLY MIX", 0, 100, 0, 1, F_PCT, 0},       [P_DROUTE] = {"ROUTE", 0, 3, 0, 1, F_ENUM, E_ROUTE},
    [P_FRATE] = {"RATE", 0, 63, 21, 1, F_FRATE, 0},        [P_FDEPTH] = {"DEPTH", 0, 100, 50, 1, F_PCT, 0},
    [P_FREGEN] = {"REGEN", -95, 95, 40, 1, F_PM, 0},       [P_FMIX] = {"FLG MIX", 0, 100, 0, 1, F_PCT, 0},
    [P_RSIZE] = {"SIZE", 0, 100, 60, 1, F_PCT, 0},         [P_RDEC] = {"DECAY", 0, 63, 35, 1, F_RDEC, 0},
    [P_RPRE] = {"PRE-DLY", 0, 100, 20, 1, F_MS, 0},        [P_RMIX] = {"REV MIX", 0, 100, 0, 1, F_PCT, 0},
    [P_RLOW] = {"LOW x", 25, 200, 100, 5, F_PCT, 0},       [P_RHIGH] = {"HIGH x", 25, 200, 60, 5, F_PCT, 0},
    [P_RXLO] = {"X-LO", 0, 31, 14, 1, F_XLO, 0},           [P_RXHI] = {"X-HI", 0, 31, 15, 1, F_XHI, 0},
    [P_L1SHP] = {"SHAPE", 0, 8, 0, 1, F_ENUM, E_LSHP},     [P_L1RATE] = {"RATE", 0, 63, 43, 1, F_LRATE, 0},
    [P_L1MIX] = {"MIX", 0, 100, 0, 1, F_PCT, 0},           [P_L1TGT] = {"TARGET", 0, NTGT_N - 1, 13, 1, F_TGT, 0},
    [P_L2SHP] = {"SHAPE", 0, 8, 1, 1, F_ENUM, E_LSHP},     [P_L2RATE] = {"RATE", 0, 63, 25, 1, F_LRATE, 0},
    [P_L2MIX] = {"MIX", 0, 100, 0, 1, F_PCT, 0},           [P_L2TGT] = {"TARGET", 0, NTGT_N - 1, 15, 1, F_TGT, 0},
    [P_ZMAT] = {"BODY", 0, 6, 0, 1, F_ENUM, E_ZMAT},     [P_ZPITCH] = {"PITCH", -24, 24, 0, 1, F_SEMI, 0},
    [P_ZDEC] = {"DECAY", 0, 63, 34, 1, F_ZDEC, 0},         [P_ZMIX] = {"RES MIX", 0, 100, 0, 1, F_PCT, 0},
    [P_ZDAMP] = {"DAMP", 0, 100, 35, 1, F_PCT, 0},         [P_ZSPRD] = {"SPREAD", 0, 100, 50, 1, F_PCT, 0},
    [P_ZHIT] = {"HIT POS", 2, 50, 13, 1, F_PCT, 0},        [P_ZTRK] = {"KEY TRK", 0, 1, 1, 1, F_ENUM, E_ONOFF},
    [P_TATK] = {"ATTACK", -100, 100, 0, 2, F_PM, 0},       [P_TSUS] = {"SUSTAIN", -100, 100, 0, 2, F_PM, 0},
    [P_TTIME] = {"TIME", 0, 100, 50, 1, F_TSC, 0},         [P_TOUT] = {"OUT", -48, 48, 0, 1, F_DBH, 0},
    [P_XDRV] = {"DRIVE", 0, 72, 0, 1, F_DBH, 0},           [P_XSHP] = {"SHAPE", 0, 3, 0, 1, F_ENUM, E_XSHP},
    [P_XBITS] = {"BITS", 2, 16, 16, 1, F_BITS, 0},         [P_XSR] = {"RATE", 0, 63, 0, 1, F_XSR, 0},
    [P_XRING] = {"RING HZ", 0, 63, 30, 1, F_XRHZ, 0},      [P_XRMIX] = {"RING MIX", 0, 100, 0, 1, F_PCT, 0},
    [P_XTONE] = {"TONE", 0, 63, 63, 1, F_RFHZ, 0},         [P_XMIX] = {"MIX", 0, 100, 100, 1, F_PCT, 0},
    [P_MORPH] = {"MORPH", 0, 100, 0, 1, F_PCT, 0},         [P_VARY] = {"VARY", 0, 100, 0, 1, F_PCT, 0},
    [P_BMODE] = {"BATCH", 0, 2, 0, 1, F_ENUM, E_BMODE},    [P_BCNT] = {"COUNT", 0, 3, 1, 1, F_ENUM, E_BCNT},
    [P_BSPC] = {"SPACE", 0, 15, 0, 1, F_BSPC, 0},          [P_BGATE] = {"GATE", 5, 90, 25, 1, F_PCT, 0},
    [P_XTGT] = {"X TGT", 0, NTGT_N - 1, 15, 1, F_TGT, 0},  [P_XAMT] = {"X AMT", -100, 100, 100, 2, F_PM, 0},
    [P_YTGT] = {"Y TGT", 0, NTGT_N - 1, 16, 1, F_TGT, 0},  [P_YAMT] = {"Y AMT", -100, 100, 60, 2, F_PM, 0},
    [P_PADM] = {"PAD", 0, 2, 0, 1, F_ENUM, E_PADM},        [P_KVEL] = {"KEY VEL", 0, 2, 0, 1, F_ENUM, E_KVEL},
    [P_KSENS] = {"SENS", 0, 100, 50, 1, F_PCT, 0},         [P_ATTGT] = {"AT TGT", 0, NTGT_N - 1, 15, 1, F_TGT, 0},
    [P_ATAMT] = {"AT AMT", -100, 100, 0, 2, F_PM, 0},
    [P_CDUTY] = {"DUTY", 0, 3, 2, 1, F_ENUM, E_CDUTY},     [P_CSWEEP] = {"SWEEP", -100, 100, 0, 2, F_PM, 0},
    [P_CARP] = {"ARP", 0, NARP - 1, 0, 1, F_ENUM, E_CARP},        [P_CARPS] = {"ARP SPD", 1, 12, 4, 1, F_INT, 0},
    [P_CSTEP] = {"STEPS", 0, 3, 0, 1, F_ENUM, E_CSTEP},    [P_CNOISE] = {"NOISE", 0, 1, 0, 1, F_ENUM, E_CNOISE},
    [P_CPRE] = {"PRESET", 0, 6, 0, 1, F_ENUM, E_CPRE},
    [P_RECM] = {"REC", 0, 2, 0, 1, F_ENUM, E_RECM},        [P_LPOS] = {"L POS", 0, 100, 40, 1, F_PCT, 0},
    [P_LLEN] = {"L LEN", 5, 95, 40, 1, F_PCT, 0},           [P_LXF] = {"XFADE", 0, 50, 20, 1, F_PCT, 0},
    [P_VOICES] = {"VOICES", 0, 2, 0, 1, F_ENUM, E_VOICES},
    [P_LPIT] = {"L PITCH", -24, 24, -12, 1, F_SEMI, 0},     [P_LDET] = {"DETUNE", 0, 50, 12, 1, F_CENT, 0},
    [P_LLVL] = {"L LEVEL", 0, 100, 70, 1, F_PCT, 0},
    [P_LMATCH] = {"MATCH", 0, 1, 0, 1, F_ENUM, E_ONOFF},    [P_LTGT] = {"TARGET", -48, 0, -6, 1, F_DBH, 0},
    [P_SDIST] = {"DIST", 0, 100, 0, 1, F_PCT, 0},           [P_SOCCL] = {"OCCLUDE", 0, 100, 0, 1, F_PCT, 0},
    [P_SPASS] = {"PASS-BY", 0, 60, 0, 1, F_SEC10, 0},       [P_SDOPP] = {"DOPPLER", 0, 24, 7, 1, F_SEMI, 0},
    [P_VSEED] = {"SEED", 1, 999, 1, 1, F_INT, 0},           [P_VKEYS] = {"KEYS", 0, 1, 0, 1, F_ENUM, E_VKEYS},
    [P_VLOCK] = {"RESEED", 0, 1, 0, 1, F_ENUM, E_VLOCK},      [P_HAAMT] = {"HA AMT", 10, 100, 100, 5, F_PCT, 0},
    [P_EVOLVE] = {"EVOLVE", 0, 100, 0, 1, F_PCT, 0},
    [P_TRATE] = {"RATE", 30, 1200, 300, 10, F_RPM, 0},     [P_TPOOL] = {"POOL", 2, 16, 6, 1, F_INT, 0},
    [P_TORDER] = {"ORDER", 0, 2, 1, 1, F_ENUM, E_TORDER},
    [P_QINT] = {"VALUE", 0, 100, 0, 1, F_PCT, 0},          [P_QSWP] = {"SWEEP", 5, 200, 30, 1, F_SEC10, 0},
    [P_QCRV] = {"CURVE", 0, 3, 0, 1, F_ENUM, E_QCRV},
    [P_Q1T] = {"TARGET 1", 0, NTGT_N - 1, 15, 1, F_TGT, 0}, [P_Q1A] = {"AMT 1", -100, 100, 60, 2, F_PM, 0},
    [P_Q2T] = {"TARGET 2", 0, NTGT_N - 1, 14, 1, F_TGT, 0}, [P_Q2A] = {"AMT 2", -100, 100, 0, 2, F_PM, 0},
    [P_Q3T] = {"TARGET 3", 0, NTGT_N - 1, 16, 1, F_TGT, 0}, [P_Q3A] = {"AMT 3", -100, 100, 0, 2, F_PM, 0},
    [P_MATK] = {"M ATK", 0, 63, 0, 1, F_ATT, 0},            [P_MDEC] = {"M DEC", 0, 63, 30, 1, F_DEC, 0},
    [P_MAMT] = {"M AMT", -100, 100, 0, 2, F_PM, 0},         [P_MTGT] = {"M TGT", 0, NTGT_N - 1, 13, 1, F_TGT, 0},
    [P_PMODE] = {"TRIGGER", 0, 5, 0, 1, F_ENUM, E_PMODE},   [P_PHITS] = {"HITS", 2, 32, 8, 1, F_INT, 0},
    [P_PTIME] = {"TIME", 2, 80, 15, 1, F_SEC10, 0},         [P_PFALL] = {"FALL", 0, 100, 70, 1, F_PCT, 0},
    [P_PPIT] = {"PITCH", -12, 12, 0, 1, F_SEMI, 0},         [P_PJIT] = {"JITTER", 0, 100, 20, 1, F_PCT, 0},
    [P_STOOL] = {"TOOL", 0, 8, 0, 1, F_ENUM, E_STOOL},      [P_SAMT] = {"AMOUNT", 1, 100, 25, 1, F_PCT, 0},
    [P_RECIPE] = {"HA KIND", 0, 7, 0, 1, F_ENUM, E_RECIPE}, [P_GEST] = {"GESTURE", 0, 2, 0, 1, F_ENUM, E_GEST},
    [P_EQLO] = {"LOW", -30, 30, 0, 1, F_DBH, 0},            [P_EQMID] = {"MID", -30, 30, 0, 1, F_DBH, 0},
    [P_EQHI] = {"HIGH", -30, 30, 0, 1, F_DBH, 0},           [P_EQMF] = {"MID HZ", 238, 920, 579, 8, F_LI, 0},   /* (Hz: a
                                                   log-frequency index, as the filter's: 100 Hz .. 10 kHz, 1 kHz) */
    [P_EQLF] = {"LOW HZ", 60, 579, 298, 8, F_LI, 0},        [P_EQHF] = {"HIGH HZ", 579, 990, 845, 8, F_LI, 0},
    [P_EQQ] = {"MID Q", 0, 100, 40, 1, F_X100, 0},          [P_EQOUT] = {"OUT", -30, 30, 0, 1, F_DBH, 0},
    [P_ELFO] = {"CHIP LFO", 0, 8, 0, 1, F_ENUM, E_OLFO},     [P_RSV2] = {"-", 0, 0, 0, 1, F_INT, 0},   /* (CHIP LFO and an
                                                   unused place, where older sessions kept 0) */
    [P_THEME] = {"THEME", 0, 4, 4, 1, F_ENUM, E_THEME},
    [P_ASSET] = {"ASSET", 0, NASSET - 1, 0, 1, F_ENUM, E_ASSET},
    [P_EMU] = {"CHIP", 0, 6, 0, 1, F_ENUM, E_EMU},          [P_ERATE] = {"RATE", 0, 100, 50, 1, F_ERATE, 0},
    [P_EGRIT] = {"GRIT", 0, 100, 30, 1, F_PCT, 0},          [P_EMIX] = {"PRINT", 0, 100, 0, 1, F_PCT, 0},
    [P_EECHO] = {"ECHO", 0, 100, 0, 1, F_PCT, 0},           [P_ETIME] = {"E TIME", 1, 15, 5, 1, F_ETIME, 0},
    [P_ETONE] = {"TONE", 0, 100, 60, 1, F_ETONE, 0},
    [P_ENG] = {"ENGINE", 0, NENG - 1, 0, 1, F_ENUM, E_ENG},
    [P_E1] = {"E1", 0, 100, 0, 1, F_ENG, 0}, [P_E2] = {"E2", 0, 100, 0, 1, F_ENG, 0}, [P_E3] = {"E3", 0, 100, 0, 1, F_ENG, 0},
    [P_E4] = {"E4", 0, 100, 0, 1, F_ENG, 0}, [P_E5] = {"E5", 0, 100, 0, 1, F_ENG, 0}, [P_E6] = {"E6", 0, 100, 0, 1, F_ENG, 0},
    [P_E7] = {"E7", 0, 100, 0, 1, F_ENG, 0},
    [P_SECRET] = {"SECRET", 0, 1, 0, 1, F_ENUM, E_ONOFF},
    [P_MSEL] = {"MACRO", 0, 3, 0, 1, F_ENUM, E_MSEL},     [P_MSTEP] = {"STEP", 1, 16, 1, 1, F_INT, 0},
    [P_MLV ... P_MLT] = {"LENGTH", 0, 32, 0, 1, F_MLEN, 0},
    [P_MV0 ... P_MV0 + 15] = {"VOL", 0, 15, 15, 1, F_INT, 0}, [P_MP0 ... P_MP0 + 15] = {"PITCH", -12, 12, 0, 1, F_SEMI, 0},
    [P_MT0 ... P_MT0 + 15] = {"TIMBRE", 0, 7, 0, 1, F_TIM, 0},
    [P_USER] = {"USER", 0, 7, 0, 1, F_ENUM, E_USER},
};
static volatile int16_t P[NP];                  /* as set */
static volatile int16_t E[NP];                  /* as heard: P plus the LFOs, rounded (for the screen) */
static volatile int32_t S8[NP];                 /* as heard, Q8 and smoothed: the engine reads this (no zipper, fine LFO steps) */
/* 01 ENGINE: each engine's seven knobs (E1 .. E7): its name, its top, where it starts, how it reads */
enum { EF_NUM, EF_PCT, EF_EN, EF_ENV7, EF_ZHZ, EF_NP, EF_YRATE, EF_DEC, EF_MS16, EF_LHZ, EF_CH3 };
typedef struct { const char *name; uint8_t hi, def, fmt; const char *const *en; } eparam_t;
static const char *const EN_DUTY[] = {"OFF", "12.5%", "25%", "50%", "75%"};
static const char *const EN_DNS[] = {"OFF", "LONG", "SHORT"};
static const char *const EN_TRI[] = {"OFF", "NOTE", "OCT DN"};
static const char *const EN_NOUT[] = {"NES", "FAMICOM"};
static const char *const EN_P2[] = {"OFF", "DETUNE", "OCT UP", "5TH UP", "OCT DN"};
static const char *const EN_DWAV[] = {"OFF", "SAW", "TRI", "SINE", "PULSE", "BASS", "VOX", "BELL", "GRIT"};
static const char *const EN_WVOL[] = {"0%", "25%", "50%", "100%"};
static const char *const EN_YMIX[] = {"TONE", "NOISE", "TONE+NS", "BUZZER", "SYNCBUZ"};
static const char *const EN_YCHD[] = {"SINGLE", "UNISON", "OCTAVE", "FIFTH", "MAJOR", "MINOR", "SUS4", "DIM"};
static const char *const EN_YENV[] = {"OFF", "DECAY", "ATTACK", "SAW DN", "TRI", "DN HOLD", "SAW UP", "UP HOLD", "TRI UP"};
static const char *const EN_ALG[] = {"ALG 1", "ALG 2", "ALG 3", "ALG 4", "ALG 5", "ALG 6", "ALG 7", "ALG 8", "DAC PCM"};
static const char *const EN_RAT[] = {"1 1 1 1", "1 2 1 2", "1 3 1 1", "1 1 4 1", "2 1 7 1", "1 14 1 3", "1 5 9 13", ".5 1 2 4"};
static const char *const EN_SSG[] = {"OFF", "SAW DN", "DECAY", "TRI", "DN HOLD", "SAW UP", "UP HOLD", "TRI UP", "ATTACK"};
static const char *const EN_SRC[] = {"22kHz", "16kHz", "11kHz", "8kHz", "4kHz"};
static const char *const EN_BRR[] = {"CLEAN", "GRIT 1", "GRIT 2", "GRIT 3"};
static const char *const EN_FIR[] = {"NONE", "LOWPASS", "SMOOTH", "HIGHPASS", "BAND"};
static const char *const EN_FMS[] = {"OFF", "SINE", "SAW", "SQUARE", "NOISE", "SAMPLE"};
static const char *const EN_FMR[] = {"x0.5", "x1", "x1.5", "x2", "x3", "x4", "x5", "x7"};
static const char *const EN_DSP[] = {"OFF", "CHORUS", "FLANGER", "MULTITAP", "WATER"};
static const eparam_t EPD[NENG][7] = {
    {{"-", 0, 0, EF_NUM, 0}, {"-", 0, 0, EF_NUM, 0}, {"-", 0, 0, EF_NUM, 0}, {"-", 0, 0, EF_NUM, 0},
     {"-", 0, 0, EF_NUM, 0}, {"-", 0, 0, EF_NUM, 0}, {"-", 0, 0, EF_NUM, 0}},
    {{"MIXER", 4, 0, EF_EN, EN_YMIX}, {"NOISE", 31, 4, EF_NP, 0}, {"CHORD", 7, 0, EF_EN, EN_YCHD}, {"ENV", 8, 0, EF_EN, EN_YENV},
     {"E RATE", 100, 40, EF_YRATE, 0}, {"SID", 100, 0, EF_PCT, 0}, {"DIGI", 100, 0, EF_PCT, 0}},
    {{"ALGO", 8, 4, EF_EN, EN_ALG}, {"FDBK", 7, 3, EF_NUM, 0}, {"RATIO", 7, 1, EF_EN, EN_RAT}, {"MOD LVL", 100, 45, EF_PCT, 0},
     {"MOD DEC", 100, 40, EF_DEC, 0}, {"DT / CH3", 100, 0, EF_CH3, 0}, {"SSG-EG", 8, 0, EF_EN, EN_SSG}},
    {{"SRC RATE", 4, 1, EF_EN, EN_SRC}, {"BRR", 3, 1, EF_EN, EN_BRR}, {"PMON", 100, 0, EF_PCT, 0}, {"ECHO", 100, 30, EF_PCT, 0},
     {"E TIME", 15, 6, EF_MS16, 0}, {"E FDBK", 95, 40, EF_PCT, 0}, {"FIR", 4, 2, EF_EN, EN_FIR}},
    {{"FM SRC", 5, 1, EF_EN, EN_FMS}, {"DEPTH", 100, 20, EF_PCT, 0}, {"RATIO", 7, 1, EF_EN, EN_FMR}, {"LFO RATE", 100, 45, EF_LHZ, 0},
     {"PLFO", 100, 0, EF_PCT, 0}, {"ALFO", 100, 0, EF_PCT, 0}, {"DSP", 4, 1, EF_EN, EN_DSP}},
    {{"DUTY", 4, 3, EF_EN, EN_DUTY}, {"PULSE 2", 4, 0, EF_EN, EN_P2}, {"WAVE", 8, 0, EF_EN, EN_DWAV}, {"W VOL", 3, 3, EF_EN, EN_WVOL},
     {"NOISE", 2, 0, EF_EN, EN_DNS}, {"ENV", 14, 7, EF_ENV7, 0}, {"ZOMBIE", 100, 0, EF_ZHZ, 0}},
    {{"DUTY", 4, 3, EF_EN, EN_DUTY}, {"PULSE 2", 4, 0, EF_EN, EN_P2}, {"TRIANGLE", 2, 0, EF_EN, EN_TRI}, {"NOISE", 2, 0, EF_EN, EN_DNS},
     {"DECAY", 15, 0, EF_NUM, 0}, {"SWEEP", 14, 7, EF_ENV7, 0}, {"OUT", 1, 0, EF_EN, EN_NOUT}},
};
/* the YM2612's two ROMs (as decapped: Nuked-OPN2): a quarter sine as -log2 (Q8), and 2^x for its way back. An operator
 * adds its attenuation (Q8 octaves / 32: 0.094 dB) to the log, and the exp turns it into 13 bits and a sign */
static const uint16_t OPN_LOGSIN[256] = {
    2137, 1731, 1543, 1419, 1326, 1252, 1190, 1137, 1091, 1050, 1013, 979, 949, 920, 894, 869, 846, 825, 804, 785,
    767, 749, 732, 717, 701, 687, 672, 659, 646, 633, 621, 609, 598, 587, 576, 566, 556, 546, 536, 527, 518, 509,
    501, 492, 484, 476, 468, 461, 453, 446, 439, 432, 425, 418, 411, 405, 399, 392, 386, 380, 375, 369, 363, 358,
    352, 347, 341, 336, 331, 326, 321, 316, 311, 307, 302, 297, 293, 289, 284, 280, 276, 271, 267, 263, 259, 255,
    251, 248, 244, 240, 236, 233, 229, 226, 222, 219, 215, 212, 209, 205, 202, 199, 196, 193, 190, 187, 184, 181,
    178, 175, 172, 169, 167, 164, 161, 159, 156, 153, 151, 148, 146, 143, 141, 138, 136, 134, 131, 129, 127, 125,
    122, 120, 118, 116, 114, 112, 110, 108, 106, 104, 102, 100, 98, 96, 94, 92, 91, 89, 87, 85, 83, 82, 80, 78, 77,
    75, 74, 72, 70, 69, 67, 66, 64, 63, 62, 60, 59, 57, 56, 55, 53, 52, 51, 49, 48, 47, 46, 45, 43, 42, 41, 40, 39,
    38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 23, 22, 21, 20, 20, 19, 18, 17, 17, 16, 15, 15,
    14, 13, 13, 12, 12, 11, 10, 10, 9, 9, 8, 8, 7, 7, 7, 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 0, 0};
static const uint16_t OPN_EXP[256] = {
    0, 3, 6, 8, 11, 14, 17, 20, 22, 25, 28, 31, 34, 37, 40, 42, 45, 48, 51, 54, 57, 60, 63, 66, 69, 72, 75, 78, 81,
    84, 87, 90, 93, 96, 99, 102, 105, 108, 111, 114, 117, 120, 123, 126, 130, 133, 136, 139, 142, 145, 148, 152, 155,
    158, 161, 164, 168, 171, 174, 177, 181, 184, 187, 190, 194, 197, 200, 204, 207, 210, 214, 217, 220, 224, 227,
    231, 234, 237, 241, 244, 248, 251, 255, 258, 262, 265, 268, 272, 276, 279, 283, 286, 290, 293, 297, 300, 304,
    308, 311, 315, 318, 322, 326, 329, 333, 337, 340, 344, 348, 352, 355, 359, 363, 367, 370, 374, 378, 382, 385,
    389, 393, 397, 401, 405, 409, 412, 416, 420, 424, 428, 432, 436, 440, 444, 448, 452, 456, 460, 464, 468, 472,
    476, 480, 484, 488, 492, 496, 501, 505, 509, 513, 517, 521, 526, 530, 534, 538, 542, 547, 551, 555, 560, 564,
    568, 572, 577, 581, 585, 590, 594, 599, 603, 607, 612, 616, 621, 625, 630, 634, 639, 643, 648, 652, 657, 661,
    666, 670, 675, 680, 684, 689, 693, 698, 703, 708, 712, 717, 722, 726, 731, 736, 741, 745, 750, 755, 760, 765,
    770, 774, 779, 784, 789, 794, 799, 804, 809, 814, 819, 824, 829, 834, 839, 844, 849, 854, 859, 864, 869, 874,
    880, 885, 890, 895, 900, 906, 911, 916, 921, 927, 932, 937, 942, 948, 953, 959, 964, 969, 975, 980, 986, 991,
    996, 1002, 1007, 1013, 1018};
static const uint16_t SCSP_LFOF[32] = {17, 19, 23, 27, 34, 39, 45, 55, 68, 78, 92, 110, 139, 160, 187, 227, 287, 331, 392,
                                       479, 607, 718, 860, 1080, 1440, 1720, 2150, 2870, 4310, 5740, 8610, 17230};   /* (the SCSP's
                                                   32 LFO rates, cHz: LFOF) */
static const uint8_t OPN_CAR[9] = {8, 8, 8, 8, 10, 14, 14, 15, 0};   /* YM2612: each algorithm's carriers (bit k: operator k + 1) */
static const char *const ENG_HOST[NENG] = {"03 OSC + SAMPLE", "ATARI ST / MSX", "MEGA DRIVE", "SUPER NES", "SATURN", "GAME BOY", "NES / FAMICOM"};
#define ENG_G (P[P_ENG] < 0 ? 0 : P[P_ENG] >= NENG ? NENG - 1 : P[P_ENG])   /* (the engine, in range) */
static int32_t p_hi(uint32_t p)                 /* a knob's top: ENGINE's seven, as its engine says */
{
    if (p == P_ELFO && ENG_G != 2) return 0;    /* (CHIP LFO: the YM2612's only) */
    return p >= P_E1 && p <= P_E7 ? EPD[ENG_G][p - P_E1].hi : PD[p].hi;
}
static const char *pname(uint32_t p) { return p >= P_E1 && p <= P_E7 ? EPD[ENG_G][p - P_E1].name : p == P_ELFO && ENG_G != 2 ? "-" : PD[p].name; }
static int p_list(uint32_t p)                   /* a list of names (its knob: dots, one a choice) */
{
    if (p >= P_E1 && p <= P_E7) return EPD[ENG_G][p - P_E1].fmt == EF_EN;
    return PD[p].fmt == F_ENUM || PD[p].fmt == F_SLOT;
}
static uint8_t CONT[NP];                        /* a continuous parameter: smoothed (enums jump) */
#define NLOCKW 8u
static uint32_t locks[NLOCKW];                  /* (NP <= 256) bit p: locked (mutations and MORPH leave it alone) */
static int lock_get(uint32_t p) { return (int)(locks[p >> 5] >> (p & 31u) & 1u); }

/* The pages follow the work, one button a step: pick the ENGINE (the console the sound is made on), start from an
 * ASSET and make the source (HOME, ARP), shape it (ENV), colour it (EDIT), glue it (GLO), place it (FX), move it (LFO: what the game
 * drives), then vary it and deliver it (SEQ). The audio chain keeps its own order (see the audio). Each button holds its
 * pages one after the other (PAGE_GRP), so pressing it walks them in that order. */
enum { PG_CHIP, PG_ASSET, PG_SRC, PG_GRN, PG_LAB, PG_ENV, PG_RES, PG_DST, PG_EQ, PG_FLT, PG_OTT, PG_DLY, PG_REV,
       PG_LFO, PG_RTPC, PG_PAD, PG_VAR, PG_PHY, PG_BAT, NPAGE,
       PG_TRN = NPAGE, PG_SPC };                /* (not pages: the views of ENVELOPES D and MULTIBAND REVERB C) */
#define NO 255u                                 /* (an empty knob) */
static const uint8_t PAGE_P[NPAGE][4][4] = {    /* [module][A B C D][knob] */
    {{P_ENG, P_E1, P_E2, P_E3}, {P_E4, P_E5, P_E6, P_E7}, {P_EMIX, P_ERATE, P_EGRIT, P_ELFO}, {P_MSEL, P_MSTEP, P_MV0, P_MLV}},   /* (C: the
                                                   whole sound printed through the engine's own DAC, last in the chain;
                                                   D: the driver's macros at the machine's frame rate (K3, K4: the macro K1 names, at STEP).
                                                   ND07 has no chip: only A and D, as A and B) */
    {{P_ASSET, P_VARY, P_RECIPE, P_VOL}, {P_CPRE, NO, NO, NO}, {P_USER, NO, NO, NO}, {NO, NO, NO, NO}},   /* (VARY, HA KIND, OUT: here
                                                   too; B: a NEW SFX of a kind, on the engine) */
    {{P_MODE, P_WAVE, P_SLOT, P_BLEND}, {P_TUNE, P_COLOR, P_STR, P_RECM}, {P_SLOOP, P_LPOS, P_LLEN, P_LXF}, {P_VOICES, P_LPIT, P_LDET, P_LLVL}},
    {{P_GPOS, P_GSIZE, P_GDENS, P_GSPRAY}, {P_GREV, P_GMODE, P_GFRZ, P_RNDP}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_STOOL, P_SAMT, NO, NO}, {NO, NO, NO, NO}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_ATT, P_DEC, P_SUS, P_REL}, {P_GLIDE, P_VELO, P_PITCH, P_VOL}, {P_MATK, P_MDEC, P_MAMT, P_MTGT}, {P_TATK, P_TSUS, P_TTIME, P_TOUT}},
    {{P_ZMAT, P_ZPITCH, P_ZDEC, P_ZMIX}, {P_ZDAMP, P_ZSPRD, P_ZHIT, P_ZTRK}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_XDRV, P_XSHP, P_XBITS, P_XSR}, {P_XRING, P_XRMIX, P_XTONE, P_XMIX}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_EQLO, P_EQMID, P_EQHI, P_EQMF}, {P_EQLF, P_EQHF, P_EQQ, P_EQOUT}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_RFFREQ, P_RFRES, P_RFMODE, P_RFPOLE}, {P_RFDEP, P_RFRATE, P_RFSRC, P_RFDRV}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_ODEPTH, P_OTIME, P_OUP, P_ODOWN}, {P_OIN, P_OOUT, P_OSTYLE, P_OPOS}, {P_OLOW, P_OMID, P_OHIGH, P_OTHR}, {P_OXLO, P_OXHI, P_OSOLO, NO}},
    {{P_DTIME, P_DFB, P_DMIX, P_DROUTE}, {P_FRATE, P_FDEPTH, P_FREGEN, P_FMIX}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_RSIZE, P_RDEC, P_RPRE, P_RMIX}, {P_RLOW, P_RHIGH, P_RXLO, P_RXHI}, {P_SDIST, P_SOCCL, P_SPASS, P_SDOPP}, {NO, NO, NO, NO}},
    {{P_L1SHP, P_L1RATE, P_L1MIX, P_L1TGT}, {P_L2SHP, P_L2RATE, P_L2MIX, P_L2TGT}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_QINT, P_QSWP, P_QCRV, NO}, {P_Q1T, P_Q1A, P_Q2T, P_Q2A}, {P_Q3T, P_Q3A, NO, NO}, {NO, NO, NO, NO}},
    {{P_XTGT, P_XAMT, P_YTGT, P_YAMT}, {P_PADM, P_GEST, P_KVEL, P_KSENS}, {P_ATTGT, P_ATAMT, NO, NO}, {NO, NO, NO, NO}},
    {{P_VARY, P_VSEED, P_VKEYS, P_VLOCK}, {P_MORPH, P_HAAMT, P_EVOLVE, P_RECIPE}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_PMODE, P_PHITS, P_PTIME, P_PFALL}, {P_PPIT, P_PJIT, NO, NO}, {NO, NO, NO, NO}, {NO, NO, NO, NO}},
    {{P_BMODE, P_BCNT, P_BSPC, P_BGATE}, {P_TRATE, P_TPOOL, P_TORDER, NO}, {P_LMATCH, P_LTGT, NO, NO}, {NO, NO, NO, NO}},
};
static uint8_t NSUB[NPAGE];                     /* how many of A B C D a page has */
static uint32_t nsub(uint32_t m);
static uint32_t rsub(void);
static const char *const PAGE_NAME[NPAGE] = {"ENGINE", "ASSETS", "OSC & SAMPLE", "GRAIN ENGINE", "SAMPLE LAB", "ENVELOPES",
                                             "RESONATOR", "DESTROY", "3-BAND EQ", "RES MOD FILTER", "3-BAND SMASH",
                                             "DELAY + FLANGER", "MULTIBAND REVERB", "LFO 1 + 2", "RTPC", "CHAOS PAD + KEYS",
                                             "VARIATION + MORPH", "PHYSICS TRIGGER", "BATCH + FIRE TEST"};
#define NGRP 8
static const uint8_t GRP_BTN[NGRP] = {BTN_HOME, BTN_ARP, BTN_ENV, BTN_EDIT, BTN_GLO, BTN_FX, BTN_LFO, BTN_SEQ};
static const uint8_t PAGE_GRP[NPAGE] = {0, 0, 0, 1, 1, 2, 3, 3, 3, 3, 4, 5, 5, 6, 6, 6, 7, 7, 7};   /* the button each module is under */
static uint8_t PMOD[NP];                        /* the page of each parameter */
static uint8_t TGT[NP], NTGT;                   /* the mod targets (LFOs, pad, aftertouch): see NTGT_N */
/* 13 the CHAOS PAD (MIDI CC16 / 17 / 18) and the aftertouch (the keys, MIDI pressure): mod sources, 0..127 */
static volatile uint8_t pad_x = 64, pad_y = 64, pad_on, pad_held, at_keys, at_midi;

static uint32_t rng_main = 0x9E3779B9u, rng_isr = 0x6C8E9CF5u, rng_hit = 0x2545F491u;
static int32_t hit_rnd[2], amp_env15;           /* the LFO shapes HIT RND (each note's own values) and AMP ENV */
DSP uint32_t xrand(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static int32_t rnd_range(int32_t lo, int32_t hi) { return hi <= lo ? lo : lo + (int32_t)(xrand(&rng_main) % (uint32_t)(hi - lo + 1)); }
DSP int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
DSP int32_t absi(int32_t v) { return v < 0 ? -v : v; }
DSP int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }
