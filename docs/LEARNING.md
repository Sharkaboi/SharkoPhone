# Learning notes

The physics and ideas behind every part of this build, in the order they show up.
Each entry covers what it is, why it works, and a rule of thumb you can reuse on other
projects. New entries are added as the build introduces new ideas.

## 1. Voltage, current, resistance
Voltage is electrical pressure difference, current is flow, resistance is how much a
part restricts the flow. **V = I × R** (Ohm's law). Power turned into heat: **P = V × I**.
Example: the ladder is 13 kΩ across 3.3 V → I = 3.3 / 13,000 = 0.25 mA, P = 0.8 mW.
Rule: compute I and P for every new part; heat and battery life come straight out of it.

## 2. Voltage divider (the key ladder)
Resistors in series share the voltage in proportion to their resistance:
`Vout = Vin × R_below / (R_below + R_above)`. Thirteen equal resistors give 13 equal
steps of 3.3/13 = 0.254 V. 1 % resistors keep each step within about ±0.01 V of target.
Rule: a divider turns a position (which key) into a voltage, and an ADC turns that into
a number. Pots work the same way: a pot is a divider you slide.

## 3. Floating inputs and pull resistors
An input connected to nothing is a tiny capacitor with almost infinite resistance. It
picks up mains hum and static and reads random values. A **pull-down** (resistor to
GND) or **pull-up** (to 3.3 V) gives it a default value. The resistor must be weak
enough that a real signal overrides it: a key (≤ 3.25 kΩ) easily overrides 100 kΩ.
Buttons use the chip's internal pull-up: released = 1, pressed (shorted to GND) = 0.
Rule: every input must always be driven by something, even if only a resistor.

## 4. Loading and source resistance
Any source behaves like a perfect voltage behind a series resistance. For ladder tap k
that resistance is (k × (13 − k) / 13) kΩ: 0.9 kΩ at the ends, 3.25 kΩ in the middle.
Whatever you connect (100 kΩ pull-down, ADC input) forms a second divider with it.
A 100 kΩ load drops the middle key by 3.25 / 103.25 ≈ 3 %.
Rule: make the load at least 10× (ideally 100×) the source resistance.

## 5. ADC (analog → digital)
The ADC compares the input with a reference voltage: **N = Vin / Vref × 4095** (12-bit).
Internally it charges a tiny sampling capacitor (a few pF) through the source
resistance, which takes about 9 × R × C to settle to 12-bit accuracy. If the sample time
is too short for a high-resistance source, readings sag.
Rule: know your reference, and give high-resistance sources enough sample time.

## 6. Ratiometric measurement
If the ladder and the ADC reference come from the same 3.3 V, a sagging supply scales
both equally and N stays the same. This is why the ladder runs from the ADC's own rail,
and why the firmware must select that rail (VREFH) as the reference.

Reading the evidence: a wrong reference shifts every key by the *same factor*.
v1a's keys are right at both ends and low only in the middle. That shape follows the
source resistance from entry 4, which is a loading or settling problem, not a reference
problem. Matching the *shape* of an error to a cause is the core debugging skill.
How it resolved: a longer sample time cut the mid-ladder sag from 11 % to 3 %. The 3 %
left is exactly the 100 kΩ loading from entry 4: predicted 2136 at K7, measured 2137.

## 7. Bounce and debouncing
Metal contacts bounce, making and breaking dozens of times over 1–10 ms, and a stylus
scraping across copper does the same. Software fix: accept a new state only after it
has been stable for N readings in a row.

## 8. Quadrature (rotary) encoder
Two switches, A and B, a quarter step apart. Turning one way, A changes before B;
turning the other way, B changes first. On each change of A, B's level tells the
direction.

## 9. Digital buses
- **I2C**: 2 wires shared by many devices, each with an address (OLED 0x3C, MPR121
  0x5A). The lines are *open-drain*: devices can only pull them low, and resistors pull
  them high. So pull-ups are mandatory, and all pull-ups on the bus act in parallel
  (board 4.7 kΩ + modules ≈ 2 kΩ total, fine; below ~1 kΩ devices struggle to pull low).
- **SPI**: 4 wires, driven high and low (*push-pull*), so it's faster, with one
  chip-select wire per device.
- **I2S**: 3 wires for audio: bit clock, word select (left/right), data.
  Bit clock = sample rate × bits × channels = 32,000 × 16 × 2 = 1.024 MHz.

## 10. Sampling and Nyquist
Sound is a pressure wave. Digital audio is its value measured fs times per second. The
highest frequency it can represent is **fs / 2**. Higher ones fold back as false lower
tones (*aliasing*), which is why naive square and saw waves sound harsh on high notes.

## 11. Musical pitch
An octave doubles the frequency. Equal temperament splits it into 12 equal ratios of
2^(1/12) ≈ 1.0595: **f = 440 × 2^((n − 69) / 12)**, with n = MIDI note (A4 = 69,
C4 = 60 = 261.63 Hz). Playing a sample 1.0595× faster raises it one semitone, which is
also why pitched-up samples sound chipmunk-like.

## 12. Real-time deadlines and interrupts
At 32 kHz the DAC needs a new sample every 31.25 µs. Late means an audible click. An
*interrupt* is the hardware tapping the CPU on the shoulder: the SAI's buffer runs low,
the CPU pauses the main loop, computes samples, and returns. Slow work (screen, knobs)
stays in the main loop.

## 13. Line, headphone and speaker levels
Line out is about 1 V into ≥ 10 kΩ, a tiny current. Headphones (16–32 Ω) need much
more current for the same voltage (I = V / R). Speakers (8 Ω) need watts (P = V² / R),
hence a power amplifier.
Rule: match the output to the load's impedance, not just its voltage.

## 14. Class-D, bridge-tied amplifier (PAM8403)
It switches its outputs fully on and off ~250,000 times a second; the speaker's
inertia and inductance average that into sound, so little energy is wasted as heat.
Both speaker terminals are driven in opposite directions (*bridge-tied load*), giving 4×
the power from 5 V. Neither terminal is ground, so wiring one to GND shorts an output.
The same reason rules it out for headphones: a headphone jack joins left and right at one
shared sleeve. Each output also sits at 2.5 V DC, which would flow through the earpieces.
The speaker wires carry that 5 V switching, so they radiate. Twist the pair: the two
wires carry equal, opposite currents, so their fields cancel. Keep it away from the
stylus input.

## 15. Grounding
Wires have resistance. Current through a shared ground wire creates a small voltage
(V = I × R) that every device on that wire sees as noise. Speaker current is large and
pulsing, so it gets its own return path to a single *star* point.

## 16. Capacitive touch (MPR121)
A pad and your finger form a capacitor (your body is a large conductor coupled to
ground). A touch adds a few pF. The MPR121 measures how long each pad takes to charge
and flags a touch when that time changes.

## 17. Flash vs RAM
Flash keeps data without power, but is erased in whole sectors and wears out after
~10,000+ writes: good for samples and presets. RAM is fast and loses everything at
power-off: good for working data.

## 18. Choosing a part
Ask, in order: does it do the job → is it voltage-compatible (3.3 V logic here) → does it
use an interface you have free (I2C / SPI / I2S / GPIO / ADC) → module or bare chip (a
module = a chip plus its support parts on a breakout) → the cheapest one that passes.
Read the datasheet, not the listing: the "OLED" bought first turned out to be a bare
panel that needs its own PCB.

## 19. Will it burn?
Compute **I = V / R**, then **P = I² × R**, and compare P with the part's rating.
Example: 10 Ω across 3.3 V draws 0.33 A and dissipates 1.1 W, which smokes a ¼ W resistor.
The ladder: 0.25 mA through 1 kΩ is 0.06 mW per resistor, so it can't heat up at all.

## 20. Tolerance: metal film vs carbon film
Metal film is ±1 %, stable with temperature, and quiet. Carbon film is ±5 %, drifts with
heat, and adds a little noise. Tolerance matters when exact values or *matching* matter
(13 equal ladder steps); it doesn't when a resistor just has to be "roughly this big"
(a 100 kΩ pull-down: anything from 47 kΩ to 220 kΩ works).

## 21. Synth building blocks, in plain words
- **Oscillator**: makes the raw tone. The waveform shape sets the character: *square* is
  buzzy and hollow (the classic Stylophone sound), *saw* is bright, *triangle* is soft,
  *sine* is pure.
- **Sub-oscillator**: a second tone one octave lower, mixed in for weight.
- **Envelope**: how a note starts and ends. *Attack* = fade-in time, *release* = fade-out
  time after the stylus lifts. A few ms of each also removes clicks.
- **Low-pass filter**: removes high frequencies, so the sound gets darker as the cutoff
  goes down. *Resonance* boosts the frequencies right at the cutoff, making it sound "wah"-like.
- **LFO and vibrato**: a slow wave (about 5–7 Hz) that nudges the pitch up and down.
  Depth = how far it nudges.
- **Echo**: the sound repeated after a delay, each repeat quieter. *Time* = gap between
  repeats, *mix* = how loud the repeats are.

## 22. ADC kickback on a high-resistance input
At the start of every conversion, the ADC connects its sampling capacitor to the pin and
dumps a little charge onto it. A low-resistance source (a ladder key, ≤ 3.25 kΩ) absorbs
that instantly. With no key touched, only the 100 kΩ pull-down drains it, which takes
microseconds, so the pin reads a false voltage. Measured on `P0_29` with nothing touched:

| Sample window | Reading |
|---|---|
| 3 clocks | ~175 |
| 35 clocks | ~135 |
| 67 clocks | ~105 |
| 131 clocks | ~60 |

Back-to-back averaging made it worse, because the charge piles up between conversions.
- **Firmware fix:** the longest sample window, one conversion per read.
- **Hardware fix:** a 100 nF capacitor from the pin to GND. It acts as a charge reservoir
  (5 pF dumped into 100 nF changes nothing) and also filters mains hum. The time
  constant 100 kΩ × 100 nF = 10 ms is still fast enough for lifting the stylus.

Rule: an ADC input wants a low-resistance source, or a capacitor right at the pin.
How it was found: change one variable at a time (reference, sample time, averaging) and
watch the reading. Holding the stylus's bare metal swung it 0 ↔ 700 (mains hum through
your body), while touching GND read 0.

