// pot_synth: a 10k pot on GPIO4 sets the pitch of a tone on the speaker. The screen shows the value and the note.
// Wiring (camera ribbon UNPLUGGED, it uses GPIO4): pot outer legs -> VCC (3V3) and GND, middle leg -> GPIO4.
// Use the GPIO4 row on the left header: it has GPIO, VCC and GND pins side by side. VCC rail jumper on 3V3.
#include <Arduino.h>
#include <driver/i2s.h>
#include "board.h"
#include "screen.h"

using namespace pins;
const int POT_PIN = 4;          // ADC1 pin (only GPIO1-20 can read a pot; 4-10 are free with the camera unplugged)
const int RATE = 16000;
const float VOLUME = 0.05f;     // 0.0 to 1.0, start low
volatile float freq = 440;
Adafruit_GFX* tft;

static void audioTask(void*) {
  static int32_t block[256];
  float phase = 0;
  for (;;) {
    float f = freq;
    for (int i = 0; i < 256; i++) {
      phase += 2 * PI * f / RATE; if (phase > 2 * PI) phase -= 2 * PI;
      block[i] = (int32_t)(sinf(phase) * VOLUME * 2147483647.0f);
    }
    size_t w; i2s_write(I2S_NUM_1, block, sizeof(block), &w, portMAX_DELAY);
  }
}

static const char* noteName(float f) {          // nearest note name, e.g. "A4"
  static char buf[8];
  static const char* N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  int midi = (int)lroundf(69 + 12 * log2f(f / 440.0f));
  snprintf(buf, sizeof buf, "%s%d", N[(midi % 12 + 12) % 12], midi / 12 - 1);
  return buf;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);                    // 0 to 4095
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(WHITE); tft->setTextSize(2); tft->setCursor(4, 6); tft->print("POT SYNTH");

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
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, NULL, 5, NULL, 0);
}

void loop() {
  static int shown = -1;
  int raw = analogRead(POT_PIN);                       // 0 (one end) to 4095 (other end)
  freq = 110.0f * powf(2.0f, raw / 4095.0f * 4.0f);    // 4 octaves: A2 (110 Hz) to A6 (1760 Hz)

  if (abs(raw - shown) > 20) {                          // redraw only when it moved
    shown = raw;
    tft->fillRect(0, 40, 128, 100, BLACK);
    tft->setTextColor(YELLOW); tft->setTextSize(4); tft->setCursor(10, 50); tft->print(noteName(freq));
    tft->setTextColor(WHITE); tft->setTextSize(1);
    tft->setCursor(10, 100); tft->printf("%.0f Hz", freq);
    tft->setCursor(10, 114); tft->printf("pot %d / 4095", raw);
    int w = raw * 120 / 4095;
    tft->fillRect(4, 130, w, 10, CYAN);
    tft->fillRect(4 + w, 130, 120 - w, 10, 0x2104);
    Serial.printf("pot=%d freq=%.1f note=%s\n", raw, freq, noteName(freq));
  }
  delay(20);
}
