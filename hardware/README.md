# Voice trainer board

One board that the ESP32 DevKit plugs into. It takes 12 V, makes 5 V for the
ESP32, and drives one or two 5 m RGB strips. The pins match `src/config.h`, so
the firmware is the same as on the breadboard.

![3D render](docs/render-3d.png)

**Not built or tested yet.** KiCad's electrical and layout checks pass with 0
errors and 0 warnings, but nobody has made one. Get the breadboard version
working before you order. (The screw terminals and power switch are missing from
the render only because this KiCad install has no 3D models for them.)

![Schematic](docs/schematic.png)

- 84 x 58.5 mm, 2 layers, the same outline and mounting holes as the
  [ventilation](https://github.com/dcxSt/ventilation/tree/main/hardware) board.
  Its 5 V converter layout is reused here.
- 12 V screw terminal → reverse-polarity MOSFET Q4 → on/off MOSFET Q5 → both
  strips and the 5 V converter U1 → D1 → DevKit `VIN`. D1 lets USB and 12 V be connected together
  while you flash.
- SW1 turns everything off, or can stay on for good. It only controls Q5, so it
  carries under 2 mA. Q5 turns on gently: the plug-in surge is about 3.5 A in
  simulation. With USB connected, the ESP32 stays on but the strips don't.
- Q1, Q2 and Q3 switch red, green and blue. R4–R6 keep the strips off while the
  ESP32 boots.
- All the high current is in wide top-layer copper along the right and bottom
  edges. It returns through ground on both layers; the bottom is almost all ground.
- C1 supplies the fast current pulses of the dimmed strips. D3–D5 catch the
  voltage spikes that long strip wires make when they switch off.
- The microphone goes on a cable (15 cm or less) from J4, so it can point at you.

| File | What it is |
| --- | --- |
| `voice-trainer.kicad_pro` | The KiCad 10 project. Open this. |
| `docs/schematic.pdf`, `docs/render-*.png` | Viewable without KiCad |
| `fab/voice-trainer-jlcpcb.zip` | Gerbers and drill files, ready to upload |
| `fab/bom.csv` | Full parts list |
| `fab/jlc-bom.csv`, `fab/jlc-cpl.csv` | Parts and placement for JLC assembly |
| `fab/fit-check-print-at-100pct.pdf` | 1:1 printout to test-fit the parts |
| `build_fab.sh` | Checks the design and regenerates `fab/` and `docs/` |

## Current and power supply

| | One 5 m strip | Two strips |
| --- | --- | --- |
| Total at 12 V, all colours on (0.6 A/m) | 3 A | 6 A |
| Current per MOSFET | 1 A | 2 A |
| Heat per MOSFET (AO3400A, including switching) | under 0.1 W | about 0.25 W |
| Ripple in C1 (rated 1.7 A), settled on white | 0.5 A | 1.0 A |
| Ripple in C1, brief peak while fading | 0.9 A | 1.75 A |
| Supply | 12 V 5 A | 12 V 8 A |
| Fuse, inline in the 12 V + wire | 4 A | 7.5 A |

The ripple figures rely on the firmware pulsing the three colours at different
moments. Code that pulses them together doubles the ripple and will overheat C1
with two strips.

0.6 A/m assumes 30 LEDs per metre. **There is no fuse on the board**, so fit an
inline one.

## Check before ordering

1. **Paper fit test.** Print `fab/fit-check-print-at-100pct.pdf` at 100 %, check
   the outline is 84 x 58.5 mm, and try the DevKit and terminals in the holes.
   The DevKit's two pin rows must be 25.4 mm apart.
2. **Terminal current rating.** The seller's datasheet for the J1 terminal should
   say 10 A or more.
3. **Strip wire order.** Find each colour with a multimeter or a 12 V supply. J2
   and J3 are labelled `12V G R B`; J2 pin 1 is B and J3 pin 1 is 12V, so go by
   the labels.

## Ordering (JLCPCB)

1. Upload `fab/voice-trainer-jlcpcb.zip`. Keep the defaults: 2 layers, 1.6 mm,
   1 oz copper.
2. Turn on **PCB Assembly**, top side, and upload `fab/jlc-bom.csv` and
   `fab/jlc-cpl.csv`. Every part in them should show as matched.
3. In the placement preview, check these before paying:
   - U1, Q4, Q5: the dot is by the small silkscreen triangle.
   - Q1–Q3: the single leg points right, towards the terminals.
   - D1: the band faces the DevKit. D3: the band faces up, towards the 12V
     terminal. D4, D5: the band faces left.
4. Solder these yourself: C1 (+ on the left, long leg), SW1, J1, J2, J3, J4 and
   the two 1x15 DevKit sockets. The 12 V and ground pads soak up heat: use a hot
   iron with a wide tip, and check the solder flows right through the hole.

## Parts

JLC prices checked 2026-12-22, each, at the smallest quantity. About $2.70 per
board, before headers, DevKit, microphone and assembly.

| Ref | Part | LCSC | USD | JLC fee? |
| --- | --- | --- | --- | --- |
| Q1, Q2, Q3 | AO3400A N-MOSFET, SOT-23 | C20917 | 0.078 | – |
| Q4, Q5 | AO4407A P-MOSFET, SOIC-8 | C16072 | 0.338 | yes |
| U1 | AP63205WU-7, 5 V 2 A buck, TSOT-23-6 | C2071056 | 0.461 | yes |
| L1 | 4.7 µH, FNR4030S4R7MT | C167874 | 0.051 | yes |
| C2, C5, C6, C9 | 22 µF 25 V, 1206 | C12891 | 0.080 | – |
| C3, C4, C7, C11 | 100 nF 50 V, 0603 | C14663 | 0.004 | – |
| C10 | 1 µF 50 V, 0603 | C15849 | 0.009 | – |
| D1 | SS34 Schottky, SMA | C8678 | 0.034 | – |
| D2 | green LED, 0805 | C2297 | 0.016 | – |
| D3, D4, D5 | B5819W Schottky, SOD-123 | C8598 | 0.024 | – |
| R1, R2, R3 | 100 Ω, 0603 | C22775 | 0.002 | – |
| R4, R5, R6, R7 | 10 kΩ, 0603 | C25804 | 0.002 | – |
| R8 | 2.2 kΩ, 0603 | C4190 | 0.002 | – |
| R9 | 100 kΩ, 0603 | C25803 | 0.002 | – |
| R10 | 22 kΩ, 0603 | C31850 | 0.002 | – |
| C1 | 470 µF 25 V low-ESR, Rubycon 25ZLJ470M10X12.5 | C108865 | 0.145 | hand-solder |
| SW1 | SS-12D00-G3 slide switch | C22355741 | 0.047 | hand-solder |
| J1 / J2 / J3 | 5 mm 2-way screw terminals: 1 / 2 / 2 | C474881 | 0.101 | hand-solder |
| J4 | 1x6 2.54 mm header | – | – | hand-solder |
| U2 | 2x 1x15 female header, 2.54 mm | – | – | hand-solder |

**C1 must be a low-ESR type rated for 1.7 A of ripple or more.** An ordinary
470 µF capacitor looks the same and will overheat.

**Why these parts:** JLC charges about $3 per order for each different
"extended" part, which is more than all the parts on a board. So everything here
is a fee-free basic part or one you solder yourself, except Q4/Q5, U1 and L1:

- **Q4, Q5:** the only fee-free P-MOSFET that fits (AO3401A) would need three in
  parallel for each, and its gate limit is right at 12 V.
- **U1 and L1:** the fee-free converter (XL1509-5.0) needs a much bigger inductor
  and a second large capacitor, both hand-soldered.

## First power-up

1. **No DevKit, no power.** Check with a multimeter that 12 V to GND and 5 V to
   GND aren't shorted.
2. **12 V only, SW1 on.** The green LED lights, and goes out with SW1 off. With it on, `VIN` on the DevKit socket reads about 5 V. Unplug at once if anything gets hot.
3. **Unplug, add the DevKit** with its USB end at the edge marked *USB end*.
   Power up: `3V3` reads 3.3 V.
4. **Unplug, add the microphone and 1 m of strip.** Test, then try a full strip.

**Always wire strips with the power off,** and check with a multimeter that `12V`
isn't shorted to `G`, `R` or `B` first. That short can destroy a MOSFET faster
than the fuse blows.

## Editing it

Open the project in KiCad 10. After changes, press `B` in the PCB editor to
refill the copper, save, then run `./build_fab.sh`.
