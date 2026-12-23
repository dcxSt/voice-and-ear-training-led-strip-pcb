#pragma once

#include <stdint.h>

// The game: finds which target note you're closest to and picks a colour.
// No Arduino code in here, so it can be tested on a computer.

struct Colour {
  float r, g, b;
  bool operator==(const Colour& o) const { return r == o.r && g == o.g && b == o.b; }
};

constexpr Colour OFF{0, 0, 0}, RED{1, 0, 0}, GREEN{0, 1, 0}, BLUE{0, 0, 1}, WHITE{1, 1, 1};

struct Note {
  char name;
  int semitonesFromA4;
  Colour settled;  // shown after you nail it and stop singing
};

constexpr Note NOTES[] = {
    {'C', -9, WHITE},
    {'E', -5, RED},
    {'F', -4, GREEN},
    {'A', 0, BLUE},
};
constexpr int NOTE_COUNT = sizeof(NOTES) / sizeof(NOTES[0]);

// How far hz is from the note in cents: negative = flat, positive = sharp.
float centsFrom(const Note& note, float hz);

class Trainer {
 public:
  // Feed every pitch reading in, with hz = 0 for "no note".
  void update(float hz, uint32_t nowMs);

  Colour colour() const;
  bool singing() const { return singing_; }
  const Note& target() const { return NOTES[target_]; }  // closest note
  float cents() const { return cents_; }                 // distance from it
  // The note held in tune for long enough during this attempt, or nullptr.
  const Note* nailed() const { return nailed_ < 0 ? nullptr : &NOTES[nailed_]; }

 private:
  bool heldSteady(float hz, uint32_t nowMs);
  void chooseTarget(float hz);

  bool singing_ = false;
  int target_ = 0;
  float cents_ = 0;
  bool inTune_ = false;
  bool holding_ = false;
  int nailed_ = -1;
  float recent_[3] = {};
  int recentCount_ = 0;
  float steadyHz_ = 0;
  uint32_t steadySinceMs_ = 0;
  uint32_t lastVoiceMs_ = 0;
  uint32_t lastInTuneMs_ = 0;
  uint32_t holdStartMs_ = 0;
};
