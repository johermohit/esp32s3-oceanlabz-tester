// camera_mic: camera on the top half of the screen, a mic animation on the bottom half.
// The mic drives a filter on the camera picture:
//   quiet = normal picture, louder = red tint + glitchy shifted rows, very loud = colours invert.
// Your camera is an OV3660. It runs warm; if it gets too hot to touch, unplug and let it cool.
// Make noise and watch. The serial monitor prints frames per second and the mic level.
#include <Arduino.h>
#include <driver/i2s.h>
#include "esp_camera.h"
#include "board.h"
#include "screen.h"

using namespace pins;

// ---------- settings you can change ----------
const float MIC_SENSITIVITY = 20000;   // lower = the filter reacts to quieter sounds
const float GLITCH_START    = 0.30f;   // how loud before rows start shifting (0-1)
const float INVERT_START    = 0.65f;   // how loud before colours invert (0-1)
// ----------------------------------------------

const int CAM_W = 128, CAM_H = 80;       // top half of the 128 x 160 screen
static uint8_t frame[CAM_W * CAM_H * 2]; // picture after the filter
Adafruit_GFX* tft;
float amount = 0;                        // smoothed mic loudness, 0 to 1

static bool cameraBegin() {
  camera_config_t c = {};
  c.pin_d0 = CAM_D0; c.pin_d1 = CAM_D1; c.pin_d2 = CAM_D2; c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4; c.pin_d5 = CAM_D5; c.pin_d6 = CAM_D6; c.pin_d7 = CAM_D7;
  c.pin_xclk = CAM_XCLK; c.pin_pclk = CAM_PCLK; c.pin_vsync = CAM_VSYNC; c.pin_href = CAM_HREF;
  c.pin_sccb_sda = CAM_SIOD; c.pin_sccb_scl = CAM_SIOC;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 10000000;            // 10 MHz: runs cooler than 20 MHz, plenty for this small picture
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QQVGA;        // 160 x 120
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  sensor_t* s = esp_camera_sensor_get();
  Serial.printf("camera sensor id: 0x%04X%s\n", s->id.PID, s->id.PID == OV3660_PID ? " (OV3660)" : "");
  if (s->id.PID == OV3660_PID) {        // same settings Espressif's CameraWebServer example uses for OV3660
    s->set_vflip(s, 1);
    s->set_brightness(s, 1);
    s->set_saturation(s, -2);
  }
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

static int micLevel() {                  // reads whatever audio is waiting, returns its loudness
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

// The mic filter: takes the 160x120 camera picture, crops the middle 128x80, applies the effects.
static void applyFilter(const uint8_t* cam, float a) {
  bool invert = a > INVERT_START;
  int glitch = a > GLITCH_START ? (int)((a - GLITCH_START) * 40) : 0;
  for (int y = 0; y < CAM_H; y++) {
    int shift = (glitch && (esp_random() & 3) == 0) ? (int)(esp_random() % (glitch * 2 + 1)) - glitch : 0;
    const uint8_t* row = cam + ((y + 20) * 160) * 2;
    uint8_t* out = frame + y * CAM_W * 2;
    for (int x = 0; x < CAM_W; x++) {
      int sx = constrain(x + 16 + shift, 0, 159);
      uint16_t v = (row[sx * 2] << 8) | row[sx * 2 + 1];
      int r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
      r = min(31, r + (int)(a * 20));                 // red tint grows with loudness
      if (invert) { r = 31 - r; g = 63 - g; b = 31 - b; }
      v = (r << 11) | (g << 5) | b;
      out[x * 2] = v >> 8; out[x * 2 + 1] = v & 0xFF;
    }
  }
}

// Bottom half: a ring that grows with the sound, plus a small level bar.
static void drawMic(float a) {
  static int lastR = 0;
  int r = 4 + (int)(a * 26);   // max 30 px so the ring stays between the label and the bar
  uint16_t c = a < 0.3f ? CYAN : (a < 0.65f ? YELLOW : RED);
  if (r < lastR) tft->fillCircle(64, 118, lastR, BLACK);
  tft->fillCircle(64, 118, r, c);
  tft->fillCircle(64, 118, max(r - 4, 0), BLACK);
  lastR = r;
  int w = (int)(a * 120);
  tft->fillRect(4, 154, w, 4, c);
  tft->fillRect(4 + w, 154, 120 - w, 4, 0x2104);
}

void setup() {
  Serial.begin(115200);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(GREY); tft->setTextSize(1); tft->setCursor(4, 84); tft->print("MIC");
  micBegin();
  if (!cameraBegin()) {
    Serial.println("Camera did not start. Is the camera ribbon plugged in and latched?");
    tft->setTextColor(RED); tft->setCursor(4, 30); tft->print("NO CAMERA");
    tft->setCursor(4, 42); tft->print("check the ribbon");
  } else {
    Serial.println("camera_mic: make some noise!");
  }
}

void loop() {
  static uint32_t frames = 0, lastLog = 0;
  int level = micLevel();
  float target = constrain(level / MIC_SENSITIVITY, 0.0f, 1.0f);
  amount = amount * 0.6f + target * 0.4f;              // smooth it so it does not flicker

  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) {
    if (fb->width == 160 && fb->height == 120) {
      applyFilter(fb->buf, amount);
      screenPushImage(0, 0, CAM_W, CAM_H, frame);
      frames++;
    }
    esp_camera_fb_return(fb);
  }
  drawMic(amount);

  if (millis() - lastLog > 1000) {
    Serial.printf("fps=%u mic=%d amount=%.2f\n", frames, level, amount);
    frames = 0; lastLog = millis();
  }
}
