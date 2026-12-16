# ND-07 // MONOLITH · FM-1 · Development

For those who build, test or publish ND-07. To use the firmware, see the [README](../README.md).

## Build and test

```sh
sh tests/run_tests.sh                              # the full suite (the same one GitHub Actions runs)
sh tests/run_host.sh tests/scripts/nd07_v04.txt    # resonator, transient, DESTROY, MORPH and BATCH: build/host/nd07.wav and PNG
sh tests/run_host.sh tests/scripts/nd07_tour.txt   # the tour of the earlier modules
sh tests/run_host.sh tests/scripts/pad.txt         # CHAOS PAD and aftertouch over MIDI
sh tests/run_host.sh tests/scripts/import.txt      # a sample via SysEx, as the web page sends it
sh tests/run_host.sh tests/scripts/chip.txt        # 02 ASSETS B: one NEW SFX of each type; on DMG and YM2149
sh tests/run_host.sh tests/scripts/engines.txt     # 01 ENGINE: the console chips, one note each
sh tests/run_host.sh tests/scripts/nav.txt         # group buttons: one tap = next game, two taps = next module
sh tests/run_host.sh tests/scripts/intro.txt       # SPC700 and SCSP: the boot sample
cc -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o /tmp/ct tests/chips_test.c -lm && /tmp/ct   # the chips against the hardware numbers
sh tests/run_host.sh tests/scripts/variation.txt   # 15 VARIATION: keys = seeded variations
sh tests/run_host.sh tests/scripts/sustain.txt     # 03 LOOP SUSTAIN: START > LOOP > STOP
sh tests/run_host.sh tests/scripts/motion.txt      # RTPC (sweep) and 13 C SPACE (PASS-BY)
sh tests/run_host.sh tests/scripts/layers.txt      # 03 D: LAYER 3 and the SHEPARD wave
sh tests/run_host.sh tests/scripts/bounce.txt      # REC BOUNCE and BATCH with MATCH
sh tests/run_host.sh tests/scripts/overdub.txt     # REC OVERDUB
sh tests/run_host.sh tests/scripts/physics.txt     # 16 PHYSICS TRIGGER: BOUNCE, DEBRIS, SCATTER
sh tests/run_host.sh tests/scripts/lab.txt         # 05 SAMPLE LAB: REVERSE, 1/2 SPD, REVERT
sh tests/run_host.sh tests/scripts/modenv.txt      # 06 C MOD ENV and the HAPPY ACCIDENT recipes
sh tests/run_host.sh tests/scripts/assets.txt      # 02 ASSETS: choose, SEL loads and plays, HAPPY ACCIDENT in the family
cc -O2 -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o /tmp/at tests/assets_test.c -lm && /tmp/at   # all 19 as WAV + levels
sh tests/run_host.sh tests/scripts/screens.txt     # all pages and games (screenshots to review the theme)
python3 tools/gen_screens_tour.py                  # regenerates screens.txt if the pages change
sh tests/run_host.sh tests/scripts/eva_states.txt  # the 07 ACID theme: freshly turned knob, lock, HAPPY ACCIDENT, modulation
python3 tools/gen_eva_font.py                      # regenerates firmware/gen/eva_font.h (07 ACID theme fonts)
sh tests/run_host.sh tests/scripts/gesture.txt     # pad GESTURE: recorded (SEL and CC19) and repeated by the note
sh tests/run_host.sh tests/scripts/eq.txt          # 09 3-BAND EQ: LOW, MID, HIGH over noise
sh tests/run_host.sh tests/scripts/export.txt      # the slot back as WAV (SysEx LEN / READ)
cc -O2 -Wall -o /tmp/sense_test tests/sense_test.c && /tmp/sense_test   # velocity with synthetic presses
python3 tools/make_install_page.py && node tests/web_install_test.mjs   # the installer page (against a simulated FM-1)
python3 tools/gen_nd07_tables.py                  # tables (sine, tanh, filters, dB, μ-law...)
python3 tools/gen_samples.py                      # the factory samples
```

## The code

`firmware/src/nd07.c` is the app. It includes, in order, its parts from `firmware/src/nd07/` (a single compilation
unit; everything stays `static`):

| file | contents |
|---|---|
| `params.c` | the parameters: ranges, names, pages; how the engine reads them (Q8) |
| `coef.c` | DSP helpers, the sample bank, the coefficients (k_update) |
| `voice.c` | the LFOs and the voice: oscillators, sample, grains and effects, sample by sample |
| `chips.c` | 01 ENGINE: the console chips |
| `chain.c` | the block chain (stage_src .. stage_out), PRINT, the audio interrupt |
| `actions.c` | the notes and what the controls do: pages, assets, recipes, sample lab, undo, locks |
| `screen.c` | the screen: header, CRT, the motion layer and its kit |
| `screen_parts.c` | the solids, the working chips, the update and start screens |
| `draw.c` | each page (draw_vis), the knobs, the footer |
| `session.c` | the session in flash, input, the main loop |

## Chip rules

Integers only, no 64-bit division, and no constants that look like ROM addresses
([docs/dinghy/RULES.md](dinghy/RULES.md)). Checked by compiling to 32-bit RISC-V without FPU (-O1, -O2, -Os). Tested
with 300 random patches using all modules: never exceeds the limiter ceiling, and no DC offset or resonator
instability.

