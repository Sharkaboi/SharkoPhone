# Workshop notes

Hands-on technique: how to do and check each physical step. `LEARNING.md` explains why
things work; this file is the how.

## Safety and handling
- Touch grounded metal before handling boards. Hold boards by the edges and keep modules
  bagged until used.
- Never power new wiring untested. Check Ω between 5 V and GND first: low and climbing
  = capacitors charging (fine); stuck near 0 Ω = short.
- Power the board only through USB-C. It has no USB-PD chip, so it always receives 5 V,
  even from a 100 W charger. If a C-to-C cable leaves it dark, use an A-to-C cable.

## Multimeter (MAS830L)
- **DC V**: black probe on GND, red on the point. Ladder taps should step by 0.25 V. All
  0 or all 3.3 V = broken chain; uneven steps = wrong value or wrong column.
- **Continuity** (beep): finds shorts and proves connections. Use it on every new joint
  and between neighbouring pins.
- **Ω**: measure resistors instead of reading colour bands, out of circuit.
  1 kΩ 1 % reads 990–1010 Ω.
  - Low values: touch the probes together first and subtract that reading. It should be
    under 0.5 Ω. More = flux or dirt on the tips (rosin insulates), loose plugs, or a
    broken lead (wiggle it and watch).
  - A probe tip doesn't fit a female socket and touches only its edge. Push a male pin
    into the socket and probe the pin.
- **Overrange**: a lone "1" at the left = more than the range shows; with the probes
  apart, it means nothing connects them.
- **Capacitor in Ω mode**: the meter's test current charges it, so the reading starts
  low, climbs, then shows "1". A steady 0 = short. Short the probes across it first to
  empty it. The dial sets the largest reading shown, not what is applied: 20k shows the
  climb; on 200 a 100 µF passes 200 Ω in milliseconds.
- **Locating a fault**: measure the path in pieces. The piece that reads high (or OL)
  holds the fault.
- **Floating reading**: a value that wanders, changes when you touch a wire, or counts
  down steadily means an open connection, not a voltage. Measure at the part's own pin,
  not on the jumper's metal: a loose socket shows the voltage on the jumper but not on
  the pin.
- **Jumpers**: beep each one end to end before it carries power or ground, flexing the
  wire near each plastic end. A broken crimp connects only some of the time.

## Breadboard
- The long edge rails (red +, blue −) run the full length.
- Each short column of 5 holes in the middle is connected; the centre trench separates
  the two halves.
- Ladder layout (top half): resistors lie flat, 3 columns each. Odd-numbered ones go in
  row a, even-numbered ones in row b: R1 cols 1→4, R2 4→7 … R13 37→40.
  - Col 1 → − rail (GND); col 40 → + rail (`3V3`).
  - Key k = column 1 + 3k, touched at row e.
- Stylus node (top half, col 45): `P0_29` jumper in row c; 100 kΩ from row a straight
  into the − rail; the "stylus" jumper in row e.
- Keep the stylus lead ≥ 10 cm from the amp and speaker wires, never alongside them: it
  picks up the amp's switching and plays notes by itself (LEARNING #29).
- Every ground must be one connected node. A part wired to an unconnected rail does
  nothing.