## 23. The original Stylophone (our reference)
1967, Dubreq. A metal (nickel-plated PCB) keyboard of about 20 keys spanning A to E,
about 1.5 octaves, played by touching a brass-tipped stylus to it. One square-wave tone,
a vibrato switch (~7 Hz wobble), a tuning knob underneath, a power switch, and a tiny
speaker. The modern GEN X-1 adds a sub-oscillator, low-pass filter, envelope, LFO and
delay; that's the feature set this build borrows.
GEN X-1 controls (its guide): side buttons −1 / −2 *add* a tone one or two octaves below
(sub-octave layers, not an octave shift) and X adds pulse-width modulation (a chorus-like
shimmer, speed set by the LFO). Knobs: envelope attack / pitch / decay (sweeps the filter,
and the pitch if Pitch is up), LFO rate / depth with a square/triangle switch, delay time /
feedback / level with an on switch, filter cutoff / resonance. Also a finger "sound strip"
for slides, line-in through the effects, line-out for headphones, and a tuning dial.

## 24. Shared wires break "ratiometric"
Ratiometric (entry 6) only works if the ladder's top really sits at the ADC reference
voltage. Adding the OLED onto the same breadboard + rail jumper made its current (~20 mA)
flow through that jumper and the rail's spring contacts, about 2 Ω together.
V = I × R = 40 mV lost, so the top keys read ~2 % low (B4 went from 3747 to 3681).
Rule: give a measurement circuit its own supply and ground wires, back to the source.
Current from other parts then can't shift its voltage. This is the same idea as the
star ground in entry 15.

