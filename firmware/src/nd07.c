/* SPDX-License-Identifier: GPL-3.0-only */
/* ND-07 // MONOLITH for the M-VAVE FM-1: a sampler and synth for game-audio sound effects.
 * The REAPER workstation (Lua ReaImGui + JSFX) rebuilt for the FM-1 in integer C (JieLi AC79: no FPU, no libgcc).
 *
 * 19 pages, in the order of the work; the eight buttons each hold one step of it:
 *   HOME  01 ENGINE           what makes the voice: ND07 (02's oscillators and samples) or a console's chip, YM2149,
 *                             YM2612, SPC700, SCSP, DMG, 2A03 (A, B: its own knobs; held keys: a chord, a key a
 *                             channel); C: PRINT, the whole result through a chip's DAC; D: the driver's macros at
 *                             the machine's own frame (VOL, PITCH, TIMBRE, SWEEP)
 *         02 ASSETS           19 starting points (EXPLODE ... SYNTH): a whole patch on the engine, loaded and played;
 *                             B: a NEW SFX of a kind (COIN, JUMP, LASER ...) for the engine
 *         03 OSC & SAMPLE     15 waves (PolyBLEP, CHIP voices, SHEPARD) and 8 sample slots; OSC, SAMPLE or a blend;
 *                             loop / sustain points, up to 3 layered voices; record your own into a slot
 *   ARP   04 GRAIN ENGINE     grains on the sample: position, size, density, spray, reverse, freeze
 *         05 SAMPLE LAB       reverse, crop, fades, half / double speed, normalize, revert, factory sound
 *   ENV   06 ENVELOPES        ADSR, glide, velocity, pitch, out; a modulation envelope to any target; D: TRANSIENT,
 *                             attack and sustain boost / cut
 *   EDIT  07 RESONATOR        6 modes: METAL GLASS WOOD STRING BELL DRUM TUBE
 *         08 DESTROY          drive (SOFT HARD FOLD RECTIFY), bits, rate, ring mod, tone
 *         09 3-BAND EQ        a low shelf, a bell, a high shelf (SVF), each band's Hz, the bell's Q, out
 *         10 RES MOD FILTER   ZDF SVF 12 / 24 dB, LP BP HP NOTCH, moved by envelope, LFO, S&H or the amp envelope
 *   GLO   11 OTT MULTIBAND    three-band up / down compression (the OTT preset), before or after the effects
 *   FX    12 DELAY + FLANGER  1 s delay and a flanger, four routings
 *         13 MULTIBAND REVERB a 4-line FDN with separate LOW / MID / HIGH decay; C: SPACE, distance, occlusion, a
 *                             pass-by with Doppler
 *   LFO   14 LFO 1 + 2        shape, rate, mix and any target
 *         (RTPC, CHAOS PAD + KEYS: out of sight until SEL + LFO; then 15 and 16, and the rest one further on)
 *   SEQ   15 VARIATION + MORPH a seed of variations on the keys; two patches and a MORPH between them
 *         16 PHYSICS TRIGGER  one key, many hits: BOUNCE DEBRIS ROLL STUTTER SCATTER
 *         17 BATCH + FIRE TEST a run of varied hits to record, or fired as a game would, level matched
 *   Also: HAPPY ACCIDENT, parameter locks, 16 undo steps, 5 themes (EVA-01 by default), the session in flash.
 *
 * The chain (mono): ENGINE (02's source or a chip) x ENV > RESONATOR > TRANSIENT > DESTROY > EQ > FILTER > OTT (pre) > DELAY
 * + FLANGER > REVERB > OTT (post) > PRINT > SPACE > limiter > out. A module at rest costs nothing; after about a
 * second of silence the whole chain sleeps. It runs in 64-sample blocks; the heavy stages run from RAM (.ram_text)
 * and call nothing.
 *
 * The panel follows one rule: a control alone does its job; with SEL held it does its second job, the same on
 * every page.
 *   HOME ARP ENV EDIT GLO FX LFO SEQ  a step of the work; a tap: the module's next knob set (A B C D, round);
 *                two quick taps: the group's next module
 *   SEL + LFO    (not on the help: RTPC and the CHAOS PAD shown, or hidden again; the session keeps it)
 *   SELECT       previous / next page              SEL + SELECT      the knob set
 *   K1..K4       the page's parameters             SEL + K           lock / unlock
 *   ALGORITHM    oscillator wave                   SEL + ALGORITHM   the theme
 *   PRESETS      sample slot                       SEL + PRESETS     the next asset, loaded and played
 *   PLAY         a held C4                         SEL + PLAY        stop everything
 *   REC          HAPPY ACCIDENT                    SEL + REC         undo
 *   SAVE         the session into flash            SEL + SAVE        clear all locks
 *   OCT- / OCT+  the octave                        SEL + OCT- / +    reset / randomize this page
 *   SEL tap      the page's own action (the footer names it); SEL held: the second jobs, one by one, on the footer
 *   MIDI in      notes with velocity, pitch bend +-2, CC1 LFO 1 mix, CC11 MORPH, CC74 filter, CC16/17/18 the pad,
 *                CC19 arm the gesture, CC123 all notes off, channel and key pressure
 *
 * Every parameter reaches the engine in Q8, glided over ~6 ms (S8), so knobs and LFOs move without steps.
 * Integer only, no 64-bit division (docs/dinghy/RULES.md). Tables: tools/gen_nd07_tables.py; samples: tools/gen_samples.py */

