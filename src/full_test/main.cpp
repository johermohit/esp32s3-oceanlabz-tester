// full_test: everything on one screen.
//   MIC bar (what the mic hears), OUT bar (what goes to the speaker), TOUCH pads GPIO4-7, a status line, and three modes. Press BOOT to switch mode:
//     1 MONITOR   - just watch the mic and touch pads
//     2 SPEAKER   - plays two alternating notes (C5 / G4)
//     3 MEGAPHONE - whatever the mic hears comes out of the speaker 2 seconds later
// The serial monitor (115200) prints the same numbers twice a second, and you can type 1, 2 or 3 there too.
// Touch pads: touch the metal end of a jumper wire plugged into GPIO4..7. Unplug the camera ribbon for clean readings.
#include <Arduino.h>
#include <driver/i2s.h>
#include "board.h"
#include "screen.h"

using namespace pins;

// ---------- settings you can change ----------
const int   RATE         = 16000;   // samples per second
const float SPEAKER_VOL  = 0.05f;   // speaker test volume (0.0 - 1.0)
const float ECHO_GAIN    = 0.6f;    // megaphone volume (lower it if it gets loud or howls)
const int   ECHO_SECONDS = 2;       // megaphone delay
const int   TOUCH_PINS[] = {4, 5, 6, 7};
// ----------------------------------------------

enum Mode { MONITOR, SPEAKER, MEGAPHONE };
const char* MODE_NAME[] = {"MONITOR", "SPEAKER", "MEGAPHONE"};
volatile Mode mode = MONITOR;
volatile int micLevel = 0;
volatile int outLevel = 0;
volatile int noteNow = 0;        // 0 = C5, 1 = G4
volatile uint32_t echoFill = 0;  // samples recorded since megaphone started

static int16_t echoBuf[RATE * ECHO_SECONDS];   // 2 s of audio (64 KB)
static int echoPos = 0;

static void i2sSetup() {
  i2s_config_t cfg = {};
  cfg.sample_rate = RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8; cfg.dma_buf_len = 256;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;

  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);           // mic on port 0
  p.bck_io_num = MIC_SCK; p.ws_io_num = MIC_WS; p.data_out_num = I2S_PIN_NO_CHANGE; p.data_in_num = MIC_SD;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL); i2s_set_pin(I2S_NUM_0, &p);

  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);           // speaker on port 1
  p.bck_io_num = SPK_BCLK; p.ws_io_num = SPK_LRC; p.data_out_num = SPK_DIN; p.data_in_num = I2S_PIN_NO_CHANGE;
  i2s_driver_install(I2S_NUM_1, &cfg, 0, NULL); i2s_set_pin(I2S_NUM_1, &p);
}

// Audio runs in its own task so drawing the screen never makes the sound stutter.
static void audioTask(void*) {
  static int32_t in[256], out[256];
  float phase = 0, hpX = 0, hpY = 0;
  uint32_t sampleCount = 0;
  Mode last = MONITOR;
  for (;;) {
    size_t got = 0;
    i2s_read(I2S_NUM_0, in, sizeof(in), &got, portMAX_DELAY);
    int n = got / 4;
    if (!n) continue;

    double sum = 0;
    for (int i = 0; i < n; i++) { double s = in[i] >> 8; sum += s * s; }
    micLevel = (int)sqrt(sum / n);

    Mode m = mode;
    if (m != last) { i2s_zero_dma_buffer(I2S_NUM_1); last = m; echoFill = 0; outLevel = 0; }

    if (m == SPEAKER) {
      for (int i = 0; i < n; i++, sampleCount++) {
        noteNow = (sampleCount / (RATE / 2)) % 2;
        float f = noteNow ? 392.00f : 523.25f;          // G4 / C5, half a second each
        phase += 2 * PI * f / RATE; if (phase > 2 * PI) phase -= 2 * PI;
        out[i] = (int32_t)(sinf(phase) * SPEAKER_VOL * 2147483647.0f);
      }
      outLevel = (int)(SPEAKER_VOL * 0.707f * 8388607);
      size_t w; i2s_write(I2S_NUM_1, out, n * 4, &w, portMAX_DELAY);
    } else if (m == MEGAPHONE) {
      double osum = 0;
      for (int i = 0; i < n; i++) {
        float x = (float)(in[i] >> 14);                 // mic sample, about 16-bit range, x4 gain
        hpY = x - hpX + 0.995f * hpY; hpX = x;          // remove DC offset
        int32_t s = (int32_t)hpY;
        if (s > 32767) s = 32767; if (s < -32768) s = -32768;
        int16_t delayed = echoBuf[echoPos];             // what the mic heard 2 s ago
        echoBuf[echoPos] = (int16_t)s;
        echoPos = (echoPos + 1) % (RATE * ECHO_SECONDS);
        out[i] = (int32_t)(delayed * ECHO_GAIN) << 16;
        double o = out[i] >> 8; osum += o * o;
      }
      outLevel = (int)sqrt(osum / n);
      if (echoFill < (uint32_t)RATE * ECHO_SECONDS) echoFill += n;
      size_t w; i2s_write(I2S_NUM_1, out, n * 4, &w, portMAX_DELAY);
    }
  }
}