## 25. Back-powering through signal pins
Every chip input has tiny protection diodes to its own supply. If the chip has no proper
supply, a high signal leaks through those diodes and half-powers it. The DAC was fed
from the 3.3 V rail instead of 5 V:

| Reading | Expected | Measured |
|---|---|---|
| DAC VIN | ~5 V | 2.88 V |
| Bit clock (BCLK) | ~1.6 V | 0.48 V |
| Word select (WSEL) | ~1.6 V | 1.26 V |

The board's I2S lines were powering the DAC and sagged under the load. No sound, and the
pins were strained.
Rule: if signal lines read low and a module's supply reads oddly, suspect its power first.
Power modules before (or with) their signal lines.
Reading clocks with a DC meter: a square wave half the time at 3.3 V averages ~1.6 V.

## 26. Why a bare small speaker is quiet on low notes
When the cone pushes air forward it also pulls air from behind. With no box, the two flow
round the edge and cancel (*acoustic short circuit*), worst at low frequencies, where the
air has time to get round. At 0.4 mW the cone visibly moved at 262 Hz but was barely
audible. Ears are also less sensitive at low frequencies. Fixes: a baffle or sealed box (the
enclosure), more power, or higher notes.
Power check: P = V² / R. 0.22 V rms into 8 Ω ≈ 6 mW, already a clear tone close up.

