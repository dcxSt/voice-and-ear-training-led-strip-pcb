#include "trainer.h"

#include <math.h>

#include "config.h"

float centsFrom(const Note& note, float hz) {
  float cents = 1200.0f * log2f(hz / A4_HZ) - 100.0f * note.semitonesFromA4;
  if (ANY_OCTAVE) cents -= 1200.0f * roundf(cents / 1200.0f);
  return cents;
}

void Trainer::select(int index) {
  *this = Trainer();
  index_ = index;
}

void Trainer::update(float hz, uint32_t nowMs) {
  if (hz <= 0) {
    recentCount_ = 0;
    if (singing_ && nowMs - lastVoiceMs_ >= SILENCE_MS) {
      singing_ = inTune_ = holding_ = false;
    }
    return;
  }

  // Median of the last three readings: one bad reading can't flash a colour,
  // and a cough or click is too short to count as singing.
  recent_[0] = recent_[1];
  recent_[1] = recent_[2];
  recent_[2] = hz;
  if (recentCount_ < 3) recentCount_++;
  if (recentCount_ < 3) return;
  const float lo = fminf(recent_[0], recent_[1]), hi = fmaxf(recent_[0], recent_[1]);
  cents_ = centsFrom(note(), fmaxf(lo, fminf(hi, recent_[2])));

  if (!singing_) {
    singing_ = true;
    nailed_ = false;  // a new attempt
  }
  lastVoiceMs_ = nowMs;

  inTune_ = fabsf(cents_) <= (inTune_ ? OUT_TUNE_CENTS : IN_TUNE_CENTS);
  if (inTune_) {
    if (!holding_) {
      holding_ = true;
      holdStartMs_ = nowMs;
    }
    lastInTuneMs_ = nowMs;
    if (nowMs - holdStartMs_ >= NAILED_MS) nailed_ = true;
  } else if (nowMs - lastInTuneMs_ > WOBBLE_MS) {
    holding_ = false;
  }
}

Colour Trainer::colour() const {
  if (singing_) return inTune_ ? GREEN : (cents_ < 0 ? RED : BLUE);
  return nailed_ ? note().settled : WHITE;
}