- Give the ladder its **own** jumpers to the board's `3V3` and `GND` pins. Other modules
  (the OLED) take their power from the rails. Sharing one jumper shifts the key readings
  (LEARNING #24).
- OLED on the breadboard: its 4 pins in 4 columns (e.g. 50–53). GND → − rail, VDD → + rail
  (`3V3`), SCK → `P1_17`, SDA → `P1_16`.
- **Two power rails**: top + = `3V3` (OLED), bottom + = `P5V0` (DAC VIN, amp VCC), marked
  with tape. Each − rail gets its own jumper to a board `GND`. Before power-up, beep the
  5 V rail against both − rails: no beep allowed. `P5V0` sits on the power row between
  `3V3` and `GND`; `VIN` is an input, never a source.
- Speaker with flush pads: quick test = jumper pins taped hard onto the pads. Proper = tin
  pad and wire, join in 1–2 s (the coil wires underneath hate heat), then hot glue.
- The FRDM's Arduino headers are female, so use M-M jumpers. Alligator clips hold pot lugs.

## Soldering
- Use a temperature-controlled iron (a sensor holds the set temperature). "Variable
  wattage" isn't the same: it sets power, so the tip still overheats or sags.
- **330 °C** for normal joints; **360–380 °C** for nickel keys and large copper.
- Heat the **pad and pin together** for 1–2 s, then feed solder into the joint, not onto
  the tip. The whole joint takes 2–3 s; longer cooks parts.
- Use flux. A good joint is a small shiny cone hugging the pin. Blobby = reflow with flux.
- Keep the tip tinned when parking it. A tip that won't wet: clean it with flux, scrub,
  re-tin within 2 s. Still dull = the tip is dead.
- Clean flux off with IPA (99 %) and a cotton bud.

## Header pins on modules
1. Push the long ends into the breadboard: it holds the pins straight.
2. Drop the module on, flux, tack one end pin, check the module sits level, tack the
   opposite end, then do the rest.
3. Beep-test neighbouring pins. Expected beeps: DAC GND–AGND.

## Wires, leads, heat-shrink
- **Solid** wire for anything that never moves; **stranded** for anything that flexes
  (solid work-hardens and snaps).
- **Lead** = a wire leaving a part, ending in a plug. Its end is the opposite of what it
  plugs into, so nothing is soldered to the board and every part comes out again.

| Job | Wire |
|---|---|
| Panel part (pot, button, encoder) → board / breadboard (female) | half M-M jumper, stranded |
| Onto a module's male pins (amp L+ / L−) | half F-F jumper |
| Longer than a half jumper | stranded 24 AWG + soldered male pin + heat-shrink |
| Short fixed link on a board or holder (GND hop between buttons) | solid wire or a resistor offcut |
| Stylus cable | 26 AWG silicone |

- Heat-shrink: slide it on *before* soldering; it shrinks to about half its diameter.
  Heat it with the iron barrel or hot air, never a flame up close.

## Parts quirks
- **4-pin tactile button**: use two diagonally opposite pins. Inside, the legs are joined
  in pairs (4 legs hold it firm on a board); pressing joins the pairs. Diagonal legs are
  always on different pairs. Legs that beep unpressed = the same pair.
  - The 12×12 legs are wider than perfboard's ~1 mm holes (a flat leg needs a hole wider
    than its diagonal). Open the holes with a 1.2–1.3 mm drill by hand (a torn pad doesn't
    matter: solder the wire to the leg), or print a holder with leg slots. Never force or
    rock a leg: it work-hardens and snaps after a few bends.
  - A broken leg is fine while its pair-mate survives: use two legs that beep only when
    pressed.
- **Pot**: middle lug = wiper; swap the outer lugs to reverse direction.
- **3-pin PJ311 jack mapping**: insert a plug, then beep each pin to the plug's tip
  (left/signal), ring (right) and sleeve (GND).

## Nickel keys
1. Salt-water test a cut piece overnight, all 4 edges scrubbed bright first: rust = a
   steel core. Unscrubbed edges can rust even on pure nickel: steel blades (scissors, the
   factory's slitter) can leave iron on them.
   Scrub with a green scouring pad or fine sandpaper (aluminium oxide, no iron); never
   steel wool or a metal file, which add iron.
2. Flatten the roll's curl (coil set, a permanent bend): bend it slightly past straight the
   other way. Pull the strip over a pen or rounded edge, curl facing away, under light
   tension; check after each pass. Then roll a smooth bottle firmly along it on glass or a
   tile. Weight alone (books) only holds it flat until released. Clean with IPA.
   - Or use the printed tool, `docs/enclosure/key_tool.scad` (36 min, 26 g; not tried yet): weave the strip
     through its 7 posts, on edge, put the cap on so it can't climb out, and pull straight. Each post bends it past straight the other way, a lot at
     first, then less and less, so little curl is left whichever way it started. Calculated: a 10 mm
     bow over one key drops below 1 mm; the glue holds the rest flat. The slot at the exit doesn't
     flatten (metal springs back from a squeeze); it stops a crooked pull from bending the strip again.
   - The same tool cuts to length: strip against the stop, snip along the tool's end face (50 or
     17 mm). The notches show where the wire goes. Never solder on it: PLA softens at 60 °C.
3. Cut 13 × 50 mm with a set square and snips (or a paper guillotine), in one smooth cut
   each: 650 mm of the 1 m strip. Scissors bend the cut end: flatten it between two flat
   metal faces (vise jaws, flat pliers). Scrub the cut ends bright (step 1), then IPA.