## 27. Digital activity heard as crackle
Every OLED update is a 1 KB I2C burst. The burst draws pulses of current, and those
pulses flow through the same ground wires as the audio. The ground under the DAC shifts by
millivolts, the amp boosts that ~16×, and you hear a crackle at the screen's update rate.
- Found by an A/B test: stop the 4×-per-second redraw and the crackle was 99 % gone.
  First the firmware was cleared: 0 audio buffer underruns.
- **Firmware fix:** redraw only when something changes.
- **Hardware fixes** (needed once the screen animates while you play):
  - separate ground runs for the audio and digital parts, meeting at one star point
  - a 100 nF capacitor plus 10–100 µF next to each module's supply pins, so the burst's
    current comes from the capacitor instead of the long wires
  - short wires on perfboard
Rule: when noise has a rhythm, find what in the system has the same rhythm.

## 28. Volume knob: squared, and smoothed
Ears judge loudness by ratios (decibels), not differences. Halving a sound's amplitude
(−6 dB) only sounds a bit quieter, so a knob mapped straight to amplitude crams almost all
the audible change into the last tenth of its turn. Squaring the knob position makes
halfway a quarter of the amplitude (−12 dB) and spreads loudness evenly. An "audio taper"
(A) pot does this in its track; ours are linear (B10K), so the firmware squares.
A turning wiper also skips along its track: for an instant the reading jumps anywhere.
Read raw, each skip is a 10 ms dip in loudness, a click; a run of them sounds like a
rattle. Averaging the reading over ~80 ms turns a skip into a small nudge.

## 29. Sound feeding back into the stylus
With the volume up, lifting the stylus left C4 playing by itself. The amp switches large
currents ~250,000 times a second and its wires radiate; the stylus pin, held only by
100 kΩ, picked that up as ~0.2 V: enough to read as C4. C4 then played, the amp kept
radiating, and the note held itself on (positive feedback, like a microphone howling next
to its speaker). At half volume the pickup sat right at the cut-off and flickered.
Rerouting the stylus lead away from the amp and speaker wires was half the fix; #30 is
the other half. The 100 nF capacitor at `P0_29` will fix both.

