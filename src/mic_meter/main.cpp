// mic_meter: a level meter for the INMP441 microphone. Clap, sing or play near it.
// The bar on the screen and the number in the serial monitor go up with the sound.
// Mic pins come from OceanLabz's guide (see lib/board/board.h). If the level stays at 0, see README "Troubleshooting".
#include <Arduino.h>
#include <driver/i2s.h>
#include "board.h"
#include "screen.h"

using namespace pins;
Adafruit_GFX* tft;

void setup() {
  Serial.begin(115200);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(WHITE); tft->setTextSize(2); tft->setCursor(10, 10); tft->print("MIC");

  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;   // INMP441 with L/R tied to GND
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8; cfg.dma_buf_len = 256;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = MIC_SCK; p.ws_io_num = MIC_WS; p.data_out_num = I2S_PIN_NO_CHANGE; p.data_in_num = MIC_SD;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &p);
}

void loop() {
  static int32_t buf[256];
  size_t got = 0;
  i2s_read(I2S_NUM_0, buf, sizeof(buf), &got, 100);
  int n = got / 4;
  if (!n) return;
  double sum = 0;
  for (int i = 0; i < n; i++) { double s = buf[i] >> 8; sum += s * s; }
  int level = (int)sqrt(sum / n);
  Serial.printf("level %d\n", level);

  int w = constrain(level / 200, 0, 108);         // bar length (change 200 to make it more or less sensitive)
  uint16_t c = w < 60 ? GREEN : (w < 90 ? YELLOW : RED);
  tft->fillRect(10, 60, w, 30, c);
  tft->fillRect(10 + w, 60, 108 - w, 30, GREY);
  delay(50);
}
