# Recording the FM-1

> **Since 1.9.9.2 the factory values ship with no effects** (filter, 3-BAND SMASH, delay and reverb at 0): CLEAN ALL leaves the
> sound dry. A reference take recorded with an earlier version does not compare with a new one; record both takes with
> the same version.

It is used to compare the FM-1 with the simulator and with the real chips (or their emulators). It is measured by
`tools/compare.py`, which finds the notes on its own: no need to play in time, only the same notes in the same order.

## Preparation

- Route the FM-1 output to an SSL2 MKII input (line or instrument, no effects). In Reaper, use a mono track at 44.1 or
  48 kHz, 24 bits, with no plugins. Set the gain so the loudest peak sits near −6 dBFS, never in the red (clipping).
- Leave half a second of silence at the start of each take (the program measures the noise floor there).
- Export each take as WAV (24-bit or float) and attach it in the chat.

## Take 1: the reference take (FM-1 against the simulator)

It is the same take that `tests/scripts/ref.txt` produces in the simulator. It checks that the FM-1 sounds the same as
the code.

1. **03 OSC & SAMPLE**: set SAMPLE to **PUNCH**, the first one, the factory sample. CLEAN ALL does not change the slot,
   and SPC700 and SCSP play that sample. With another slot, or if it reads **USER 1** (a user sample loaded over it;
   **05 SAMPLE LAB → FACTORY** restores it), those two notes will not match the simulator.
2. **CLEAN ALL**: press **SEL + OCT−** twice in a row (within 1 s). All knobs go to their factory value: no vibrato and
   no glide. This is what `ref.txt` does, so both takes start from the same state without touching anything by hand.
3. **01 ENGINE A**, K1 on **ND07**. Play **C4** for one second, release, rest for half a second, then play **C5** for
   one second.
4. Move K1 one step to the right (**YM2149**) and play the same two notes. Then repeat for **YM2612**, **SPC700**,
   **SCSP**, **DMG** and **2A03**: 14 notes in total.

Do not touch any other knobs. Play C4 and C5 via MIDI if you have a keyboard; otherwise use the FM-1 keys and OCT. There
is no need to start on time: the program aligns the two takes automatically and joins a note that was split in two.
Then run:

```
sh tests/run_host.sh tests/scripts/ref.txt                       # the simulator: build/host/nd07.wav
python3 tools/compare.py build/host/nd07.wav toma1.wav --ref --png toma1.png
```

## Take 2: the real chips (optional, and the most valuable)

Play the same notes on two very simple sounds, on the FM-1 and on the reference: a console, an accurate emulator
(Genesis Plus GX with Nuked, SameBoy, ares), or a tracker that uses those cores (Furnace). On the FM-1, use ENGINE A and
B:

| Chip | On the FM-1 | On the reference |
| --- | --- | --- |
| YM2149 | MIXER TONE, CHORD OFF, ENV OFF, SID 0, DIGI 0 | one channel, tone, volume 15, no envelope |
| DMG | DUTY 50 %, PULSE 2 OFF, WAVE OFF, NOISE OFF, ENV OFF, ZOMBIE OFF | channel 1, duty 50 %, volume 15, no envelope |

Start with **CLEAN ALL** (press SEL + OCT− twice): it removes the LFO 1 vibrato (it moves the pitch and muddies the
harmonics) and the glide (with glide on, C5 starts sliding up from C4 even after the note is released). Then, in 06
ENVELOPES, set ATTACK 0, SUSTAIN 100 %, and a short RELEASE, so the envelope does not mask the chip's own.

- Use the same duty on both sides: 50 % on the FM-1 is 50 % on the reference. Check the instrument's duty in the
  emulator or tracker before recording.
- Play the same notes in the same order (C4 and C5), with half a second of silence between them in both takes. Without
  that gap the program joins two notes into one.
- In Furnace, each take must use the chip's own system. A SNES take cannot have content above 16 kHz (the DSP runs at
  32 kHz); if it does, it is not the SNES and is not a valid reference. Use the same notes (C4 and C5) on each chip so
  that all takes are compared the same way.

`python3 tools/compare.py referencia.wav fm1.wav --png toma2.png`

## Video

Record a short video of the screen while recording take 1 (especially the footer, with the CPU as it passes through
each engine). If possible, also play something with SPC700 and YM2612 and several modules enabled: this is the heaviest
case.

## What the program reports

For each pair of notes: the pitch (and how many cents apart), the level, the brightness (spectral centroid), harmonics 1
to 8, the noise that does not fall on the harmonics, the attack and the decay. Values that differ by more than 10 cents
or 3 dB are marked with **!**. The program does not listen for you: it shows where to listen.
