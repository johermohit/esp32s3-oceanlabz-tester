// camera_live: live camera picture on the whole screen.
// Press BOOT to switch the view:
//   1 WIDE      - the picture as the camera sees it (128 x 120, middle of the screen)
//   2 ROTATE R  - turned right to fill the tall screen (120 x 160)
//   3 ROTATE L  - turned left to fill the tall screen (120 x 160)
// The serial monitor prints frames per second.
#include <Arduino.h>
#include "esp_camera.h"
#include "board.h"
#include "screen.h"

using namespace pins;
Adafruit_GFX* tft;
static uint8_t out[128 * 160 * 2];       // one screen of pixels
int view = 0;
const char* VIEW_NAME[] = {"WIDE", "ROTATE R", "ROTATE L"};

static bool cameraBegin() {
  camera_config_t c = {};
  c.pin_d0 = CAM_D0; c.pin_d1 = CAM_D1; c.pin_d2 = CAM_D2; c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4; c.pin_d5 = CAM_D5; c.pin_d6 = CAM_D6; c.pin_d7 = CAM_D7;
  c.pin_xclk = CAM_XCLK; c.pin_pclk = CAM_PCLK; c.pin_vsync = CAM_VSYNC; c.pin_href = CAM_HREF;
  c.pin_sccb_sda = CAM_SIOD; c.pin_sccb_scl = CAM_SIOC;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QQVGA;        // 160 x 120
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  sensor_t* s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) { s->set_vflip(s, 1); s->set_brightness(s, 1); s->set_saturation(s, -2); }
  return true;
}

static inline void copyPx(const uint8_t* cam, int sx, int sy, uint8_t* dst) {
  const uint8_t* p = cam + (sy * 160 + sx) * 2;
  dst[0] = p[0]; dst[1] = p[1];
}

static void drawFrame(const uint8_t* cam) {
  if (view == 0) {                                   // wide: middle 128 of the 160 columns, all 120 rows
    for (int y = 0; y < 120; y++) memcpy(out + y * 256, cam + (y * 160 + 16) * 2, 256);
    screenPushImage(0, 20, 128, 120, out);
  } else {                                           // rotated: 120 wide x 160 tall
    for (int oy = 0; oy < 160; oy++)
      for (int ox = 0; ox < 120; ox++) {
        int sx = view == 1 ? oy : 159 - oy;
        int sy = view == 1 ? 119 - ox : ox;
        copyPx(cam, sx, sy, out + (oy * 120 + ox) * 2);
      }
    screenPushImage(4, 0, 120, 160, out);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);                          // BOOT button
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  if (!cameraBegin()) {
    Serial.println("Camera did not start. Check the ribbon.");
    tft->setTextColor(RED); tft->setCursor(4, 70); tft->print("NO CAMERA");
    while (true) delay(1000);
  }
  Serial.println("camera_live: press BOOT to change the view.");
}

void loop() {
  static uint32_t frames = 0, last = 0, lastBtn = 0;
  static bool btnWas = true;
  bool btn = digitalRead(0);
  if (!btn && btnWas && millis() - lastBtn > 300) {
    lastBtn = millis();
    view = (view + 1) % 3;
    tft->fillScreen(BLACK);
    Serial.printf("view: %s\n", VIEW_NAME[view]);
  }
  btnWas = btn;

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return;
  if (fb->width == 160 && fb->height == 120) { drawFrame(fb->buf); frames++; }
  esp_camera_fb_return(fb);

  if (millis() - last > 1000) { Serial.printf("fps=%u view=%s\n", (unsigned)frames, VIEW_NAME[view]); frames = 0; last = millis(); }
}
