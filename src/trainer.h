#pragma once

#include <stdint.h>

// The game: compares what you sing with the target note and picks a colour.
// No Arduino code in here, so it can be tested on a computer.

struct Colour {
  float r, g, b;
  bool operator==(const Colour& o) const { return r == o.r && g == o.g && b == o.b; }
};

constexpr Colour RED{1, 0, 0}, GREEN{0, 1, 0}, BLUE{0, 0, 1}, WHITE{1, 1, 1};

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
  void select(int index);
  void next() { select((index_ + 1) % NOTE_COUNT); }

  const Note& note() const { return NOTES[index_]; }
  Colour colour() const;
  bool singing() const { return singing_; }
  bool nailed() const { return nailed_; }
  float cents() const { return cents_; }

 private:
  int index_ = 0;
  bool singing_ = false;
  bool inTune_ = false;
  bool holding_ = false;
  bool nailed_ = false;
  float cents_ = 0;
  float recent_[3] = {};
  int recentCount_ = 0;
  uint32_t lastVoiceMs_ = 0;
  uint32_t lastInTuneMs_ = 0;
  uint32_t holdStartMs_ = 0;
};
