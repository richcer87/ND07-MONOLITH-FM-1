# ND-07 // MONOLITH · FM-1 · Changelog

## 1.0.1: names of its own

- **11 3-BAND SMASH:** the multiband compressor's new name (it was OTT MULTIBAND); its STYLE with deep upward and
  downward on all three bands is now **SMASH**. The page, its screen, its knobs and its sound are the same.
- **Theme 07 ACID:** the purple-and-lime theme's new name (it was EVA-01). Same colours and fonts.
- ND-07 uses no product names of other companies for its own modules or themes. The consoles' names stay where they
  say which sound chip an engine follows.
- Sessions, USER patches and backups load as they are (they keep numbers, not names). Sound unchanged, byte for byte.

## 1.0: first public release

The first public release, out together with [ND-07 // MONOLITH 1.0 for REAPER](https://richaudio.itch.io/nd-07-monolith).
Internally it is build 2.0: the numbers below (0.4 to 1.9.9.12) are the development history, kept as it was.

- **A pocket sound-design station for game audio** on the M-VAVE FM-1: 19 pages in the order of the work, from the
  engine to VARIATION, PHYSICS, BATCH and FIRE TEST.
- **Seven engines:** the ND07 synth and the sound chips of six consoles (YM2149, YM2612, SPC700, SCSP, DMG, 2A03), each
  with its own arithmetic, band-limited pulses and its DAC on PRINT.
- **The FM-1 BRIDGE** with MONOLITH for REAPER (Full edition): sample banks both ways, REMOTE (the FM-1 as its
  controller) and PATCH (the same sound on both sides). See [With MONOLITH for REAPER](README.md#with-monolith-for-reaper).
- **Install:** the installer page offers the stable release first and the latest build of `main` second; the Windows
  installer downloads the stable release. Each release is on GitHub Releases with its SHA-256 sums and a build
  attestation.
- **Polish since 1.9.9.12:** the web page and the installer page fully in English (the backup downloads as
  `ND07_backup_….nd07`); the parameter glide skips the parameters already where they go, about a third less work in that
  block every 64 samples; sound and screens unchanged, byte for byte, in all 32 test scripts.
- Sessions, USER patches and samples from the development builds load as they are.

## Development history

Builds before the public release, newest first. Earlier still (0.4 to 1.8): [docs/HISTORY.md](docs/HISTORY.md).

### v1.9.9.12: PATCH, the same sound in MONOLITH and on the FM-1

- **PSET (SysEx command 14)** sets knobs one by one: a flags byte (1: the first message of a patch, one undo step for all of it; 2: the last, the screen says PATCH: MONOLITH), then 5 bytes per knob (index in 2 x 7 bits, value + 32768 in 3 x 7 bits). Each value is clamped to the knob's range. SAMPLE, THEME, the USER pick and the secret page are left alone. The answer carries how many knobs were taken.
- **PREAD (SysEx command 15)** reads knobs back: up to 64 indexes (2 x 7 bits each), answered as 3 x 7 bits per value (value + 32768).
- ND-07 // MONOLITH for REAPER (1.0, Full edition) uses them in its FM-1 BRIDGE: **SEND PATCH** puts the pad's dry sample in a slot and sets the knobs both share (envelope, pitch, stretch, the resonant filter, grains, the multiband, the transient shaper, the output); **GET PATCH** brings those knobs, and the active slot when the FM-1 plays a sample, back into MONOLITH.
- New host test `tests/scripts/patch.txt`. Sound and screens are unchanged; the start screen reads v1.9.9.12.

### v1.9.9.11: REMOTE, the FM-1 as ND-07 // MONOLITH's controller

- **REMOTE (SysEx command 13):** while ND-07 // MONOLITH for REAPER (1.0, Full edition) has its FM-1 BRIDGE in REMOTE, it sends `F0 7D 4E 37 0D 01 F7` about once a second, and the FM-1 becomes its controller over USB:
  - **Keys** go out as notes on channel 1, with velocity, and do not play the FM-1's own engine. In MONOLITH, C4 to C5 (white keys) trigger pads 1–8, and F3 to B3 (white keys) pick banks 1–4.
  - **K1–K4** go out as CC 20–23 and **SELECT** as CC 25, relative (64 + steps): K1–K4 move the four knobs of the knob set chosen in MONOLITH, SELECT picks the set.
  - **REC** goes out as CC 24 (MONOLITH's HAPPY ACCIDENT) and **PLAY** as CC 26 (MONOLITH's trigger).
  - With **SEL** held, every control does its usual FM-1 job.
- **Back to normal:** `REMOTE 0`, or 3 seconds without `REMOTE 1` (MONOLITH closed, the cable out), gives everything back. The screen says REMOTE: MONOLITH and REMOTE OFF.
- New host test `tests/scripts/remote.txt`. Without REMOTE, sound and screens are unchanged, byte for byte; the start screen reads v1.9.9.11.

### v1.9.9.10: a whole bank over SysEx

- **SLOT (SysEx command 12):** `F0 7D 4E 37 0C slot F7` makes that sample slot the active one, as turning SAMPLE would, and answers with its length. After it, LEN and READ read that slot. A computer can now read all 8 slots in one go: ND-07 // MONOLITH for REAPER (1.0, Full edition) uses it in its FM-1 BRIDGE to bring a whole FM-1 bank into its pads, and to send its 8 pads to the 8 slots.
- While the FM-1 is recording or receiving a sample, SLOT answers "busy" (status 1) and changes nothing.
- New host test `tests/scripts/bank.txt`: factory slots 1 and 5 and an imported slot 6 read back through SLOT, LEN and READ. Sound and screens are unchanged; the version on the start screen reads 1.9.9.10.

### v1.9.9.9: English

- **The whole repository in English:** README, changelog, history, the module and chip references, recording and
  development guides, the web page, the installer page and the Windows installer.
- **README:** what the firmware does as a game-audio tool up front, a screen gallery (`assets/screens.png`), badges,
  "Before you start" with the essentials, and credits.
- **Docs renamed:** `docs/MODULES.md`, `docs/RECORDING.md`, `docs/HISTORY.md`, `docs/DEVELOPMENT.md`.
- `fmhub.json`: the Hub listing describes the seven engines and the current feature set.

### v1.9.9.8: cleanup

- **README reordered:** the top section is "What you need to know", covering what to read before installing or using the firmware.
- **Development moved out of the README:** tests, code, chip rules, CPU and how to publish now live in `docs/DEVELOPMENT.md`.
- **Dinghy:** its documentation (API, rules, SMK-37, MAKE-IT-YOURS) moves to `docs/dinghy/`.
- **Removed:** `docs/DUALCORE.md` (a plan that was never built) and a duplicate workflow in `.github` that never ran.
- **MODULES:** outdated data corrected: pulses and squares use BLEP, and the YM2612 ladder is a centered gap.
- **Code:** removed what was no longer used (an arpeggio function that was never called, two tables nobody read, and a repeated random generator). Comments updated: navigation, the D macros at each machine's speed, BLEP, and CC19 and CC123 in the MIDI list. Sound and screens do not change: the 30 test scripts produce the same audio and the same screenshots, byte for byte.

### v1.9.9.7: SNES and Saturn start with their own sample

- **No oscillator:** the SPC700 and the SCSP play the SAMPLE from 03 OSC & SAMPLE A at the key of each note, as the real chips do. With a short hit in 1-SHOT, every key is a hit: this is how many games sounded with drums tuned per key.
- **LOOP decides:** in 03 OSC & SAMPLE C, LOOP (1-SHOT, LOOP or SUSTAIN) decides whether a note holds. SUSTAIN repeats it while you hold the key, then plays to the end.
- **Starting sample:** when you pick SPC700 or SCSP in 01 ENGINE A, if the SAMPLE is the factory PUNCH (or the one the other of the two set), the engine loads its own. SPC700 → 6 VOX AH (a sung "ah") in SUSTAIN, which lasts as long as the key, with BRR and echo. SCSP → 7 BELL (FM bell) in 1-SHOT. A sample of yours, or any other slot you chose, stays as it is.
- **Backup sine:** the SCSP plays a sine only when no sample is loaded.

### v1.9.9.6: pulses without aliasing (2A03, DMG, YM2149)

- **BLEP on pulses:** each edge lands where it should, like a step run through a 64-row table read with linear interpolation (windowed sinc, 0.40 fs cutoff, Kaiser 9; `tools/gen_nd07_tables.py`). Applies to the pulses of the 2A03 and the DMG, and to the YM2149 tone (with MIXER TONE). Previously it was a box average.
- **2A03 after the mix:** pulses are limited after the NES mixer's non-linear curve, with a step the height of that curve. The console bends the pulses before any filter, and that curve adds no aliasing either.
- **Aliasing against Furnace (NES):** with the 12.5 % pulse, inharmonic aliasing drops from −27 to −56 dB at C5 and from −26 to −58 dB at C6; Furnace gives −55 and −58 dB. Harmonic 8 of the pulse now sits on a true zero (−92 dB; previously −44 dB), as in Furnace. In the simulator (C4 / C5): YM2149 −33 / −30 → −48 / −45 dB, DMG −33 / −30 → −58 / −57 dB, 2A03 −31 / −30 → −59 / −59 dB.
- **Levels and tuning:** levels are unchanged (within 0.02 dB), and energy per band above 4 kHz is within 1–2 dB of Furnace. Tuning already matched to 0.02 Hz: 522.71 Hz and 1045.41 Hz. The other engines are identical, byte for byte.
- **Delay:** those pulses come out 8 samples (0.18 ms) later.

### v1.9.9.5: navigation within the module

- **Group buttons:** one tap moves to the next knob set in the module (A → B → C → D → A). Previously, after the last set, it moved to the next module on the button.
- **Double tap:** two quick taps (under 300 ms) on the same button go to the next module in its group, starting at A. A module with only one knob set moves to the next one on a single tap.
- **Other group:** a button from another group goes to its first module, at A. **SELECT** and **SEL + SELECT** are unchanged.
- The SEL hold help names the double tap: "BUTTON x2: NEXT MODULE".

### v1.9.9.4: the YM2612 LFO and the USER screen

- **CHIP LFO** (01 ENGINE, C, the fourth knob; YM2612 only): the chip's LFO as a driver would set it, in 8 settings: VIB S, VIB, VIB DEEP, TREM, VIB+TREM, SLOW WOW, BUZZ 48 and GROWL 72. It uses the chip's 8 speeds (3.98 to 72.2 Hz), the PMS depth in cents and the AMS depth (1.4, 5.9, 11.8 dB) on the carriers, with the triangle in the chip's steps. With other engines the knob reads "-". At OFF it sounds the same as before, byte for byte.
- It takes a reserved slot in the session: saved sessions load it at OFF.
- **02 ASSETS C (USER):** the 8 USERs as a ring of cartridges seen from above, which rotates until the chosen one is in front. Octagons show the engine's initial where there is a patch, and dotted diamonds mark empty slots. The one in front breathes. Below it, its name and its engine.

### v1.9.9.3: backup, YM2612 DETUNE and order

- **BACKUP** on the web page (`web/index.html`): exports the session to a `.nd07` file (as it is on the FM-1, with A / B and the locks) and the 8 USERs, and imports them back (the session, the USERs, or both; an empty USER does not erase anything). Via SysEx: PGET, PPUT, PDATA, PEND. Incoming data is checked (size, brand, version) before it is written.
- **YM2612 DETUNE from the chip's DT1 table** (instead of cents): a few Hz depending on the note, so low notes beat more slowly than high ones, as on the Mega Drive. At 10, 20 and 30, DT1 values 1, 2 and 3. With DT / CH3 at 0 it sounds the same as before, byte for byte.
- The SEL hold help names the USERs (02 C) and the FACTORY RESET (SEL at power-on).
- Documentation order: the README is the quick guide; each engine and each screen moves to `docs/MODULES.md`; the changelog entries before 1.9 move to `docs/HISTORY.md`. `docs/RECORDING.md`: reference takes are compared only within the same version (since 1.9.9.2 the start is dry).

### v1.9.9.2: FACTORY RESET, USER and a clean start

- **FACTORY RESET:** hold SEL at power-on (or within the first 3 s) for 2 s. Everything returns to a freshly installed state and is saved that way; recorded samples and USERs stay. Releasing early, or pressing another button, cancels it.
- **02 ASSETS C, USER:** eight patches of yours. SAVE stores there, SEL loads and plays (it respects locks, with UNDO). Each one shows its engine. They live apart from the session, in their own place in flash.
- **A clean start:** factory values no longer include a filter, OTT, delay or reverb (previously REV MIX 18 %, DLY MIX 15 %, the LP filter and the OTT). CLEAN ALL and FACTORY RESET sound dry. The assets are unchanged: they always set their effects from scratch.
- CLEAN ALL and the module RESET do not move the selected USER.
- Sessions from 1.9.3 to 1.9.9.1 load the same way (test in `chips_test`). New tests: `user.txt` and `reset.txt`.

### v1.9.9.1: DETUNE on the YM2612

- **DT / CH3** (YM2612, B): from 1 to 30 is the **DETUNE**, with each operator a few cents off (up to +12 / −8 / +4 cents at 30). This gives the chorus of brass and FM strings. Above 30 it is CH3 as before (each operator with its own pitch). The knob reads "9 DT" or "45 %".
- Sessions saved earlier move CH3 into the new range and sound the same (test in `tests/chips_test.c`).
- RANDOM on the YM2612: half without DT / CH3, a third with DETUNE, the rest with CH3.
- A 3-note chord on the YM2149 costs about 90 more instructions per sample than a single note (measured with callgrind).
- Versions can now be X.Y.Z.W (`tools/build.py --release 1.9.9.1`).
- Cleanup: the comments in `nd07.c` and `chips.c` name the 2A03, the chords and the per-machine driver rhythm.

### v1.9.9: the chips, reviewed against their sources

Each chip was reviewed against hardware measurements and the most accurate emulators (MAME, Genesis Plus GX, Nuked-OPN2, snes_spc, gbdev, nesdev). What was found, chip by chip and with sources, is in `docs/CHIPS.md`.

- **YM2612:** the ladder of the discrete YM2612 as measured: +4 steps of 9 bits from 0 upward and −3 downward (previously a single step). Quiet notes and tails sound harsher, as on the console. Also in PRINT YM2612.
- **YM2612:** the model 1 low-pass rises to ~6.1 kHz (previously ~3.9 kHz, the one from later boards): more brightness.
- **Driver macros at each machine's rate:** YM2149 at 50 Hz (the Atari ST VBL), DMG at 59.73 Hz, 2A03 at 60.10 Hz; the others stay at 60. YM arpeggios sound as they do on the ST.
- **2A03:** the pulse 1 sweep goes down in one's complement (−c − 1), as the chip does.
- Already correct and verified: the YM2149 LFSR and mix, the gaussian table, the BRR and echo of the S-DSP, the output capacitor and noise of the DMG, and the non-linear mix and filters of the 2A03.

### v1.9.8: chords on the chips

- **YM2149, DMG and 2A03 play chords:** each held key takes a chip channel, as in a tracker. The newest is the voice (channel 1); the two before it, newest first, take channels 2 and 3. YM2149: the three squares (instead of CHORD). DMG: pulse 2, then the wave (if WAVE is OFF, it plays the triangle at 50 %). 2A03: pulse 2, then the triangle. Each note sits on the period grid of its channel, so the chord detunes as it does on the console.
- A single envelope for the chord (the voice is still one). With one key nothing changes: the single-note tests give the same audio, byte for byte, as 1.9.7.
- The A screen of each chip lights the channels the chord uses.
- New test: `tests/scripts/chord.txt` (C4, E4, G4 on each).

### v1.9.7: the code in parts

- `firmware/src/nd07.c` (6,300 lines) is split into ten parts in `firmware/src/nd07/`: parameters, coefficients, voice, chips, chain, actions, screen, screen parts, pages and session. nd07.c includes them in order, so it is still a single compilation unit and nothing changes. The 25 simulator tests give the same audio and the same screens, byte for byte, as 1.9.6.
- The register review in `tools/build.py` and `tools/gen_screens_tour.py` now reads the parts too.

### v1.9.6: two new screens and calibrating against recordings

- **10 RES MOD FILTER:** the topography is gone. The curve is drawn like a filter box, with brightness at the bottom. The sound is shown as columns of dots, lit where it passes and off where the filter cuts it. When the curve moves it leaves fading ghosts (an LFO or envelope sweep looks like a fan). The peak is a knob that vibrates with RES.
- **05 SAMPLE LAB:** the spinning ring is gone. The slot is a strip, and the tool works it in a loop: REVERSE flips it like a card, LOOP squeezes the region to its edges, FADE IN / OUT close its wedge, HALF / DOUBLE stretch or shrink it, NORMALIZE raises it to full scale, and REVERT and FACTORY rewind it. The tool's sign is on the left and the playhead is on top.
- `tools/compare.py` aligns the two takes by itself (by level envelope) and matches notes by time rather than by order, so a note that was split in two no longer shifts the ones after it. The pitch is the median of 100 ms frames and reports how much it moves (it warns if there is vibrato). It gives the overall gain difference between the takes.
- The reference take (`ref.txt` and `docs/RECORDING.md`) starts with **CLEAN ALL** instead of the SYNTH asset: no vibrato or glide, and no knobs to move by hand. It has 14 notes; the 1.9.5 takes (15, with SYNTH) can still be read.

### v1.9.5: two new samples and CLEAN ALL

- **Factory samples:** slot 1 is **PUNCH** (a close-quarters hit: the body falls from 140 to 55 Hz, with the slap at 1.6 kHz and a click on top), and slot 5 is **SWORD** (the swish of a rising blade and its "shing" metallic ring tuned to C4, with a rasp). They replace BOOM and WHOOSH; the others sound the same. If you had your own sample in those slots, it stays there: **05 SAMPLE LAB → FACTORY** brings in the new one.
- **CLEAN ALL:** **SEL + OCT−** twice within 1 s. The first press resets the module on the current page (as always, and the notice says "AGAIN: ALL"). The second sets every parameter on every page to its factory value, locked or not, and stops everything that is sounding. The sample slot, the theme, hidden pages, locks and A / B are kept. A single **SEL + REC** undoes it all. The SEL hold help shows it.
- `docs/RECORDING.md`: take 1 with factory slot 1 (PUNCH) and the 2A03 engine; take 2 with LFO 1 and GLIDE at 0, the same duty on both sides and half a second between notes.
- The engines sound the same as in 1.9.4.

### v1.9.4: the NES

- **ENGINE 2A03** (NES / Famicom): two pulses with duty and sweep, the 32-step triangle, the 15-bit noise with its 16 periods, and the hardware envelope at 240 Hz. The note lands on the chip's 11-bit period (a C7 sounds 14 cents sharp, as on the console).
- The NES's **non-linear mix** (nesdev): pulses on one side, triangle and noise on the other. They do not add linearly.
- **OUT:** the NES filters (90 and 440 Hz down, 14 kHz up) or the Famicom's (37 Hz).
- **PRINT DMC:** the 7-bit delta channel at its 16 rates.
- The D macros work with the 2A03: TIMBRE is the duty, or triangle only, or long / short noise.
- The other engines sound the same as in 1.9.3.

### v1.9.3: the driver macros

- **ENGINE D is the macro editor**, one frame at a time at 60 Hz: VOL, PITCH and TIMBRE, 16 steps each, with their length (once or looping), plus SWEEP. K1 selects the macro, K2 the step, K3 the value and K4 the length. The screen draws them as bars and marks the step that is playing.
- **TIMBRE** depends on the engine: the duty or the noise (DMG and the ND07 CHIP waves), the MIXER (YM2149), and the modulator level in 3 dB steps (YM2612).
- ARP and STEPS are no longer knobs; they are macros. Earlier sessions, assets and NEW SFX convert themselves (the same arpeggio, the same volume step). STEPS at 30 and 15 Hz becomes 60 Hz.
- The session format grows (macros are saved). Sessions from 1.6 to 1.9.2 still load.

### v1.9.2: measuring against the real thing

- `tools/compare.py`: two recordings of the same notes, side by side. It finds the notes by itself (useful for a take played by hand) and reports, for each pair, the pitch in cents, the level, brightness, harmonics 1 to 8, noise, attack and decay. It flags what differs and can draw the spectra.
- `tests/scripts/ref.txt`: the reference take (SYNTH, then each engine at C4 and C5), identical on the simulator and the FM-1. `docs/RECORDING.md` explains how to record it with the SSL2 and Reaper, and holds the take against the real chips.
- No sound changes.

### v1.9.1: what happens after the chip

- **YM2149:** the three outputs are tied together, as on the Atari ST and MSX: a resistor network (MAME's model, with measured resistors), not a sum. Three channels together give 1.89 times one; chords and *digi-drums* tighten as they do on the ST.
- **YM2612:** the note envelope travels inside the chip as attenuation of the carriers, so a note that fades passes through the 9-bit DAC and its ladder, as on the console. After that comes the Mega Drive model 1 low-pass (~3.9 kHz, the one from Genesis Plus GX).
- **SPC700:** the S-DSP runs at its 32 kHz (each sample computed and held), the echo runs at 32 kHz with the FIR in hardware order and its rounding, and the SNES output filter is two poles at 16 kHz. Echo now reaches 512 ms.
- **PRINT:** the same output filters, with the Mega Drive's corrected (previously ~6.4 kHz).
- `tests/chips_test.c`: the YM2149 network, the two filters and the YM2612 attenuation.
- With ENGINE ND07, the sound is identical to 1.9.

### v1.9: 01 ENGINE without repetition

- Each thing about the chip is in one place: the chip on K1, its console above the screen, its knobs on A and B, its DAC on C, and the driver on D. Removed the repeated name on the screen, the chip cartridges and the engine label in the driver.
- **PRINT no longer picks a chip:** it prints through the engine's DAC. Its knobs are PRINT (the mix, 0 % = off), RATE and GRIT.
- **With ND07 the page has two sets:** A, with the wave or the sample from 03 as it sounds, and the driver (B). No empty sets remain.
- Earlier sessions load, and a PRINT that was off stays off. No sound changes in the tests.
