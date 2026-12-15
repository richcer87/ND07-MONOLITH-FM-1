# ND-07 // MONOLITH · FM-1 · Modules in detail

Each engine on page 01, PRINT and the macros, pages 02 ASSETS B and C, and what each screen draws. The controls and the workflow are in the [README](../README.md).

## ENGINE (page 01)

The engine comes first. With **ENGINE** (K1 on A), the voice is produced by a console chip, with its parts and its tricks. **ND07** is the original engine (03 OSC & SAMPLE). ASSETS, HAPPY ACCIDENT and the recipes sound through the engine you chose and do not change it. A noise asset (EXPLODE, HIT, DEBRIS...) asks the chip for its noise. Each engine has seven knobs (A and B; when you switch engines, they start at a point that already sounds). 03 still supplies the sample, its loop points and the SUSTAIN. The envelope of 06 is still the VCA, so with SUSTAIN at 100 % you hear the chip's envelope as is.

Each part of the chip is in one place: the chip on K1, its console above the screen, its knobs on A and B, its DAC on C and the driver on D. With **ND07** there is no chip. The page shows only A (with the waveform or the sample from 03, as it sounds) and the driver, which becomes B.

| Engine | Console | Knobs | What it does |
| --- | --- | --- | --- |
| **YM2149** | Atari ST, MSX | MIXER, NOISE, CHORD, ENV, E RATE, SID, DIGI | Three square waves, 17-bit LFSR noise and a 32-step envelope (8 shapes). MIXER: TONE, NOISE, TONE+NS, **BUZZER** (the envelope at the note's frequency: the Atari bass) and **SYNCBUZ** (the square wave resets the envelope). CHORD spreads the three channels (unison, octave, fifth, chords). **SID**: the volume opens and closes near the pitch (the PWM of SID-voice). **DIGI**: the sample through the volume register (the *digi-drums*). |
| **YM2612** | Mega Drive / Genesis | ALGO, FDBK, RATIO, MOD LVL, MOD DEC, DT / CH3, SSG-EG | 4-operator FM with the 8 algorithms and feedback on operator 1. **DT / CH3**: from 1 to 30 sets the **DETUNE**, using the chip's DT1 table: a few Hz up or down depending on the note, so low notes beat more slowly than high ones (the chorus of FM brass and strings; at 10, 20 and 30, DT1 is 1, 2 and 3). Above 30, **CH3**: each operator gets its own pitch, outside the harmonic series (bells, metal, engines). **SSG-EG**: the modulator envelopes in loop, normal or inverted. ALGO **DAC PCM**: channel 6 playing the sample at 8 bits. In C, the fourth knob is **CHIP LFO**: the chip's LFO in 8 settings (VIB S, VIB, VIB DEEP, TREM, VIB+TREM, SLOW WOW, BUZZ 48, GROWL 72). |
| **SPC700** | Super NES | SRC RATE, BRR, PMON, ECHO, E TIME, E FDBK, FIR | No oscillator. It plays **the sample** from 03 OSC & SAMPLE A (SAMPLE) at each note's key, stored at SRC RATE (22–4 kHz), encoded as **BRR** (4 bits, blocks of 16; GRIT thickens it) and read with the S-DSP's Gaussian interpolation. **LOOP** (03 C) decides whether the note is held: SUSTAIN repeats it while you hold the key. When you pick the engine, if SAMPLE is the factory PUNCH (or the 7 BELL of the SCSP), it starts with **6 VOX AH** on SUSTAIN. **PMON**: pitch modulated by another voice. The **echo** with its 8-tap FIR (filters like the ones games used), E TIME in 16 ms steps, and feedback. |
| **SCSP** | Saturn | FM SRC, DEPTH, RATIO, LFO RATE, PLFO, ALFO, DSP | No oscillator. It plays **the sample** from 03 OSC & SAMPLE A (SAMPLE) at each note's key, as 16-bit PCM with its phase modulated by any wave (sine, saw, square, noise, or the sample itself). **LOOP** (03 C) decides whether the note is held: 1-SHOT lets it play once. When you pick the engine, if SAMPLE is the factory PUNCH (or the 6 VOX AH of the SPC700), it starts with **7 BELL** (FM bell) on 1-SHOT. With no sample, it plays a sine. The slot's LFO: **PLFO** to pitch, **ALFO** to level. **DSP**: one of its DSP programs (CHORUS, FLANGER, MULTITAP, WATER: the "underwater" effect). |
| **DMG** | Game Boy | DUTY, PULSE 2, WAVE, W VOL, NOISE, ENV, ZOMBIE | Two pulses (DUTY: 12.5, 25, 50 or 75 %), the 32-step 4-bit wave channel with its volume at 100/50/25 %, LFSR noise (NOISE: LONG at 15 bits or SHORT at 7), the hardware volume envelope (64 Hz), and **ZOMBIE**: the volume pushed upward until it wraps around. Output goes through the output capacitor. |
| **2A03** | NES / Famicom | DUTY, PULSE 2, TRIANGLE, NOISE, DECAY, SWEEP, OUT | Two pulses (DUTY: 12.5, 25, 50 or 75 %; PULSE 2 in unison, detuned, an octave or a fifth up), the 32-step 4-bit **triangle** (no volume control: it sounds or it doesn't, as on the console; NOTE or one octave down), the 15-bit LFSR noise with its 16 NTSC periods (NOISE: LONG or SHORT, the 93-step mode), the hardware envelope **DECAY** (240 Hz steps), and the pulses' **SWEEP**. **OUT**: the NES output (two high-pass filters at 90 and 440 Hz: the thin sound of the bass) or the Famicom output (only 37 Hz). |

**Chords on the chips (1.9.8).** On YM2149, DMG and 2A03, each key you hold takes a channel of the chip, as in a tracker: the newest one is the voice (channel 1), and the two before it, most recent first, take channels 2 and 3. YM2149: its three squares, instead of CHORD. DMG: pulse 2, then the wave. 2A03: pulse 2, then the triangle. Each note falls on the period grid of its channel, so the chord detunes the way it does on the console. It is a single envelope (the voice is one); with one key, the knobs work as usual. YM2612, SPC700 and SCSP remain single-voice.

**Using each chip's arithmetic.** What the chip does with numbers is done with its numbers:

- **YM2149:** the measured table of its DAC (not the theoretical 1.5 dB one). The note goes through its 12-bit pitch period at 2 MHz / 16, so high notes detune the way the chip does (a C7 sounds at 2083 Hz, not 2093). Noise and envelope also use their whole-number periods.
- **DMG:** the note through its 11-bit period, 131072 / (2048 − x) (a C7 sounds at 2080.5 Hz). Noise uses one of its eight dividers. The output capacitor uses its real constant.
- **2A03:** the note through the pulse's 11-bit period, 1789773 / 16 / (t + 1) (a C7 sounds at 2110.5 Hz, 14 cents sharp, as on the console; below period 8 the pulse goes silent, as on the chip). The triangle runs at half that rate. Noise uses the period in its table closest to the target. And the NES's **non-linear mix** (the nesdev formulas, measured from the console): the pulses on one side, triangle and noise on the other, and neither side adds linearly. That is why the triangle drops when the noise rises, as in *Super Mario Bros.*
- **YM2612:** each operator uses the chip's two ROMs (the sine in logarithmic form and the exponential, as read from the *die*), attenuation in 0.094 dB steps, TOTAL LEVEL in 0.75 dB steps, DECAY with the chip's rate table, the note on its 11-bit F-NUMBER, feedback at 4π, and the 9-bit DAC with its *ladder*: a 7-step gap at the zero crossing, centered (±3.5). This produces the distortion at low volume, measured in Genesis Plus GX.
- **SPC700:** the 512-entry Gaussian table read from the SNES, and the four BRR decoder filters, bit by bit (from snes_spc, LGPL). The encoder tries all four on each block and keeps the one that comes back closest.
- **SCSP:** the LFO at its 32 rates (0.17–172 Hz), and PLFO / ALFO at their 8 depths.
- Pulses and squares (YM2149, DMG, 2A03) use BLEP (1.9.9.6): each edge lands where it falls, between samples, passed through a windowed sinc. Aliasing sits about 45–59 dB down, as in the Furnace NES capture.

**And what happened after the chip** (1.9.1), because that is also the sound you remember:

- **YM2149:** the three outputs tied to a single wire, as on the Atari ST and the MSX. It is a resistor network, not a sum: three channels up sound 1.89 times as loud as one, not 3. It uses MAME's model with the resistor values measured by fpgaarcade. That is why notes stacked together squeeze together, and the ST's *digi-drums* distort as they did on the ST.
- **YM2612:** the note's envelope lives inside the chip, as attenuation of the carriers (in 0.094 dB steps), instead of a VCA after it. A note that fades passes through the 9-bit DAC and its *ladder* as on the console, with its roughness at low volume. Then the Mega Drive model 1 low-pass (one pole, ~6.1 kHz: measured on a Japanese model 1 VA1; later boards are darker).
- **SPC700:** the S-DSP runs at its 32 kHz: each sample is computed at 32 kHz and held. The echo cycles at 32 kHz with its FIR in hardware order (FIR 0 is the oldest tap), seven taps that wrap at 16 bits with the last one clipped, and the output passes through the SNES filter after the DAC (two poles at 16 kHz).
- **2A03** (1.9.4): output goes through the NES filters (high-pass at 90 and 440 Hz, low-pass at 14 kHz) or the Famicom's (high-pass at 37 Hz).
- **PRINT** uses the same output filters (Mega Drive, SNES, NES).

Not covered: the engine is **mono** (one voice per chip), so the DMG's hard panning and the S-DSP's L/R phase inversion do not apply. The SCSP's 32 slots and its full programmable DSP are not included: it has one voice and four fixed programs. The YM2612 has one channel, not six, and runs at 44.1 kHz rather than its 53 kHz. It is not a cycle-accurate emulator. Fidelity comes from the hardware documentation, from emulators built from die shots and measurements, and from tests (`tests/chips_test.c`) that compare against their numbers. The final judge is your ear: `docs/RECORDING.md` shows how to record the FM-1, and `tools/compare.py` measures the recording against the simulator or against the real chip.

**C (PRINT):** prints everything that sounds, effects included, through the DAC of the same chip, at the end of the chain: as if the finished SFX were stored in the console and played from there. It uses the chip's sample rate (no anti-alias filter, as in the hardware), its DAC and its output filter. **PRINT** is the mix (0 % = off, the default), **RATE** is the sample rate and **GRIT** is the coarser DAC. You do not need to choose a chip: it is the engine's chip.

| DAC | Consoles | What it emulates | GRIT |
| --- | --- | --- | --- |
| **YM2149** | Atari ST, MSX | The volume register used as a DAC (the ST's *digi-drums*), with the measured levels | 32 envelope steps → 16 volume-register steps |
| **YM2612** | Mega Drive / Genesis | The 8-bit DAC channel through the 9-bit DAC with its *ladder*, and the model 1 output filter (~6.1 kHz) | 9 → 6 bits |
| **S-DSP** | Super NES | BRR (the four filters, the best one per block) and Gaussian interpolation with its table | Coarser BRR |
| **SCSP** | Saturn | Linear PCM with linear interpolation | 16 → 8 bits |
| **DMG** | Game Boy | The wave channel: 4-bit samples, volume at 100 / 50 / 25 %, and the output capacitor (high-pass) | 16 → 8 → 4 levels |
| **DMC** | NES / Famicom | The DMC channel: a 7-bit counter that only goes up or down by 2 per sample (1 bit per sample, the *delta*), so fast changes get rounded into ramps; with the console's 14 kHz low-pass | — |

- **RATE:** the chip's sample rate, within the range its games used (YM2149 4–22 kHz, YM2612 4–26 kHz, S-DSP 8–32 kHz, SCSP 11–44 kHz, DMG 2–16 kHz, DMC 4.2–33.1 kHz: its 16 NTSC rates). Lower = more aliasing, more period feel.
- **D: the driver macros**, frame by frame at the machine's rate (YM2149: the Atari ST's 50 Hz; DMG: 59.73 Hz; 2A03: 60.10 Hz; the rest: 60), as the game drivers did (and as Furnace or FamiTracker edit them). Three 16-step macros: **VOL** (0–15, through the envelope: the chips' 16 levels), **PITCH** (±12 semitones: arpeggios) and **TIMBRE** (whatever each engine uses: the duty or noise of the DMG and of the CHIP wave types, the YM2149 MIXER, the modulator level of the YM2612 in 3 dB steps); plus **SWEEP**. K1 picks the macro, K2 the step, K3 its value, K4 the length: OFF, 1 to 16 once (it stays on the last step), or loop. The screen draws them as bars: the active length lit, the loop with its bracket, the step being edited framed, and the step currently playing in white. They work with any engine and are saved with the patch.

**02 ASSETS B (NEW SFX):** PRESET picks the type (COIN, JUMP, LASER, HIT, POWERUP, EXPLODE, BLIP), and SEL generates a new one with the engine you have. In 03 OSC & SAMPLE, the CHIP waves of the ND07 engine take the pulse width from COLOR (12.5, 25, 50, 75 %) and the noise clock (from 75 % up, short noise).

**02 ASSETS C (USER):** eight slots for your patches. K1 picks USER 1..8 (each shows its engine or EMPTY). **SAVE** stores the full patch there, and **SEL** loads it and plays it, like an asset: anything locked stays locked, and an UNDO brings it back. They sit in their own flash memory: CLEAN ALL and FACTORY RESET do not erase them, and a future version will keep reading them.

## Screens

Each page has its own object drawn in one-pixel lines that moves with the sound, the knobs and the notes, and that keeps breathing in silence. The output is analyzed on every frame (256-point FFT in 24 bands, the level, the attacks, and the last second of both). When you turn a knob, its cell lights up for 1.2 s with the value; the screen is not covered. With HAPPY ACCIDENT, everything spins faster for a moment.

| Page | Object |
| --- | --- |
| Home | the monolith is drawn from its edges, with two orbits and dust around it, "ND-07" written with a cursor and the version; any button skips it |
| Update | the five installation steps, the monolith filling with green and "DO NOT UNPLUG"; orange if it fails, with its code |
| ENGINE | on A and B, the chip as its manual drew it: the YM2149 channels and the shape of its envelope, the YM2612 algorithm with its operators lit by their envelopes, the BRR block and the SPC700 FIR taps, the SCSP slot and DSP program, the DMG channels in LCD segments and its wave RAM, the four 2A03 channels with the triangle in steps, the duty and the output; with ND07, the wave or the sample from 03 as is; on C (PRINT), the DAC as a part with its pins and the output in steps; on D, the pitch of the first 0.8 s and the sound in 8-bit blocks |
| ASSETS | a small spectrometer on the status line; on B, the seven NEW SFX types and the engine they will sound on · on C, the 8 USERs as a ring of cartridges that rotates until the chosen one is in front |
| OSC & SAMPLE | the oscillator as a wavetable seen from the side: the cycle in front, and behind it the same wave with less COLOR; the sample as stems with tips; on D, a ring of strokes, one per voice |
| GRAIN ENGINE | each grain is a ring that is born where it reads, grows and shrinks; the edges of SPRAY are dotted |
| SAMPLE LAB | the slot as a strip, and the tool doing its work over and over (as it is, the change, as it ends up): REVERSE flips it like a card, LOOP squeezes what is left over, the fades draw their wedge, the speeds stretch or squeeze it, NORMALIZE raises it, and REVERT and FACTORY rewind it |
| ENVELOPES | the ADSR with nodes; the active stage in white; the voice as a growing ring; on D (TRANSIENT), a wave from the attack on each hit and the gain as a needle |
| RESONATOR | the struck body, one ring per mode, stacked like the material; each ring trembles while it sounds |
| DESTROY | a wireframe sphere through the shaper: HARD squares it, FOLD folds it, BITS snaps it to a grid |
| 3-BAND EQ | the response (LOW, MID, HIGH summed) filled in, with one handle per band, over the live spectrum on the same scale |
| RES MOD FILTER | the filter curve as in a filter box, with its brightness below; the sound as columns of dots, bright where the curve lets them through and dim where it cuts them; when it moves (LFO, envelope, the knob), the curve leaves fading ghosts; the peak is a handle that vibrates as much as RES |
| 3-BAND SMASH | wireframe cylinder, prism and pyramid; arrows showing what raises and lowers the gain |
| DELAY + FLANGER | the echoes as slabs receding toward a vanishing point |
| REVERB | the room as a tunnel of frames: SIZE separates them, DECAY keeps them lit; on C (SPACE), wavefronts from the source that converge in front as they pass (Doppler) |
| LFO 1 + 2 | a harmonograph with the pen's trail |
| VARIATION | the seed as a constellation; in MORPH, a cube that turns into an octahedron |
| PHYSICS | a stem per hit and a ball that bounces between them |
| BATCH | a wave on each new hit |