4. Key lead, straight: on the underside of one end, 3 mm from the edge: scuff, flux, tin
   at ~380 °C; lay the tinned stranded wire on it and join in 1–2 s. Tin only ~2 mm of
   wire so the joint stays short: the test joint came out ~5 × 2.3 mm and held a 1–2 kg
   tug. Scrub the flux off with IPA at once: residue holds moisture, and plated steel
   rusts under it. That end hides under the lid's lip, so the joint never shows.
5. Tug-test, continuity-test, and label the wires 1–13. Seal all 4 edges of each key with
   a thin line of clear nail varnish (or B7000), brushed along the edge: our strip is
   nickel-plated steel, which rusts where the edges bare the core (DECISIONS H2). Never
   on the top face: it insulates. Never crease a key: a sharp bend cracks the plating,
   and the fold rusts.
6. Glue each key into a printed pocket: 8.2 mm wide, 1 mm walls (pitch 9.2 mm), 0.2 mm
   deep (one layer). A 1 mm wall only 0.2 mm tall is a raised line on the face, not a fin:
   two nozzle lines, nothing to snap off. Fit test on the P1S: 8.1–8.4 all take the strip (8.2 leaves room for hand-cut
   edges); 0.4 deep sits below the walls, 0.2 deep sits flush.
   - Glue: a few small dots of flexible glue (B7000) under the key, never a full film.
     It fills the gaps under a slightly bent key and peels off for a replacement. Not foam
     tape: too thick and springy.
   - Solder first, on the bench; glue second. The key plate has a 3.5 × 6 mm slot along
     the key under each joint: the joint sits in it and the wire goes down through it,
     so the key lies flat.
     The lid's window is ~3 mm shorter than the keys at each end: its lip covers and
     clamps both key ends. No soldering near the plastic. Solder is metal-to-metal, so
     glue placed later can't get between.
   - Wipe any squeeze-out off the top with IPA at once: glue on the top insulates.
   - Weight the keys flat (a book on a sheet of paper) for 24 h while it cures.
   - Never lacquer the top surface.

## Ladder module
- Pick the 13 resistors that measure closest to each other (Ω mode). Matching matters
  more than the exact value.
- Resistors stand upright (hairpin): body on one hole, top lead looped into the hole one
  column to the right. Odd ones go in row 3, even ones in row 4, so no hole holds 2 leads.
  ```
  row 4        ·  R2 →  ·  R4 →  · … R12 →   R14 →
  row 3      R1 →  ·  R3 →  ·  R5 → …   ·  R13 →    ·
  row 2                                             ●     ← inner pin
  row 1       ●    ●    ●    ●    ●   …   ●    ●    ●     ← 14-pin header + outer pin
  column      1    2    3    4    5   …   13   14   15
  node       GND   K1   K2   K3   K4  …  K12  K13  3V3 in
  ```
- R14 = 220 Ω between K13 and the `3V3` input: a ground lead touching the top key draws
  15 mA instead of shorting the supply.
- Column 15 is a 2-pin piece standing across the header. The outer pin is bridged to pin 14
  (K13). The inner pin is the `3V3` input: column 15's wire runs from R14 to the inner pin
  only, clear of that bridge.
- Back side: in each column, run the leads flat down the column to that column's
  header pin and solder them there. Each column = one node; no lead crosses columns.
- Easier than bending long leads ("trim and bridge"):
  1. Tape the resistor tops so they stay upright.
  2. Solder each lead at its own hole and trim it to 1 mm. Keep the offcuts.
  3. Straighten an offcut (roll it under a ruler) and lay it flat across the column's
     pads, header pad included.
  4. Solder it at each pad. One separate offcut per column.
- Resistor bodies may touch (the coating insulates). Bare leads may touch only within the
  same column.
- Check it unpowered, probing the long header pins (that tests the header joints too):
  - Neighbouring pins never beep.
  - Ω from col 1 to each pin (20 k range) = 1, 2 … 13 kΩ.
  - Pin 14 ↔ inner pin (2k range) ≈ 220 Ω. Too high to beep: read the value.
  - Two neighbours reading the same = a solder bridge between those columns.
  - OL from pin k onward = the chain is open between pins k−1 and k (a lead or column
    wire not soldered). OL at one pin only = its column wire misses the header pad.
