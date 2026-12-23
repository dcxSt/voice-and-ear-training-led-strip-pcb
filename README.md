# voice-and-ear-training-led-strip-pcb

Sing a note and a 12 V RGB LED strip tells you how you're doing. An ESP32
listens through a small microphone, measures your pitch and sets the colour.

| You are | Strip |
| --- | --- |
| singing too low | red |
| singing too high | blue |
| in tune (within ±25 cents) | green |
| silent | dim white, or the note's own colour once you've nailed it |

Hold green for 1.5 s to nail a note. When you stop singing, the strip settles on:

| Target | Frequency | Settles on |
| --- | --- | --- |
| C | 261.6 Hz | white |
| E | 329.6 Hz | red |
| F | 349.2 Hz | green |
| A | 440.0 Hz | blue |

Any octave counts, so low and high voices both work. Press the button for the
next note; the strip blinks that note's colour twice. C settles on white whether
or not you nailed it, so watch for a full 1.5 s of green (or the serial log).

**Status:** the firmware compiles, and the pitch detection and game logic pass
their tests on a computer. The [PCB](hardware/README.md) is designed and passes
KiCad's checks. Neither has been tried on real hardware yet.

## Shopping list for the breadboard prototype

Prices are rough, for small quantities.

| Qty | Part | ~USD | Notes |
| --- | --- | --- | --- |
| 1 | ESP32 DevKit, 30-pin (ESP32-WROOM-32) | 6 | original ESP32, not C3 or S3 |
| 1 | INMP441 I2S microphone module | 4 | usually needs its header pins soldered |
| 3 | **IRLB8721** N-channel MOSFET, TO-220 | 4 | fits a breadboard; get 5 for spares |
| 3 | 100 Ω resistor | | gate series |
| 3 | 10 kΩ resistor | | gate pull-down |
| 1 | push button | | |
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

## Wiring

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

Button: between D13 and GND.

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
3. Connect the strip and 12 V. It should glow dim white. If the colours are
   swapped, swap the drain wires (or the pin numbers in `src/config.h`).
4. If a MOSFET gets too hot to touch, unplug: it isn't turning on fully.

## Build and flash

Needs [PlatformIO](https://platformio.org/).

```sh
pio run -t upload       # build and flash
pio device monitor      # live pitch; type c, e, f or a to pick a note
pio test -e native      # run the tests on your computer, no ESP32 needed
```

## Tuning (`src/config.h`)

| Symptom | Change |
| --- | --- |
| Reacts to background noise | raise `MIN_RMS` |
| Ignores quiet singing | lower `MIN_RMS` |
| Too hard / too easy | `IN_TUNE_CENTS`, `OUT_TUNE_CENTS`, `NAILED_MS` |
| Must sing the exact octave (C4, E4, F4, A4) | `ANY_OCTAVE = false` |
| Supply too small, or too bright | lower `LED_MAX` |
| `mic: no data`, or never a pitch | check SCK, WS, SD, and L/R to GND |

## How it works

- `src/pitch.cpp`: the YIN algorithm on 64 ms of sound, 31 times a second.
- `src/trainer.cpp`: compares the pitch with the target and picks the colour.
- `src/main.cpp`: microphone, PWM, button and serial.
