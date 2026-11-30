// camera_check: a short, safe camera test. Runs the camera for about 5 seconds, then switches it OFF.
//   Step 1: talks to the camera chip and reads its ID   -> proves power, clock (XCLK) and SDA/SCL pins are right
//   Step 2: takes 3 pictures and checks their size      -> proves the 8 data pins and sync pins are right
//   Step 3: shows the last picture on the screen        -> you can see it with your own eyes
// Then the camera is switched off and the program just waits. Press RESET (EN) to run it again.
#include <Arduino.h>
#include "esp_camera.h"
#include "board.h"
#include "screen.h"

using namespace pins;
Adafruit_GFX* tft;
int line = 0;

static void say(const char* txt, uint16_t c = WHITE) {   // prints on the screen and in the monitor
  Serial.println(txt);
  tft->setTextColor(c); tft->setTextSize(1); tft->setCursor(2, 90 + line * 10); tft->print(txt);
  line++;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  say("CAMERA CHECK");

  camera_config_t c = {};
  c.pin_d0 = CAM_D0; c.pin_d1 = CAM_D1; c.pin_d2 = CAM_D2; c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4; c.pin_d5 = CAM_D5; c.pin_d6 = CAM_D6; c.pin_d7 = CAM_D7;
  c.pin_xclk = CAM_XCLK; c.pin_pclk = CAM_PCLK; c.pin_vsync = CAM_VSYNC; c.pin_href = CAM_HREF;
  c.pin_sccb_sda = CAM_SIOD; c.pin_sccb_scl = CAM_SIOC;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 10000000;
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QQVGA;          // 160 x 120
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;

  // Step 1
  if (esp_camera_init(&c) != ESP_OK) {
    say("1 FAIL: camera not found", RED);
    say("ribbon in? latched?", RED);
    say("or camera pins wrong", RED);
    return;
  }
  sensor_t* s = esp_camera_sensor_get();
  char msg[40];
  snprintf(msg, sizeof msg, "1 OK: chip id 0x%04X", s->id.PID);
  say(msg, GREEN);
  if (s->id.PID == OV3660_PID) { s->set_vflip(s, 1); s->set_brightness(s, 1); s->set_saturation(s, -2); }

  // Step 2
  int good = 0;
  for (int i = 0; i < 3; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) {
      Serial.printf("  picture %d: %dx%d, %u bytes\n", i + 1, fb->width, fb->height, (unsigned)fb->len);
      if (fb->width == 160 && fb->height == 120 && fb->len == 160 * 120 * 2) good++;
      if (i == 2 && good) {
        // Step 3: show the middle 128 x 80 of the last picture
        static uint8_t img[128 * 80 * 2];
        for (int y = 0; y < 80; y++) memcpy(img + y * 256, fb->buf + ((y + 20) * 160 + 16) * 2, 256);
        screenPushImage(0, 0, 128, 80, img);
      }
      esp_camera_fb_return(fb);
    }
  }
  snprintf(msg, sizeof msg, "2 %s: %d of 3 pictures", good == 3 ? "OK" : "FAIL", good);
  say(msg, good == 3 ? GREEN : RED);
  say(good ? "3 picture shown above" : "3 no picture", good ? GREEN : RED);

  esp_camera_deinit();                      // camera OFF (stops its clock) so it does not heat up
  say("camera switched off", GREY);
  say("RESET = test again", GREY);
}

void loop() { delay(1000); }
