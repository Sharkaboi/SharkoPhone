# Decisions

Settled choices, each with its reason. To change one, edit it here and in `CLAUDE.md`.
Things that need your hands are at the bottom.

## Scope
- **In:** 13-key stylus keyboard, synth tones, microSD samples (an extra), OLED with
  menu + GIF screensaver, 4 knobs, encoder, 5 buttons, speaker + headphones, a touch
  row of 5 backing pads (MPR121, after v2).
- **Out:** record/loop, presets. Aux-in stays optional hardware (v4).
- **Reference instrument:** the original Stylophone has a buzzy square-wave tone, a
  tuning knob, a vibrato switch and a power switch, nothing else. The modern GEN X-1 adds
  sub-oscillator, filter, envelope, LFO and delay. We sit between the two.

## Software

**D1 Language: C on the board, nothing on a PC.** The gadget is standalone: power it and
play. A PC is only used to write and flash the firmware, and to design the printed parts.
No Python tools are planned.

**D2 Samples: microSD, optional.** No card, no samples on it, or the card pulled out
while playing → synth tones, automatically.
```
SD card (FAT32)
└── STYLO/
    ├── SAMPLES/
    │   └── <bank name>/      one folder = one bank; the Sound button cycles banks
    │       ├── 01.WAV … 13.WAV   one clip per key, each at its own speed (soundboard)
    │       └── any.WAV           or a single file, pitched across the 13 keys
    └── SCREENSAVER/
        └── *.GIF             looped, shrunk to 128×64 black & white
```
- WAV: PCM 8/16-bit, mono or stereo, any sample rate, any length. Clips are streamed from
  the card rather than loaded into RAM, so length is unlimited.
- The SD-over-SPI driver isn't in the installed SDK: about 150 lines to write, or fetch
  NXP's `sdmmc` component. Decided at v3.

**D3 Sample rate: 32 kHz, 16-bit.** The original is analog, so it has no sample rate to
copy. 32 kHz reproduces up to 16 kHz, beyond what the speaker or most ears use. WAVs at
44.1/48 kHz are converted while being pitched, which happens anyway.

**D4 Feeding the DAC: render in the SAI interrupt, no DMA.** Measured budget:

| Load | Cost |
|---|---|
| CPU time per sample at 32 kHz | 4,687 cycles available |
| Synth: 2 voices + filter + vibrato + echo (hardware float) | ~150 cycles ≈ 3 % |
| SAI interrupt overhead (8,000 per second, 4 frames each) | ~1 % |
| SD streaming, 64–400 KB/s over SPI (~1.5 MB/s) | ≤ ~30 % of the SPI bus, main loop |
| OLED frame, 1 KB over I2C at 400 kHz | ~23 ms → GIF at 15 fps uses ~35 % of the bus |

Rule: the main loop must never stall longer than the audio buffer (~64 ms), so the OLED
is sent in chunks.

**D5 Voices: 2 for the stylus.** The note being touched, plus the previous one fading
out, so release and echo tails overlap. The stylus can touch one key at a time.

**D6 Synth engine:**
- Waveforms: square (classic, default), saw, triangle, sine.
- Sub-oscillator one octave down.
- Attack/release envelope.
- Low-pass filter: cutoff on a knob, resonance in the menu.
- Vibrato: depth on a knob, speed in the menu.
- Echo: time and mix in the menu.

**D7 Tuning knob = the original's tuning knob.** Shifts every note by up to ±1 semitone
to match another instrument or a song. Centre = standard pitch (A4 = 440 Hz).

**D8 Record/loop: dropped.** Record outside the gadget and put clips on the SD card.

**D9 Presets: dropped.** The original has none. Menu settings reset at power-on; saving
them to the SD card can come later.

**D10 Touch row: 5 backing pads (MPR121), stage v2b.** Hold a pad and its pattern loops
(bass line, drone, chord; drum loops from the SD card later) under the stylus melody;
release stops it. Patterns are fixed, not recorded (D8 stands). Start in C at a menu
tempo. The pads sit between the stylus tray and the keys, equal-width like function keys:
nickel offcuts under a ~1 mm printed skin, so the stylus never touches them. Same I2C bus
as the OLED at 0x5A (ADD → GND), polled 100×/s. The 5 push buttons stay.

**D11 Controls:**

| Control | Does |
|---|---|
| Volume knob | Loudness. Firmware caps the maximum to protect IEMs |
| Tuning knob | ±1 semitone fine tune |
| Cutoff knob | Brightness (low-pass filter) |
| Vibrato knob | Vibrato depth; fully down = off |
| Octave − / + | Shift all keys an octave, ±2 octaves |
| Mode | Synth tones ↔ SD samples |
| Sound | Next waveform (tones) or next bank (samples) |
| Screen | Screensaver on/off |
| Encoder | Turn = choose setting · push = edit · turn = change |
| Toggle switch | Speaker on/off (hardware) |

**D12 RGB LED: 7 on/off colours, one per note letter;** sharps share their letter's colour.

**D13 OLED: our own small driver and drawing code.** Text, lines and bitmaps, so anything
can be drawn. Screensaver: GIFs from the SD card, decoded on the board with a small
open-source decoder (AnimatedGIF, Apache-2.0) kept in `firmware/lib/`. Without a card it
falls back to a built-in screensaver: a live oscilloscope of the sound. The Screen button
toggles it. Otherwise the display shows the note and the menu.

**D14 Code layout:** one firmware project, one folder per feature.

## Hardware

**D15 Toggle = speaker on/off,** in series with the speaker wire. The amp stays
powered, because an unpowered amp fed a signal can distort the headphones. An *LFO* (low-frequency
oscillator) is a slow wave, about 5–7 times a second, that wobbles the pitch: that's
vibrato. The vibrato knob sets how much wobble, and fully down is off. It applies to
tones and samples alike, so no switch is needed.