- Spotting bridges by eye: phone camera at 2–3× zoom, light from the side.
- In use: col 1 → GND, the inner pin → `3V3` on its own jumper. Key k = column 1 + k;
  key 13 on pin 14 or the outer pin. `3V3` on pin 14 instead bypasses R14.

## Cutting perfboard
- Cut along a line of holes (that column is lost): the holes act like perforations.
- Score both sides along the line with a craft knife against a steel ruler, 5–6 firm
  passes each. Clamp the board at a table edge with the score on the edge, then bend down
  once: it snaps.
- FR4 is fibreglass: sand the edge damp or outdoors, wipe the dust, don't breathe it.

## Power + stylus board
- Holes are column · row in the board's printed letters: `D·S` = column D, row S.
  Columns A–R run along the long side, rows A–Z along the short side. Turned over, left
  and right swap.
- Top view, edge pads on the left; strips counted from the edge:

| Strip | Holes | Signal |
|---|---|---|
| 1st | B · C–H | Q+: quiet `3V3` (pots) |
| 2nd | D · C–H | Q−: quiet `GND` |
| 3rd | G · C–H | D+: digital `3V3` (OLED, SD, MPR121, encoder, buttons) |
| 4th, the long one | J · C–P | D−: digital `GND` |
| 5th | M · C–F | `SDA` (`P1_16`) |
| 6th | O · C–F | `SCL` (`P1_17`) |
| Single, upper | A · N | STY: stylus in |
| Single, lower | A · U | `P0_29`: to the board's ADC pin |

- Bus wires on the back: Q+ B·C–J; Q− D·C–J, then over to column C (C·P, C·S);
  D+ G·C–M; D− the J strip's pins.
- Stylus path: STY → 1 kΩ lying flat (A·O–A·S) → node (A·S, B·S, B·T, wire to A·U) →
  `P0_29`; 100 kΩ standing (B·S–C·S) from the node to Q−.
- Capacitors: 100 nF B·J–D·J (quiet), 100 nF B·T–C·T (stylus: across the 100 kΩ),
  100 µF H·K (+) to I·K (−) and 100 nF H·M–I·M (digital).
  - Links on the back are the parts' own legs, bent flat onto the next pad: H·K → G·K,
    I·K → J·K, H·M → G·M, I·M → J·M.
- Check unpowered; probe a socket through a male jumper pin pushed into it:
  - STY → `P0_29` ≈ 1 kΩ. `P0_29` → Q− ≈ 97 kΩ (≈ 0: a wire touches the ground wire;
    OL: the ground wire is open).
  - Q+ ↔ Q− and D+ ↔ D−: no beep. Neighbouring strips: no beep.
  - D+ ↔ D− on 20k: a number that climbs, then "1" (the 100 µF charging). A steady
    0 = short.
- Write the signal names beside each strip with a fine permanent marker.
  The 100 kΩ pull-down stays off the module, at the stylus input.

## Audio board
- The 12 × 26-hole offcut of a green board, holes named column · row by the printed letters:
  columns T–E from the cut edge, rows Z (top) to A.

| Part | Holes |
|---|---|
| DAC, 9-pin socket | T·Q–B·Q: VIN, 3VO, GND, WSEL, DIN, BCLK, Lout, AGND, Rout |
| DAC, other side | U·Y–Y·Y: a 5-pin socket that only holds it |
| Input from the FRDM | T·N 5V, V·N GND, W·N WSEL, X·N DIN, Y·N BCLK; U·N empty |
| Amp, chip side down | in, column U: K −, J +, G R, F G, E L; out, column C: K R−, J R+, F L+, E L− |
| Speaker, male pins | E·F L+, E·E L− |
| Capacitors | 100 nF T·P–V·P and T·M–V·M; 100 µF V·J (+) to V·I (−) |
| 10 kΩ | V·L–Z·L: Lout to GND; V·E–Z·E: Lout to the amp's L |

- Wires on the back: 5V T·Q–T·J–V·J; GND V·Q–V·K–U·K and V·I–W·I–W·K–V·K; I2S W, X, Y from
  Q to N; Lout Z·Q–Z·E; V·E–U·E; unused R input to G, U·G–U·F; speaker C·F–E·F, C·E–E·E.
