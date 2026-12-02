# ND-07 // MONOLITH · FM-1 · History, v0.4 to v1.8

Changes from v1.9 onward are in [CHANGELOG.md](../CHANGELOG.md).

## v1.8: the engine first, chips with their own numbers

- **01 ENGINE opens the flow.** First you choose what makes the sound (ND07 or a game console's chip), then the asset or synth: 01 ENGINE · 02 ASSETS · 03 OSC & SAMPLE. Loading an asset, a recipe or a HAPPY ACCIDENT no longer changes the engine; a noise asset asks the chip for its noise.
- **No repeated chips.** SOUND CHIPS no longer lives in ASSETS: it is **PRINT**, the C game of ENGINE (PRINT, RATE, GRIT, MIX), and when it is on it follows the engine. The PRINT echo was removed (the SPC700 has its own); TONE is now the console's real output filter (the Mega Drive model 1's). The 60 Hz driver moves to game D.
- **NEW SFX** (PRESET) is game B of 02 ASSETS. **DUTY** and **NOISE** live inside the DMG engine, where they are on the hardware; in ND07's CHIP waves, COLOR sets them.
- **Each chip with its own arithmetic:** the measured YM2149 DAC and its integer periods for tone, noise and envelope; the DMG's 11-bit period and noise dividers; the YM2612's logsin and exp ROMs, its envelope rate table, TOTAL LEVEL in 0.75 dB steps, F-NUMBER and the 9-bit DAC with its *ladder*; the SNES Gaussian table and the four BRR filters (the encoder picks the best one per block, also in PRINT); the 32 SCSP LFO rates. Square waves place their edges between samples: no aliasing.
- `tests/chips_test.c` checks the chips against hardware numbers.
- Sessions from 1.6 and 1.7 load (the DMG maps its old PULSE and NOISE).

## v1.7: boot and update

- **Boot screen:** the monolith is drawn, two orbits surround it, and "ND-07 // MONOLITH" is written with the version. It lasts 1.8 s, and any button or knob skips it.
- **Own update screen:** when you install a `.fwsc` from the page, the FM-1 shows the five steps (PACKAGE, CHECK HEAD, LOADER, CONFIRM, RESTART), the monolith filling up, and "DO NOT UNPLUG". If something fails, it shows UPDATE FAILED with its code.
- **Lighter:** the 3-BAND EQ curve is computed only when a knob changes (before, on every frame); unused code removed. No sound changes.

## v1.6: the chip as engine

- **03 CHIP ENGINE:** the voice can come from a game console's chip instead of 02: **YM2149** (three squares, noise, the 32-step envelope, BUZZER and SYNCBUZ, SID, DIGI), **YM2612** (4-operator FM, 8 algorithms, feedback, CH3 with per-operator pitch, SSG-EG, the DAC channel and the *ladder* step), **SPC700** (4-bit BRR, Gaussian interpolation, PMON, echo with an 8-tap FIR), **SCSP** (16-bit PCM with FM from any wave, PLFO, ALFO and DSP programs) and **DMG** (two pulses, wave RAM, 15- or 7-bit noise, hardware envelope and *zombie mode*). **ND07** is the original engine. Each engine has its seven knobs and its own screen. See the README.
- What was CHIP OSC is now inside: the 60 Hz *driver* (SWEEP, ARP, ARP SPD, STEPS) in C, for any engine; DUTY, NOISE and PRESET in D. SEL generates a NEW SFX with the engine you have.
- **09 3-BAND EQ** instead of VOWEL + SHIFT: low shelf, bell and high shelf (Simper SVF), ±15 dB, the frequency of each band, the bell's Q and OUT. The assets that used the mouth voice (MONSTER, UI ERR, ENGINE) were rebuilt with the EQ and an LFO on OUT.
- **TRANSIENT** is now game D of 06 ENVELOPES, and **SPACE** is game C of 13 MULTIBAND REVERB: 19 pages.
- **RTPC and CHAOS PAD + KEYS are hidden.** See the end of the README.
- No sound changes in anything that was not touched: with ENGINE ND07, the audio tests give the same result bit for bit as 1.5 (except those that go through HAPPY ACCIDENT, which now also randomizes the EQ). Previous sessions load; whatever was VOWEL + SHIFT starts flat.

## v1.5

- **SOUND CHIPS moves to 01 ASSETS** (games B and C): the console is chosen at start, together with the asset. Back to 21 pages.
- **SYNTH asset:** an open, sustained, dry saw with a bit of vibrato; the best starting point to hear what each chip does.
- **02 OSC & SAMPLE:** the oscillator as a wavetable seen from the side (the cycle in front, and behind it the same wave with less COLOR) and the sample as stems with tips.
- **10 VOWEL + SHIFT:** a mouth that says the vowel, opens with the sound and trembles with GROWL.
- **11 RES MOD FILTER:** the filled response is back, with the topography drawn on top.
- ASSETS in four columns.

