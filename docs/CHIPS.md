# The chips: what makes them sound the way they do

Notes from the 1.9.9 revision onward. For each chip: what defines its sound according to hardware measurements and the most accurate emulators, what ND-07 does, and what is missing. The numbers come from the sources at the end; none of this comes from listening. To compare against a real FM-1, see `docs/RECORDING.md` and `tools/compare.py`.

## YM2149 (Atari ST, MSX)

| What | The chip | ND-07 |
|---|---|---|
| Tone | 12-bit counter at clock / 8; the square flips every period: f = clock / (16 · TP); TP 0 behaves as 1 | same, at 2 MHz (the ST); the note snaps to the nearest period; the square uses BLEP (below) |
| Noise | 17-bit LFSR, input = bit 0 XOR bit 3, output = bit 0 (verified on AY-3-8910 and YM2149, MAME); advances at half the tone rate: clock / (16 · NP) | same |
| Volume | 32 logarithmic steps in the envelope (the AY has 16) | MAME's 32-step table |
| Mix | the three outputs tied through resistors, not summed: two channels come out 1.9 times as loud as one | MAME's resistor model |
| Driver | ST music ran on VBL: 50 Hz (PAL); YM files store one frame every 882 samples at 44.1 kHz | **1.9.9:** macros at 50 Hz (previously 60) |

**1.9.9.6:** the tone square uses BLEP: each edge lands where it belongs, like a step passed through a 64-row table with linear interpolation. In the simulator reference (C4 / C5), aliasing drops from −33 / −30 to −48 / −45 dB, and levels do not change.

## YM2612 (Mega Drive / Genesis)

| What | The chip | ND-07 |
|---|---|---|
| Operators | sine in logarithmic form and exponential, in ROM (read from the *die*: Nuked-OPN2) | the same tables |
| Output | each channel truncated from 14 to 9 bits and multiplexed by an internal DAC | same |
| *Ladder* | the discrete YM2612 adds +4 steps (of 9 bits) when the output is 0 or positive and −3 when it is negative: a 7-step gap at the zero crossing. This is the roughness of quiet notes and fade-outs (Genesis Plus GX, "discrete YM2612") | **1.9.9:** +4 / −3, centered (the output capacitor removes the DC average). Previously it was a single step |
| Filter | model 1: one pole (6 dB/oct). In Genesis Plus GX, 45 % at 48 kHz follows the curve of a Japanese model 1 VA1 up to 12 kHz (~6.1 kHz cutoff); the default 60 % corresponds to later boards. Model 2 has two poles and is darker | **1.9.9:** ~6.1 kHz (previously ~3.9 kHz, the later-board value) |
| DETUNE | per-operator DT1: a table of 4 × 32 phase steps by *key code* (MAME, `fm.c`): a few Hz depending on the note | **1.9.9.3:** DT / CH3 from 1 to 30 with that table (10, 20, 30: DT1 1, 2, 3; in between, interpolated); operators 0, +DT, −DT, +DT / 2 |
| LFO | 8 rates (3.98, 5.56, 6.02, 6.37, 6.88, 9.63, 48.1, 72.2 Hz); PMS in 8 pitch depths, AMS in 4 volume depths (0, 1.4, 5.9, 11.8 dB) | **1.9.9.4:** CHIP LFO, 8 driver settings with those rates and depths; pitch on a 32-step triangle, volume from 0 to 126 on the carriers |
| Missing | its native 53 267 Hz (ND-07 computes at 44.1 kHz) | pending |

## SPC700 / S-DSP (SNES)

