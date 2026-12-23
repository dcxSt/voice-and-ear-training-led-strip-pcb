#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unity.h>

#include <initializer_list>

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

void test_silent_and_talking_stay_off() {
  Trainer tr;
  assertColour(OFF, tr.colour());
  feed(tr, 0, 1000);
  assertColour(OFF, tr.colour());
  // Speech: the pitch keeps gliding by several semitones a second.
  for (int i = 0; i < 100; i++) {
    tr.update(150 * powf(2, 0.4f * sinf(i * 0.3f)), t += 32);
    assertColour(OFF, tr.colour());
  }
}

void test_a_held_note_switches_on() {
  Trainer tr;
  feed(tr, noteHz(0), 200);
  assertColour(OFF, tr.colour());
  feed(tr, noteHz(0), 200);
  assertColour(GREEN, tr.colour());
}

void test_finds_the_note_by_itself() {
  for (int i = 0; i < NOTE_COUNT; i++) {
    for (int octave = -1; octave <= 1; octave++) {
      for (int cents : {-45, 0, 45}) {
        Trainer tr;
        feed(tr, noteHz(i, cents, octave), 500);
        TEST_ASSERT_EQUAL_CHAR(NOTES[i].name, tr.target().name);
        assertColour(cents < 0 ? RED : cents > 0 ? BLUE : GREEN, tr.colour());
      }
    }
  }
}

void test_between_notes_goes_to_the_closest() {
  // Cents above C. E is 400, F 500, A 900, the next C 1200.
  const struct { int cents; char note; Colour colour; } cases[] = {
      {150, 'C', BLUE}, {250, 'E', RED}, {650, 'F', BLUE}, {750, 'A', RED},
      {1000, 'A', BLUE}, {1100, 'C', RED}};
  for (const auto& c : cases) {
    Trainer tr;
    feed(tr, noteHz(0, c.cents), 500);
    TEST_ASSERT_EQUAL_CHAR(c.note, tr.target().name);
    assertColour(c.colour, tr.colour());
  }
}

void test_halfway_between_notes_does_not_flicker() {
  Trainer tr;
  feed(tr, noteHz(1, 45), 500);  // sharp E
  for (int i = 0; i < 50; i++) {
    feed(tr, noteHz(1, i % 2 ? 46 : 54), 96);
    assertColour(BLUE, tr.colour());
  }
  feed(tr, noteHz(1, 70), 200);  // clearly nearer F now
  TEST_ASSERT_EQUAL_CHAR('F', tr.target().name);
  assertColour(RED, tr.colour());
}

void test_settles_if_nailed_otherwise_goes_off() {
  for (int i = 0; i < NOTE_COUNT; i++) {
    Trainer tr;
    feed(tr, noteHz(i), 1200);  // too short
    feed(tr, 0, 500);
    assertColour(OFF, tr.colour());
    feed(tr, noteHz(i), 2200);
    assertColour(GREEN, tr.colour());
    feed(tr, 0, 60000);
    assertColour(NOTES[i].settled, tr.colour());
    feed(tr, noteHz(i, 45), 600);  // new attempt clears it
    feed(tr, 0, 500);
    assertColour(OFF, tr.colour());
  }
}

void test_letting_go_of_a_nailed_note_keeps_it() {
  Trainer tr;
  feed(tr, noteHz(2), 2200);      // nail F
  feed(tr, noteHz(2, -90), 100);  // voice drops towards E as you stop
  feed(tr, 0, 500);
  assertColour(NOTES[2].settled, tr.colour());
}

void test_sliding_to_another_note_restarts_the_hold() {
  Trainer tr;
  feed(tr, noteHz(1), 1200);
  feed(tr, noteHz(2), 1200);
  TEST_ASSERT_NULL(tr.nailed());
  feed(tr, noteHz(2), 600);
  TEST_ASSERT_EQUAL_CHAR('F', tr.nailed()->name);
}

void test_wobble_ok_but_drift_restarts_hold() {
  Trainer a;
  feed(a, noteHz(0), 1300);
  feed(a, noteHz(0, 45), 96);
  feed(a, noteHz(0), 700);
  TEST_ASSERT_NOT_NULL(a.nailed());
  Trainer b;
  feed(b, noteHz(0), 1300);
  feed(b, noteHz(0, 45), 400);
  feed(b, noteHz(0), 1000);
  TEST_ASSERT_NULL(b.nailed());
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
  RUN_TEST(test_silent_and_talking_stay_off);
  RUN_TEST(test_a_held_note_switches_on);
  RUN_TEST(test_finds_the_note_by_itself);
  RUN_TEST(test_between_notes_goes_to_the_closest);
  RUN_TEST(test_halfway_between_notes_does_not_flicker);
  RUN_TEST(test_settles_if_nailed_otherwise_goes_off);
  RUN_TEST(test_letting_go_of_a_nailed_note_keeps_it);
  RUN_TEST(test_sliding_to_another_note_restarts_the_hold);
  RUN_TEST(test_wobble_ok_but_drift_restarts_hold);
  RUN_TEST(test_breath_gap_and_glitch_dont_flicker);
  return UNITY_END();
}
