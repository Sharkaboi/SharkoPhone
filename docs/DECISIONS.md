# Decisions

Settled choices, each with its reason. To change one, edit it here and in `CLAUDE.md`.
Things that need your hands are at the bottom.

## Scope
- **In:** 13-key stylus keyboard, synth tones, microSD samples (an extra), OLED with
  menu + GIF screensaver, 4 knobs, encoder, 5 buttons, speaker, headphones through the
  USB sound card, a touch row of 5 backing pads (MPR121, after v2).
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
    ├── card.py               run it on the PC after adding files; the web page makes the same
    ├── TRACKS.SND            up to 5 looping backing tracks, one per touch pad (D10)
    ├── TRACKS/               its originals
    ├── SAMPLES/
    │   ├── <bank name>.SND   one file = one bank; the Sound button cycles banks
    │   └── <bank name>/      its originals: 13 clips, one per key (soundboard),
    │                         or a single one, pitched across the keys
    └── SCREENSAVER/
        ├── FILMS/*.flm       what the board plays (D13)
        └── GIFS/             the originals
```
- The board reads only `.SND` and `.flm`; originals can be in any format and can stay off the card.
- `.SND`: one card block (512 bytes) with the list of clips, then the clips, 32 kHz mono, 4 bits a
  sample in packets of 16 bytes (LEARNING #50). A clip starts on a card block, so blocks go
  straight into RAM and are unpacked one sample at a time in the audio interrupt.
- Why this format, measured on our 89 sounds and on the board (cycles per sample):

  | Format | Size of WAV | Error below the sound | Cycles | Extra RAM |
  |---|---|---|---|---|
  | WAV | 100 % | – | 5 | – |
  | **4-bit packets** | 27 % | 42 dB | 12 | – |
  | IMA ADPCM | 25 % | 35 dB | 32 | – |
  | QOA | 21 % | 37 dB | 44 | – |
  | FLAC | 59 % | exact | 292 | 28 KB |
  | MP3 / AAC | 20 % | below hearing | 196 / 163 | 16 / 27 KB |
  | Opus | 15 % | below hearing | 422 | 25 KB |

  The card is the bottleneck, not the processor: a quarter of the bytes is worth 7 cycles more.
- Clips are streamed, so length is unlimited.
- One file per bank and per film, not one for everything: a single file would save ~3 KB of RAM and
  under 0.7 ms per note, but changing one GIF would mean writing all of it again.
- The SD-over-SPI driver isn't in the installed SDK, so `firmware/sd/` is our own; the SDK's
  FatFs sits on top. 24 MHz: ~1.8 MB/s, checked over 1 MB of reads and 3.4 MB of writes.
- Not in the repo: sounds from sample packs stay on the card and in `private/`.

**D3 Sample rate: 32 kHz, 16-bit.** The original is analog, so it has no sample rate to
copy. 32 kHz reproduces up to 16 kHz, beyond what the speaker or most ears use. The card makers
convert everything to it.

**D4 Feeding the DAC: render in the SAI interrupt, no DMA.** Measured budget:

| Load | Cost |
|---|---|
| CPU time per sample at 32 kHz | 4,687 cycles available |
| Synth: 2 voices + sub + 3 backing + filter + vibrato + echo, measured | ~3,900 of 9,375 cycles ≈ 42 % (audio.c compiled with -O2); at most ~4,900 with USB sound |
| Reading stylus, knobs, buttons, encoder (1 ms timer interrupt) | ~3 % |
| SD streaming, 17 KB/s per clip (68 two octaves up) | main loop, ~1 ms per read |
| OLED frame, 1 KB over I2C at 400 kHz | ~25 ms on the bus, ~1 % of the processor (I2C interrupt) |

Rule: nothing waits by hand for slow hardware except the SD card, ~1 ms per read (LEARNING #49).
Interrupts, most urgent first: audio 0; inputs and I2C 2; USB 3 (in copy mode it holds on to the card for
up to 40 ms). Measured with everything on: a key usually sounds 3–6 ms after the touch
(3 ms of that is debounce), 40 % of the processor is spare, RAM 29 % full.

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

**D10 Touch row: 5 backing pads (MPR121), stage v2b.** Hold a pad and it plays under the
stylus melody; release stops it. Three modes, chosen in the menu:
- **Chords:** C, Dm, F, G, Am, one per pad, as a drone, bass line, arpeggio or stabs. A new
  pad changes the chord without losing the beat.
- **Loops:** five fixed patterns in C.
- **Tracks** (the default): a looping track per pad from the SD card. Tap = start, tap again =
  stop, tap another = switch, so the hand stays free. No tracks on the card → chords. They
  skip the filter and echo, which are for the melody.

Patterns are fixed, not recorded (D8 stands); tempo and pad level are in the menu. The pads
sit behind the keys (D25), equal-width like function keys: nickel offcuts
under a **0.6 mm** printed skin (tested: a press reads 30–64, hovering ≤ 14, trigger 20), so
the stylus never touches them. In the case the nickel must be stuck flat to the skin (an air
gap kills the signal), and the pad wires short and away from hands and metal: they sense
too. Same I2C bus as the OLED at 0x5A (ADD → GND), polled 100×/s. The 5 push buttons stay.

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
| Encoder | First touch = show the menu · turn = choose setting · push = edit · turn = change |
| Toggle switch | Speaker on/off (hardware) |

**D12 RGB LED: dropped.** It lit up in a colour per note letter, under a window in the lid. The screen shows the
note already, so the LED stays off and the lid has no window for it.

**D13 OLED: our own small driver and drawing code.** Text, lines and bitmaps, so anything
can be drawn. One colour (cyan), each dot on or off. Screensaver: GIFs that the PC has turned
into films, lists of ready-made screens: the board only reads them, 1 ms each. The card makers
(`card.py` on the card and the web page `docs/card/`) make them. Converting on the board was tried,
right after copying: 22 s of waiting for a 6 MB GIF. The card needs at least one sound bank too. Without a card: a live oscilloscope of the sound. The Screen button
toggles it. Otherwise there are two pages (`ui/`), the common pattern of small instrument screens:
- **Home:** the sound's name, the note, and a live picture of the sound. At rest: the wave's shape.
- **Setting:** name, one big value, a bar. Comes up when a knob or the menu knob is touched, leaves after 3 s.
  The highlight sits on what the next turn changes: the name (another setting) or the value.
- One main thing per page and nothing smaller than 2 mm: it is read from arm's length. Font: Roboto Condensed
  Bold (Apache 2.0). 20 pictures a second at most, and none while nothing changes: a quiet bus is a quiet speaker.

**D14 Code layout:** one firmware project, one folder per feature.

## Hardware

**D15 Toggle = speaker on/off,** in series with the speaker wire. The amp stays
powered, because an unpowered amp fed a signal can distort the headphones. An *LFO* (low-frequency
oscillator) is a slow wave, about 5–7 times a second, that wobbles the pitch: that's
vibrato. The vibrato knob sets how much wobble, and fully down is off. It applies to
tones and samples alike, so no switch is needed.

**D16 Headphones: through the USB sound card (D24); a socket can be added later.** Plug the
gadget into a computer or phone and listen on its headphones. The UDA1334A's output may
suit line-level loads (~3 kΩ) rather than headphones (Adafruit's guide, not checked here),
so a jack would need a resistor pad or a driver chip: a second audio path the sound card
already gives. The DAC's own jack stays unused inside the case.
- The back wall has a hole and a pocket for one panel socket, closed with a printed cover. Two
  sockets are on hand; it could be headphones out or aux-in.
- What headphones would need: the socket, a small headphone driver board, and wires from the DAC's
  right output and ground. Only the left output feeds the speaker, so the firmware can play one and
  silence the other. Plug detection: the socket's switch contact (check with the meter) to a spare pin.

**D24 USB sound card or card drive on the second USB-C port (`J11`), built in v5.** `J11` goes to the
chip's own high-speed USB, so it is software only, plus a second USB-C opening in the
case. Standard USB device types need no drivers or custom app on Mac, Windows or
Android (the gadget stays standalone):
- Sound card: the computer hears the synth's own output. Speaker toggle off, listen in the computer's headphones, record in
  any app (matches D8). Monitoring delay depends on the computer (~5–30 ms typical).
- One cable for everything, in `J11`: power, PC sound out through our speaker, and our
  sound into the PC, as one USB device like a headset. `J10` is then only for flashing.
- Format: audio class 2, 32 kHz 16-bit, stereo from the PC, mono to it. The volume knob sets
  both. PC sound plus ours is capped at ~0.4 W for the 1 W speaker.
- Tested on Windows 11 only. Phones and Macs still to try.
- SD card as a USB drive, chosen in the menu, **USB: synth / copy**. Synth = USB sound in and
  out, and only the instrument uses the card. Copy = the card is a read-write drive on the
  computer and the instrument leaves it alone: two writers would corrupt the file system.
  Tested on the bench (2026-12-24) as a separate firmware from the SDK's
  `usb_device_msc_ramdisk`: Windows writes 785 KB/s, reads 1,100 KB/s, 89 files identical.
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
13 × 50 mm pieces and glue them into printed pockets (layout: D25).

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
    L+/L− pins away from GND pins; 1 spare 5 V point.
- **Ladder**: unchanged, its own `3V3`/`GND` pair. Board pins: one `3V3` each for ladder,
  quiet and digital buses; one `GND` each for those three plus audio.
- Unknown until built: 5 V current at playing volume, SD current spikes, whether 100 nF
  fixes the stylus margin, GIF-screensaver noise.

**D25 Enclosure: two printed shells, 180 × 140 × 45 mm** (GEN X-1: ~190 × 130 × 45). The
13 full-size keys (~119 mm) and the FRDM (118 × 55) set the size. Drawn in
`docs/enclosure/case.scad`: one `part=` per printed piece, plus stand-ins of the bought parts
to check that nothing overlaps. Pictures: `render.sh`. Assembly: WORKSHOP.
- **A size we aren't sure of gets its own small part** (screen window, card holder, clamps), so
  a wrong guess costs minutes of printing, not the 2 h lid. A different screen = a new window.
- Lid printed face down on textured PEI: the face gets the plate texture, and the cages
  and bosses underneath need no supports (an ironed face would need face up + supports).
  Base printed floor down. 5 screws from below into inserts in the lid's posts, and one through the back wall
  at the left: that corner had none, and an unsupported corner can buzz.
- Post roots flare at 45°: a sharp inner corner concentrates the stress where the layers would split. Hooks
  over the boards slope underneath for the same reason they need no support.
- Panel, for a right-handed player (stylus hand on the right):
  - Right: stylus tray at the front edge, then the 13 keys, then the 5 touch pads. Pads behind the keys, as on the
    GEN X-1: the stylus hand comes in from the front and would rest on anything there; the free hand reaches
    the pads from the left, above it. All key names in one row in front of the keys. Pads: solid white, no numbers.
  - Everything on the left stands on three columns, 22 mm apart: octave – +, then the knobs 2 × 2 (vibrato, cutoff;
    volume, tuning), then MODE / SOUND / SCREEN. The screen spans MODE and SOUND, the menu knob stands over SCREEN.
  - Back right: speaker, and beside it the logo instead of a name: an 18 mm shark's fin with two claw marks, which are
    the speaker's own slot lines carried on. The speaker switch sits in the back wall behind the speaker, up = on.
- Inside: FRDM at the back left, both USB-C ports in the left wall; audio board under the
  knobs; power + stylus board under the keys; touch board and ladder at the front; card slot in
  the back wall, and a covered hole for an audio socket (D16).
- The screen sits with its pins towards the player, or they would hit the back wall: the
  firmware turns the picture 180°.
- Keys: a separate key plate under a lid window ~3 mm shorter than the keys at each end,
  so the lid's lip covers and clamps the ends and hides the wire joints (`key-end.svg`).
  Pockets 8.2 mm wide, 1 mm walls (pitch 9.2 mm), 0.2 mm deep.
- Sharps: a ledge of the lid covers the back 15 mm of each of the five, like a piano's black keys: seen and felt, and
  the 2-3 grouping shows where C is. 29 mm of every key stays bare. They lie on the key plate, so they can't bend.
- **Plugging and unplugging loads the case, never a solder joint** (LEARNING #52):
  - USB: the sockets' metal shells sit in close holes in the wall, faces flush with the outside,
    so a cable pushed sideways leans on the wall. Pushing in: the board rests against two
    ribs. Pulling out: against the wall, and on 4 screws into brass.
  - Card: the slot's metal body lies on a table in its holder, with stops in front and behind. A socket in the back wall sits in a pocket.
    Stylus cable: it weaves round 3 posts, so a tug never reaches its pin.
- **Speaker: sealed to the lid, with an open hole in the back wall** (LEARNING #51): a foam ring under its
  rim, grille Ø35. The hole (Ø18) takes one of three push-in pieces: slotted cover, short ring Ø15, closed.
  Simulated in the real case shape: the open hole is loudest, a long tube hardly helps. Final choice by
  ear. No cone or horn: at this size it only helps above ~1 kHz.
- Touch pads: a bar with 4 screws presses all 5 against the lid and clamps the key plate's back edge. Foam tape between bar and pads is
  the spring: it evens out the force, and it keeps pushing, where a bent plastic lever slowly gives
  way (*creep*). No tape between pad and lid, so no extra gap for the finger to sense through.
- Button caps, knobs, switch, encoder, speaker hook: pieces of the lid (`lid_test`) are printed first.
- Menu knob: printed (`knob`), none of the bought ones fits the encoder's D-shaped shaft.
- Buttons: lid cages + a backing strip (M2 screws); printed caps.
- Repairable: screws only, no glue holding parts; modules plug in; the key plate
  unclamps; keys peel off.

**D26 Stylus: a plug tip on a straight silicone cable, no spring reel.** Spring reels fail
(tension, broken posts), retractable cables draw breakage complaints, and a GEN X-1
review reports its stylus cable failing early.
- Tip: a 3.5 mm plug in a printed grip. Only its tip contact is wired; ring and sleeve
  stay unconnected, so no metal on the stylus is ground.
- Cable: 26 AWG stranded silicone. Stylophone owners report it breaking where it bends in the
  holder: so the pen's end is a trumpet (6 mm radius), and the hole sits 7 mm behind it, edges rounded.
- Against pulling: 3 posts it weaves round, with wider heads that keep it down. The usual method for
  printed cases; a knot bends the wire sharply, a cable tie digs into soft silicone.
- The cable leaves through a hole at the tray's right end, the stylus hand's side, so it never
  crosses the pads. Pull out what you need, push it back after; the slack lies under the keys.
- The inner end is a male pin in the STY hole of the power + stylus board. No socket: the PJ311's
  pins don't fit the board's holes, and a pin still passes the lid's 4 mm hole when the cable is replaced. Fallback: a coiled cable (durable, tugs a little).

**D27 Panel labels: two-colour inlaid legends.** Closest to double-shot keycaps: legend and
panel are both plastic, coloured through 2–3 layers, flush, so they can't wear off. The lid
prints face down, so legends sit on the sharpest (bed) surface; text 3 mm tall, every stroke
≥ 0.5 mm: in the slicer's preview thinner ones vanished (E became I, `#` was gone). The lid needs
the *Arachne* wall setting (line width follows the shape). Printed with a 0.6 mm nozzle: the
lettering is exactly the first layer, 0.3 mm, printed as a job of its own before the lid. No AMS: manual filament swaps during those layers. Proven on a test coupon
first. Fallbacks: colour by layer only (legends 0.2 mm proud or recessed, swaps only at a
layer change), or UV printing / laser engraving at a print shop. Touch pads are filled
the same way.

## Repo

**D19** Purge `nxp-docs/` from history, force-push, ignore it, and link NXP's pages.
**D20** Ignore `firmware/mcux_include.json` and `firmware/.vscode/mcuxpresso-tools.json`
(machine paths). The README documents how to recreate them.
**D21** Rewrite history without the Claude co-author line, and force-push.

**D22 Power switch: none; unplugging the cable turns it off.** Power can only enter through
a USB-C port, so a switch needs an inline switch cable, or a case rocker with a USB-C
socket and a short power-only cable into the board: extra parts for little gain. If one
is ever added: switch only the 5 V wire, rated ≥ 1 A (the amp takes ~0.3 A at full 1 W).

## Hardware checks (answered)

| # | Check | Answer |
|---|---|---|
| H1 | Spare PAM8403s | Several on hand; ignore the possibly dead one |
| H2 | Nickel strip | Nickel-plated steel, not pure nickel. Salt water 24 h: 3 of 4 edges rusted, one an uncut factory edge; a creased piece rusted heavily along the fold (bending cracks the plating); flat faces clean. Seal the key edges, never crease a key (WORKSHOP); swap in pure nickel if a face rusts |
| H3 | FRDM mounting | Board BOM lists 4 unplated 3.2 mm holes (BH1–BH4, M3), probably under the rubber feet. Peel one to confirm; otherwise use a printed cradle |
| H4 | OLED pins | 1–4 = **GND, VDD, SCK, SDA** (GND first) |
| H5 | Iron | Old 25 W iron works after cleaning the tip oxide and reseating it. It solders the key strip: a test joint held a 1–2 kg tug |
| H6 | ADC table | The 100 kΩ pull-down was fitted on the breadboard when it was recorded |
| H7 | Stylus | Temporary: any bare metal (3.5 mm plug tip, screwdriver bit). Continuity-test it to the wire |
| H8 | Power switch | See D22 |