## 30. The ADC remembers the last pin
One converter measures every pin in turn. It first charges a tiny sampling capacitor (a
few pF) to the pin's voltage, and that charge stays until the next reading. After the
volume knob (up to 3.3 V), the stylus pin got that charge dumped onto it. With no key,
only 100 kΩ drains it, so the reading rose with the knob: lifts at volume 2800–4060 read
as C4 (231–286). Fix: read the stylus twice, 50 µs apart. The first read takes the dump,
100 kΩ drains it within microseconds, and the second read is real: 43 lifts, idle ≤ 178.
A key (≤ 3.25 kΩ) or a 100 nF capacitor holds the pin too firmly to care. Now the dump is the last
reading of each millisecond (#49), so there is a whole 1 ms to drain it.

## 31. A lookup table needs blending
The tone comes from a 256-entry table of one sine cycle. At 440 Hz each sample advances
3.52 entries; taking the nearest entry rounds every sample a little, and that rounding
repeats in a pattern of its own: faint extra tones (~1/250 of the note) at unrelated
frequencies, heard as a thin second note under A4. Blending linearly between the two
entries around the exact position makes the error ~30 dB smaller: inaudible.

## 32. A stuck I2C bus
I2C has a clock wire (SCL, driven by the board) and a data wire (SDA, which either side
may pull low); pull-ups hold both high when idle. A device takes one bit per clock pulse.
A spike on SCL (the amp switching nearby) can look like an extra pulse: the device's count
slips, and if it was pulling SDA low (an acknowledge or a 0 bit) when the board stopped
clocking, it waits for a clock that never comes and holds SDA low. Every later transfer
fails. SW1 resets only the microcontroller; the OLED stays powered and stuck, which is why
only a power cycle cured it. Recovery: drive SCL as a plain pin and pulse it (at most 9: a
byte plus acknowledge) until the device lets SDA go, then restart the I2C hardware. The
firmware does this whenever a screen write fails, and once at boot: resetting the board in
the middle of a screen transfer (SW1, flashing) strands the OLED the same way.

## 33. Mixing light: why yellow looks green
The RGB LED is three tiny LEDs in one package. Red + green light mixes to yellow,
green + blue to cyan, red + blue to magenta, all three to white. Eyes are most sensitive
to green (~555 nm), so at equal drive the green chip looks far brighter than the red one:
the "yellow" reads green and the white reads cold. Fix: dim each colour separately by
switching it on and off faster than the eye sees (PWM) and give green the shortest
on-time. The same trick sets overall brightness.

## 34. Waveforms, harmonics and aliasing
Every repeating wave is its note plus quieter copies at 2×, 3×, 4× … the frequency
(harmonics); their mix is the tone. Sine: none (pure). Triangle: odd ones, fading fast
(mellow). Square: odd ones, fading slowly (hollow, buzzy: the Stylophone). Saw: all of them
(bright). A sample rate of 32 kHz can only hold tones up to 16 kHz. A square or saw jumps
in zero time, and that jump holds harmonics far above 16 kHz; they don't vanish but fold
back down as out-of-tune whistles (aliasing), worst on high notes. PolyBLEP rounds each
jump off over one sample either side, removing most of them for a few multiplies.

## 35. Envelope and voices
A note's loudness over time is its envelope. Ours moves the level a fixed fraction of the
way to its target each sample (1/64 up, 1/1,280 down at 32 kHz): the same curve as a
capacitor charging or discharging through a resistor, with time constants ~2 ms (attack)
and ~40 ms (release; −40 dB after ~0.2 s). Fast attack = no click but instant; slower
release = a ring-out after lifting. With one voice, a new key would have to cut the old
tail; with two, the new note swells in on the free voice while the old one fades.

## 36. A lost ground
A part is powered by the difference between its supply pin and its ground pin. Lose the
ground and the part's ground floats up toward its supply through its own circuitry: we
measured the D− strip at 2.84 V against real ground, and the OLED saw ~1 V across its pins.
An unpowered chip still connects to its signal lines through input protection diodes, so it
dragged both I2C lines down to ~0.8 V and every transfer failed. A meter reading that
wanders, changes when you touch a wire, or counts down steadily is an open connection: the
meter's 10 MΩ input slowly charges the stray capacitance (here the 100 µF across D+/D−). A
short looks different: the supply collapses, parts get warm, ground stays at 0 V. The cause
was one jumper with a broken wire inside its crimp, so the fault followed the jumper from
pin to pin.

## 37. A low-pass filter
A buzzy wave is its note plus harmonics (#34). A low-pass filter turns down everything above
its cutoff, more the further above: ours loses 12 dB per octave, so one octave up is a
quarter as strong. Low cutoff = only the note, muffled; high = every harmonic, bright; below
the note itself = near silence. In hardware it is a resistor feeding a capacitor: the
capacitor follows slow changes but can't charge fast enough for quick ones. Ours is that
circuit twice, computed for every sample, with two stored numbers in place of the two
capacitor voltages. The knob covers 60 Hz to 15 kHz by ratio, not by hertz, because the ear
hears equal ratios as equal steps.

## 38. Vibrato
A note's pitch is how far the oscillator moves through its wave on each sample. Vibrato
multiplies that step by a slow sine, 7 times a second like the original: a longer step is
a higher note, a shorter one lower. It scales by ratio, so low and high notes wobble by the
same musical amount. The knob sets the depth, up to half a semitone (50 cents) each way.
It runs in the audio interrupt, sample by sample; in the main loop the speed would stumble
whenever the screen redraws.

## 39. A rotary encoder
A knob with no end stops and no position: only two switches, A and B, that open and close
once per click, a quarter cycle apart. Which one moves first tells the direction. The code
looks at both 1000 times a second and keeps the last pair: each legal step to a neighbouring
pair is a quarter turn forwards or back. A bouncing contact steps forward and back again, so
its errors cancel without any waiting time. It runs in its own timer interrupt because the
main loop can take a few milliseconds while the screen is being sent, and would miss steps
on a fast spin.

## 40. Echo
A ring of memory holds the last 0.6 s of sound. Every sample is written into the ring, and
the one written a set time ago is read back and added to what you hear: that is one repeat.
Writing a quieter copy of that repeat back in makes it come round again and again, each time
fainter (ours loses 7 dB per round, 45 % of the level). At 100 % it would never stop; above
that it would grow until it clips. Changing the time glides the reading point along the ring
instead of jumping, so the pitch bends for a moment, like a tape machine changing speed.

## 41. Telling a finger from drift
A touch pad's untouched level moves slowly with humidity, warmth and what lies nearby, so the
MPR121 keeps a baseline and follows it. It treats any change below 2 counts between two looks
as drift. Looking every few milliseconds, it saw a slowly approaching finger as hundreds of
tiny drifts and moved the baseline along with it: pressed hard, yet "untouched". Looking once
a second, the same finger is always a big step. The trigger level then sits between a finger
hovering above (≤ 14 counts) and a light press (~30).

## 42. An SD card
A card is a chip with its own small computer. Over SPI (four wires: select, clock, data out,
data in) we send 6-byte commands and it answers: "wake up", "how big are you", "read block
N". It only knows numbered blocks of 512 bytes. Files are a convention on top: FAT32 keeps a
table saying which blocks belong to which file, and the FatFs library reads that table for
us. SPI swaps a byte in both directions on every 8 clocks, so to receive we must send
something (0xFF).

Two traps. The SDK's transfer function can report "done" with its last bytes still on their
way when the audio interrupt cuts in, and then silently skips the next transfer; our own loop
counts the bytes that came back. And its default settings pause around every byte: without
the pauses, at 12 MHz instead of 6, reading went from 260 to 1,000 KB/s.

## 43. Playing a clip while reading it
A clip is too big for RAM, so it is streamed. The main loop reads 2 KB at a time into a ring,
the audio interrupt takes samples out of the other side at a steady pace, and the ring (0.2 s)
hides the uneven moments of the card. If the reader ever overtakes the writer you hear a gap:
that is what the counters in our tests looked for. Playing a clip faster makes it higher:
stepping 2 samples at a time is an octave up. Most steps land between two samples, so the two
neighbours are blended.

## 44. A stack that runs out
Local variables live on the stack, and ours was 2 KB (4 KB since USB). A folder listing with a few 500-byte
locals, calling itself for each subfolder, ran over the end into other variables and the board
froze without a message. Big buffers are `static` here: they get a fixed place, and the linker
says at build time if they don't fit.

## 45. Two clocks that never agree
Over USB the computer sends one packet of sound per millisecond, by its own clock. Our DAC
takes 32 samples per millisecond, by ours. No two crystals run at exactly the same speed, so
one side always gains: after a while there is a sample too many, or none left (a click). Our
ring keeps 3 ms waiting and we tell the computer, packet by packet, how many samples to send
next: a little over 32 when the ring runs low, a little under when it fills up. That number is
the "feedback". Towards the computer it is easier: we just send 31 or 33 now and then.

The number must be in the unit the computer expects. Ours said "4 per 1/8 ms" where Windows
reads "per packet": it sent too few and the sound broke up. Asking for 32 per packet fixed it.
The test: play a pure tone to the board, send it straight back, record it. One lost sample
shows as a jump in the wave's phase; 20 s had none.

## 46. Crystal or built-in oscillator
A chip can make its own clock from a resistor and capacitor inside the silicon. It is free,
but its speed varies from chip to chip and with warmth: ours ran 0.3 % fast, so every note was
6 cents sharp. A quartz crystal is a sliver of stone that rings at one frequency set by its
size, right to a few thousandths of a percent. The board carries one (24 MHz), needed for USB
anyway, so the audio clock now comes from it. Measured against the computer's clock: 31,999.6
samples a second instead of ~32,110.

## 47. Greys on a screen that has none
Each dot of our OLED is on or off. Greys are faked: a patch with half its dots lit looks half as
bright from a distance (*dithering*). Going dot by dot, we pick black or white, whichever is
nearer, and pass the error on to the neighbours, so that the next ones make up for it. Passing on
all of it turned a small picture to mud. Atkinson's method, from the first Macintosh, passes on
only 6/8: dark areas go fully black, light ones fully white, and only the middle gets dots.
Sharpening the edges first helps as much: at 128 × 64 the outlines carry the picture.

## 48. Do the work where it is cheap
Unpacking a web GIF means building 200,000 pixels per picture to keep 8,192 dots. The board can do
it, but needs 22 s for a 6 MB GIF. A PC needs a third of a second, once, and stores exactly the
bytes that the panel wants. Same idea as a sine table: compute ahead, look up later. MP4 or WebP
files are smaller still, but the smaller the file, the more work to unpack it, and here space is
free (4 GB card, 1 KB a picture) while computing isn't.

## 49. Don't wait, get called
Sending a screen takes 25 ms because the wire is slow, not because it is work: the processor put a
byte in, then stared at the hardware until the next one fitted. Everything else in the loop (keys,
buttons, card) waited too, so keys took up to 50 ms and short button taps were missed. An interrupt turns
it around: hand over the data, do other things, and the hardware calls when it needs more. Cost of a
whole screen: 1 % of the processor instead of all of it.

The other half: things that must happen on time don't belong in a loop whose length varies. The
stylus, knobs and buttons are now read by a timer, exactly once a millisecond. The loop only asks what
they found. Priorities decide who may interrupt whom: sound first, then inputs and screen, then USB.

What can go wrong: a jammed wire means the call never comes. So the loop also looks at the clock, and
after 20 ms without an answer it resets the bus.

## 50. Sound in 4 bits
A sound wave is smooth: the last two samples tell roughly where the next one goes. So don't store the
sample, store how wrong the guess was. That error is small and fits in 4 bits instead of 16. Super
Nintendo and PlayStation did this, on far slower chips than ours.

- Every 30 samples form a packet with one extra byte: which of 16 ways to guess fits best here, and how many
  times to double the 4-bit errors. Quiet parts get fine steps, loud ones coarse steps.
- Unpacking is two multiplications, a shift and two additions: 12 cycles. MP3 needs 200, because it takes the
  sound apart into frequencies and has to put it together again.
- What is lost turns up as faint noise, about 1/100 of the sound, and it rises and falls with it: the
  sound itself covers it.
- Packing is the hard side (try guesses, keep the best), but it happens once, on the PC.

Size is speed here: a quarter of the bytes means a quarter of the time spent reading the card, and four
times as much sound in the same RAM.

## 51. What a box does for a small speaker
A bare cone's front and back waves cancel at low notes (#26). A closed box traps the back wave,
so only the front one gets out.
- Simulated in the real case shape (770 ml of air), square sound, C4–C5, against the bare speaker: about
  +5 dB with the back hole closed, +9 dB with it open. 10 dB sounds about twice as loud. The speaker's own
  values are assumed (12 combinations tried), so trust the order, not the exact numbers.
- It only works if air can't leak past the rim: hence the foam ring.
- A hole with a tube can add more. The air in the tube is a weight, the air in the case a spring:
  together they swing at one note, like blowing over a bottle (*Helmholtz resonator*). Near that
  note the tube adds to the cone; below it, it cancels again.
  - A longer tube or a narrower hole = a heavier plug = a lower note. A long tube puts it below our keys,
    where a 40 mm cone has nothing to give. A short, wide hole puts it at the low end of them. In between, the
    short ring gives ~1 dB less but more even notes.
  - Checked against the standard box equations (Thiele/Small, what WinISD-type programs use): closed case and
    rings agree within 0.3 dB on average. The equations miss that our boards crowd the open hole.
  - The gaps in the case (cable, card, USB, buttons: ~60 mm²) act like a small hole of the same kind:
    harmless here. Only the speaker's rim must seal.
- High notes: the case is as long as half a wave at ~900 Hz, so pressure waves stand between its walls and
  some notes come out a few dB louder than others.
- A horn or cone in front works only when its mouth is large next to the wavelength: at 262 Hz that
  is 1.3 m. One that fits this case would lift only the high notes, so it would sound thinner.

## 52. Where a plug's force goes
Every push, pull and sideways knock on a cable has to end somewhere.
- Straight on a board, it ends in the solder joints that hold the socket. Solder is soft: many
  small bends crack it (*fatigue*), even if no single one was hard.
- The cable is a lever: 5 N of sideways pull 30 mm out presses on the socket with several times
  that force.
- Fix: give the force a shorter way into something thick. The socket's metal shell touches the case
  wall before its joints can bend; the board leans on ribs, not on its screws.
- A cable needs two different things: something that stops a *pull* before the joint (posts, clamp), and a
  wide, smooth curve where it *bends* (a sharp edge makes every bend happen at one spot, and the strands break).
- Why posts hold: each turn round one adds friction in proportion to the pull that is already there, so it grows
  exponentially with the angle (*capstan effect*, like a rope round a bollard).
- A brass insert keeps its thread; a screw straight into plastic wears it out after a few rounds.
- What is left is the contact wear itself: USB-C sockets are specified for 10,000 cycles, ten a day
  for almost three years.

## 53. Dimming by switching (PWM)
An LED's brightness is hard to set with voltage: a little less and it goes dark. So keep the voltage and
switch it on and off faster than the eye follows (*pulse-width modulation*). On half the time looks dimmer,
though more than half as bright: eyes are not linear.
- (The LED was dropped later, D12; the method is the point.) Our three LED pins were outputs of one hardware timer. It counts 0–479, 25,000 times a second; each output
  is on until the count reaches its own number. Changing a colour = writing three numbers; the processor
  does nothing else.
- 25 kHz, not 200 Hz: every switch pulls a small pulse of current through the shared ground. Above hearing,
  whatever leaks into the audio is silent.
- On-times: red 50 %, green 30 %, blue 23 %, to bring down the colours that outshine red (#33).
- How we checked without a scope: a test build read the three pins 12,000 times in 20 ms and counted how
  often each was low.

## 54. A good page out of 8,192 dots
Our screen is 128 × 64 dots, 22 × 11 mm, each dot on or off.
- **One thing big.** Text is readable from arm's length at about 2 mm. That is 13 dots, so four lines at most:
  one page = one main thing, the rest on another page.
- **Letters made for dots.** A computer font drawn with greys looks ragged in pure on/off. Ours was turned into
  dots once, at exactly two sizes (13 and 24 dots tall), and stored as columns of bits.
- **Highlight = flip.** Turning every dot of a box to its opposite (*XOR*) makes a filled box on black and dark
  letters on light over text. One function draws boxes, bars and highlights.
- **Redraw always, send rarely.** The page is drawn into memory 20 times a second, which costs little. It is sent only
  if it differs from the last one: no list of "what changed" to forget something in, and a silent bus at rest.
- The page code doesn't know it runs on a board, so the PC can run the same code with a scripted player and
  save the screens as pictures. Bugs in buttons and time-outs show up before flashing.

## 55. A filter that remembers
The 100 nF at the stylus input swallows short noise because it needs time to fill and drain. After a lift only
the 100 kΩ drains it: 100 kΩ × 100 nF = 10 ms for each fall to 37 %.
- On the way down the voltage passes the level of every lower key and stays ~5 ms in the last ones. Counting
  "the same key for 3 ms" took that for a note.
- A held key stands still, a draining capacitor doesn't: `keys.c` now also asks for a steady voltage.
- General rule: a filter trades noise for delay. Anything reading it must expect the slide.

## 56. The names on the keys
- Pitch itself is smooth: a string or a voice can sound any frequency. Instruments with keys pick fixed steps.
- An **octave** is a doubling: our left C is 262 Hz, our right C 523 Hz. The two sound like the same note, one higher,
  because every wave of the low one fits two of the high one. So the names start again there.
- Between them lie 12 equal steps (*semitones*, #11 has the maths): C C# D D# E F F# G G# A A# B, then C again.
- **Sharp (#)** = one step up. E to F and B to C are only one step apart already, so there is no key left for E# or B#: they
  would be F and C. That is also why a piano has no black key there.
- A piano's black keys are the sharps. They are raised and narrow so that a hand can span an octave. A stylus slides
  over flat metal and needs neither: 13 equal keys, one step each. Ours keep the raised black part only as a landmark:
  twos and threes, and C is always the key left of the two.

## 57. A fuse that resets itself
A glass fuse melts once. Ours (a *PTC*, or polyfuse) is a slice of plastic filled with carbon grains between two metal plates.
- Cold, the grains touch and conduct: about 1 Ω. More than ~1 A heats the plastic, it swells, and the grains lose touch.
  The resistance jumps, and only a trickle still flows: just enough to keep it hot, so it stays off.
- Unplug the power and it cools and shrinks, and the grains touch again. After a trip it stays a little more resistive.
- It needs seconds, not microseconds: it protects wires and the board's supply from a lasting short, not a chip from a spike.
- It looks like a ceramic capacitor. Meter on ohms: the fuse reads ~1 Ω, a capacitor reads nothing.
