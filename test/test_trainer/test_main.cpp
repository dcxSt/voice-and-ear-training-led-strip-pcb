#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unity.h>

#include "../../src/pitch.h"
#include "../../src/trainer.h"

static float frame[pitch::FRAME];

// Voice-like tone. `fundamental` can be weak, as it is through small mics.
static void sing(float hz, float amp, float fundamental = 1, float noise = 0, float phase = 0) {
  const float parts[] = {fundamental, 0.8f, 0.6f, 0.3f, 0.2f};
  for (int i = 0; i < pitch::FRAME; i++) {
    float v = 0;
    for (int h = 0; h < 5; h++) {
      if (hz * (h + 1) < SAMPLE_RATE / 2) {
        v += parts[h] * sinf(2 * (float)M_PI * fmodf(hz * (h + 1) * i / SAMPLE_RATE, 1) + phase * (h + 1));
      }
    }
    frame[i] = amp * (v + noise * (2.0f * rand() / RAND_MAX - 1));
  }
}

static float errorCents(float got, float want) { return got > 0 ? 1200 * log2f(got / want) : 9999; }

void setUp() {}
void tearDown() {}

void test_pitch_accuracy_across_voice_range() {
  float worst = 0;
  for (float hz = 82; hz < 900; hz *= 1.013f) {
    for (float phase = 0; phase < 3; phase += 1) {
      sing(hz, 0.05f, 1, 0, phase);
      worst = fmaxf(worst, fabsf(errorCents(pitch::detect(frame), hz)));
    }
  }
  printf("worst clean error: %.2f cents\n", worst);
  TEST_ASSERT_LESS_THAN_FLOAT(8, worst);
}

void test_pitch_weak_fundamental_and_noise() {
  float worst = 0;
  for (float hz = 100; hz < 700; hz *= 1.02f) {
    sing(hz, 0.02f, 0.2f, 0.3f);
    worst = fmaxf(worst, fabsf(errorCents(pitch::detect(frame), hz)));
  }
  printf("worst noisy error: %.2f cents\n", worst);
  TEST_ASSERT_LESS_THAN_FLOAT(15, worst);
}

void test_silence_and_noise_are_not_notes() {
  for (int i = 0; i < pitch::FRAME; i++) frame[i] = 0;
  TEST_ASSERT_EQUAL_FLOAT(0, pitch::detect(frame));
  for (int n = 0; n < 200; n++) {
    for (int i = 0; i < pitch::FRAME; i++) frame[i] = 0.1f * (2.0f * rand() / RAND_MAX - 1);
    TEST_ASSERT_EQUAL_FLOAT(0, pitch::detect(frame));
  }
}

static uint32_t t;
static void feed(Trainer& tr, float hz, uint32_t ms) {
  for (uint32_t end = t + ms; t < end; t += 32) tr.update(hz, t);
}
static float noteHz(int i, float cents = 0, int octave = 0) {
  return 440 * powf(2, (NOTES[i].semitonesFromA4 + cents / 100) / 12 + octave);
}
static void assertColour(Colour want, Colour got) { TEST_ASSERT_TRUE(want == got); }

void test_cents_and_octaves() {
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 0, centsFrom(NOTES[0], 261.63f));
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 0, centsFrom(NOTES[0], 130.81f));
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 100, centsFrom(NOTES[1], 349.23f));  // F is a sharp E
}

void test_colours_while_singing() {
  for (int i = 0; i < NOTE_COUNT; i++) {
    for (int octave = -1; octave <= 1; octave++) {
      Trainer tr;
      tr.select(i);
      assertColour(WHITE, tr.colour());
      feed(tr, noteHz(i, -60, octave), 200);
      assertColour(RED, tr.colour());
      feed(tr, noteHz(i, 60, octave), 200);
      assertColour(BLUE, tr.colour());
      feed(tr, noteHz(i, 5, octave), 200);
      assertColour(GREEN, tr.colour());
    }
  }
}

void test_settles_only_when_nailed() {
  for (int i = 0; i < NOTE_COUNT; i++) {
    Trainer tr;
    tr.select(i);
    feed(tr, noteHz(i), 800);  // too short
    feed(tr, 0, 500);
    assertColour(WHITE, tr.colour());
    feed(tr, noteHz(i), 1800);
    assertColour(GREEN, tr.colour());
    feed(tr, 0, 500);
    assertColour(NOTES[i].settled, tr.colour());
    feed(tr, noteHz(i, 80), 200);  // new attempt clears it
    feed(tr, 0, 500);
    assertColour(WHITE, tr.colour());
  }
}

void test_wobble_ok_but_drift_restarts_hold() {
  Trainer a;
  feed(a, noteHz(0), 1000);
  feed(a, noteHz(0, 45), 96);
  feed(a, noteHz(0), 700);
  TEST_ASSERT_TRUE(a.nailed());
  Trainer b;
  feed(b, noteHz(0), 1000);
  feed(b, noteHz(0, 45), 400);
  feed(b, noteHz(0), 1000);
  TEST_ASSERT_FALSE(b.nailed());
}

void test_breath_gap_and_glitch_dont_flicker() {
  Trainer tr;
  feed(tr, noteHz(0), 500);
  tr.update(noteHz(0, 500), t += 32);  // single bad reading
  assertColour(GREEN, tr.colour());
  feed(tr, 0, 200);
  assertColour(GREEN, tr.colour());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_pitch_accuracy_across_voice_range);
  RUN_TEST(test_pitch_weak_fundamental_and_noise);
  RUN_TEST(test_silence_and_noise_are_not_notes);
  RUN_TEST(test_cents_and_octaves);
  RUN_TEST(test_colours_while_singing);
  RUN_TEST(test_settles_only_when_nailed);
  RUN_TEST(test_wobble_ok_but_drift_restarts_hold);
  RUN_TEST(test_breath_gap_and_glitch_dont_flicker);
  return UNITY_END();
}
