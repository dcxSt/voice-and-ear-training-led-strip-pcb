#include <Arduino.h>
#include <driver/i2s_std.h>
#include <driver/ledc.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "pitch.h"
#include "trainer.h"

namespace {

constexpr int CHUNK = 128;  // 8 ms: how often the lights update
static_assert(HOP % CHUNK == 0, "HOP must be a multiple of CHUNK");

i2s_chan_handle_t mic = nullptr;
float audio[pitch::FRAME] = {};
int newSamples = 0;
Trainer trainer;

// --- Microphone ------------------------------------------------------------

void micBegin() {
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  ESP_ERROR_CHECK(i2s_new_channel(&chan, nullptr, &mic));

  i2s_std_config_t cfg = {};
  cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
  cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
  cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;  // mic's L/R pin is at GND
  cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk = static_cast<gpio_num_t>(PIN_MIC_SCK);
  cfg.gpio_cfg.ws = static_cast<gpio_num_t>(PIN_MIC_WS);
  cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.din = static_cast<gpio_num_t>(PIN_MIC_SD);
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(mic, &cfg));
  ESP_ERROR_CHECK(i2s_channel_enable(mic));
}

// Waits for the next CHUNK samples and appends them to `audio`.
bool micRead() {
  static int32_t raw[CHUNK];
  size_t bytes = 0;
  if (i2s_channel_read(mic, raw, sizeof(raw), &bytes, 100) != ESP_OK || bytes != sizeof(raw)) {
    return false;
  }
  memmove(audio, audio + CHUNK, (pitch::FRAME - CHUNK) * sizeof(float));
  // High-pass at ~50 Hz: removes the mic's DC offset and room rumble.
  static float lastIn = 0, lastOut = 0;
  for (int i = 0; i < CHUNK; i++) {
    const float in = raw[i] / 2147483648.0f;
    lastOut = 0.98f * (lastOut + in - lastIn);
    lastIn = in;
    audio[pitch::FRAME - CHUNK + i] = lastOut;
  }
  return true;
}

// --- Lights ----------------------------------------------------------------

constexpr uint8_t kLedPins[3] = {PIN_LED_R, PIN_LED_G, PIN_LED_B};
constexpr uint32_t kLedFull = 1 << LED_PWM_BITS;  // duty for always on

void ledsBegin() {
  ledc_timer_config_t timer = {};
  timer.speed_mode = LEDC_HIGH_SPEED_MODE;
  timer.duty_resolution = static_cast<ledc_timer_bit_t>(LED_PWM_BITS);
  timer.timer_num = LEDC_TIMER_0;
  timer.freq_hz = LED_PWM_HZ;
  timer.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&timer));
  for (int i = 0; i < 3; i++) {
    ledc_channel_config_t ch = {};
    ch.gpio_num = kLedPins[i];
    ch.speed_mode = LEDC_HIGH_SPEED_MODE;
    ch.channel = static_cast<ledc_channel_t>(i);
    ch.timer_sel = LEDC_TIMER_0;  // shared, so the three stay in step
    ESP_ERROR_CHECK(ledc_channel_config(&ch));
  }
}

// Red pulses at the start of each PWM cycle, green in the middle, blue at the
// end. Pulsing all three together would draw the strips' whole current in one
// spike, up to twice the ripple in the board's input capacitor.
void ledWrite(int i, float level) {
  // Squared, because eyes see half power as much brighter than half.
  const uint32_t duty = lroundf(level * level * LED_MAX * kLedFull);
  // End blue one count early: a pulse ending exactly on the timer's wrap might
  // never switch off.
  const uint32_t start = duty < kLedFull ? (kLedFull - 1 - duty) * i / 2 : 0;
  const auto ch = static_cast<ledc_channel_t>(i);
  ledc_set_duty_with_hpoint(LEDC_HIGH_SPEED_MODE, ch, duty, start);
  ledc_update_duty(LEDC_HIGH_SPEED_MODE, ch);
}

void lightsUpdate() {
  const Colour c = trainer.colour();
  const float level = trainer.singing() ? LED_SINGING : LED_SETTLED;

  // Glide to the new colour over a few tens of ms.
  static Colour shown{0, 0, 0};
  constexpr float kGlide = 0.3f;
  shown.r += kGlide * (c.r * level - shown.r);
  shown.g += kGlide * (c.g * level - shown.g);
  shown.b += kGlide * (c.b * level - shown.b);
  ledWrite(0, shown.r);
  ledWrite(1, shown.g);
  ledWrite(2, shown.b);
}

}  // namespace

void setup() {
  ledsBegin();
  Serial.begin(115200);
  micBegin();
  Serial.println("Voice trainer. Hold a C, E, F or A.");
}

void loop() {
  if (micRead()) {
    newSamples += CHUNK;
  } else {
    Serial.println("mic: no data");
  }

  if (newSamples >= HOP) {
    newSamples = 0;
    const Note* before = trainer.nailed();
    const float hz = pitch::detect(audio);
    trainer.update(hz, millis());
    if (hz > 0 && trainer.singing()) {
      Serial.printf("%c  %6.1f Hz  %+5.0f cents\n", trainer.target().name, hz, trainer.cents());
    }
    const Note* nailed = trainer.nailed();
    if (nailed && nailed != before) Serial.printf("nailed %c!\n", nailed->name);
  }
  lightsUpdate();
}