- Check with both modules out: 5V ↔ GND climbs to "1"; each I2S hole N ↔ Q beeps and its
  neighbour doesn't; Lout ↔ GND and Lout ↔ U·E ≈ 10 kΩ; speaker pins never beep to GND.
- Static like a badly tuned radio: re-seat the three I2S jumpers first.

## Touch board (HW-017, MPR121)
- 3.3V → D+, GND and ADD → D−, SDA, SCL to their strips, IRQ empty. Electrodes 0–4 = pads.
  Never 5 V. Clean the flux off its pins with IPA: it leaks between the electrodes.
- Pad: 17 × 8 mm of nickel strip, a thin wire soldered to the middle of its back. Foam tape on both
  sides of the joint sticks it to the clamp bar, which presses it flat against the lid. No air gap
  between nickel and lid.
- Hands off the wires and the tile's back while testing; reset with nothing near the pads, so
  the board learns the untouched level.

## SD module
- Names are printed on the back. Back towards you, card slot left, top to bottom: `3V3`, `CS`,
  `MOSI`, `CLK`, `MISO`, `GND`. To `P1_3`, `P1_0`, `P1_1`, `P1_2`; power from the digital strips.
- Cards must be FAT32. Windows formats some small cards as NTFS: the board then answers but
  finds no files.

## Panel-part leads
- Cut an M-M jumper in half: male ends plug into the board's female headers and the
  breadboard. The final carrier will use female sockets for panel leads.
- Need it longer than a half jumper: stranded wire with one male header pin soldered on
  the end, heat-shrink over the joint. Bare wire ends don't plug in reliably.
- Strip 3 mm, twist, tin, solder. Slide heat-shrink on first and shrink it over the joint.
- Pot (shaft towards you, lugs down): left = GND, middle = wiper, right = 3V3 →
  clockwise raises the voltage.
  - Check before and after: outer lugs ≈ 10 kΩ; wiper to the GND lug rises as you turn
    clockwise.
  - Probe at the leads' male pins, not the lugs, so the leads are tested too. Turn
    slowly: the reading sweeps smoothly; a jump or a flash of OL = worn track or bad lead.
  - Always measure outer ↔ outer as well. Each lug is only pressed onto the end of the
    track, and a hot iron loosens it (two pots died this way). The wiper still sweeps to the
    good lug, but outer ↔ outer reads "1", and in circuit the wiper stays at the good lug's
    voltage at every position. Solder 2–3 s per lug and let it cool before the next.
  - Wiggle test for an intermittent lead: beep mode from each lug to its own pin, flex
    the lead at both ends; the beep must never drop out.
  - Heat-shrink won't pass over a lug joint. Strip only 3 mm so the insulation reaches the
    lug, then one hot-glue blob over all three lugs: it insulates them and relieves strain.
  - Never mistake the wiper lead for an outer one. A wiper plugged into a rail shorts
    `3V3` to `GND` when the knob reaches the other rail's end. Swapped outer leads only
    reverse the direction. Wiper the same colour as an outer lead: tape-flag the wiper.