| What | The chip | ND-07 |
|---|---|---|
| Interpolation | the 512-entry "Gaussian" table read from the SNES, over 4 samples, with the original's 16-bit overflow | the table and formula from snes_spc, bit by bit |
| BRR | 16-sample blocks, 4 bits, 4 filters | the encoder tries all 4 filters per block and keeps the closest; the decoder is the chip's |
| Echo | 8-coefficient FIR in hardware order, with 16-bit overflow | same, at 32 kHz |
| Output | 32 kHz, the analog filter at ~16 kHz | same |
| Missing | the S-DSP noise generator, the exact ADSR/GAIN curves (the envelope is ND-07's, exponential in decay) | pending |

## SCSP (Saturn)

Linear 16-to-8-bit PCM with linear interpolation, FM between slots, the LFOs, and some DSP programs. There were no changes in this revision.

## DMG (Game Boy)

| What | The chip | ND-07 |
|---|---|---|
| Pulses | 8 steps per cycle; duty 12.5 / 25 / 50 / 75 % (00000001, 10000001, 10000111, 01111110) | the widths; the edges land where they should and use BLEP (band-limited) |
| DAC | 4 bits per channel, 0 → −1.0 and 15 → +1.0 | unipolar per channel, and the capacitor removes the DC |
| Filter | the output capacitor: factor 0.999958 per cycle at 4 194 304 Hz on the DMG (0.998943 on GBC); at 44.1 kHz, ~0.996 | 32640 / 32768 = 0.9961: the DMG value |
| Noise | 15-bit LFSR (or 7), bit 0 XOR bit 1; divider 8, 16, 32 ... 112 shifted | same |
| Driver | the Game Boy's VBL: 59.73 Hz | **1.9.9:** macros at 59.73 Hz (738 samples) |
| Missing | the DAC charge and discharge at power-on (SameBoy still approximates them) | — |

**1.9.9.6:** the pulses use BLEP (64-row table, linear interpolation). In the simulator reference (C4 / C5), aliasing drops from −33 / −30 to −58 / −57 dB, and levels do not change.

## 2A03 (NES / Famicom)

| What | The chip | ND-07 |
|---|---|---|
| Pulses | 11-bit period, 16 · (t + 1) CPU cycles; t < 8 silences the channel | same period; the edges use BLEP, after the non-linear mix curve (below) |
| Sweep | pulse 1 subtracts in one's complement (−c − 1), pulse 2 in two's complement (−c); a target above $7FF silences the channel | **1.9.9:** pulse 1 subtracts −c − 1 (previously −c) |
| Triangle | 32 steps of 4 bits, no volume | same |
| Noise | 15-bit LFSR, tapped at bit 1 or 6 (short mode); 16 NTSC periods | same |
| Mix | non-linear: pulses on one side, triangle + noise + DMC on the other (nesdev formulas) | same |
| Filters | NES: high-pass at 90 and 440 Hz, low-pass at 14 kHz; Famicom: 37 Hz | same |
| Driver | NTSC: 60.10 Hz | **1.9.9:** macros at 60.10 Hz (734 samples) |
| Missing | the length counter, the triangle's linear counter | — |

**1.9.9.6:** the pulses are band-limited after the NES's non-linear mix curve, with a step the height of that curve. The console bends the pulses before any filter, and that curve adds no aliasing either. In the simulator reference (C4 / C5), aliasing drops from −31 / −30 to −59 / −59 dB, and levels do not change.

## What is left for later

- YM2612: compute at its native 53 267 Hz.
- S-DSP: the noise and the ADSR/GAIN curves.
- Calibrate everything against the FM-1 using the captures in `docs/RECORDING.md`.

## Furnace references

- **NES (2A03):** 12.5 % pulse, C5 and C6. The tone already matched to 0.02 Hz (522.71 Hz and 1045.41 Hz, the NTSC period). Inharmonic aliasing drops from −27 to −56 dB on C5 and from −26 to −58 dB on C6; Furnace gives −55 and −58 dB. Harmonic 8 of the 12.5 % pulse sits at −92 dB, a true zero as in Furnace (previously −44 dB). Energy per band above 4 kHz is within 1–2 dB of Furnace.
- **YM2612 vs. YM2610 (Neo Geo):** the harmonic floor of Furnace's YM2612 *ladder* sits around −52 dBFS at the third harmonic, against the note's initial fundamental at −10.6 dBFS: about 41 dB below. Ours sits about 43 dB below a full-scale fundamental. The two are equal to about 2 dB if Furnace's default patch has the carrier near maximum level, which the recording alone does not confirm. The YM2610 falls below −100 dB. It was not changed in this revision.
- **SNES and GBA:** Furnace's captures came out identical to each other and carry content up to 20 kHz, which a real SNES (DSP at 32 kHz) cannot produce. They were not used.

## Sources

- MAME, `ay8910.h` / `ay8910.cpp` (AY and YM2149 LFSR): https://git.redump.net/mame/plain/src/devices/sound/ay8910.h
- cpcwiki, PSG: https://cpcwiki.eu/index.php/PSG
- ym2149-rs (YM2149 emulator for the Atari ST, based on AtariAudio by Arnaud Carré): https://docs.rs/crate/ym2149/latest
- Genesis Plus GX, `ym2612.c` (9-bit DAC and discrete YM2612 *ladder*): https://grok.dragonflybsd.org/xref/dports/games/libretro-genesis_plus_gx/Genesis-Plus-GX-7f83bc5/core/sound/ym2612.c
- Model 1 filter measurements (libretro forum, Genesis Plus GX thread): https://forums.libretro.com/t/genesis-plus-gx-where-is-the-audio-lowpass-filter/12169?page=3
- Nuked-OPN2 (YM3438 / YM2612 from the *die*): https://github.com/nukeykt/Nuked-OPN2
- snes_spc 0.9.0 (Shay Green), Gaussian table and BRR; nesdev, Gaussian table: https://nesdev.nes.science/f12/t10586.xhtml
- gbdev, Game Boy sound hardware: https://gbdev.gg8.se/wiki/articles/Gameboy_sound_hardware
- nesdev, APU Sweep: https://www.nesdev.org/wiki/APU_Sweep
- nesdev, APU Pulse: https://www.nesdev.org/wiki/APU_Pulse
