#include "pitch.h"

#include <math.h>

namespace pitch {

float detect(const float* x) {
  float energy = 0;
  for (int i = 0; i < PITCH_WINDOW; i++) energy += x[i] * x[i];
  if (sqrtf(energy / PITCH_WINDOW) < MIN_RMS) return 0;

  // diff[lag]: how badly the sound matches itself shifted by `lag` samples.
  // norm[lag]: the same, divided by its average so far; near 0 = periodic.
  static float diff[MAX_LAG + 1];
  static float norm[MAX_LAG + 1];
  diff[0] = 0;
  norm[0] = 1;
  float sum = 0;
  for (int lag = 1; lag <= MAX_LAG; lag++) {
    float d = 0;
    for (int i = 0; i < PITCH_WINDOW; i++) {
      const float e = x[i] - x[i + lag];
      d += e * e;
    }
    diff[lag] = d;
    sum += d;
    norm[lag] = sum > 0 ? d * lag / sum : 1;
  }

  // The first dip below the threshold is the period. Taking the deepest dip
  // instead would often land an octave low.
  const int minLag = static_cast<int>(SAMPLE_RATE / PITCH_MAX_HZ) - 1;
  int best = 0;
  for (int lag = minLag; lag < MAX_LAG; lag++) {
    if (norm[lag] < YIN_THRESHOLD) {
      while (lag + 1 < MAX_LAG && norm[lag + 1] < norm[lag]) lag++;
      best = lag;
      break;
    }
  }
  if (best == 0) return 0;

  // Fit a parabola through the dip to get a fraction of a sample. Without it,
  // one sample at A4 is already ~48 cents.
  const float a = diff[best - 1], b = diff[best], c = diff[best + 1];
  const float curve = a - 2 * b + c;
  const float shift = curve > 0 ? 0.5f * (a - c) / curve : 0;
  const float hz = SAMPLE_RATE / (best + shift);
  return hz >= PITCH_MIN_HZ && hz <= PITCH_MAX_HZ ? hz : 0;
}

}  // namespace pitch