#define APP_NAME "ND-07"
#define STORE_MAGIC 0x3730444Eu                 /* "ND07" */
#define CV_MAX (240u * 112u)
#if !defined(BOARD_SMK37) || !BOARD_SMK37
#define SLOT_SECT 8u                            /* 32 KiB sample slots: 1.48 s at 22.05 kHz mu-law */
#endif
#include <stdint.h>
static void app_idle(void);
#define LCD_IDLE app_idle
#if !defined(DINGHY_HOST) && !(defined(BOARD_SMK37) && BOARD_SMK37)
#define FM1_ANALOG 1                            /* the key velocity (fm1_input.h; nd07_sense.h): sampled only while KEY VEL is on */
static void sense_sample(uint32_t col, uint32_t rowbit, uint32_t v, uint32_t driven);
static int sense_drive(uint32_t col, uint32_t rowbit);
static int sense_led_ok(uint32_t col, uint32_t rowbit);
#define FM1_INPUT_ANALOG(col, rowbit, v, driven) sense_sample(col, rowbit, v, driven)
#define FM1_INPUT_DRIVE(col, rowbit) sense_drive(col, rowbit)
#define FM1_INPUT_LED_OK(col, rowbit) sense_led_ok(col, rowbit)
#endif
static int app_sysex(const uint8_t *p, uint32_t n);
#define APP_SYSEX app_sysex                     /* the web page's samples and backup (web/index.html), before the updater sees them */
#define APP_GOTO app_goto                       /* (the host tests' "page P S") */
static void app_ota_show(uint32_t step, int32_t code);
#define APP_OTA_SHOW app_ota_show                /* the update's own screen (platform.c: ota_show) */
#include "platform.c"
#include "nd07_sense.h"
#include "nd07_tables.h"
#include "nd07_samples.h"

/* The audio engine runs from RAM (.ram_text): no fetches through the XIP flash cache in the hot loop. Code there may
 * call nothing (tools/build.py checks it), so every DSP helper is forced inline into the one RAM function, dsp_block. */
#define DSP static inline __attribute__((always_inline))
#ifdef DINGHY_HOST
#define DSP_RAM static __attribute__((noinline))
#else
#define DSP_RAM static __attribute__((section(".ram_text"), noinline, used))
#endif
/* Flash code (XIP, 0x02xxxxxx) cannot call RAM code (0x01C0xxxx) directly: it is beyond the 23-bit jump range
 * (the linker: "relocation truncated to fit: R_PI32V2_LONG_JUMP_23M2"). RAM_CALL goes through a pointer the compiler
 * cannot fold back into a direct call (as fm1_flash.h's FL_FAR); on the host it is a plain call. */
#ifdef DINGHY_HOST
#define RAM_CALL(fn) fn
#else
static inline void *ram_far(void *p) { void *volatile q = p; return q; }
#define RAM_CALL(fn) ((__typeof__(&fn))ram_far((void *)&fn))
#endif

#define DLY_N 44100u                            /* 1 s */
#define FLG_N 1024u
#define PRE_N 4096u                             /* the reverb runs at 22.05 kHz: 100 ms is 2205 */
#define RV_N 4096u                              /* an FDN line's ring (the longest line: 2393) */
#define SMP_MAX (SLOT_MAX - 4u)
#define ONE16 65536u
#define ENV_MAX (32767 << 8)

typedef struct { uint32_t len; uint8_t d[SMP_MAX]; } smprec_t;
_Static_assert(sizeof(smprec_t) <= SLOT_MAX, "a sample record fills one flash slot at most");
static int16_t dly_buf[DLY_N] __attribute__((section(".pool")));
static int16_t flg_buf[FLG_N] __attribute__((section(".pool")));
static int16_t rv_pre[PRE_N] __attribute__((section(".pool")));
static int16_t rv_line[4][RV_N] __attribute__((section(".pool")));
static int16_t rv_ap1[128] __attribute__((section(".pool")));
static int16_t rv_ap2[256] __attribute__((section(".pool")));
static int16_t smp16[SMP_MAX] __attribute__((section(".pool")));   /* the active slot when it holds a recording: 16-bit */
#define DSP_N 4096u                              /* the SCSP engine's DSP line (chorus, flanger, taps): 93 ms */
static int16_t dsp_buf[DSP_N] __attribute__((section(".pool")));
#define EM_N 16384u                             /* the SPC700 engine's echo line: 512 ms at its 32 kHz */
static int16_t em_buf[EM_N] __attribute__((section(".pool")));
static smprec_t rec __attribute__((section(".pool")));       /* the recorder, and the flash staging (8-bit mu-law) */

/* The rest, in order (one translation unit, as before: firmware/src/nd07/) */
#include "nd07/params.c"                /* the parameters: their ranges, labels and pages; the engine's view of them (Q8) */
#include "nd07/coef.c"                  /* the DSP helpers, the sample bank, the coefficients (k_update, from E) */
#include "nd07/voice.c"                 /* the LFOs, the voice: the oscillators, the sample, the grains and the effects, sample by sample */
#include "nd07/chips.c"                 /* 01 ENGINE: the consoles' sound chips, one voice each */
#include "nd07/chain.c"                 /* the chain block by block (stage_src .. stage_out), PRINT, the audio interrupt */
#include "nd07/actions.c"               /* notes, and what the controls do: pages, assets, recipes, the sample lab, undo, locks */
#include "nd07/screen.c"                /* the screen: the header, the CRT, the motion layer and its kit */
#include "nd07/screen_parts.c"          /* the solids, the chips at work, the update and the start screens */
#include "nd07/draw.c"                  /* each page drawn (draw_vis), the knobs, the footer */
#include "nd07/session.c"               /* the session in flash, the input, the main loop */