## v1.4

- **22 SOUND CHIPS:** the last page prints all the sound through a game console's chip: YM2149 (Atari ST, MSX), YM2612 (Mega Drive), S-DSP (Super NES), SCSP (Saturn) and DMG (Game Boy). See the README.
- **Factory samples packed losslessly:** the same 16 bits, 136 KB less flash. They are unpacked into RAM when the slot is chosen.
- **Screens as vector toys:** one object per page, drawn in one-pixel lines that move with the sound, the knobs and the notes (see the table in the README). It replaces the trail field of 1.3: almost the same flash and 26 KB less RAM.
- **Polish:** knob names without odd abbreviations (BODY, DOWN, UP, KEY TRK, RING MIX, VALUE, REVERSE), messages that fit in the footer, code comments up to date, README reorganized and this history split out; unneeded test files and workflows removed.
- The sound of all tests is bit-identical to 1.2. Sessions from 1.1, 1.2 and 1.3 load.

## v1.3: work order and moving screens

**The pages follow the flow of a game SFX**, one button per step:

| Step | Button | Pages |
| --- | --- | --- |
| Start and create the source | **HOME** | 01 ASSETS · 02 OSC & SAMPLE · 03 CHIP OSC |
| Material | **ARP** | 04 GRAIN ENGINE · 05 SAMPLE LAB |
| Shape | **ENV** | 06 ENVELOPES · 07 TRANSIENT |
| Color | **EDIT** | 08 RESONATOR · 09 DESTROY · 10 VOWEL + SHIFT · 11 RES MOD FILTER |
| Glue | **GLO** | 12 OTT MULTIBAND |
| Place | **FX** | 13 DELAY + FLANGER · 14 MULTIBAND REVERB · 15 SPACE + MOTION |
| Move (what the game controls) | **LFO** | 16 LFO 1 + 2 · 17 RTPC · 18 CHAOS PAD + KEYS |
| Vary and deliver | **SEQ** | 19 VARIATION + MORPH · 20 PHYSICS TRIGGER · 21 BATCH + FIRE TEST |

