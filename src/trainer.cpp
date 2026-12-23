#include "trainer.h"

#include <math.h>

#include "config.h"

float centsFrom(const Note& note, float hz) {
  float cents = 1200.0f * log2f(hz / A4_HZ) - 100.0f * note.semitonesFromA4;
  if (ANY_OCTAVE) cents -= 1200.0f * roundf(cents / 1200.0f);
  return cents;
}

// True once the pitch has stayed put for START_MS. Talking slides around too
// much to pass, so only a held note switches the light on.
bool Trainer::heldSteady(float hz, uint32_t nowMs) {
  if (steadyHz_ <= 0 || fabsf(1200.0f * log2f(hz / steadyHz_)) > START_CENTS) {
    steadyHz_ = hz;
    steadySinceMs_ = nowMs;
  }
  return nowMs - steadySinceMs_ >= START_MS;
}

void Trainer::chooseTarget(float hz) {
  int best = 0;
  for (int i = 1; i < NOTE_COUNT; i++) {
    if (fabsf(centsFrom(NOTES[i], hz)) < fabsf(centsFrom(NOTES[best], hz))) best = i;
  }
  // Once singing, only switch when the new note is clearly closer. Otherwise a
  // pitch halfway between two notes would flicker between red and blue.
  const float now = fabsf(centsFrom(NOTES[target_], hz));
  const bool switchNote = !singing_ || now - fabsf(centsFrom(NOTES[best], hz)) > SWITCH_CENTS;
  if (best != target_ && switchNote) {
    target_ = best;
    inTune_ = holding_ = false;
  }
  cents_ = centsFrom(NOTES[target_], hz);
}

void Trainer::update(float hz, uint32_t nowMs) {
  if (hz <= 0) {
    recentCount_ = 0;
    if (nowMs - lastVoiceMs_ >= SILENCE_MS) {
      singing_ = inTune_ = holding_ = false;
      steadyHz_ = 0;
    }
    return;
  }

  // Median of the last three readings, so one bad reading can't flash a colour.
  recent_[0] = recent_[1];
  recent_[1] = recent_[2];
  recent_[2] = hz;
  if (recentCount_ < 3) recentCount_++;
  if (recentCount_ < 3) return;
  const float lo = fminf(recent_[0], recent_[1]), hi = fmaxf(recent_[0], recent_[1]);
  const float pitch = fmaxf(lo, fminf(hi, recent_[2]));
  lastVoiceMs_ = nowMs;

  if (!singing_ && !heldSteady(pitch, nowMs)) return;
  chooseTarget(pitch);
  if (!singing_) {
    singing_ = true;
    nailed_ = -1;  // a new attempt
  }

  inTune_ = fabsf(cents_) <= (inTune_ ? OUT_TUNE_CENTS : IN_TUNE_CENTS);
  if (inTune_) {
    if (!holding_) {
      holding_ = true;
      holdStartMs_ = nowMs;
    }
    lastInTuneMs_ = nowMs;
    if (nowMs - holdStartMs_ >= NAILED_MS) nailed_ = target_;
  } else if (nowMs - lastInTuneMs_ > WOBBLE_MS) {
    holding_ = false;
  }
}

Colour Trainer::colour() const {
  if (singing_) return inTune_ ? GREEN : (cents_ < 0 ? RED : BLUE);
  return nailed_ < 0 ? OFF : NOTES[nailed_].settled;
}
