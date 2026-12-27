# CLAUDE.md — FRDM-MCXN236 Stylophone

Full project context. Read it fully before helping. Settled choices: `docs/DECISIONS.md`.
Concepts: `docs/LEARNING.md`. Hands-on technique: `docs/WORKSHOP.md`.

## Who I am and how to work with me
- Developer, strong coding, **near-zero electronics**. Windows + VS Code; dev tools live
  on Z:, C: stays clean. Goal beyond this build: do electronics projects on my own.
- **Teach as you go:** for every step, say what it is, why it works (down to the physics),
  and how to do and verify it. New concepts go into `docs/LEARNING.md`, techniques into
  `docs/WORKSHOP.md`.
- **My learning method:** understand one layer down and treat the rest as a black box;
  run it first, then dissect it; park deep questions; work in ~1 h steps. I'm a
  perfectionist, so keep me moving.
- **Don't guess.** Check the board docs, netlist and parts list before stating anything.
- **Look before designing:** before settling a design, see how others solve it (products, engineering guides,
  forums, Reddit; several, not one), then say which pattern we follow and why. Do the same for older choices.
- **Name board pins by their silkscreen label** (`P0_29`, `3V3`, `GND`, `5V`), never by
  header number (`J2.1`); the header numbers aren't printed on the board.
- **Least code:** fewest lines, reading like pseudocode. One folder per feature.
- **Docs:** minimal, bullet points, technical English, no padding.
- **Incremental commits:** one working, tested step per commit. No Claude/AI attribution.
- **Public repo** (github.com/Sharkaboi/SharkoPhone): no WIP, build output, SDK copies,
  machine paths or personal info. Private material goes in `private/` (git-ignored).
- The gadget is standalone. C on the board; no PC-side tools, except the film makers for
  the SD card: `tools/card.py` and the web page in `docs/card/`.

## What we're building
A 13-key stylophone on the FRDM-MCXN236. A stylus (a 3.5 mm plug tip on a silicone
cable, D26) touches nickel keys wired as a resistor ladder. It has synth tones
(square/saw/triangle/sine, sub-oscillator, envelope, filter, vibrato, echo), optional
microSD samples (pitched, or one clip per key), an OLED with menu and GIF screensaver,
4 knobs, an encoder, 5 buttons, an RGB LED, and speaker out; headphones through the USB
sound card (v5). Reference: the original Stylophone (square tone, tuning, vibrato) plus
GEN X-1-style extras. Every module plugs into sockets, so the board can be reused with
zero desoldering. A row of 5 touch backing pads (MPR121, v2b) loops a bass line or drone
under the stylus. Case: 180 × 140 × 45 mm, keys on the right (D25). Dropped:
record/loop, presets.

## Status
- **v0 ✅** Toolchain works; hello_world builds, flashes, prints on **COM3 @ 115200**.
- **v1a ✅** `firmware/main.c` + `adc/` + `keys/`: the ladder on `P0_29` → key → serial,
  printed 4×/s (`note  adc N  expect M`).
  - ADC settings: reference VREFH (`Alt1`), 131-clock sample window, one conversion per
    read, no averaging.
  - Measured: keys within −4 … −76 counts of k × 315 (the 100 kΩ load, worst mid-ladder);
    no key ≈ 60. Decode = nearest step, `(adc + 157) / 315`.
  - Holding the stylus's bare metal injects mains hum (0–700): fingers off the tip. A
    100 nF capacitor at the input is planned.
  - Command-line flashing fails while a VS Code debug session is attached.
