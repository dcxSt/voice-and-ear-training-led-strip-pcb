# Voice trainer board

One board that the ESP32 DevKit plugs into. It takes 12 V, makes 5 V for the
ESP32, and drives one or two 5 m RGB strips. The pins match `src/config.h`, so
the firmware is the same as on the breadboard.

![3D render](docs/render-3d.png)

**Not built or tested yet.** KiCad's electrical and layout checks pass with 0
errors and 0 warnings, but nobody has made one. Get the breadboard version
working before you order. (The screw terminals and the button are missing from
the render only because KiCad has no 3D models for them.)

![Schematic](docs/schematic.png)

- 84 x 58.5 mm, 2 layers, the same outline and mounting holes as the
  [ventilation](https://github.com/dcxSt/ventilation/tree/main/hardware) board.
  Its 5 V converter layout is reused here.
- 12 V screw terminal → reverse-polarity MOSFET Q4 → both strips and the 5 V
  converter U1 → D1 → DevKit `VIN`. D1 lets USB and 12 V be connected together
  while you flash.
- Q1, Q2 and Q3 switch red, green and blue. R4–R6 keep the strips off while the
  ESP32 boots.
- All the high current is in wide top-layer copper along the right and bottom
  edges. The bottom layer is almost all ground.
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
| Heat per MOSFET (AO3400A, 48 mΩ worst case) | 0.05 W | 0.19 W |
| Supply | 12 V 5 A | 12 V 8 A |
| Fuse, inline in the 12 V + wire | 4 A | 7.5 A |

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
   - U1, Q4: the dot is by the small silkscreen triangle.
   - Q1–Q3: the single leg points right, towards the terminals.
   - D1: the band faces the DevKit. C1: + is on the left.
4. Solder these yourself: J1, J2, J3 (screw terminals), J4 (1x6 header) and the
   two 1x15 DevKit sockets.

## Parts

LCSC prices checked 2026-12-22, each, at the smallest quantity. About $2 per
board, before headers, DevKit, microphone and assembly fees.

| Ref | Part | LCSC | USD |
| --- | --- | --- | --- |
| Q1, Q2, Q3 | AO3400A N-MOSFET, SOT-23 | C20917 | 0.079 |
| Q4 | AO4407A P-MOSFET, SOIC-8 | C16072 | 0.343 |
| U1 | AP63205WU-7, 5 V 2 A buck, TSOT-23-6 | C2071056 | 0.465 |
| L1 | 4.7 µH, FNR4030S4R7MT | C167874 | 0.079 |
| C1 | 100 µF 35 V, 6.3 x 7.7 mm | C2836437 | 0.049 |
| C2 | 22 µF **25 V**, 1206 (12 V side) | C12891 | 0.081 |
| C5, C6, C8 | 22 µF 16 V, 0805 (5 V side only) | C98190 | 0.037 |
| C3, C4, C7 | 100 nF 50 V, 0603 | C14663 | 0.005 |
| D1 | SS34 Schottky, SMA | C8678 | 0.035 |
| D2 | green LED, 0805 | C2297 | 0.017 |
| R1, R2, R3 | 100 Ω, 0603 | C22775 | 0.002 |
| R4, R5, R6, R7 | 10 kΩ, 0603 | C25804 | 0.002 |
| R8 | 2.2 kΩ, 0603 | C4190 | 0.002 |
| SW1 | tactile switch, 5.1 mm SMD | C318884 | 0.020 |
| J1 / J2 / J3 | 5 mm 2-way screw terminals: 1 / 2 / 2 | C474881 | 0.102 |
| J4 | 1x6 2.54 mm header | – | – |
| U2 | 2x 1x15 female header, 2.54 mm | – | – |

## First power-up

1. **No DevKit, no power.** Check with a multimeter that 12 V to GND and 5 V to
   GND aren't shorted.
2. **12 V only.** The green LED lights and `VIN` on the DevKit socket reads about
   5 V. Unplug at once if anything gets hot.
3. **Unplug, add the DevKit** with its USB end at the edge marked *USB end*.
   Power up: `3V3` reads 3.3 V.
4. **Unplug, add the microphone and 1 m of strip.** Test, then try a full strip.

## Editing it

Open the project in KiCad 10. After changes, press `B` in the PCB editor to
refill the copper, save, then run `./build_fab.sh`.
