#pragma once

#include "config.h"

// YIN pitch detector (de Cheveigne & Kawahara, 2002). No Arduino code in here,
// so it can be tested on a computer.
namespace pitch {

constexpr int MAX_LAG = static_cast<int>(SAMPLE_RATE / PITCH_MIN_HZ) + 2;
constexpr int FRAME = PITCH_WINDOW + MAX_LAG;

// Frequency in Hz of FRAME samples (range -1..1), or 0 if there's no clear note.
float detect(const float* samples);

}  // namespace pitch
