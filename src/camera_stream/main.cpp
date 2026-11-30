// camera_stream: sends the camera picture (and the mic level) to the Mac over the USB cable.
// On the Mac, run tools/cam_viewer.py (see README) and it opens the live picture in your browser.
// Uses the UART USB port at 2,000,000 baud. Do not open the PlatformIO serial monitor at the same time.
#include <Arduino.h>
#include <driver/i2s.h>
#include "esp_camera.h"
#include "board.h"
#include "screen.h"

using namespace pins;
Adafruit_GFX* tft;

static bool cameraBegin() {
  camera_config_t c = {};
  c.pin_d0 = CAM_D0; c.pin_d1 = CAM_D1; c.pin_d2 = CAM_D2; c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4; c.pin_d5 = CAM_D5; c.pin_d6 = CAM_D6; c.pin_d7 = CAM_D7;
  c.pin_xclk = CAM_XCLK; c.pin_pclk = CAM_PCLK; c.pin_vsync = CAM_VSYNC; c.pin_href = CAM_HREF;
  c.pin_sccb_sda = CAM_SIOD; c.pin_sccb_scl = CAM_SIOC;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_QVGA;           // 320 x 240
  c.jpeg_quality = 12;                     // 10 = better picture, bigger; 20 = smaller, faster
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  sensor_t* s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) { s->set_vflip(s, 1); s->set_brightness(s, 1); s->set_saturation(s, -2); }
  return true;
}

static void micBegin() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8; cfg.dma_buf_len = 256;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = MIC_SCK; p.ws_io_num = MIC_WS; p.data_out_num = I2S_PIN_NO_CHANGE; p.data_in_num = MIC_SD;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &p);
}

static int micLevel() {
  static int32_t buf[256];
  static int level = 0;
  size_t got;
  while (i2s_read(I2S_NUM_0, buf, sizeof(buf), &got, 0) == ESP_OK && got > 0) {
    double sum = 0; int n = got / 4;
    for (int i = 0; i < n; i++) { double s = buf[i] >> 8; sum += s * s; }
    level = (int)sqrt(sum / n);
  }
  return level;
}

static void status(const char* a, const char* b, uint16_t c) {
  tft->fillRect(0, 40, 128, 40, BLACK);
  tft->setTextSize(1); tft->setTextColor(c);
  tft->setCursor(4, 44); tft->print(a);
  tft->setCursor(4, 58); tft->print(b);
}

void setup() {
  Serial.setTxBufferSize(16384);
  Serial.begin(2000000);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(WHITE); tft->setTextSize(2); tft->setCursor(4, 10); tft->print("STREAM");
  micBegin();
  if (!cameraBegin()) { status("NO CAMERA", "check the ribbon", RED); while (true) delay(1000); }
  status("Streaming to Mac", "run cam_viewer.py", GREEN);
}

void loop() {
  static uint32_t frames = 0, last = 0, bytes = 0;
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return;
  int mic = micLevel();
  uint32_t len = fb->len;
  uint16_t m = (uint16_t)constrain(mic / 20, 0, 1000);     // mic level scaled 0-1000
  // frame = "CAMF" + 4-byte length + 2-byte mic level (little-endian) + JPEG bytes
  uint8_t hdr[10] = {'C', 'A', 'M', 'F',
                     (uint8_t)len, (uint8_t)(len >> 8), (uint8_t)(len >> 16), (uint8_t)(len >> 24),
                     (uint8_t)m, (uint8_t)(m >> 8)};
  Serial.write(hdr, sizeof hdr);
  Serial.write(fb->buf, len);
  esp_camera_fb_return(fb);
  frames++; bytes += len;

  if (millis() - last > 1000) {                            // update the little screen once a second
    char a[24], b[24];
    snprintf(a, sizeof a, "%u fps, %u KB/s", (unsigned)frames, (unsigned)(bytes / 1024));
    snprintf(b, sizeof b, "mic %d", mic);
    status(a, b, GREEN);
    frames = 0; bytes = 0; last = millis();
  }
}
