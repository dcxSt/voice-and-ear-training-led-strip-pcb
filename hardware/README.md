# PCB plan

A carrier board the ESP32 DevKit plugs into. It takes 12 V, makes 5 V for the
ESP32, and drives one or two 5 m RGB spools. Build the breadboard version first.

It reuses three pieces from
[ventilation](https://github.com/dcxSt/ventilation/tree/main/hardware): the
30-pin DevKit socket footprint, the AP63205 5 V buck section, and the
`make_jlc_files.py` assembly script.

## Design numbers

| | One 5 m spool | Two spools |
| --- | --- | --- |
| Total 12 V current (0.6 A/m, all colours on) | 3 A | 6 A |
| Current per MOSFET | 1 A | 2 A |
| Heat per MOSFET (AO3400A, 48 mΩ worst case) | 0.05 W | 0.19 W |
| Supply | 12 V 5 A | 12 V 8 A |
| Fuse (inline, in the supply lead) | 4 A | 7.5 A |

The 0.6 A/m assumes 30 LEDs/m. Measure your strip before choosing a supply.
No heatsinks needed.

## Schematic

```text
J1 12V ─ Q4 (reverse polarity) ─┬─ +12V ─┬─ J2/J3 strip +12V
                                │        └─ C1 100 µF
                                └─ U1 buck ─ +5V ─ D1 ─ DevKit VIN
DevKit D25/D26/D27 ─ 100 Ω ─ gate Q1/Q2/Q3 ─ drain ─ strip R/G/B
                               └ 10 kΩ ─ GND
DevKit 3V3, D14, D33, D32 ─ J4 microphone      D13 ─ SW1 ─ GND
```

Every connection:

| Net | Connects |
| --- | --- |
| `VIN_RAW` | J1.1, Q4 drain |
| `+12V` | Q4 source, C1+, C2, C3, U1 VIN and EN, J2.+12V, J3.+12V |
| `Q4_G` | Q4 gate, R7 (10k to GND) |
| `SW` | U1 SW, L1, C4 |
| `BST` | U1 BST, C4 |
| `+5V` | L1, U1 FB, C5, C6, D1 anode, R8 |
| `ESP_VIN` | D1 cathode, DevKit VIN |
| `+3V3` | DevKit 3V3, J4.VDD, C7 |
| `R_GPIO` / `G_GPIO` / `B_GPIO` | DevKit D25 / D26 / D27, R1 / R2 / R3 |
| `R_GATE` / `G_GATE` / `B_GATE` | R1 / R2 / R3, R4 / R5 / R6 (10k to GND), Q1 / Q2 / Q3 gate |
| `STRIP_R` / `STRIP_G` / `STRIP_B` | Q1 / Q2 / Q3 drain, J2 and J3 R / G / B |
| `MIC_SCK` / `MIC_WS` / `MIC_SD` | DevKit D14 / D33 / D32, J4 |
| `BTN` | DevKit D13, SW1 |
| `LED_A` | R8, D2 anode |
| `GND` | J1.2, Q1–Q3 source, U1 GND, all capacitor returns, D2 cathode, SW1, both DevKit GNDs, J4.GND, J4.L/R |

Q4 looks backwards, but drain to the input is correct: its body diode starts it
conducting, then the gate turns it fully on. With the supply reversed it stays
off. A series diode would waste about 3 W at 6 A.

D1 lets USB and 12 V both be plugged in while you flash.

## Layout

2 layers, 1 oz copper, about 84 x 58.5 mm (the same as the fan board), small
parts on top. Every signal is on the `VIN` side of the DevKit except `3V3`.

```text
 ┌───────────────────────────────────────────────┐
 │ o   USB end                 U1 L1    C1    o  │
 │   ┌─────────────┐  D1       C2-C6    Q4  ┌──┐ │
 │   │3V3       VIN│  D2                    │J1│ │ 12 V in
 │   │GND       GND│                        └──┘ │
 │   │          D13│── SW1                       │
 │   │   ESP32  D14│──────┐            Q1     J2 │ strip 1
 │   │  DevKit  D27│─ R3  │            Q2        │
 │   │          D26│─ R2  │            Q3     J3 │ strip 2
 │   │          D25│─ R1  │                      │
 │   │      D33 D32│──────┴── J4 mic             │
 │   └─────────────┘                             │
 │ o   antenna: no copper here                o  │
 └───────────────────────────────────────────────┘
```

Order of work, most important first:

1. **Place J1, Q4, J2, J3 and Q1–Q3 together on the right edge.** All the high
   current then stays in one corner, away from the ESP32 and microphone.
2. **Use copper pours, not traces, for `+12V` and the MOSFET ground return.**
   Make them at least 5 mm wide everywhere. Make `STRIP_R/G/B` at least 2 mm wide.
3. **Fill the bottom with a solid GND plane.** Put 4 or more vias beside each
   MOSFET source and at least 8 at J1's ground.
4. **Copy the buck layout from the fan board** without rearranging it. C2 and C3
   sit right against U1, and `SW` stays short.
5. Put R1–R3 and R4–R6 close to the MOSFET gates.
6. Route the signals last, at 0.25 mm. Keep `MIC_*` away from U1, L1 and `STRIP_*`.
7. Label every connector pin on the silkscreen, plus `12V`, `+` and `−`.
8. Run ERC and DRC to 0 errors, then print it 1:1 and test-fit the real parts.

The microphone goes on a cable (15 cm or less), not on the board, so it can
point at you.

## Parts

LCSC prices and stock checked on 2026-12-22. Price is each, at the smallest
quantity break.

| Ref | Part | LCSC | USD |
| --- | --- | --- | --- |
| Q1, Q2, Q3 | AO3400A N-MOSFET, SOT-23 | C20917 | 0.079 |
| Q4 | AO4407A P-MOSFET, SOIC-8 | C16072 | 0.343 |
| U1 | AP63205WU-7, 5 V 2 A buck, TSOT-23-6 | C2071056 | 0.465 |
| L1 | 4.7 µH, FNR4030S4R7MT | C167874 | 0.079 |
| C1 | 100 µF 35 V, 6.3 x 7.7 mm | C2836437 | 0.049 |
| C2 | 22 µF **25 V**, 1206 (buck input) | C12891 | 0.081 |
| C3, C4, C7 | 100 nF 50 V, 0603 | C14663 | 0.005 |
| C5, C6 | 22 µF 16 V, 0805 (buck output) | C98190 | 0.037 |
| D1 | SS34 Schottky, SMA | C8678 | 0.035 |
| D2 | green LED, 0805 | C2297 | 0.017 |
| R1, R2, R3 | 100 Ω, 0603 | C22775 | 0.002 |
| R4, R5, R6, R7 | 10 kΩ, 0603 | C25804 | 0.002 |
| R8 | 2.2 kΩ, 0603 | C4190 | 0.002 |
| SW1 | tactile switch, 5.1 mm SMD | C318884 | 0.020 |
| J1 | 2-way screw terminal, 5 mm | C474881 | 0.102 |
| J2, J3 | each: two 2-way screw terminals side by side | C474881 | 0.204 |
| J4 | 1x6 2.54 mm header: VDD GND L/R SCK WS SD | – | – |
| – | 2x 1x15 female header for the DevKit | – | – |

That's about $2 of parts per board, before the headers, DevKit, microphone and
JLC's assembly fees.

The 22 µF 0805 capacitor on the fan board (C45783) was out of stock, so this
uses C12891 for the 12 V side. Don't put the 16 V part there.

## Check before ordering

- **Strip plug order.** Your strip's pads read B, R, G, +12V. Confirm with a
  multimeter which plug pin is which, then label J2 and J3 to match.
- **Plugging the strip straight in.** Its pins look like 2.54 mm pitch. If you
  measure that, add a 1x4 female header in parallel with J2. The pins are thin
  and round, so test the grip. One header pin would carry all 3 A of a full
  spool, which is about its limit; use the screw terminals for full spools.
- **Screw terminal current rating** on its datasheet: J1 needs 8 A or more.
- **DevKit row spacing** is 25.4 mm in that footprint. Measure your board.