**D16 Headphones: deferred until everything else is built.** The UDA1334A's output may
suit line-level loads (~3 kΩ) rather than headphones (Adafruit's guide, via the design
review; not yet checked here). Keep the options open:
- The case gets a round hole for a panel-mount 3.5 mm jack, wired by leads to whatever
  source wins: the DAC line out through a resistor pad, a headphone driver (e.g. TS922),
  or a TLV320DAC3100 board. Not worth it: a printed blanking plug fills the hole.
- The audio board exposes a line-out header (L, R, GND) for that future module.
- Any option: a resistor pad and the firmware cap protect IEMs; measure before ears.
- The USB sound card (D24) may make the jack unnecessary.

**D24 USB sound card on the second USB-C port (`J11`), stage v5.** `J11` goes to the
chip's own high-speed USB, so it is software only, plus a second USB-C opening in the
case. Standard USB device types need no drivers or custom app on Mac, Windows or
Android (the gadget stays standalone):
- Sound card first (SDK example `usb_device_audio_generator`): the computer hears the
  synth's own output. Speaker toggle off, listen in the computer's headphones, record in
  any app (matches D8). Monitoring delay depends on the computer (~5–30 ms typical).
- SD card as a USB drive next (the RAM-disk example needs adapting); the instrument
  pauses its own SD use while mounted.
- MIDI later: no ready class in this SDK, more work.
- Power can come from either port: each feeds the 5 V rail through its own diode.
**Never drive headphones from a PAM8403.**
- Its two outputs per channel are both driven (bridge-tied), and a headphone jack joins
  L and R at one shared sleeve, which shorts them.
- Each output sits at 2.5 V DC and switches at ~250 kHz. That DC would flow through the
  earpieces.

**D17 Speaker mute: manual,** with the toggle. The DAC jack's switch contact could
auto-mute later.

**D18 Keys + enclosure in OpenSCAD** (a programming language for 3D models). The
nickel strip already comes at key width (8 mm), so no paper template is needed: cut
13 × 50 mm pieces and drop them into printed pockets.

**D23 Consolidate the bench into two modules before the rest of v2.** Every pin is
assigned, and the remaining features are firmware. Reviewed independently by four
models; claims checked against the netlist.
- **Power + stylus board**: female sockets throughout.
  - Quiet bus (pots, stylus): `3V3` ×6, `GND` ×6, on its own `3V3`/`GND` jumper pair.
  - Digital bus (OLED, SD, MPR121, encoder, buttons): `3V3` ×6, `GND` ×14, own pair. SD
    and OLED current bursts then can't shift knob or key readings.
  - I2C fan-out: `SDA` ×4, `SCL` ×4 from `P1_16`/`P1_17` (OLED + MPR121 share them).
  - Stylus node: stylus in, lead to `P0_29`, 100 kΩ to the quiet GND, 100 nF footprint.
  - No 5 V on this board, so a misplugged lead can't reach a 3.3 V module.
  - Footprints for 100 nF + 47–100 µF where the digital 3V3 enters.
- **Audio board**: DAC and amp in sockets.
  - One 5-pin input header: 5V, GND, BCLK, WSEL, DIN, so the DAC never gets I2S
    without power (LEARNING #25). BCLK and WSEL also sit next to `P5V0`/`GND`.
  - Amp input: DAC Lout through a series resistor, a pull-down, the unused right input
    to GND; aux-in spot (each source through its own 10 kΩ, or aux is drowned out).
  - Star ground at the input header; capacitor footprints at DAC VIN and amp VCC;
    L+/L− pins away from GND pins; 1 spare 5 V point; line-out header L, R, GND for a
    later headphone module (D16).
- **Ladder**: unchanged, its own `3V3`/`GND` pair. Board pins: one `3V3` each for ladder,
  quiet and digital buses; one `GND` each for those three plus audio.
- Unknown until built: 5 V current at playing volume, SD current spikes, whether 100 nF
  fixes the stylus margin, GIF-screensaver noise.

## Repo

**D19** Purge `nxp-docs/` from history, force-push, ignore it, and link NXP's pages.
**D20** Ignore `firmware/mcux_include.json` and `firmware/.vscode/mcuxpresso-tools.json`
(machine paths). The README documents how to recreate them.
**D21** Rewrite history without the Claude co-author line, and force-push.

**D22 Power switch: add one.** Without it, the gadget turns on whenever the power bank is
plugged in. It switches only the USB 5 V wire, never GND or data. Easiest: a USB cable
with an inline on/off switch (no soldering). Otherwise a small slide switch on a USB
breakout. Rate it ≥ 1 A: the build draws ~0.2 A at today's volume cap, but the amp alone
takes ~0.3 A at the speaker's full 1 W.

## Hardware checks (answered)

| # | Check | Answer |
|---|---|---|
| H1 | Spare PAM8403s | Several on hand; ignore the possibly dead one |
| H2 | Nickel strip | Not salt-tested; no rust so far. Test before the final key plate |
| H3 | FRDM mounting | Board BOM lists 4 unplated 3.2 mm holes (BH1–BH4, M3), probably under the rubber feet. Peel one to confirm; otherwise use a printed cradle |
| H4 | OLED pins | 1–4 = **GND, VDD, SCK, SDA** (GND first) |
| H5 | Iron | Old 25 W iron works after cleaning the tip oxide and reseating it |
| H6 | ADC table | The 100 kΩ pull-down was fitted on the breadboard when it was recorded |
| H7 | Stylus | Temporary: any bare metal (3.5 mm plug tip, screwdriver bit). Continuity-test it to the wire |
| H8 | Power switch | See D22 |