// ---------- screen ----------
// Layout (128 x 160): title, MIC bar, OUT bar, 4 touch rows, mode line, status line.
Adafruit_GFX* tft;
int touchBase[4];
const int Y_MIC = 30, Y_OUT = 54, Y_TOUCH = 78, Y_MODE = 136, Y_STATUS = 148;

static void drawFrame() {
  tft->fillScreen(BLACK);
  tft->setTextSize(1); tft->setTextColor(WHITE);
  tft->setCursor(4, 4);           tft->print("FULL TEST");
  tft->setTextColor(GREY); tft->setCursor(70, 4); tft->print("BOOT=next");
  tft->setTextColor(WHITE);
  tft->setCursor(4, Y_MIC - 10);  tft->print("MIC (input)");
  tft->setCursor(4, Y_OUT - 10);  tft->print("OUT (speaker)");
  tft->setCursor(4, Y_TOUCH - 10); tft->print("TOUCH GPIO 4-7");
}

static void drawMode() {
  tft->fillRect(0, Y_MODE, 128, 10, BLACK);
  tft->setTextSize(1); tft->setTextColor(YELLOW); tft->setCursor(4, Y_MODE);
  tft->printf("%d %s", (int)mode + 1, MODE_NAME[mode]);
}

static void status(const String& txt, uint16_t c) {   // bottom line, only redrawn when it changes
  static String last;
  if (txt == last) return;
  last = txt;
  tft->fillRect(0, Y_STATUS, 128, 10, BLACK);
  tft->setTextSize(1); tft->setTextColor(c); tft->setCursor(4, Y_STATUS); tft->print(txt);
}

static void bar(int y, int w, uint16_t c) {
  w = constrain(w, 0, 120);
  tft->fillRect(4, y, w, 10, c);
  tft->fillRect(4 + w, y, 120 - w, 10, 0x2104);
}

static uint16_t levelColour(int w) { return w < 70 ? GREEN : (w < 100 ? YELLOW : RED); }

static void setMode(Mode m) { mode = m; drawMode(); Serial.printf("mode: %s\n", MODE_NAME[m]); }

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);                      // BOOT button
  tft = &screenBegin();
  drawFrame();
  drawMode();
  for (int i = 0; i < 4; i++) touchBase[i] = touchRead(TOUCH_PINS[i]);
  i2sSetup();
  xTaskCreatePinnedToCore(audioTask, "audio", 8192, NULL, 5, NULL, 0);
  Serial.println("full_test: BOOT button or type 1/2/3 to change mode.");
}

void loop() {
  static uint32_t lastBtn = 0, lastTouch = 0, lastLog = 0;
  static bool btnWas = true;

  bool btn = digitalRead(0);                      // BOOT pressed = LOW
  if (!btn && btnWas && millis() - lastBtn > 300) { lastBtn = millis(); setMode((Mode)((mode + 1) % 3)); }
  btnWas = btn;
  if (Serial.available()) { char c = Serial.read(); if (c >= '1' && c <= '3') setMode((Mode)(c - '1')); }

  int lvl = micLevel, out = outLevel;
  bar(Y_MIC, lvl / 150, levelColour(lvl / 150));
  bar(Y_OUT, out / 150, levelColour(out / 150));

  if (millis() - lastTouch > 250) {
    lastTouch = millis();
    int touched = -1;
    for (int i = 0; i < 4; i++) {
      int d = (int)touchRead(TOUCH_PINS[i]) - touchBase[i];
      bool on = d > touchBase[i] / 20;            // 5 % above the resting value = touched
      if (on && touched < 0) touched = TOUCH_PINS[i];
      int y = Y_TOUCH + i * 14;
      tft->fillRect(4, y, 16, 10, BLACK);
      tft->setTextColor(on ? CYAN : GREY); tft->setCursor(4, y + 1); tft->printf("T%d", TOUCH_PINS[i]);
      tft->fillRect(24, y, 100, 10, BLACK);
      if (d > 0) tft->fillRect(24, y, constrain(d * 100 / max(touchBase[i] / 4, 1), 0, 100), 10, on ? CYAN : 0x2104);
    }

    // status line: plain words for what is happening right now
    if (touched >= 0)            status("Pad GPIO" + String(touched) + " touched!", CYAN);
    else if (mode == MONITOR)    status(lvl > 3000 ? "Hearing you!" : "Talk, clap or touch", lvl > 3000 ? GREEN : GREY);
    else if (mode == SPEAKER)    status(noteNow ? "Playing G4" : "Playing C5", YELLOW);
    else {
      uint32_t f = echoFill;
      if (f < (uint32_t)RATE * ECHO_SECONDS) status("Recording... " + String(f * 10 / RATE / 10.0, 1) + "s", ORANGE);
      else status("LIVE: echo after 2s", GREEN);
    }
  }

  if (millis() - lastLog > 500) {
    lastLog = millis();
    Serial.printf("mode=%s mic=%d touch=", MODE_NAME[mode], lvl);
    for (int i = 0; i < 4; i++) Serial.printf("%d%s", (int)touchRead(TOUCH_PINS[i]) - touchBase[i], i < 3 ? "," : "\n");
  }
  delay(30);
}
