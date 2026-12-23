# voice-and-ear-training-led-strip-pcb

Sing a note and a 12 V RGB LED strip tells you how you're doing. An ESP32
listens through a small microphone, measures your pitch and sets the colour.

![The board, rendered in KiCad](hardware/docs/render-3d.png)

There's nothing to press. Hold a note and the strip lights up by itself:

| You are | Strip |
| --- | --- |
| silent, or just talking | off |
| holding a note that's too low | red |
| holding a note that's too high | blue |
| in tune (within ±25 cents) | green |

It listens for four notes and always compares you with the closest one:

| Note | Frequency | Settles on |
| --- | --- | --- |
| C | 261.6 Hz | white |
| E | 329.6 Hz | red |
| F | 349.2 Hz | green |
| A | 440.0 Hz | blue |

Hold green for 1.5 s to nail the note. When you stop singing, the strip settles
on that note's own colour until you sing again. If you didn't nail it, the strip
goes off.

Any octave counts, so low and high voices both work. Between two notes, the
closest one wins: a D is a sharp C (blue) or a flat E (red), whichever is nearer.
E and F are only a semitone apart, so a badly sharp E turns into a flat F.

**Status:** the firmware compiles, and the pitch detection and game logic pass
their tests on a computer. The [PCB](hardware/README.md) is designed and passes
KiCad's checks. Neither has been tried on real hardware yet.

## What's going on

```mermaid
flowchart LR
    V([Your voice]) --> M[Microphone]
    M -->|sound as numbers| E[ESP32<br/>finds the pitch,<br/>picks a colour]
    E -->|3.3 V on/off signals| Q[3 MOSFETs<br/>one per colour]
    Q -->|switch the 12 V current| L([RGB strip])
```

1. The **microphone** sends sound to the ESP32 as numbers.
2. The **ESP32** works out the note you're holding 31 times a second, finds the
   closest of the four, and picks red, green or blue.
3. The strip needs 12 V and a lot of current, which would destroy an ESP32 pin.
   So each colour has a **MOSFET**: a switch that a small 3.3 V signal can turn
   on and off. Switching it very fast sets the brightness.

You can build this two ways: on a **breadboard** (start here, the shopping list
is below) or on the **custom board** shown next.

## The schematic

The schematic shows what connects to what. Wires with the same name are joined,
even when no line is drawn between them.

[![Schematic](hardware/docs/schematic.png)](hardware/docs/schematic.pdf)

| Block | What it does |
| --- | --- |
| 12 V input | Power comes in at J1. Q4 blocks it if the wires are backwards. Q5 turns the whole board on and off. |
| 12 V to 5 V buck | Makes 5 V to power the ESP32, without wasting much as heat. |
| Microphone and power switch | J4 is the plug for the microphone. SW1 tells Q5 to turn on or off. |
| ESP32 DevKit | The brain. It plugs into two rows of sockets. |
| Strip drivers | Q1, Q2 and Q3 are the red, green and blue switches. |
| RGB strips | Screw terminals for one or two strips, both showing the same colour. |

## The board

The board turns those connections into copper. It's 84 x 58.5 mm with two
copper layers.

| Top | Bottom |
| --- | --- |
| ![Top render](hardware/docs/render-top.png) | ![Bottom render](hardware/docs/render-bottom.png) |
| ![Top copper](hardware/docs/layout-top.png) | ![Bottom copper](hardware/docs/layout-bottom.png) |

The first row is how it should look; the second row is just the copper. Both
bottom pictures show the same side, but the render is seen from below and the
copper as if looking down through the board, so they're mirror images.

- **Left:** the ESP32 plugs in here. The empty patch keeps copper away from its
  WiFi antenna.
- **Top middle:** the 5 V converter.
- **Bottom middle:** the on/off switch. You can leave it on.
- **Right and bottom edges:** 12 V in, and the two strip outputs. The copper is
  wide here because this is where the high current flows.
- **Bottom layer:** almost all ground, the shared return path for everything.

The screw terminals and power switch are missing from the renders only because
KiCad has no 3D models for them.

