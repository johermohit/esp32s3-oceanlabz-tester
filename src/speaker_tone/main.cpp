// speaker_tone: plays a C major scale, then "Twinkle Twinkle" through the MAX98357A amp.
// The note name is shown on the screen. Start with the speaker away from your ear.
// Speaker pins come from OceanLabz's guide (see lib/board/board.h).
#include <Arduino.h>
#include <driver/i2s.h>
#include "board.h"
#include "screen.h"

using namespace pins;
Adafruit_GFX* tft;
const int RATE = 16000;
const float VOLUME = 0.05f;   // 0.0 to 1.0. Start low.

void playNote(const char* name, float freq, int ms) {
  tft->fillRect(0, 50, 128, 40, BLACK);
  tft->setTextColor(YELLOW); tft->setTextSize(3); tft->setCursor(30, 55); tft->print(name);
  Serial.printf("%s %.1f Hz\n", name, freq);
  static int32_t block[160];
  static float phase = 0;
  int blocks = ms * RATE / 1000 / 160;
  for (int b = 0; b < blocks; b++) {
    for (int i = 0; i < 160; i++) {
      float env = (b > blocks - 4) ? 0 : 1;      // short gap between notes
      block[i] = (int32_t)(sinf(phase) * VOLUME * env * 2147483647.0f);
      phase += 2 * PI * freq / RATE;
      if (phase > 2 * PI) phase -= 2 * PI;
    }
    size_t w; i2s_write(I2S_NUM_1, block, sizeof(block), &w, portMAX_DELAY);
  }
}

void setup() {
  Serial.begin(115200);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(WHITE); tft->setTextSize(2); tft->setCursor(10, 10); tft->print("SPEAKER");

  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8; cfg.dma_buf_len = 256;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = SPK_BCLK; p.ws_io_num = SPK_LRC; p.data_out_num = SPK_DIN; p.data_in_num = I2S_PIN_NO_CHANGE;
  i2s_driver_install(I2S_NUM_1, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_1, &p);
}

void loop() {
  const char* scale[] = {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"};
  const float  freq[] = {261.63, 293.66, 329.63, 349.23, 392.00, 440.00, 493.88, 523.25};
  for (int i = 0; i < 8; i++) playNote(scale[i], freq[i], 400);

  // Twinkle Twinkle: C C G G A A G
  const int tune[] = {0, 0, 4, 4, 5, 5, 4};
  for (int i = 0; i < 7; i++) playNote(scale[tune[i]], freq[tune[i]], i == 6 ? 800 : 400);
  i2s_zero_dma_buffer(I2S_NUM_1);
  delay(2000);
}
