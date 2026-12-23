#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// Pins (30-pin ESP32 DevKit: "D25" on the silkscreen = GPIO25).
// All on the same side of the board, to keep the PCB simple.
// ---------------------------------------------------------------------------

// Each drives an N-MOSFET gate through 100 ohm, with 10k from gate to GND.
// HIGH = colour on. Never connect the strip itself to these pins.
constexpr uint8_t PIN_LED_R = 25;
constexpr uint8_t PIN_LED_G = 26;
constexpr uint8_t PIN_LED_B = 27;

// INMP441 I2S microphone. Power from 3V3, L/R pin to GND.
constexpr int PIN_MIC_SCK = 14;
constexpr int PIN_MIC_WS  = 33;
constexpr int PIN_MIC_SD  = 32;

// ---------------------------------------------------------------------------
// Lights
// ---------------------------------------------------------------------------

constexpr uint32_t LED_PWM_HZ   = 20000;  // above hearing, so the mic ignores it
constexpr uint8_t  LED_PWM_BITS = 10;

// Brightness limits, 0-1. LED_MAX caps everything: lower it for a small supply.
constexpr float LED_MAX     = 1.0f;
constexpr float LED_SINGING = 1.0f;   // red / green / blue feedback
constexpr float LED_SETTLED = 0.35f;  // the colour a nailed note settles on

// ---------------------------------------------------------------------------
// Pitch detection
// ---------------------------------------------------------------------------

constexpr int   SAMPLE_RATE     = 16000;
constexpr int   PITCH_WINDOW    = 1024;    // samples compared, 64 ms
constexpr float PITCH_MIN_HZ    = 75.0f;
constexpr float PITCH_MAX_HZ    = 1000.0f;
constexpr int   HOP             = 512;     // new pitch every 32 ms
constexpr float YIN_THRESHOLD   = 0.15f;   // lower = pickier about clean notes
constexpr float MIN_RMS         = 0.0015f; // loudness gate, full scale = 1

// ---------------------------------------------------------------------------
// Trainer
// ---------------------------------------------------------------------------

constexpr float    A4_HZ           = 440.0f;
constexpr bool     ANY_OCTAVE      = true;   // a C is a C, high or low voice
constexpr uint32_t START_MS        = 250;    // hold a pitch this long to switch on
constexpr float    START_CENTS     = 50.0f;  // ...staying within this
constexpr float    SWITCH_CENTS    = 15.0f;  // how much closer another note must be
constexpr float    IN_TUNE_CENTS   = 25.0f;  // go green within this
constexpr float    OUT_TUNE_CENTS  = 35.0f;  // leave green beyond this (no flicker)
constexpr uint32_t NAILED_MS       = 1500;   // stay green this long to nail it
constexpr uint32_t WOBBLE_MS       = 150;    // brief slips don't restart the hold
constexpr uint32_t SILENCE_MS      = 300;    // no note for this long = stopped
