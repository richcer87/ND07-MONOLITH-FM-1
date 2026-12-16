# ND-07 // MONOLITH · FM-1

**A pocket sound-design station for game audio.** ND-07 // MONOLITH is custom firmware for the M-VAVE FM-1 that turns
the little synth into a creative tool for designing video game sound effects: impacts, lasers, UI blips, pickups,
whooshes, creatures, retro chip sounds. You build a sound, mutate it, vary it, and fire it off the way the game would.

[![Release](https://img.shields.io/github/v/release/richcer87/ND07-MONOLITH-FM-1?style=flat-square&color=a0f050&label=release)](https://github.com/richcer87/ND07-MONOLITH-FM-1/releases/latest)
[![Device](https://img.shields.io/badge/device-M--VAVE%20FM--1-8a5cf6?style=flat-square)](#install-and-update)
[![Made for](https://img.shields.io/badge/made%20for-game%20audio-f0a030?style=flat-square)](#what-it-does)
[![License](https://img.shields.io/badge/license-GPL--3.0--only-555?style=flat-square)](LICENSE)

<p align="center"><img src="assets/screens.png" alt="ND-07 screens: the six console sound chips, 3-BAND SMASH and the reverb" width="100%"></p>

**New here?** The [quick start](docs/QUICKSTART.md) gets you from a fresh install to a laser, a NES coin and twelve
game-ready variations in five minutes; there is a [one-page card](assets/quickstart.png) to keep next to the FM-1.

It is the hardware sibling of the ND-07 // MONOLITH workstation for REAPER, written in integer C for the FM-1's JieLi
AC79 chip (no FPU), and built on [Dinghy](https://github.com/zvenson/dinghy) by zvenson (USB, MIDI, updates, USB
rescue, screen and flash). GPL-3.0-only.

---

## What it does

- **19 pages in the order of the work.** Pick an engine, a starting asset, build the source, shape it, color it, place
  it in space, move it like the game would, then vary and deliver it.
- **Seven engines.** The ND07 synth engine (15 waves, 8 sample slots, grains, layers), or the sound chip of a console
  with its own arithmetic: **YM2149** (Atari ST / MSX), **YM2612** (Mega Drive), **SPC700** (Super NES),
  **SCSP** (Saturn), **DMG** (Game Boy) and **2A03** (NES). Band-limited pulses, the YM2612 ladder, the SNES Gaussian
  and echo, the NES nonlinear mixer and output filters.
- **19 game-audio assets** to start from (EXPLODE, IMPACT, LASER, WHOOSH, RISER, UI, PICKUP, MONSTER...) and
  **8 USER** slots for your own patches.
- **A full sound-design chain:** modal RESONATOR, TRANSIENT shaper, DESTROY, 3-band EQ, resonant filter,
  3-BAND SMASH (upward and downward multiband compression), delay + flanger, multiband reverb with SPACE (distance,
  occlusion, pass-by Doppler), and **PRINT**: the finished sound through the chip's own DAC.
- **Built for iteration:** ☢ **HAPPY ACCIDENT** mutations, parameter locks, 16 steps of UNDO, MORPH between two
  patches, seeded **VARIATION** on the keys, **PHYSICS** triggers (bounce, debris, scatter), **BATCH** renders and a
  FIRE TEST that plays your sound the way a game fires it.
- **A Web MIDI companion page** with a full-screen Chaos Pad for your phone, sample import from any audio file, and a
  backup of your session and USER patches.
- **A bridge to [ND-07 // MONOLITH for REAPER](https://richaudio.itch.io/nd-07-monolith)** over USB: whole sample
  banks both ways, the FM-1 as MONOLITH's controller (REMOTE), and the same patch on both sides (PATCH). See
  [With MONOLITH for REAPER](#with-monolith-for-reaper).

## Before you start

1. **Installing is at your own risk.** Hold **OCT−** while powering on to enter USB rescue; the
   [FM-1 Firmware Hub](https://thefirmwarehub.com) takes you back to the official firmware.
2. **ND-07 may overwrite what another custom firmware saved in flash** (sessions, samples). Install it over the
   official firmware.
3. **You start on 01 ENGINE.** Group buttons: **one tap** = the module's next knob set (A → B → C → D → A);
   **two quick taps** (< 300 ms) = the group's next module.
4. **Hold SEL** for each control's second job (lock, UNDO, theme...). **Tap SEL** for the page's own action; the
   footer always names it.
5. **SAVE** stores the session. On **02 ASSETS C** it stores the patch in the chosen USER slot.
6. **Clean start:** the factory values are dry (no filter, 3-BAND SMASH, delay or reverb). **SEL + OCT− twice** (within 1 s) =
   CLEAN ALL; UNDO brings it back. **FACTORY RESET** = power on with SEL held for 2 s. Your USER patches and samples
   stay.
7. **The SNES and Saturn engines have no oscillators.** They play the SAMPLE of 03 at each key, and **LOOP** (03 C)
   decides whether a note holds. Picked from the default PUNCH, they start on VOX AH (SNES, held) and BELL (Saturn).
8. **One voice, no audio input.** YM2149, DMG and 2A03 spread held keys over their channels as chords. Recording means
   resampling the FM-1's own output, or importing a file through the web page.
9. **Two hidden pages** (RTPC and CHAOS PAD): **SEL + LFO** shows them.

## Install and update

**The easiest way: the installer page** (Chrome or Edge, nothing to install):
`https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html`

1. Connect the FM-1 over USB and press **Connect FM-1**.
2. The page offers the **stable release** (pick it) and the **latest build of `main`** (newer, less tested). You can
   also drop any ND-07 `.fwsc` on it, for example one from [Releases](https://github.com/richcer87/ND07-MONOLITH-FM-1/releases).
3. Press **Install**. It takes about a minute and the FM-1 restarts by itself. If anything is interrupted, reconnect
   and press Install again: it finishes the write that was left half done.

**On Windows, with a double click:** `tools/ND07-Update.cmd` (next to `tools/fm1_install.py`) downloads the stable
release and installs it; drop a `.fwsc` on it to install that one. It needs Python 3 (it installs `mido` and
`python-rtmidi` the first time). By hand: `py tools\fm1_install.py nd07.fwsc`.

**Emulator:** [joakimeriksson.github.io/fm1-emu](https://joakimeriksson.github.io/fm1-emu/) opens a `.fwsc` without
the device.

**FM-1 Firmware Hub:** for going back to the official firmware and for publishing ND-07 to others. How releases and
updates are made: [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## The workflow

Each group button is a step of the work. **SELECT** walks through all 19 pages. You start on **01 ENGINE**: first what
makes the sound, then the asset or the synth.

| Step | Button | Pages |
| --- | --- | --- |
| Engine, starting point and source | **HOME** | 01 ENGINE · 02 ASSETS · 03 OSC & SAMPLE |
| Material | **ARP** | 04 GRAIN ENGINE · 05 SAMPLE LAB |
| Shape | **ENV** | 06 ENVELOPES (D: TRANSIENT) |
| Color | **EDIT** | 07 RESONATOR · 08 DESTROY · 09 3-BAND EQ · 10 RES MOD FILTER |
| Glue | **GLO** | 11 3-BAND SMASH |
| Place | **FX** | 12 DELAY + FLANGER · 13 MULTIBAND REVERB (C: SPACE) |
| Move (what the game controls) | **LFO** | 14 LFO 1 + 2 |
| Vary and deliver | **SEQ** | 15 VARIATION + MORPH · 16 PHYSICS TRIGGER · 17 BATCH + FIRE TEST |

| # | Page | Knobs A | Knobs B (C, D) |
| --- | --- | --- | --- |
| 01 | **ENGINE** | ENGINE and the engine's first three | B: the engine's other four · C: PRINT, RATE, GRIT · D (the driver macros): MACRO, STEP, the value, LENGTH (with ND07 only A and the macros, as B) |
| 02 | **ASSETS** | ASSET, VARY, HA KIND, OUT | B: PRESET (SEL: a NEW SFX of that kind on the engine) · C: USER (8 patches of your own: SAVE stores, SEL loads) |
| 03 | OSC & SAMPLE | SOURCE, WAVE (15 waves), SAMPLE, BLEND | B: TUNE, COLOR, STRETCH, REC · C: LOOP, L POS, L LEN, XFADE · D: VOICES, L PITCH, DETUNE, L LEVEL |
| 04 | GRAIN ENGINE | POS, SIZE, DENS, SPRAY | REVERSE, GRAIN, FREEZE, RND PIT |
| 05 | SAMPLE LAB | TOOL, AMOUNT | — |
| 06 | ENVELOPES | ATTACK, DECAY, SUSTAIN, RELEASE | B: GLIDE, VELO, PITCH, OUT · C: M ATK, M DEC, M AMT, M TGT · D (TRANSIENT): ATTACK, SUSTAIN, TIME, OUT |
| 07 | RESONATOR | BODY, PITCH, DECAY, RES MIX | DAMP, SPREAD, HIT POS, KEY TRK |
| 08 | DESTROY | DRIVE, SHAPE, BITS, RATE | RING HZ, RING MIX, TONE, MIX |
| 09 | **3-BAND EQ** | LOW, MID, HIGH (±15 dB), MID HZ | LOW HZ, HIGH HZ, MID Q, OUT |
| 10 | RES MOD FILTER | FREQ, RES, MODE, SLOPE | DEPTH, RATE, MOD SRC, ANALOG |
| 11 | 3-BAND SMASH | A: DEPTH, TIME, UP, DOWN · B: IN, OUT, STYLE, PLACE | C: LOW, MID, HIGH, THRESH · D: X-LO, X-HI, SOLO |
| 12 | DELAY + FLANGER | TIME, FDBK, DLY MIX, ROUTE | RATE, DEPTH, REGEN, FLG MIX |
| 13 | MULTIBAND REVERB | SIZE, DECAY, PRE-DLY, REV MIX | B: LOW x, HIGH x, X-LO, X-HI · C (SPACE): DIST, OCCLUDE, PASS-BY, DOPPLER |
| 14 | LFO 1 + 2 | SHAPE, RATE, MIX, TARGET (LFO 1) | SHAPE, RATE, MIX, TARGET (LFO 2) |
| 15 | VARIATION + MORPH | VARY, SEED, KEYS, RESEED | MORPH, HA AMT, EVOLVE, HA KIND |
| 16 | PHYSICS TRIGGER | TRIGGER, HITS, TIME, FALL | PITCH, JITTER |
| 17 | BATCH + FIRE TEST | BATCH, COUNT, SPACE, GATE | B: RATE, POOL, ORDER · C: MATCH, TARGET |

The signal chain (mono): ENGINE (03's source or a chip) × ENV → RESONATOR → TRANSIENT → DESTROY → EQ → FILTER →
SMASH (PRE) → DELAY + FLANGER → REVERB → SMASH (POST) → PRINT → SPACE → limiter → out.

Every engine, PRINT, the macros and every screen in detail: [docs/MODULES.md](docs/MODULES.md).

## Panel

One rule: **each control does its own job; with SEL held it does its second job, the same on every page.** A tap of
SEL is the page's action (the footer names it). Hold SEL without touching anything and the footer cycles through the
second jobs; releasing does nothing.

| Control | Alone | With SEL held |
| --- | --- | --- |
| Group buttons | one tap: the module's next knob set (A→B→C→D→A); two quick taps (< 300 ms): the group's next module | (the same) |
| **SELECT** | previous / next page (all 19) | the page's knob set A B C D |
| **K1..K4** | the page's parameters | lock / unlock that parameter |
| **ALGORITHM** | oscillator wave | theme (07 ACID, 01 TEST, 02 PROD...) |
| **PRESETS** | sample slot | previous / next asset: loaded and played (from any page) |
| **PLAY** | a held C4 | **STOP ALL**: stops BATCH, FIRE TEST, PHYSICS, the RTPC sweep and every note |
| **REC** | ☢ HAPPY ACCIDENT (within the HA KIND family) | **UNDO** |
| **SAVE** | save the session (with A and B, and the recorded sample); on **02 ASSETS C**, save the patch to the chosen USER | clear all locks |
| **OCT− / OCT+** | octave | **RESET** / **RANDOMIZE** the page's module (on ASSETS: a random asset). **OCT−** again within 1 s: **CLEAN ALL**, every parameter of every page to its factory value, locked or not; the sample slot, theme, locks and A / B stay, and an **UNDO** brings it all back |
| Keys **F3..G5** | play (hold = sustained note, monophonic, last note wins, legato glide) | |
| **SEL (tap)** | the page's action: **02 ASSETS** A: load and play the asset, B: NEW SFX (a new sound of the PRESET on the engine), C: load the chosen USER · **03** REC ARM / STOP · **05** apply the tool · **13** C: play a pass-by · **15** A: new seed, B: store A, then B · **16** play the pattern · **17** BATCH (A, C) or FIRE TEST (B) / stop · the rest: randomize the module (locks respected) | |

**FACTORY RESET:** power on the FM-1 with **SEL** pressed (or press it within the first 3 s) and hold it for 2 s: the
screen says HOLD SEL: FACTORY RESET, then FACTORY RESET. Everything as freshly installed: every parameter at its
factory value (theme, slot and hidden pages too), no locks, no A / B or gesture, on page 01, saved as the session.
Recorded samples and USER patches stay (a slot gets its factory sound back with **05 SAMPLE LAB → FACTORY**). Releasing
SEL early, or pressing another button, cancels it.

| Input | |
| --- | --- |
| **MIDI in** | notes with velocity, pitch bend ±2, CC1 = LFO 1 MIX, **CC11 = MORPH**, CC74 = filter FREQ, **CC16 / CC17 / CC18 = pad X / Y / play**, **CC19 = arm gesture recording**, channel and poly pressure = aftertouch, CC123 = all notes off |
| **SysEx** | `F0 7D 4E 37 cmd … F7`: samples from `web/index.html` (HELLO, BEGIN slot length, DATA μ-law in 7 bits, END save) and back (LEN: length and name of the active slot; READ pos: 128 16-bit samples; SLOT n: make slot n the active one, to read a whole bank; REMOTE 1/0: the FM-1 as ND-07 // MONOLITH's controller; PSET / PREAD: knobs one by one, for MONOLITH's PATCH; see the changelog), and the page's backup (PGET / PPUT: the session and the USER patches) |

## The web page: Chaos Pad, samples and backup

`web/index.html` (Web MIDI, nothing to install) has three parts. **BACKUP** saves your session (as it is on the FM-1,
with A / B and the locks) and your 8 USER patches to a `.nd07` file, and restores them (session only, USER only, or
both; an empty USER in the file erases nothing). **CHAOS PAD**: a full-screen XY pad, a pressure strip and a 13-note
keyboard with velocity by where you touch. **SAMPLES**: drop any audio file; it is converted to mono 22.05 kHz, you
hear it exactly as it will sound, and it goes into one of the 8 slots over SysEx. The pad and the strip only move
parameters while the CHAOS PAD page is shown (see [Hidden pages](#hidden-pages)).

| | How |
| --- | --- |
| **Android** (best) | USB-C to USB-C cable (or OTG adapter) from the phone to the FM-1. Open the page in **Chrome**, CONNECT, allow MIDI. The XY pad, pressure strip, keyboard and ● GESTURE work with your finger; ⛶ = full screen. |
| **Computer** | Chrome or Edge (Windows, Mac, Linux), a regular USB cable. |
| **iPhone / iPad** | Safari has no Web MIDI. Use a MIDI app with an XY pad (TouchOSC, Lemur, MIDI Designer...) through a USB adapter and send CC16, CC17 and CC18. |
| **Wireless** | The FM-1 has no usable Bluetooth or Wi-Fi in this firmware. You can bounce through a computer: phone → (Wi-Fi, e.g. TouchOSC) → computer → USB → FM-1. |

The page needs **https** or **localhost** (a browser rule for MIDI): to try it locally, run `python3 -m http.server`
and open `localhost`. Publishing it: [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## With MONOLITH for REAPER

[ND-07 // MONOLITH](https://richaudio.itch.io/nd-07-monolith) is the same idea as a REAPER workstation: 32 pads,
a seven-module chain, HAPPY ACCIDENT, UCS naming and export for Wwise and FMOD. The **Full edition** has an
**FM-1 BRIDGE** panel that talks to this firmware over the same USB cable, so the FM-1 becomes the hands-on half of
the workstation:

| In MONOLITH's FM-1 BRIDGE | What happens |
| --- | --- |
| **Banks, FM-1 → REAPER** | the 8 sample slots of the FM-1 land on 8 of MONOLITH's pads: design on the hardware, finish and export in REAPER |
| **Banks, REAPER → FM-1** | 8 pads go to the 8 slots: take your REAPER sounds to the FM-1 and play them through the chips and the chain |
| **REMOTE** | the FM-1 is MONOLITH's controller: C4–C5 (white keys) trigger pads 1–8, F3–B3 pick banks 1–4, K1–K4 move the open module's knobs, SELECT picks the knob set, REC is HAPPY ACCIDENT, PLAY triggers. With **SEL** held every control does its usual FM-1 job. The screen says REMOTE: MONOLITH |
| **SEND PATCH / GET PATCH** | the same sound on both sides: the pad's dry sample and the knobs both share (envelope, pitch, stretch, filter, grains, the multiband, the transient shaper, output), either way. One UNDO on the FM-1 takes a patch back |

How to use it: connect the FM-1 over USB, open MONOLITH in REAPER and its **FM-1 BRIDGE** panel. Close other
programs that hold the FM-1's MIDI port (the web page, the installer). REMOTE ends by itself 3 seconds after
MONOLITH closes or the cable comes out; nothing on the FM-1 changes until you use the bridge. The protocol is open
(SysEx `F0 7D 4E 37 …`, see the table in [Panel](#panel) and the changelog).

## Your own factory samples

Put `01_NAME.wav` … `08_NAME.wav` in `samples/` (any rate, mono or stereo, 8/16/24-bit PCM; NAME up to 8 letters),
run `python3 tools/gen_samples.py` and push. They are converted to 22.05 kHz 16-bit, up to 1.48 s, and packed without
loss (the script checks they unpack to the same samples). Pitched sounds should sit on C4. The current ones are
synthesized, and their WAVs are in `samples/` to listen to: **PUNCH**, METAL, ZAP, GLITCH, **SWORD**, VOX AH, BELL and
DRONE.

A slot holding a sample of your own (recorded or imported) covers the factory one until you restore it with
**05 SAMPLE LAB → FACTORY**.

## Limits of this version

- **Monophonic:** one voice (YM2149, DMG and 2A03 spread held keys over their channels as chords). Polyphony would
  multiply the CPU cost; a 2–4 voice paraphonic mode may come later.
- **The FM-1 has no audio input:** recording means resampling its own output, or uploading a file with
  `web/index.html`.
- **One core:** the AC791N has two; the engine fits in one (worst case ~1790 instructions per sample).
- Samples at 22.05 kHz; your recordings are stored in flash as 8-bit μ-law (1.48 s per slot). The factory ones are
  16-bit, packed without loss.
- BATCH is timed from the main loop: each hit's start can move by a few milliseconds (the silence trimming is
  unaffected).

## Hidden pages

Two pages are hidden: **RTPC** (a game parameter, swept or by hand, over three targets with a curve) and
**CHAOS PAD + KEYS** (the XY pad over MIDI, key velocity, aftertouch and a recorded gesture). **SEL + LFO** shows them
and hides them again; the session remembers. While hidden they do nothing (the pad, the gesture, aftertouch and RTPC
stop moving parameters); when shown, they sit on the LFO button as 15 and 16, and the SEQ pages move to 17–19.

## Documentation

| Document | What's in it |
| --- | --- |
| [docs/QUICKSTART.md](docs/QUICKSTART.md) | getting around and three recipes, the fastest way in ([printable card](assets/quickstart.png)) |
| [docs/MODULES.md](docs/MODULES.md) | every engine (ENGINE A to D), PRINT, the macros, 02 ASSETS B and C, and what each screen draws |
| [docs/CHIPS.md](docs/CHIPS.md) | what makes each console chip sound the way it does, what ND-07 does and where the numbers come from |
| [docs/RECORDING.md](docs/RECORDING.md) | how to record the FM-1 and compare it with the simulator or the real chips |
| [CHANGELOG.md](CHANGELOG.md) · [docs/HISTORY.md](docs/HISTORY.md) | what changed in 1.0, and the development history before it |
| [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) | building and testing, the code, the chip's rules, CPU and publishing |
| [docs/dinghy/](docs/dinghy/DINGHY.md) | the Dinghy platform: API, chip rules, SMK-37 and making your own firmware |

## Feedback

Found a bug, or missing something for your sound design? [Open an issue](https://github.com/richcer87/ND07-MONOLITH-FM-1/issues/new/choose):
there is a short form for each. If ND-07 is useful to you, a rating on the
[FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/nd07monolith/) helps other sound designers find it.

## Credits

Built on [Dinghy](https://github.com/zvenson/dinghy) by zvenson. The installer page uses the SLOOP update protocol by
Leo Kuroshita (GPL-3.0). Chip behavior follows the documentation and the measurement-based emulators listed in
[docs/CHIPS.md](docs/CHIPS.md). ND-07 // MONOLITH by Ricardo Cervantes, GPL-3.0-only.