To see or change the design, open `hardware/voice-trainer.kicad_pro` in
[KiCad](https://www.kicad.org/) 10 (free). Parts list, ordering steps and
first power-up checks are in the [board README](hardware/README.md).

## Shopping list for the breadboard prototype

Prices are rough, for small quantities.

| Qty | Part | ~USD | Notes |
| --- | --- | --- | --- |
| 1 | ESP32 DevKit, 30-pin (ESP32-WROOM-32) | 6 | original ESP32, not C3 or S3 |
| 1 | INMP441 I2S microphone module | 4 | usually needs its header pins soldered |
| 3 | **IRLB8721** N-channel MOSFET, TO-220 | 4 | fits a breadboard; get 5 for spares |
| 3 | 100 Ω resistor | | gate series |
| 3 | 10 kΩ resistor | | gate pull-down |
| 1 | 12 V DC supply, centre-positive | 10 | 2 A runs 1–2 m; 5 A runs a whole 5 m spool |
| 1 | barrel jack to screw terminal adapter | 1 | |
| 1 | inline fuse holder and 3 A fuse | 3 | in the 12 V + wire |
| 1 | breadboard and jumper wires | 8 | |
| | thicker wire, 20 AWG (0.5 mm²) | | for 12 V and ground to the strip |

**You don't need the regulator yet:** power the ESP32 from USB.

**Already have MOSFETs?** Look for an "IRL" prefix: IRLZ44N and IRL540N will do
for a short strip. IRFZ44N, IRF520 and IRF540 will *not* work properly, because
3.3 V doesn't turn them on fully. That includes the common red "IRF520 MOSFET
module".

## Breadboard wiring

```text
12 V + ──[fuse]──────────────────────────── strip +12V
strip R ──── drain  Q1  source ──┐
strip G ──── drain  Q2  source ──┼── GND ── 12 V −  and  ESP32 GND
strip B ──── drain  Q3  source ──┘

D25 ──[100 Ω]──┬── gate Q1      (D26 → Q2 → G,  D27 → Q3 → B)
               └──[10 kΩ]── GND
```

IRLB8721 with the writing facing you, left to right: **gate, drain, source**.
The metal tab is also the drain, so don't let the tabs touch each other.

| Microphone | ESP32 |
| --- | --- |
| VDD | 3V3 (never 5 V) |
| GND | GND |
| L/R | GND |
| SCK | D14 |
| WS | D33 |
| SD | D32 |

- **The strip's R, G and B wires carry up to 12 V.** They go only to MOSFET
  drains, never to the ESP32.
- **All grounds must be joined:** the 12 V supply, the MOSFETs and the ESP32.
- **Start with 1 m of strip or less.** That's about 0.6 A in total. Breadboard
  contacts aren't good for the 3 A of a full spool, so run the strip's 12 V and
  the MOSFET ground return in thicker wire, off the breadboard.
- **To use your regulator instead of USB:** set it to 5 V, measure it, then
  connect it to `VIN`. Don't have USB plugged in at the same time.

### First power-up

1. ESP32 on USB only, no 12 V. Flash it and run `pio device monitor`. Hum: you
   should see a frequency and cents. This proves the microphone works.
2. Unplug everything and check with a multimeter that 12 V + and GND aren't
   shorted.
3. Connect the strip and 12 V. It stays off until you hold a note. Slide slowly
   up from below a C: red, then green, then blue. If the colours are swapped,
   swap the drain wires (or the pin numbers in `src/config.h`).
4. If a MOSFET gets too hot to touch, unplug: it isn't turning on fully.

## Build and flash

Needs [PlatformIO](https://platformio.org/).

```sh
pio run -t upload       # build and flash
pio device monitor      # live pitch and closest note
pio test -e native      # run the tests on your computer, no ESP32 needed
```

## Tuning (`src/config.h`)

| Symptom | Change |
| --- | --- |
| Reacts to background noise | raise `MIN_RMS` |
| Ignores quiet singing | lower `MIN_RMS` |
| Talking or music sets it off | raise `START_MS` |
| Slow to light up | lower `START_MS` |
| Too hard / too easy | `IN_TUNE_CENTS`, `OUT_TUNE_CENTS`, `NAILED_MS` |
| Must sing the exact octave (C4, E4, F4, A4) | `ANY_OCTAVE = false` |
| Supply too small, or too bright | lower `LED_MAX` |
| Never shows a pitch | check the mic wiring: SCK, WS, SD, and L/R to GND |

## The code

- `src/pitch.cpp`: the YIN algorithm on 64 ms of sound, 31 times a second.
- `src/trainer.cpp`: spots a held note, finds the closest target and picks the colour.
- `src/main.cpp`: microphone, PWM and serial log.