- On power-up you are on **01 ASSETS**: choose a starting point, and move forward button by button.
- The RESONATOR moved from HOME to EDIT (it colors, it doesn't generate). LFO and SEQ changed places: first the sound is moved, and at the end it is varied and delivered. BATCH is the last page: the delivery.
- The audio chain did not change order, and the sound is identical (all audio tests give the same result bit for bit as 1.2). HAPPY ACCIDENT gives the same results as before. Sessions from 1.1 and 1.2 load.

**Screens as vector toys.** Each page has its own object, drawn in thin one-pixel lines in the theme colors, that moves with what plays, with the knobs and with the notes; in silence it keeps breathing slowly. The output is analyzed on every frame (256-point FFT, 24 bands from 60 Hz to 11 kHz, the level, the attacks and the last second of both). The object is drawn first, and the page's words on top. With HAPPY ACCIDENT everything spins faster for a moment. The references were used as inspiration (OP-1 screens, Kentaro plugins, HUDs, wireframe geometry, scientific plates), not copied.

| Page | Object |
| --- | --- |
| ASSETS | a small spectrum meter to the right of the status line |
| OSC & SAMPLE | A/B: the oscillator cycle wrapped around a spinning ring; the sample as its outline. D: a ring of strokes per voice, spinning faster the more they detune |
| CHIP OSC | the sound in 8-bit blocks; at rest, a square wave walks |
| GRAIN ENGINE | each grain a ring that is born where it reads, rises and shrinks (SIZE sets its size; reverse in white); the SPRAY edges dotted |
| SAMPLE LAB | the slot wrapped around a spinning ring, the tool as a sign at the center (<<, [ ], wedges, spring, arrows, return arrow, the monolith); what the tool touches, highlighted on the ring; where it sounds |
| ENVELOPES | the ADSR with nodes; the stage where the voice is, bright; the voice as a ring that grows with the envelope |
| TRANSIENT | each hit a wave from the attack; the gain as a needle |
| RESONATOR | the struck body, seen from above at an angle: one ring per mode, stacked like the material (METAL hexagonal plates, GLASS a goblet, WOOD boards, STRING strings, BELL a bell, DRUM a drum, TUBE a tube); each ring trembles while its mode sounds |
| DESTROY | a wireframe sphere passing through the shaper: HARD squares it, FOLD folds it, RECTIFY turns it into a dome; BITS snaps its points to a grid, RATE holds them; it swells with the sound |
| VOWEL + SHIFT | a topographic map of the spectrum (5 contours, newest on the outside); SHIFT rotates it |
| RES MOD FILTER | the last second of the spectrum as a receding family of curves, under the filter response |
| OTT | per-band wireframe solids (cylinder, prism, pyramid); an arrow: raises the gain it adds, lowers the gain it removes |
| DELAY + FLANGER | the echoes as slabs toward a vanishing point (FDBK how many, TIME how far they rotate) |
| REVERB | the room as a tunnel: SIZE spreads its frames, DECAY how long they stay lit; the ceiling is HIGH's decay and the floor LOW's; the sound enters frame by frame |
| SPACE | wavefronts from the source; as they pass they bunch up in front (Doppler) |
| LFO 1 + 2 | a harmonograph with the last 32 positions of the pen; each LFO's shape, small, next to its target |
| CHAOS PAD | the field from its corners, the finger's trail; in SPRING, the line that returns it to the center |
| VARIATION | A: the seed as a constellation. B: A is a cube, B an octahedron, and the mix travels between the two, transforming according to MORPH |
| PHYSICS | each hit a stem with a head; when touched, a ball bounces from hit to hit |
| BATCH | each new hit, a wave from its bar |

- **The featured value** (an idea from the OP-1's language, with its own shapes): when you turn a knob, its value fills the screen for 1.2 s, large, with thin-stroke drawn numerals, in that knob's color (orange if it has a lock).
- Cost: the screen redraws at 25 frames per second while something plays and at 15 at rest, outside of audio. Crisp lines cost less than the old trail field: the firmware takes almost the same flash (+0.6 KB) and uses 26 KB less RAM.

## v1.2: 15 ASSETS, starting points for sound design

A new page, the first one on the **SEQ** button: 18 base game sounds ready to play, each built from modules the ND-07 already has (they are not samples: they are patches, and everything can be edited).

| Family | Assets |
| --- | --- |
| Impacts | **EXPLODE** (noise that closes, a low body from the resonator and a room), **IMPACT** (struck metal, falling tone), **HIT** (a punch: a sine that falls quickly, saturated), **DEBRIS** (debris: PHYSICS DEBRIS over wood hits, each one a variation) |
| Weapons | **GUNSHOT** (bright noise click, clipped and compressed, with a bounce), **LASER** (saw that falls two octaves, with flanger and echo), **ZAP** (discharge: folded noise, bitcrush, ring mod, a bandpass that jumps) |
| Movement | **WHOOSH** (noise that grows through a bandpass that opens and closes), **RISER** (endless SHEPARD rise, the filter opening) |
| UI | **UI OK** (positive: rises a fifth), **UI ERR** (negative: low, with a buzz, drops a bit), **UI TICK** (short, high sine), **PICKUP** (the coin: a 25% pulse that jumps a fourth) |
| Game | **POWERUP** (rising 8-bit major arpeggio), **MAGIC** (metallic three-voice FM, glass resonator, long echoes), **MONSTER** (low voice with a moving VOWEL and GROWL), **ALARM** (two-tone siren while you hold the key), **ENGINE** (engine: with RTPC, INTENS speeds it up) |

- **How:** (in 1.3: **HOME** → 01 ASSETS.) **K1** chooses (the grid marks which one), **SEL** loads it and plays it. The top says LOADED, or **EDITED** in orange once you have changed something. The keys play it at any note.
- **Loading an asset** sets everything to its factory value and then the asset's settings; it does not touch your samples, SAMPLE LAB, BATCH, CHAOS PAD or the theme. It can be undone with **UNDO**.
- **From there to variations:** each asset comes with its **VARY** (K2) and its **HAPPY ACCIDENT** family (K3 HA KIND: IMPACT, WEAPON, WHOOSH, UI, MAGIC...): HAPPY ACCIDENT mutates without leaving the sound type. Then **SEQ ×3 → BATCH** with MATCH gets 8–16 variations recorded at an even level. **K4 OUT** is its volume.
- **Levels:** the 18 sound roughly equally loud (the loudest 300 ms near −15 dBFS, peaks below −1.5 dB), checked in `tests/assets_test.c`, which also saves them as WAVs in `build/host/assets/`.
- The SEQ and LFO pages are renumbered (15 VARIATION is now 16, and so on up to 21 CHAOS PAD); **SEQ** reaches ASSETS first and once more to VARIATION. The header chain has one extra stroke.
- Fixed: the sample could read 1 sample past its end when a loop wrapped (no audible effect, but outside the array). The audio of everything else did not change (bit-identical result).

The 1.1 session does load (the asset starts at EXPLODE, unloaded).

## v1.1: EVA-01 theme (Acid Eva-01)

A new theme, the fifth, and the startup theme in a new session: the "acid tech" graphic with the **01 TEST** palette.
**Purple** = structure (the page number, the lines, the messages), **lime** = what you touch, **green** = the signal,
**orange** = lock or warning. Flat blocks, corner cut marks on the display, no frames.

- **Header:** the page number in a purple block (lime during HAPPY ACCIDENT), the name in large type, and below it the chain (one stroke per module; lime = current page) and the games A B C D.
- **Knobs:** four cells in their color (K1 lime, K2 green, K3 purple, K4 bone). The knob you just turned **fills its cell** for 1.2 s, black on color. Above: the knob (a dotted arc; a list: its positions) and a bar (orange = lock; green = LFO, purple = RTPC / MOD ENV, bone = pad or aftertouch). Numbers are large with a small unit; words are in a medium cut. An empty cell is hatched.
- **Footer:** SEL in lime with what it does on that page; messages (LOCKED, HAPPY ACCIDENT, ...) in a purple bar.
- **Text:** three new Inter fonts (SIL OFL, `assets/fonts/`), 4-bit antialiasing, generated with `tools/gen_eva_font.py`. `cv_text` now blends the edges with what is beneath them: the text looks clean even over color blocks. Uppercase, figures and signs only (about 21 KB of flash); the display texts still use Terminus.
- **Everything fits:** `tests/eva_fit_test.c` goes through every parameter at every value (over 14,000) and every name: nothing gets cut. On the other themes, long names are no longer cut either (TARGET 1, 10 MOD SRC, CHIP PLS...).
- Details: SHIFT above 1 kHz is shown as `+1.25k`; KEYS = VARIANT (it was VARIATNS); page 18 is called LFO 1 + 2. The 32 px font (24 KB) was replaced by the 16 px one drawn at double size: the firmware did not grow from the new fonts.

The audio did not change (bit-identical result). The 1.0 session loads too, with its theme: **SEL + OCT+** until it reads EVA-01.

## v1.0

**09 VOWEL + SHIFT** (button **EDIT**, second page; in the chain after DESTROY and before the filter):

| Game | Knobs | What it does |
| --- | --- | --- |
| A | VOWEL, SIZE, RES, V MIX | Formant filter: three band-passes at the formants of **U O A E I**, with continuous morphing between them (VOWEL accepts LFO, MOD ENV, RTPC and the pad: a mouth that speaks). **SIZE** moves the formants ±12 st (down = bigger creature). **RES** = how narrow. The screen draws the real response. |
| B | SHIFT, FDBK, S TIME, S MIX | **Frequency shifter**: moves all frequencies by the same Hz (0.2 Hz to 2 kHz, ±; fine near 0). Sounds metallic, inharmonic, robotic. With **FDBK** and **S TIME** (1–90 ms) the output feeds back into itself: the spiral that rises or falls endlessly (barber pole), sci-fi, unstable energy. The screen shows the partials of the last note (gray) and where they go (color), and the feedback echoes. |
| C | GROWL, G RATE | A rough, irregular tremolo (15–120 Hz) before the formants: throat, growl, engine. |

Off (V MIX, S MIX and GROWL at 0) costs nothing, and the sound is identical. It runs from flash, like the source; its real cost shows in the CPU readout in the footer.

**From FM-1 to computer:** in `web/index.html`, SAMPLES tab, **⇩ DOWNLOAD SLOT (.wav)** downloads the active slot as it sounds (a recording, a BOUNCE, whatever you did in SAMPLE LAB, or a factory sound): 16-bit, mono, 22.05 kHz, named and dated (`ND07_USER_3_20261117_134500.wav`). Useful for sketches and for moving material into REAPER; for the final asset, record the USB output at 44.1 kHz. Via SysEx: `LEN` (6) and `READ` (7) (see the MIDI table).

The 0.9 session does not load (20 pages, new parameters).

## v0.9: creative tools

| Tool | Where | What it does |
| --- | --- | --- |
| **MOD ENV** | 06 ENVELOPES, game C | A second one-shot envelope per note: rises over M ATK, falls over M DEC (curve), and moves **M AMT** (±) of any parameter (**M TGT**). The pitch drop of an impact, the sweep of a laser, a filter that opens. The screen draws the curve and the live value. |
| **PHYSICS TRIGGER** | 16 (SEQ ×3) | A key plays a pattern of hits: **BOUNCE** (bounces that get closer together and weaker), **DEBRIS** (many at first, then loose, each at its own level), **ROLL** (even and restless), **STUTTER** (machine gun), **SCATTER** (random while you hold the key: drops, sparks, ambiences). HITS, TIME, FALL (how much the level drops), PITCH (how much the tuning changes toward the end), JITTER. The pattern comes from the SEED: same seed, same pattern. With VARY, each hit is a variation. SEL plays it with the last note. |
| **SAMPLE LAB** | 05 (ARP ×2) | Works on the active slot in place, without spending CPU when played: REVERSE, CROP (to the loop region of 01 C), FADE IN / FADEOUT (over AMOUNT), 1/2 SPD (an octave down, twice as long, up to 1.48 s), 2x SPD, MAX LVL (normalize) and REVERT (the slot as saved). SEL applies; SAVE stores it in flash. With BOUNCE first, any engine sound becomes material. Pre-verb: REVERSE, BOUNCE with reverb, REVERSE. |
| **HA KIND** (recipes) | 14, game B | HAPPY ACCIDENT (REC button) inside a recipe: FREE (as always), IMPACT, WHOOSH, UI, MAGIC, MONSTER, WEAPON, AMBIENT. Each press gives a new sound of that type; it respects the locks and HA AMT; it does not change slot. |
| **GESTURE** | 19, game B · SEL | Records a movement of the Chaos Pad (up to 4 s), and each note repeats it: 1-SHOT or LOOP. Armed with SEL on page 19, or with **● GESTURE** on the phone page; saved with the session. |

**Phone as Chaos Pad:** `web/index.html` now has the ● GESTURE button, full screen, and keeps the screen on. See "Connect the phone".

There were 19 pages in 0.9 (in 1.0 there are 20: from VOWEL + SHIFT on, the following ones go up one number); the 0.8 session does not load. *(The page numbers in the earlier version sections below are those of their time; the module table has the current ones.)*

## v0.8: redesigned interface and fixes

**The screen, top to bottom:**

- **Chain map** (top, in place of the "// MONOLITH" label): one mark per module, grouped by button. Bright and colored = the module is acting on the sound; underlined = the page you are on. At a glance you know what is on, without paging through.
- **Page:** the number in a pill, the name, and the knob games (A B C D; only if there is more than one).
- **Knobs by what they are:** lists are drawn as their positions in a row (two-option ones, like a switch; in OFF / BYPASS they are dimmed); ± are filled from the center; the rest from the left. The value is in white and the name in gray. **Orange with a padlock** = locked. **Dot + value in color** = something is modulating it (LFO, RTPC, pad or aftertouch), and the number is its value at that moment.
- **Footer:** what **SEL** does on this page (REC ARM, NEW SFX, PLAY PASS, NEW SEED, BATCH / FIRE / STOP, SWEEP, RANDOMIZE), lock + number of locks, the octave if it is not 0, arrow + UNDO steps, an orange box if the recorded sample is not in flash, the CPU (on the device) and an **output meter** (−48..0 dBFS, the last 3 dB in orange, with a 1 s peak hold).

**Order:**

- **MORPH** is no longer a page with a single knob: it is in **13 VARIATION + MORPH, game B** (MORPH, HA AMT, EVOLVE), next to BATCH, which is the one that uses A and B. **SEL + OCT− / OCT+** store A / B in that game. There are 17 pages.
- **LAYER** moved from the envelope to **01 OSC & SAMPLE, game D** (it is part of the source), with its own screen: each layer, its tuning and its level.
- **Destination list** (LFO, RTPC, pad, aftertouch): only what the sound can hear. 18 entries that did nothing were removed (seed, batch modes, REC, MATCH...).
- The "SEL: …" notices and repeated texts were removed from the screens (they are in the footer); the CHAOS PAD no longer draws over its texts; SPACE draws distance rings and shows level, real low-pass and reverb; BATCH shows the gaps for the hits to come.

**Fixed:**

- When a BATCH finished with RESEED, the "NEW SEED" notice was lost.
- Keys = variations: releasing one key cut the note even if another key was still pressed.
- **BOUNCE** now leaves OUT so the sample plays at the level it was recorded at (as far as OUT 100% allows).
- After an OVERDUB, the loop points are searched again at the zero crossings of the new sample.
- SPACE no longer starts from an old filter state on power-up (a possible click).
- The screen no longer redraws 20 times per second at rest on 7 of the pages; it does while there is sound (including reverb tails).
- The 0.7 session does not load (the destination list changed).

## v0.7: a pillar for game assets

Built from the REAPER version, designed for what a game engine does with a sound.
**The pages changed numbers** (grouped by button; table below, already in the 0.8 order). The 0.6 session does not load.

| What | Where | What for |
| --- | --- | --- |
| **Keys = variations** | 13 VARIATION · KEYS: VARIANT | Each key triggers variation *n* of the last note: same seed, same result, always. SEL: new seed |
| **Seed, HA AMT, EVOLVE** | 13 VARIATION | VARY sets the randomness per hit; HA AMT sets how much HAPPY ACCIDENT moves; EVOLVE pushes 3 parameters on each note (steps with UNDO) |
| **LFO HIT RND / AMP ENV** | 15 LFO · SHAPE | A random value per hit (or per variation), and the envelope as a modulation source |
| **FIRE TEST** | 14 BATCH, game B · SEL | Fires at RATE (30..1200 rpm) from a pool of variations: RANDOM, NO REPT or SHUFFLE, like a random container |
| **Meter + MATCH** | 14 BATCH, game C | Peak of each hit in dBFS, SPREAD between the loudest and the quietest, and the mean; with MATCH ON, at the end of the BATCH it adjusts OUT so the mean lands on TARGET |
| **START > LOOP > STOP** | 01, game C · LOOP: SUSTAIN | While you hold, the loop (L POS, L LEN, XFADE, at zero crossings); on release it continues to the end of the sample |
| **REC: OVERDUB / BOUNCE** | 01, game B · REC | OVERDUB adds the new take to the slot (same level, normalized). BOUNCE records the sound to the slot and leaves the chain dry (SAMPLE, effects at 0, with UNDO) to keep designing on top |
| **LAYER 2 / 3** | 01, game D | Layers of the same source: L PITCH (e.g. −12 st, body), DETUNE (a detuned double), L LEVEL |
| **SHEPARD** | 01 · WAVE 15 | Six sines in octaves under a bell: endless rise (COLOR > 50%) or fall (< 50%). Charge-ups, alarms, tension |
| **RTPC** | 16 RTPC | A 0..100% value (INTENS) through a curve (LINEAR, EXP, LOG, S-CURVE) toward 3 destinations with their amount. SEL: sweep 0 → 100% in SWEEP with the note held (engine speeding up, something charging) |
| **SPACE + MOTION** | 12 SPACE | DIST (level, air absorption, more reverb), OCCLUDE (a wall: muffled and −12 dB), PASS-BY (each note passes from side to side in that time) with DOPPLER in semitones. SEL: play a pass |

## v0.6: 14 CHIP OSC

Console-style 8-bit sound for retro SFX (**HOME** button, second page: 02 since 0.7).

- **Three new waves** in WAVE (or with ALGORITHM): **CHIP PLS** (the NES pulse with its 4 widths: **DUTY** 12.5 / 25 / 50 / 75%), **CHIP TRI** (the 32-step 4-bit triangle) and **CHIP NSE** (15-bit LFSR register noise, like the NES's; **NOISE** LONG or SHORT 93, the periodic "metallic" noise; COLOR = how fast it runs).
- **The 60 Hz frame** (over any source, including samples and grains): on a console the sound driver changed everything once per video frame, and that is half of the 8-bit sound.
  - **SWEEP** ±: the pitch rises or falls each frame (jumps, lasers, drops). Fine near 0, up to 2/3 of an octave per frame.
  - **ARP**: OCT, 5TH, 4TH, MAJOR, MINOR, TRILL, OCT DN (cycling) and UP 4TH / UP 5TH / UP OCT (rise once and stay: the coin). **ARP SPD** = frames per step (1 = 60 Hz).
  - **STEPS**: the volume in 16 levels that change at 60 / 30 / 15 Hz, like the NES's 4-bit volume.
- **PRESET + SEL**: pick the type (**COIN, JUMP, LASER, HIT, POWERUP, EXPLODE, BLIP**), and each press of **SEL** makes a new sound of that type, with random values within its recipe, like sfxr. It only touches the source, the envelope, TUNE and this page; it respects the locks; the rest of the chain (resonator, DESTROY, OTT, reverb) still adds on. Combine it with **VARY + BATCH** to get 8–16 variations of a coin in a single take.
- The screen draws the pitch of the first 0.8 s (SWEEP + ARP) exactly as it will sound.
- With SWEEP 0, ARP OFF and STEPS OFF it costs nothing: the result is identical to before.

**Fixed:** the "audition" (the short C4 note that plays after HAPPY ACCIDENT or when randomizing a module) did not sound: the note was released before the attack. It now lasts 150 ms.

## v0.5

- **13 CHAOS PAD + KEYS** (LFO button, third page): an XY pad like the Korg Kaoss Pad, from the phone or the computer. **X TGT / Y TGT** = any parameter (the same list as the LFOs), **X AMT / Y AMT** = how much and in which direction (±). **PAD**: SPRING (on release it returns to where it was), LATCH (it stays), PLAY (touching the pad triggers the last note: the pad as an instrument). Via MIDI: **CC16 = X, CC17 = Y, CC18 = touch/release**. The screen shows the pad, the finger, and where each axis goes. SEL on this page: random destinations.
- **Aftertouch as a modulation source:** **AT TGT / AT AMT**. It arrives via MIDI (channel pressure and poly pressure) or from the FM-1 keys (below).
- **Velocity from the FM-1 keys (beta, OFF by default):** **KEY VEL** = OFF / VEL / VEL+AT, **SENS** = how much force is needed for 127. The FM-1 has no velocity: its keys are domes with a carbon pad, and the chip can measure the resistance of 20 of the 27 keys (rows PA7 and PA8; the 7 keys in the top row have no converter and sound with a fixed velocity). It is the method of [Velo / MONK-1](https://github.com/charlesvestal/fm1-monk) (Charles Vestal), simplified. With KEY VEL on, each note waits about 6 ms for its measurement. **Not tested on hardware:** if something odd happens with the keys or the LEDs, turn it off.
- **Web page `web/index.html`** (Web MIDI, nothing to install):
  - **CHAOS PAD:** the XY pad at full screen, a pressure strip (aftertouch) and a 13-note keyboard with velocity based on where you touch the key.
  - **SAMPLES:** drag any audio (WAV, MP3, AIFF, OGG, FLAC); it is converted to mono 22.05 kHz, trimmed and normalized; you hear it as it will sound, and it is sent to one of the 8 slots via SysEx (and saved to flash).
- Cleanup: the oscilloscope and the saturation table, which were no longer used, were removed (~2 KB of flash and some CPU in the audio interrupt), with no compiler warnings in the app.

## Page table for v0.6 (for comparison)



| # | Button | Module | Knobs A | Knobs B |
| --- | --- | --- | --- | --- |
| 01 | HOME | OSC & SAMPLE | SOURCE (OSC / SAMPLE / MIX), WAVE (14 waves), SAMPLE (slot 1..8), BLEND | TUNE, COLOR, STRETCH, LOOP |
| 02 | HOME ×2 | **RESONATOR** | MATERL, PITCH, DECAY, RES MIX | DAMP, SPREAD, HIT POS, KEYTRK |
| 03 | ENV | AMP ENVELOPE | ATTACK, DECAY, SUSTAIN, RELEASE | GLIDE, VELO, PITCH, OUT |
| 04 | ENV ×2 | **TRANSIENT** | ATTACK, SUSTAIN, TIME, OUT | — |
| 05 | EDIT | RES MOD FILTER | FREQ, RES, MODE, SLOPE | DEPTH, RATE, MOD SRC, ANALOG |
| 06 | EDIT ×2 | **DESTROY** | DRIVE, SHAPE, BITS, RATE | RING HZ, RNG MIX, TONE, MIX |
| 07 | ARP | GRAIN ENGINE (on the sample) | POS, SIZE, DENS, SPRAY | REV %, GRAIN, FREEZE, RND PIT |
| 08 | SEQ | OTT MULTIBAND (A B C D) | A: DEPTH, TIME, UPWD, DOWNWD · B: IN, OUT, STYLE, PLACE | C: LOW, MID, HIGH, THRESH · D: X-LO, X-HI, SOLO |
| 09 | FX | DELAY + FLANGER | TIME, FDBK, DLY MIX, ROUTE | RATE, DEPTH, REGEN, FLG MIX |
| 10 | GLO | MULTIBAND REVERB | SIZE, DECAY, PRE-DLY, REV MIX | LOW x, HIGH x, X-LO, X-HI |
| 11 | LFO | LFO x2 | SHAPE, RATE, MIX, TARGET (LFO 1) | SHAPE, RATE, MIX, TARGET (LFO 2) |
| 12 | LFO ×2 | **MORPH + BATCH** | MORPH, VARY, BATCH (mode), COUNT | SPACE, GATE |
| 13 | LFO ×3 | **CHAOS PAD + KEYS** (A B C) | A: X TGT, X AMT, Y TGT, Y AMT | B: PAD, KEY VEL, SENS · C: AT TGT, AT AMT |
| 14 | HOME ×3 | **CHIP OSC** | DUTY, SWEEP, ARP, ARP SPD | STEPS, NOISE, PRESET |


## v0.4

*(The page numbers in the v0.4 and v0.5 sections are those of that time; the table above has the current ones.)*

- **02 RESONATOR:** a bank of 6 resonators (modes) that turns any source into a struck object. **MATERL:** METAL (free bar), GLASS, WOOD, STRING (harmonic), BELL (hum, prime, minor third, fifth, nominal), DRUM (circular membrane), TUBE (odd harmonics). PITCH ±24 semitones; with **KEYTRK** ON it follows the key, OFF stays at C3. DECAY 20 ms–8 s; **DAMP** makes the high modes die out faster (wood = a lot, glass = little); **SPREAD** opens or closes the distance between modes (50% = the real material); **HIT POS** is where it is struck (near the edge = bright, at the center = the even modes almost vanish). The best source is something short with noise: NOISE with a short decay, ZAP, GLITCH, or your recordings. The screen shows where the modes fall and how loud they are.
- **04 TRANSIENT:** a transient shaper with three envelope followers. **ATTACK** ±100 raises or cuts the hit (−100 turns it into a swell); **SUSTAIN** ±100 lengthens or dries the tail; **TIME** scales the times (0.1x–10x); OUT compensates. Below about −70 dB it does not act: it does not raise the background noise.
- **06 DESTROY:** DRIVE up to +36 dB toward SOFT (tanh), HARD (clip), FOLD (wavefolder) or RECTIFY (full-wave rectification: raises an octave); **BITS** 16→2; **RATE** lowers the sample rate (44.1 kHz → 223 Hz, with aliasing, on purpose); **RING HZ / RNG MIX** ring mod 20 Hz–4.7 kHz; **TONE** 12 dB low-pass; **MIX** dry/wet. Radios, robots, retro UI, glitches, laser weapons.
- **12 MORPH + BATCH:**
  - **MORPH A↔B:** store two patches and move between them. On page 12: **SEL + OCT-** stores **A**, **SEL + OCT+** stores **B**. Turn **MORPH**: each continuous parameter travels from A to B (list parameters switch at 50%), and **locked parameters do not move**. MORPH accepts an LFO (a slow saw = an energy build-up) and CC11 via MIDI. When you edit another knob, the panel stays at the current mix and the morph is released (the header says MORPH while it is active). Quick flow: store A, ☢ HAPPY ACCIDENT, store B, turn MORPH.
  - **VARY:** each note comes out a bit different: pitch, filter, decay, the resonator, the drive, the volume, the grain position, and even 1% of the sample start. It is the Wwise/FMOD round-robin, done in the sound. 0% = off.
  - **BATCH** (press **SEL** on page 12): plays COUNT hits (4, 8, 12, 16) with the last note you played. **SPACE AUTO** waits until the tail drops below −60 dB before the next hit (long tails do not pile up), or sets a fixed 0.5–7.5 s; **GATE** is how long each note is held. Modes: **RANDOM** (each hit with its VARY), **A>B** (hits go from A to B in equal steps, no randomness: small to big, clean to destroyed) and **A>B+RND** (both). Records a single take in REAPER via USB and cut it at the silences (Dynamic Split). SEL again stops it.

## Before v0.4

- **Oscillators:** SINE, TRI, SAW, SQUARE, PULSE, SUPRSAW, NOISE, SUB-SAW, FORMANT, METALFM, PADSCAN (PolyBLEP antialiased). **COLOR** changes with the wave: pulse width, supersaw detune, noise brightness, wavetable morph, or which part of the sample PADSCAN scans.
- **Samples:** 8 slots with factory sounds (BOOM, METAL, ZAP, GLITCH, WHOOSH, VOX AH, BELL, DRONE), tuned to C4. **Recording to a slot:** on page 01, press **SEL** (REC ARMED), then play a note: it records the FM-1 output (all processing, reverb included) up to 1.48 s or up to 0.6 s of silence. **SAVE** stores it in flash. **SAMPLE LAB → TOOL FACTORY** returns the slot to its factory sound.
- **OTT:** the OTT preset algorithm from Ableton (the one that copies Xfer's OTT): 3 Linkwitz-Riley bands at 24 dB/oct at 88.3 Hz and 2.5 kHz, RMS detection, downward compression (66.7:1 / ∞:1) and upward (1:4.17) per band. DEPTH, TIME, UPWD, DOWNWD, IN, OUT, LOW/MID/HIGH, THRESH, SOLO, STYLE (OTT, SMOOTH, PUNCH, AGGR) and PLACE (PRE FX / POST FX).
- **Delay + Flanger** (4 routes), **multiband reverb** (LOW / MID / HIGH, each with its own decay) and **2 LFOs** assignable to any parameter (now also to the new modules and to MORPH).

## CPU optimizations (v0.4)


- **Block-based, RAM-resident engine:** the chain processes 64-sample blocks, module by module (each checks its switches once per block and keeps its state in registers), and the heavy stages (resonator, transient, DESTROY, filter, OTT, delay, flanger, reverb and output) run from RAM (`.ram_text`, ~12 KB) instead of being read from flash through the XIP cache. They make no calls, as `tools/build.py` requires. The oscillators stay in flash due to their size. The result is bit-identical to the sample-by-sample engine (patches without randomness). Measured gain on the host: −12%; the RAM gain only shows on the device.
- **The whole engine is mono:** −9 to −17% depending on the patch.
- **Tails no longer load the voice chain:** ~90 ms after the voice goes silent, resonator, transient, DESTROY, filter and OTT PRE stop computing; only delay and reverb continue. A one-shot with its reverb tail dropped from ~1210 to **~565** (−53%), the typical SFX case.
- **Rest:** after ~1.1 s of total silence, the whole engine sleeps until the next note.
- Each module's coefficients are only recalculated when one of its knobs (or its LFO) moves.
- Reverb: 32-bit feedback and modulation every 8 steps; limiter: one division every 4 samples.
- **Fixed** (also present in v0.3): at silence, the filter and the OTT crossovers were left with a DC offset of a few LSBs, which the OTT boosted ~20 dB and sent to the delay and reverb. They are now released.

With everything on at once (MIX + supersaw + stretched sample + OTT POST + delay + flanger + reverb + 2 LFOs + the three new modules) it is ~1790 (v0.3, with fewer modules, used ~1920 in its worst case). The footer shows the real CPU on the device; if it goes above ~90% and crackles, use the table above.