## CPU

Measured on the host (instructions per sample; the reference for engines that fit on the FM-1 is ~1000–1500). The table
shows the cost of each module when enabled, over the default patch (~1015). **The whole engine is mono** (the output
sends the same signal to L and R): delay, flanger, reverb and 3-BAND SMASH process a single channel.

| Module | Cost | How to reduce it |
| --- | --- | --- |
| 3-BAND SMASH (PRE or POST FX) | ~270 | STYLE BYPASS or DEPTH 0 = 0 |
| 24 dB filter with ANALOG | ~265 | 12 dB: ~150 · **ANALOG 0** (linear): −105 |
| Reverb | ~250 | REV MIX 0 = 0 |
| RESONATOR | ~210 | RES MIX 0 = 0 |
| SUPRSAW | +170 over SAW | — |
| DESTROY (all on) | ~110 | each part turned off costs nothing |
| TRANSIENT | ~95 | ATTACK and SUSTAIN at 0 = 0 |
| 3-BAND EQ | ~50 per band | a band at 0 dB costs nothing; all flat = 0 |
| ENGINE (one chip) | replaces the oscillator: DMG, 2A03 and YM2149 cost a little more per edge (BLEP); SCSP +160 (with DSP); YM2612 +225; SPC700 +310 (with echo; the BRR encoder tries its four filters) | ENGINE ND07 = 0 |
| Delay / Flanger | ~80 / ~30 | MIX 0 = 0 |
| LAYER 2 / 3 | the SOURCE ×2 / ×3 (with SUPRSAW, the most expensive) | VOICES MONO = 0 · in SAMPLE, only with STRETCH 1.00x |
| SHEPARD | ~ same as SUPRSAW | — |
| SPACE | very little | DIST, OCCLUDE, PASS-BY at 0 = 0 |

PRINT (ENGINE C) costs little (one sampling step, one converter and one filter per sample). On the unit, it shows in the
footer.

## Publishing

**One-time setup:** on GitHub, go to **Settings → Pages → Build and deployment → Source: GitHub Actions**. Until then the
page is not published (the firmware still builds and is stored under Actions → **nd07-fwsc**).

The full cycle of an update: merge (or push) to `main` → GitHub Actions builds the firmware, runs the tests and publishes
the installer page with that `.fwsc` (about 5 minutes) → open the page → Install. The installer page is available at
`https://richcer87.github.io/ND07-MONOLITH-FM-1/install.html`.

The Chaos Pad, samples and backup page (`web/index.html`) goes out with it, at
`https://richcer87.github.io/ND07-MONOLITH-FM-1/` (the workflow copies all of `web/` to the site).

**Releases and the stable channel.** A release is a tag: `git tag v1.0 && git push origin v1.0`. The workflow builds the
release packages (identity `FM-1_4707Y` for release X.Y, the version on the start screen), their `SHA256SUMS` and a build
attestation, and publishes them on GitHub Releases. The next build of `main` (a push, or *Run workflow* on `main`) puts
the newest release's FM-1 package on the site as `fw/stable/nd07.fwsc` with `fw/stable/release.json`: the installer
page offers it first, and `tools/ND07-Update.cmd` downloads it. The latest build of `main` stays at `fw/nd07.fwsc` for
testing. Public numbers start at 1.0 (internally 2.0, after the 1.9.9.x development builds).
Each release's notes end with the same two links, so people who like it can say so and people who hit a problem know
where to go: *Bugs and ideas: [Issues](https://github.com/richcer87/ND07-MONOLITH-FM-1/issues/new/choose) · If ND-07 is
useful to you, rate it on the [FM-1 Firmware Hub](https://thefirmwarehub.com/firmware/nd07monolith/).* The quick start
card (`assets/quickstart.png`) uses screens from the host simulator; when a page it shows changes, shoot them again.

The installer page uses the SLOOP update protocol (`web/fm1ota.js`, `web/fm1pkg.js`, Leo Kuroshita, GPL-3.0), bundled
into a single file (`python3 tools/make_install_page.py` generates it from `web/install.src.html`), so it also works
when opened from disk. It only accepts ND-07 packages (`FM-1_4707N`) that include the update loader, and it checks the
package CRCs before writing.

**The FM-1 Firmware Hub** is used to return to the official firmware and to publish ND-07 for others. It installs with
one click from the browser, checks the package, and lets you go back to the official firmware. It is not for iterating,
though: it only lists firmware tested on a real FM-1, reads the repository once a night, and offers the latest *release*
(the ones created by `git tag vX.Y && git push --tags`, with build attestation). Submission starts at
`https://thefirmwarehub.com/submit/`; before that, check "Is my identity free?" for `FM-1_4707N`. `fmhub.json` already
has the listing, and `assets/fmhub.png` is its picture (a 512 × 512 title card with the 3-BAND SMASH screen from the host simulator).
Both flash chips are accepted (Puya P25Q80 `0x856014` and UC25HQ80 `0xB36014`, `firmware/hal/fm1_flash_map.h`), as the Hub asks. Its rules for `fmhub.json`: `what` up to 300 characters of plain text, `sounds` set (`own`: the factory samples are synthesized by `tools/gen_samples.py`), and after a first submission the `verify` code from the Hub's mail.

The package identity is `FM-1_4707N` (4707 = N D 0 7; `FM-1_950` already belongs to CS-1).