- Flag each lead set with tape (VOL, TUNE, OCT−, OCT+): bare leads all look alike.
- 4-pin button: two diagonally opposite legs. Continuity beeps only while pressed.
- Speaker: one F-F jumper cut in half; the female ends plug onto the amp's L+ and L−.
  Polarity doesn't matter for a single speaker.
  - Any colour but red, orange or black: a black lead invites plugging an amp output
    into GND, which shorts it.
  - Tin the wire. Flux and tin the tab's outer end, away from the thin cone wires.
  - Lay the wire on the tab, iron on top for 1–2 s, hold it still for 3 s as it cools.
  - Check: 6–8 Ω between the two female ends (the coil). Under 1 Ω = tabs bridged.
  - Hot glue over both joints and the first cm of wire, onto the frame. No glue on the
    cone or its rubber edge.
  - Twist the pair (LEARNING #14).
  - A rattle that comes and goes with loudness: check the speaker isn't touching anything.
    A loud cone moves enough to buzz against nearby metal.
- Toggle (SPDT: middle lug + one end lug): a female lead onto the amp's L+, a male lead
  into the speaker's L+ lead. It sits inline, so the speaker leads never change.
  - Pick the end lug by meter, not by eye: it must beep to the middle lug with the lever
    in your "on" position (the lever points away from the lug it connects).
- Colours: black = GND, orange = 3V3, red = 5 V.

## Stylus (D26)
- Tip: a 3.5 mm plug in a printed grip; wire its tip contact only (ring and sleeve
  unconnected, so no metal on the stylus is ground).
- Cable: stranded silicone, through the grip's end cap before soldering.
- Inner end: half an M-M jumper soldered on, joint under heat-shrink; its male pin goes into the STY hole.
- Put it down through the lid's hole, then weave it round the 3 posts: press it past their heads, on
  alternating sides. Test: pull at the lid's hole; the pin must not move.

## 3D-printed mounting
- Brass heat-set inserts (M3 × 8 × 4.2): print the hole at 3.9 mm, at least 1 mm deeper
  than the insert. Posts ≥ 9 mm. Insert test (PLA+, holes 3.8–4.2): 3.9 and 4.0 both went
  in straight and held; the smaller hole grips harder.
  - Fit: wipe the tip clean (solder in the thread stops the screw). Insert on the hole,
    tip in its bore, let it sink under the iron's own weight; stop flush, lift straight up.
    Iron at 220 °C (PLA) or 240 °C (PETG); an uncontrolled iron runs hotter: work fast.
  - Check: a screw stands square, drives smoothly, tightens without spinning the insert
    and holds a tug.
  - Remove: screw in a few turns, heat the insert 5–10 s, pull out by the screw; pick the
    PLA out of the knurls while warm.
- Small modules: M2 screws into printed nut traps. Avoid nylon screws: they strip.
- Mock the panel layout in cardboard before modelling it.
- Perfboard modules: drill two opposite corner holes to 2.2 mm, M2 screws onto printed
  posts. No drill: slide the board into printed grooves (board thickness + 0.2 mm) with a
  snap latch at the open end. Sand cut edges smooth.
  - Tested (green 1.6 mm board): 1.8 is loose (holds sideways, falls out upside down);
    2.0 lets it droop. Use 1.6–1.7 (untested) plus the latch.
- Pots and encoder: the threaded bushing goes through a lid hole, held by its own nut.
  Both are M7: hole 7.25 mm in the 2.2 mm lid (P1S test: 7.0 is tight and the thread
  bites the plastic; 7.25 slides in and the nut clamps). A washer under the nut.
- Speaker toggle: M6, hole 6.25 mm.
- A round hole never stops a part turning: match its anti-rotation feature.
  - Pot (Jenstar): flats on both sides of the bushing, facing the lugs and away → double-D
    hole; the lugs then all point the same way.
  - Toggle: one flat → D hole, plus its toothed washer under the nut.
  - Encoder (KY-040): round bushing → screw its board to a printed post.
  - Flat sizes: no caliper, so print a gauge of flat sizes in a lid-thick plate; pick
    the tightest the bushing enters and can't turn in.
  - Pot result (P1S, PLA+): 7.25 round with flats 6.0 apart. 5.8 doesn't take the thread;
    6.0 rocks ~10–15° until the nut is tight, then holds; 6.2 turns ~30°, 6.6 ~55°.
  - Speaker (40 mm): drops through a printed 40.2 pocket with ~0.2–0.5 mm play and can
    turn. Use 40.0 (not yet printed) and hold it with a clip ring, no glue.
  - Grille: diagonal slots at 45°, 2.0 wide with 1.6 between them, in a Ø38 circle
    (~45 % open). Round holes printed patchy on both faces: each hole's outline shades
    differently from the fill. Slots parallel to the fill lines keep the face even.
  - Panel jack (aux-in, short thread): hole 6.25; wall 1.2 mm at the jack. The nut gets
    3–3.5 turns at 1.2, 2 at 1.6 (flush), under 1 at 2.0 and 2.5. Thin the wall only
    around the jack, with a pocket from the inside that also holds the jack's body so it
    can't turn: the nut alone lets it spin under force.
    - Jack: round thread 4 mm long, no flat, no tab; nut 2 mm thick. Body 12 wide × 6
      tall × 14 deep (into the case), pins 3 mm below it. Pocket: body outline + 0.3,
      open at the bottom so the pins clear the wall.
  - Toggle result: 6.25 round, flat 5.6 from the opposite edge. 5.4 doesn't take the
    thread; 5.6 is snug (wiggles 5–10°, holds with the nut); 5.8 turns freely. If the lid
    prints it tight, shave the flat with a craft knife.
  A notch takes the anti-rotation tab, if there is one.
- Buttons: printed caps with a flange under the lid, resting on the plunger. Hides the
  bare plungers. Cap hole = stem + 0.25 mm, a 0.4 mm 45° bevel on the face, and a
  0.6 × 0.3 mm groove in each hole: the slicer hides the layer seam there, so it can't
  rub the stem (3 holes tested: all slide freely).
- Polished outside: print the lid face-down on the textured plate; deboss the labels
  (a filament swap at a layer gives two colours); screws only from below, beside the
  rubber feet (over them, every opening would peel the feet off).
- Leads long enough to lay the open lid beside the base. Everything unplugs at the
  power board, audio board or FRDM headers. Keep the 20 cm jumpers (about 15 g more than
  cut-to-length leads): tie the slack in bundles along the walls so the lid can't pinch it.
- SD module: its slot edge against a wall cutout (microSD is 11 mm wide: cut ~13 × 2.5 mm)
  with a finger notch, so cards swap with the case closed. Screw the module to a printed
  bracket: card pushes then load the bracket, not the header pins.
  - Friction slot (ours; the card sticks out): set the module back from the wall by
    stickout − wall thickness, so the card ends flush with the outside. Ours: metal slot 3 mm beyond the
    board, card 7 mm beyond the slot. A pinch notch
    above and below the card lets fingers grip it.
  - Push-push slot (clicks in, springs out): thin the wall to ~1 mm at the cutout so a
    fingernail reaches the card.

## Wiring that stays
Loose jumpers work free when the case is carried, and one of ours broke inside. Wires that sit side by side on the
FRDM move into one bigger housing (*Dupont housing*, 2.54 mm; kit with 1–8 places):
- A jumper is a crimped metal pin in a 1-place housing. Lift the housing's plastic tab with a needle, pull the wire
  out, push it into the big one until it clicks. No crimping, no glue, and a bad wire can still be swapped.
- One wire at a time: its place in the housing = its hole in the socket. Tug each one after the click.
- Two rows: 4+6 over 6+4 (like bricks), 8 over 8, 5 over 5, tabs outwards, tape around both.
- Letter on each plug, a mark on the end nearest the USB ports, a cable tie 2–3 cm behind it, so a pull never
  reaches the pins.
- Second ground to the sound board: the `GND` next to the first one → U·N, joined to V·N on the back.
- Resettable fuse (0.5 A hold, 1 A trip) in the red `P5V0` wire: the 3.3 V regulator limits itself, nothing limits the
  5 V. It heats up and turns into a high resistance, then recovers when unplugged. Drop at our current ~0.2 V.

## Case assembly
Sizes and reasons: DECISIONS D25. Print a part: `openscad -D 'part="lid"' -o lid.stl case.scad`
(names at the end of `case.scad`).

| Print | Time | Weight | Notes |
|---|---|---|---|
| `usb_test`, `strips`, `pad_bar_test`, `knobs3`, `bezel`, `sd_bracket`, `sd_bar` | 54 min | 28 g | First: every size that came from a ruler or a photo |
| `legend_test`, `lid_test` | 35 min | 19 g | Pieces of the real lid: corner, encoder, touch pad, stylus tray, two hooks |
| `caps`, stylus | 1 h 06 | 12 g | Orange, 0.18 mm layers; the stylus with an 8 mm brim |
| `base` | 2 h 22 | 138 g | 0.3 mm layers |
| `legend`, then `lid` | 1 h 55 | 75 g | Two jobs on one plate, see below |
| `keyplate` | 24 min | 19 g | |
| `oled_bar`, `dogs`, `ports`, `pad_bar` | 24 min | 14 g, solid | |

(P1S, 0.6 mm nozzle, 0.3 mm first layer then 0.24, 3 walls, 15 % infill, wall generator *Arachne*.)

- The hole sizes above were tested with a 0.4 nozzle. A wider line rounds corners more and can
  make holes smaller, so `lid_test` and `usb_test` check them again: knob, cap and switch holes, one insert.
- What to try on the test pieces:
  - The corners of `usb_test` and `lid_test` must close on each other without force: that is the seam of the
    whole case. An M2.5x6 must pull a board tight on the small post.
  - USB sockets drop into `usb_test`, the speaker switch screws into its back piece. On another piece the stylus cable snaps past the posts' heads and holds. The card goes in and out through `sd_bracket`, module lying in it.
  - Screen in `bezel`, switched on: it slides about 1 mm each way, so the picture can be centred.
  - `knobs3`: three fits for the encoder's shaft (1–3 notches underneath). Keep the one that is snug.
  - Encoder and one pot in `lid_test`, knobs on: they should hang 1–2 mm above the lid, and
    the encoder's must still push down. The pot's shaft
    is plastic: if its knob sits too high, saw the shaft shorter by the difference.
  - Speaker with its foam ring under the hook: it must go in and squeeze the foam a little.
- White lettering without a colour changer: it is exactly the first layer (0.3 mm; our white covers in
  that). Not tried yet, so `lid_test` goes first.
  1. Print `legend` in white. Leave it on the plate, touch nothing.
  2. Change to black. Print `lid` at the same place (both files are already placed: don't move or arrange them), with bed levelling **off** in the send dialog: the
     nozzle would measure the letters instead of the plate. It still touches the bed's centre once to find its height:
     place both so that no letter is near it (ours falls in the key window, 25 mm from any white).
  3. The black fills in around the letters at the same height, then covers their backs.
  - The slicer pulls every first layer back by 0.15 mm (*elephant foot compensation*: it bulges when pressed onto the
    bed). With two jobs both pull back: a 0.3 mm gap round each letter. So: compensation 0 for `legend`; the lid's
    pockets are drawn 0.15 smaller.
  - Letters need gaps of about one line (0.6 mm), or the black can't get in between: wider letter spacing.
  - Found by painting the slicer's nozzle paths (G-code) as lines of their real width over the design: do that before a
    long print with fine detail.
- A bridge must cross the short side of its gap. The slicer picks the direction itself, and chose the long one for the
  stylus tray's floor: lines hanging free for 115 mm instead of 4.6. Look at the blue lines in the preview. To turn them:
  a *modifier* box around the spot with its own *bridge direction* (90°).

- Inserts: 11 long (5 lid posts, 2 speaker clamps, 1 board clamp, 1 screen, 2 card), 5 short (FRDM posts, back wall screw).
- Screws: M3x10 ×8 (5 lid, from below; 1 screen; 2 card), M3x8 ×3 clamps, M3x6 ×5 (4 FRDM, 1 back wall), M2.5x6 ×4
  green boards, M2x6 + nut ×7 (3 button strips, 4 pad bar).
- A *clamp* ("dog") is one screw with a printed toe that presses on the part next to it. It
  holds a part that has no holes of its own, and one screw frees it.

1. Inserts into lid and base. Let them cool before any screw. The FRDM's posts stand close to 33 mm high walls:
   the iron must be thinner than ~6.5 mm over that length, or go in at the free side.
2. Lid, face down on a cloth: window, then the screen, then its bar: right end under the hook, screw on the left loose, centre the lit picture, tighten. Buttons with caps, then their
   strips. Knobs' nuts. Foam ring, then the speaker: tilt it under its hook.
   Two clamps hold it.
3. Nuts into the 4 slots behind the key window. Key plate: front edge under the 3 hooks.
4. Touch pads on their bar with foam tape, wires out through its gaps. Bar on, 4 screws: its front lip also holds
   the key plate's back edge.
5. Base: speaker switch into the back wall, flat of its thread up: its lever points to the flat when on. FRDM next: tilt it ~10°, sockets into the wall holes, then down past the two ribs, 4 screws. Green boards: cut edge
   under the lips, then 2 screws each. Touch board and ladder: push each under its lip up
   to the wall, then one clamp holds both. They sit 4 mm higher, because the ladder reaches over the edge of the
   power board. Touch board with its solder side down.
6. Card holder: bracket, module, bar: push its lip against the module, then tighten. Cover on the audio socket's hole. Slotted cover in
   the back hole; compare it by ear with the ring and the closed piece.
7. Lay the lid beside the base, plug everything in, test, tie the wires along the walls, close: 5 screws from
   below, then the one through the back wall. Rubber feet into the 4 recesses.
8. Tests in the closed case: copy the card over USB and compare the files (the card driver can't see a wrong
   bit); touch pads and stylus with the volume at full (amp and speaker wires are close now).