- **v1b ✅** `i2c/` (FC5 on `P1_16`/`P1_17`, bus scan at boot) + `oled/` (SSD1306
  driver, 1 KB frame buffer, unscii 8×8 font, text at any scale). The screen shows the
  title, the note at 3× size, and the ADC value. The scan finds 0x3c; all 13 notes show in order.
  - With the OLED on the same breadboard + rail as the ladder, top keys read ~2 % low (the
    jumper's voltage drop). Fix: separate `3V3`/`GND` jumpers for the ladder.
    Idle rose to ~95 (I2C bursts disturbing ground), still under 157.
- **v1c ✅** `audio/`: SAI1 as I2S master at 32 kHz, 16-bit stereo.
  - Clock: PLL1 = 24.576 MHz (24 MHz crystal / 25 × 512 / 20), BCLK 1.024 MHz. Until v5 it
    came from the chip's own oscillator: 0.3 % fast, notes 6 cents sharp (LEARNING #46).
  - Pins `P3_16`/`P3_17`/`P2_8`, pin function 10.
  - The FIFO-request interrupt refills 2 frames, 16k times a second.
  - Sine table with a phase-accumulator oscillator and a 5 ms fade in/out.
  - Each key plays its equal-temperament pitch.
  - Heard on the speaker (DAC Lout → PAM8403 → 8 Ω); `LEVEL_MAX` 2048 (1/16, ~0.1 W).
  - The screen redraws only on a note change: 4×/s redraws crackled (LEARNING #27).
  - Breadboard power: top rails `3V3` (OLED); bottom rails `P5V0` (DAC VIN, amp), each
    with its own `GND` jumper. DAC VIN reads 4.6 V.
  - Debug lessons: a DAC fed from 3V3 was back-powered through its I2S pins (LEARNING #25).
    A bare small speaker hardly radiates low notes (#26).
  - Headphones: through the USB sound card (v5), not the DAC's own jack.
- **De-clutter 1 ✅** ladder module on perfboard: neighbouring pins don't beep, 1–13 kΩ
  steps. On the board all 13 keys decode.
  - Top keys up to −111 counts (the 100 kΩ load explains ~1/3). Idle up to 152, only 5
    under the C4 boundary: idle is read while the note still sounds. Fix before v1d raises
    the volume: 100 nF at `P0_29`, or an idle threshold of ~220.
- **De-clutter 2 ✅** speaker leads (grey half F-F jumpers, hot-glued): coil 7.7 Ω, plays.
  - The probes read 10.7 Ω touching each other after probing fluxed joints (rosin
    insulates). Clean the tips and joints with IPA before low-Ω readings.
- **De-clutter 3 ✅** half M-M leads on 4 pots and the 2 octave buttons (hot glue and
  colour fixes later).
- **De-clutter 4 ✅** power + stylus board built (layout: WORKSHOP). Unpowered checks:
  STY → `P0_29` 0.99 kΩ, `P0_29` → quiet GND 97.4 kΩ, no shorts between strips.
  Capacitors go in when they arrive. Key strip solder test passed (1–2 kg tug).
- **Ladder R14 ✅** 220 Ω between K13 and the `3V3` input (WORKSHOP): a short at the top
  key draws 15 mA, not a supply short. Measured: pin 1 → 14 12.81 kΩ, 14 → `3V3` in
  223 Ω. Key step becomes 310 counts at the next flash.
- **v1d ✅** playable instrument:
  - Idle guard in `keys/`: under 260 = no key. Measured: idle up to 212 at full volume,
    C4 from 320. C5 untested: its `3V3` pin is under a jumper.
  - Volume knob on `P0_28`: reads 0–4095, squared, smoothed over ~80 ms (wiper skips
    would click), capped at `LEVEL_MAX`. The "rattle" heard then was the speaker touching
    a metal object.
  - Lifts at high volume played a phantom C4: amp pickup on the stylus lead (LEARNING #29)
    plus the ADC's leftover knob charge (#30). Fixes: lead rerouted; stylus read twice,
    50 µs apart. Lifts at full volume clean (idle ≤ 212). The 100 nF at `P0_29` is the
    real fix.
  - Tuning knob on `P0_27`: ±1 semitone, smoothed, middle 5 % = standard pitch, applied
    every pass so it bends a held note. At +96 cents A4 = 465 Hz. Centre (440 Hz) not yet
    checked by ear or tuner.
  - Sine table now blended between entries: a faint second note under A4 is gone
    (LEARNING #31).
  - Seen: the OLED froze on its first frame (fixed by a power cycle, not by SW1): I2C
    bus lock-up (LEARNING #32). Fast back-and-forth on adjacent keys dropped notes: ~50 ms
    per change (3 reads × 10 ms + a ~23 ms screen send), and bounces read as lifts.
  - Fixes: loop every 1 ms; a key counts after 3 ms, a lift after 30 ms (rides over
    bounce). The screen goes out in small pieces (~1.6 ms) from the loop. A failed write
    pulses SCL to free the bus, re-inits the panel and resends. Tested: fast rubbing on
    adjacent keys keeps up; 5 min, no freeze, no bus errors.
  - Octave buttons in `buttons/` (`P2_0` −, `P0_21` +; pull-ups, 20 ms debounce): ±2
    octaves, note names follow (C2…C7), a held note jumps at once. Tested B3…B6.
    Low notes sound much quieter on the bare speaker (LEARNING #26).
  - RGB LED in `led/` (D13: red `P4_18`, green `P4_19`, blue `P4_17`, on = pin low): one
    colour per note letter, off with no key. Full brightness; green outshines red (D
    looks green, not yellow) and white looks bluish (LEARNING #33). Dim + balance with
    PWM at v4, sized to the light pipe.
- **v2 ✅** synth:
  - Waveforms on SOUND (`P3_18`): square (default) → saw → triangle → sine; square and
    saw edges rounded with PolyBLEP against aliasing (LEARNING #34); square/saw scaled
    to ~sine loudness. The OLED top line shows the wave. Tested by ear.
  - Audio interrupt measured at ≤ ~1,000 cycles (2 samples, square + PolyBLEP) of 9,375
    available at 150 MHz: ~11 % of the CPU.
  - Boot: the I2C scan and OLED set-up now run before `audio_init()`. After it, the
    scan failed on every boot (audio interrupt cutting into its empty transfers) and
    the screen only woke after the loop's recovery. Plus one recovery at boot.
  - Two voices with an attack/release envelope (~2 ms / ~40 ms time constants): a new
    key or octave starts on the free voice while the last fades; the sum is capped at
    `LEVEL_MAX` (LEARNING #35). Tested by ear: no clicks on fast changes.
  - Low-pass filter on the cutoff knob (`P0_26`): 60 Hz–15 kHz, 12 dB per octave, no
    resonance yet. Fully down is near silence. Tested by ear; the audio interrupt with it
    takes ≤ ~2,150 of 9,375 cycles.
  - Demo in `demo/`: SW2 on the FRDM plays a 20 s tune of our own through every wave and
    the filter.
  - Vibrato on `P0_24`: 7 Hz like the original, 0–50 cents, fully down = off. Runs in the
    audio interrupt (now ≤ ~2,350 cycles). Measured with the PC mic: 7.02 Hz, ±45 cents.
  - Encoder menu: `encoder/` (read in a 1 ms timer interrupt) + `menu/`. One setting on the
    screen's bottom line: turn = choose, push = edit (`>`), turn = change. Resonance,
    sub-oscillator, attack, release, vibrato speed; defaults return at power-on. The audio
    interrupt takes ≤ ~3,900 cycles with the sub on. Measured with the mic, tried by hand.
  - Echo in the menu: mix 0–100 %, time 40–600 ms, each repeat 7 dB down, 38 KB of RAM.
    Gaps measured exact with the mic. Audio interrupt with everything on: ≤ ~4,400 of 9,375
    cycles.
- **De-clutter 5 ✅** the bench runs on the power + stylus board and the audio board; the
  breadboard is out. Encoder and all 5 buttons are wired.
  - Key step 310 (R14): all 13 keys decode, C5 included (3956–3992, boundary 3875).
  - The OLED kept dropping out: one ground jumper was broken inside (LEARNING #36). The
    code now sets the panel up again after any failed write; I2C ran at 100 kHz until v3.
  - Two pots died from soldering heat and are replaced (WORKSHOP).
- **v2b ✅** backing pads: `touch/` (MPR121 at 0x5A) + `backing/`. Hold a pad: a chord
  (C, Dm, F, G, Am) as drone, bass, arp or stabs, or one of five loops in C; mode, level and
  tempo in the menu. Tested on the bench with one real pad (nickel under a 0.6 mm skin) and
  bare wires for the other four.
  - The baseline filter must look rarely (0x32 = 0xFF), or a slow finger counts as drift.
  - `audio.c` is compiled with -O2 even in the debug build: everything on takes ≤ ~3,900 of
    9,375 cycles.
- **v3 (sounds) ✅** `sd/` (own SPI card driver, SDK FatFs, read-only) + `samples/`: banks and
  backing tracks streamed from the card. Card layout: D2.
  - MODE = tones ↔ card sounds, SOUND = next bank. A bank is one clip per key, or one clip
    pitched across the keys.
  - Pads default to **tracks**: tap = start, tap again = stop. No tracks on the card → chords.
  - No card, or pulled out while playing → tones; it is picked up again within ~1 s.
  - Reads ~1 MB/s at 12 MHz. Scripted test: 12 banks × 13 keys over a track, no late data, audio
    interrupt ≤ ~2,200 of 9,375 cycles, loop point exact. Tried by hand.
  - The stack is small (4 KB): FatFs objects and buffers must be `static` (LEARNING #44).
- **v5 (USB) ✅** `usb/` on `J11`, menu setting **USB: synth / copy** (D24), back to synth at
  power-on.
  - Synth = sound card "SharkoPhone": PC sound out of our speaker, our sound into the PC. The
    PC is told how many samples to send **per packet** (LEARNING #45).
  - Copy = the card as a read-write drive; the instrument lets go of it and finds it again
    after switching back. Reads 980 KB/s, writes 885 KB/s.
  - Interrupt priorities: audio 0, encoder 2, USB 3 (a card transfer in it takes up to 40 ms).
  - Tested on Windows 11: no lost sample in 20 s each way; 89 files compared; 4 rounds of
    switching with and without ejecting; audio interrupt ≤ ~2,500 of 9,375 cycles.
- **v3 (screensaver) ✅** `screensaver/` (D13). SCREEN = on/off; each time on,
  the next film (`.flm`) from the card, then a live picture of the sound (all there is without a
  card). Touching a setting brings the normal screen back; playing doesn't.
  - A film is a list of ready-made 1 KB screens; the board reads one in ~1 ms. Made from GIFs by
    `tools/card.py` (a copy lives on the card) or the web page `docs/card/index.html`.
  - I2C at 400 kHz: up to 20 pictures a second.
  - Tested: screens match the files bit for bit, at the GIF's speed. With clips, a track, keys and
    USB sound at once: no late audio, no gaps, no bus errors. The mic hears no added noise.
  - Converting on the board also worked, but took 22 s for a 6 MB GIF.
- **Speed + packed sounds ✅** the loop no longer waits for the screen or the inputs (D4, LEARNING #49).
  - `inputs/`: a 1 ms timer interrupt reads stylus, knobs, buttons and encoder. The I2C interrupt sends
    the screen in the background, with a 20 ms timeout.
  - Sounds come as `.SND` (D2, LEARNING #50), 4 bits a sample, still packed in RAM. The board no
    longer reads WAV.
  - Card at 24 MHz. Echo buffer in SRAMX. RAM 67 → 29 %.
  - Touch → note with clips, track, film and USB sound: 14 ms (max 21) → 4 ms (max 7). 40 ms button
    taps: 0 → all seen. Two octaves up no longer drops samples.
  - Tested: 12 banks × 13 keys at two octaves, tracks bit-exact, recovers from a jammed
    I2C bus, no-key reading ≤ 162 (guard 260), 108 files compared over USB copy. Played by hand. Page tested in Chrome and Firefox.
- **v4 LED dimming ✅** `led/`: timer 3 dims each colour in hardware at 25 kHz (`LEVEL` in `led.c`). On-times
  measured at the pins, colours judged right by eye; no change in the stylus reading or the audio. Final
  brightness: in the case.
- **v4 (case), v0 design, not printed:** `docs/enclosure/case.scad` (D25). Checked on the computer: no
  part overlaps another, every printed part is one solid piece and needs no supports, and all
  lettering comes out in the slicer. Printer: P1S, now with a 0.6 mm nozzle: ~5 h, ~250 g.
  - Sizes are from a ruler (±0.5 mm). Print the
    test pieces before the base and the lid (hole sizes were tested with a 0.4 nozzle).
  - The cyan OLED stays; its window is a separate small part.
- **v4 (screen pages), not yet tried on the board:** `ui/` (D13): a home page and a setting page, new font. The menu,
  the knobs and the screensaver's live picture use it. Tested on the PC by running `main.c` with a scripted player.
  To check on the board: touch → note time, noise while playing, brightness of the highlight.
- **Next:** print and assemble the case (WORKSHOP), then set `IN_CASE` in
  `oled/oled.c` to 1: it turns the picture 180° (the OLED's pins face the player there).
- **Parts:** all on hand and header pins soldered. Status per part in
  `docs/MCXN236-Stylophone-BOM.csv`. Open checks H1–H8 are in `docs/DECISIONS.md`.

## Proven toolchain (don't re-derive)
- **VS Code + "MCUXpresso for VS Code"**, SDK west flow, board id **`frdmmcxn236`**,
  SDK 26.06 at `z:\frdm_mcxn236\frdm_mcxn236`. Installer components: SDK Developer,
  Arm GNU Toolchain 14.2.1, LinkServer, Config Tools, cmake, ninja, git.
- Python 3.12.1 at `Z:\Python`; extension venv at `~/.mcuxpressotools/.mcux-venv-3.12`.
- Solved gotchas: disable the Windows Store python aliases (exit 9009); Ninja on PATH;
  CMake ≥ 3.30; one complete installer toolchain (don't mix a manual one).
- Machine-local, git-ignored: `firmware/mcux_include.json`,
  `firmware/.vscode/mcuxpresso-tools.json`. README shows how to recreate them.
- Command-line build (Git Bash). Put the installer's CMake 3.30 first: `Z:\CMake` is an
  old 3.28 that breaks reconfigures.
  ```
  cd firmware
  export PATH="$HOME/.mcuxpressotools/ninja-1.13.2:$HOME/.mcuxpressotools/cmake-3.30.0-windows-x86_64/bin:$PATH"
  cmake --preset debug && cmake --build debug        # → debug/firmware.elf
  /c/NXP/LinkServer_26.6.137/LinkServer.exe flash MCXN236:FRDM-MCXN236 load debug/firmware.elf
  ```
  - Newer VS Code extension versions rewrite `CMakePresets.json` and drop
    `mcux_include.json`. The preset then fails with "set ARMGCC_DIR": export `ARMGCC_DIR`,
    `SdkRootDirPath` and `POSTPROCESS_UTILITY` (values: README's template), put the
    venv's `Scripts` on PATH, and run `cmake -S . -B debug` instead.
- Flash + serial via **J10 (MCU-Link USB-C)**. JP6 open = serial on.
- Boot prints: open the serial monitor, then press **SW1 (reset)**.
- Debugging = `PRINTF` to COM3.
- Every MCUXpresso project contains `__repo__` (a junction to the SDK), which is ignored.
  Imported examples (`frdmmcxn236_*/`) are reference only and ignored.
  `frdmmcxn236_sai_interrupt/` is the v1c starting point: its SAI pins and clock match
  our DAC wiring, but it initialises the not-fitted DA7212 codec over I2C and hangs.
  Strip the codec code.

## Board facts (FRDM-MCXN236 rev C, MCXN236VDF, Cortex-M33 150 MHz, FPU + DSP)
- Memory: **1 MB flash, 224 KB RAM + 96 KB SRAMX** (at 0x04000000; the echo buffer is there), 8 MB QSPI
  flash.
- Onboard DA7212 codec and J14/J21 audio jacks are **not fitted** → external DAC.
- RGB LED: R=P4_18, G=P4_19, B=P4_17. Buttons: SW1 reset, SW2=P0_20, SW3=P0_6 (ISP).
  SW2 starts the demo; SW3 is spare.
- Solder jumpers SJ1–SJ5 ship **1-2 shorted**: J2.6=P1_3, J2.8=P1_0, J1.3=P2_0.
- I2C FC5 has **4.7 kΩ pull-ups on the board** (R6/R7).
- FC3 SPI pins also go to the MCU-Link USB-SPI bridge (R153–R156 fitted).
- Accelerometer links R13/R14/R18 are **not fitted**, so P0_21/P0_23/P0_24 are free.
- **Never use:**
  - P0_25 (light sensor)
  - P4_15/P4_16 (CAN transceiver)
  - P0_16/P0_17 (microphone)
  - P5_7 (USB-C controller)
  - P3_12 (QSPI flash)
- No USB-PD chip: USB-C always delivers 5 V. Power only through USB-C; unplugging is the
  off switch (D22).
- Size 118 × 55 mm (UM12041). Mounting: 4 unplated 3.2 mm holes (BH1–BH4, M3) at the
  corners, 1–2 mm from the edges, probably under the rubber feet. 15 mm tall with feet.
- Source of truth: the FRDM-MCXN236 design files (netlist + BOM) and UM12041 from
  nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXN236.
  Per-pin detail: `docs/FRDM-MCXN236-Header-Pinout.md`.

## Pin map (verified against netlist + BOM)
Use the "MCU pin" name: it's what the underside silkscreen shows. A label printed on two
pins is the same signal, so either works. The Header column is for cross-checking docs.
| Function | MCU pin | Header | Notes |
|---|---|---|---|
| Stylus (key ladder) | P0_29 = ADC0_B21 | J2.1 | 100 kΩ pull-down to GND |
| Knob: volume | P0_28 = ADC0_B20 | J2.3 | |
| Knob: tuning | P0_27 = ADC0_B19 | J2.5 | |
| Knob: filter cutoff | P0_26 = ADC0_B18 | J2.7 | |
| Knob: vibrato depth | P0_24 = ADC0_B16 | J2.17 | all 5 analog inputs = ADC0 side B |
| I2S bit clock → DAC BCLK | P3_16 = SAI1_TX_BCLK | J1.1 | |
| I2S word select → DAC WSEL | P3_17 = SAI1_TX_FS | J1.11 | |
| I2S data → DAC DIN | P2_8 = SAI1_TXD0 | J1.5 | MCLK unused |
| I2C SDA (OLED 0x3C) | P1_16 = FC5 | J2.18 | OLED pins: GND, VDD, SCK, SDA |
| I2C SCL | P1_17 = FC5 | J2.20 | |
| SPI MOSI (SD) | P1_0 = FC3_P0 | J2.8 | |
| SPI SCK | P1_1 = FC3_P1 | J2.12 | |
| SPI MISO | P1_2 = FC3_P2 | J2.10 | |
| SPI CS | P1_3 = FC3_P3 | J2.6 | |
| Encoder A | P0_23 | J2.2 | |
| Encoder B | P3_14 | J2.4 | |
| Encoder push | P0_22 | J2.9 | |
| Button octave − | P2_0 | J1.6 | |
| Button octave + | P0_21 | J1.10 | |
| Button mode | P2_7 | J1.12 | |
| Button sound | P3_18 | J1.9 | |
| Button screen | P1_7 | J1.13 | |
| Touch pads (MPR121, 0x5A) | P1_16 / P1_17 | J2.18 / J2.20 | Shares the OLED bus; ADD → GND; IRQ unused |
| Spare GPIO | P2_9 J1.15 · P4_6 J4.2 · P4_12 J4.10 · P4_13 J4.12 · P0_18 J4.5 · P4_21 J3.3 | | |
| 5 V (label `P5V0`) | J3.10 | | DAC VIN, PAM8403. Power row: –, 3V3, RESET, 3V3, **P5V0**, GND, GND, VIN |
| 3.3 V (label `3V3`) | J3.4, J3.8, J4.1 | | ladder, knobs, OLED, SD, encoder |
| GND | J2.14, J3.12, J3.14, J4.3 | | Spare `3V3`/`GND` also on the J8 and J9 connectors (netlist) |

Buttons and encoder: switch to GND, internal pull-up, no resistors.

## Keyboard
- 13 nickel-plated steel keys (DECISIONS H2), 8 × 50 mm, glued in printed pockets with
  1 mm walls (pitch 9.2 mm, ~119 mm wide), under the lid's window (D25). **Never lacquer
  the key tops:** a clear coat insulates.
- Ladder on a perfboard module: `GND–R–K1 … R–K13–220 Ω–3.3 V`; 13 × 1 kΩ 1 %. The
  220 Ω limits a top-key short to 15 mA. Key k ≈ k × 0.250 V (310 counts). 100 kΩ
  pull-down at the stylus input.
- One stylus + one ADC = one key at a time. The firmware uses 2 voices so tails overlap.

## Audio
- SAI1 as I2S master, **32 kHz 16-bit stereo**, no MCLK, feeding the UDA1334A
  (VIN 5 V; config pins open).
- Samples are rendered in the SAI interrupt (budget in DECISIONS D4).
- Headphones: through the v5 USB sound card (D16, D24): the computer or phone drives
  them. No headphone jack on the case. **Never PAM8403 → headphones.**
- Speaker: DAC Lout → 10 kΩ pull-down → PAM8403 (5 V) → L+ / toggle / speaker / L−.
  **Bridge-tied: speaker never to GND.**
- Volume is software (knob → ADC → scale).

## Build order (each stage tested before the next)
- v0 ✅ · v1a ✅ ladder → ADC → note · v1b ✅ OLED · v1c ✅ sound to speaker
- **Next session: de-clutter by soldering only what is final.**
  1. ✅ Ladder module on perfboard: 13 resistors, 14-pin header (WORKSHOP).
  2. ✅ Speaker leads (half-jumpers, hot glue).
  3. Half-M-M leads (male ends) on 2 pots + 2 buttons for v1d; the rest at v2. Signal leads
     plug straight onto the board; `3V3`/`GND` leads go into the breadboard rails (the board
     has only 3 `3V3` and 4 `GND` pins).
  4. Colour code: red = 5 V, orange = 3V3, black = GND; short jumpers.

  5. Consolidate (D23): power + stylus board (quiet and digital buses, I2C fan-out) and
     audio board; capacitors go into reserved footprints when they arrive. The breadboard
     then goes. No carrier board: the FRDM screws onto printed posts (D25).
- v1d ✅ instrument: octave buttons, RGB LED, volume and tuning knobs. Milestone: playable.
- v2 ✅ synth: waveforms, sub-oscillator, envelope, filter, vibrato, echo, encoder menu
- v2b ✅ backing pads: MPR121 touch row; hold a pad = backing under the stylus (D10)
- v3 microSD samples ✅ (FatFs + SPI driver); screensaver ✅
- v4 build: OpenSCAD enclosure 180 × 140 × 45 mm (D25), nickel key plate, stylus cable
  (D26), two-colour legends (D27), speaker stage, LED light pipe with PWM dimming,
  openings for both USB-C ports
- v5 USB on `J11` ✅ (D24): one cable for power and sound both ways: the PC hears and records
  the synth, and PC sound plays through our speaker; or, chosen in the menu, the SD card as
  a USB drive. MIDI later

## Firmware shape
- Setup once, then `while (1) { read inputs → decide → update outputs }`.
- Exceptions: audio is made in the SAI interrupt, inputs are read in the 1 ms timer interrupt, the
  screen is sent by the I2C interrupt.
- Screen updates are an audio noise source (I2C current bursts through shared ground,
  LEARNING #27). On the soldered boards the mic hears no difference with the screensaver on.
  A pass of the loop takes 1 ms, at most ~8 (SD reads).
- I2S format mismatch is the classic "no sound" trap (I2S, 16-bit, stereo).
- Debounce buttons and keys.

## Design for reuse and wear
- Solder the cheap side, plug the expensive side. Panel parts use half-jumper leads.
- Wear order: stylus cable (strain relief, removable plug) → stressed joints (hot glue)
  → key tarnish (polish; never lacquer contact faces) → modules last.

## Cautions
1. Never use the pins listed under "Never use".
2. FC3 SPI is shared with the MCU-Link bridge, the first suspect if SD is flaky.
3. Star ground. 4. Never ground a PAM8403 output; never drive headphones from one.
5. Feed a PC line-in, not mic-in. 6. The breadboard hisses; perfboard is quieter.

## Files
- `README.md`: setup.
- `docs/DECISIONS.md`: settled choices + open checks.
- `docs/LEARNING.md`, `docs/WORKSHOP.md`.
- `docs/MCXN236-Stylophone-Wiring-Plan.md`, `docs/FRDM-MCXN236-Header-Pinout.md`.
- `docs/MCXN236-Stylophone-BOM.csv`: parts on hand and their status.
- `tools/card.py`, `docs/card/index.html`: sounds and GIFs → the SD card's files.
- `docs/enclosure/`: `case.scad` (the case), `render.sh` + `view.scad` (pictures), key-end section.
