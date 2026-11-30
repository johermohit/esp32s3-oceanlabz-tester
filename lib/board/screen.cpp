// Screen driver for the 1.8" TFT on the OceanLabz expansion board.
// Uses slow "software SPI" (plain pin toggling): simple and reliable on this board's pins.
//   A = QDTech / Samsung S6D02A1. Init sequence from Adafruit_QDTech by Gilchrist
//       (https://github.com/zigwart/Adafruit_QDTech), based on Adafruit's ST7735 library, MIT license.
//   B/C/D = Sitronix ST7735 (Adafruit library), black / green / red tab.
#include "screen.h"
#include <Arduino.h>
#include <Adafruit_ST7735.h>
#include "soc/soc.h"
#include "soc/usb_serial_jtag_reg.h"
#include "soc/gpio_struct.h"
#include "board.h"

using namespace pins;

static void bb(uint8_t b) {
  for (int i = 7; i >= 0; i--) { digitalWrite(TFT_MOSI, (b >> i) & 1); digitalWrite(TFT_SCLK, HIGH); digitalWrite(TFT_SCLK, LOW); }
}
static void wc(uint8_t c) { digitalWrite(TFT_DC, LOW);  digitalWrite(TFT_CS, LOW); bb(c); digitalWrite(TFT_CS, HIGH); }
static void wd(uint8_t d) { digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW); bb(d); digitalWrite(TFT_CS, HIGH); }

static const uint8_t QD_INIT[] = {
    29,
    0xf0, 2, 0x5a, 0x5a, 0xfc, 2, 0x5a, 0x5a, 0x26, 1, 0x01,
    0xfa, 15, 0x02, 0x1f, 0x00, 0x10, 0x22, 0x30, 0x38, 0x3A, 0x3A, 0x3A, 0x3A, 0x3A, 0x3d, 0x02, 0x01,
    0xfb, 15, 0x21, 0x00, 0x02, 0x04, 0x07, 0x0a, 0x0b, 0x0c, 0x0c, 0x16, 0x1e, 0x30, 0x3f, 0x01, 0x02,
    0xfd, 11, 0x00, 0x00, 0x00, 0x17, 0x10, 0x00, 0x01, 0x01, 0x00, 0x1f, 0x1f,
    0xf4, 15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x07, 0x00, 0x3C, 0x36, 0x00, 0x3C, 0x36, 0x00,
    0xf5, 13, 0x00, 0x70, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6d, 0x66, 0x06,
    0xf6, 11, 0x02, 0x00, 0x3f, 0x00, 0x00, 0x00, 0x02, 0x00, 0x06, 0x01, 0x00,
    0xf2, 17, 0x00, 0x01, 0x03, 0x08, 0x08, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x04, 0x08, 0x08,
    0xf8, 1, 0x11, 0xf7, 4, 0xc8, 0x20, 0x00, 0x00, 0xf3, 2, 0x00, 0x00,
    0x11, 0x80, 50,
    0xf3, 2 + 0x80, 0x00, 0x01, 50, 0xf3, 2 + 0x80, 0x00, 0x03, 50, 0xf3, 2 + 0x80, 0x00, 0x07, 50, 0xf3, 2 + 0x80, 0x00, 0x0f, 50,
    0xf4, 15 + 0x80, 0x00, 0x04, 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x07, 0x00, 0x3C, 0x36, 0x00, 0x3C, 0x36, 0x00, 50,
    0xf3, 2 + 0x80, 0x00, 0x1f, 50, 0xf3, 2 + 0x80, 0x00, 0x7f, 50, 0xf3, 2 + 0x80, 0x00, 0xff, 50,
    0xfd, 11, 0x00, 0x00, 0x00, 0x17, 0x10, 0x00, 0x00, 0x01, 0x00, 0x16, 0x16,
    0xf4, 15, 0x00, 0x09, 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x07, 0x00, 0x3C, 0x36, 0x00, 0x3C, 0x36, 0x00,
    0x36, 1, 0x08, 0x35, 1, 0x00, 0x3a, 1 + 0x80, 0x05, 150, 0x29, 0, 0x2c, 0};

class QDTech : public Adafruit_GFX {
 public:
  QDTech() : Adafruit_GFX(128, 160) {}
  void begin() {
    for (int p : {TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST}) pinMode(p, OUTPUT);
    digitalWrite(TFT_CS, HIGH); digitalWrite(TFT_SCLK, LOW);
    digitalWrite(TFT_RST, HIGH); delay(100); digitalWrite(TFT_RST, LOW); delay(100); digitalWrite(TFT_RST, HIGH); delay(200);
    const uint8_t* a = QD_INIT; uint8_t n = *a++;
    while (n--) {
      wc(*a++); uint8_t na = *a++; uint8_t ms = na & 0x80; na &= 0x7F;
      while (na--) wd(*a++);
      if (ms) { uint16_t d = *a++; delay(d == 255 ? 500 : d); }
    }
    wc(0x36); wd(0xC8);  // portrait, as in the original library
  }
  void win(int x0, int y0, int x1, int y1) { wc(0x2A); wd(0); wd(x0); wd(0); wd(x1); wc(0x2B); wd(0); wd(y0); wd(0); wd(y1); wc(0x2C); }
  void drawPixel(int16_t x, int16_t y, uint16_t c) override {
    if (x < 0 || y < 0 || x >= 128 || y >= 160) return;
    win(x, y, x, y); wd(c >> 8); wd(c);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 128) w = 128 - x;
    if (y + h > 160) h = 160 - y;
    if (w <= 0 || h <= 0) return;
    win(x, y, x + w - 1, y + h - 1);
    digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
    for (int32_t i = (int32_t)w * h; i > 0; i--) { bb(c >> 8); bb(c); }
    digitalWrite(TFT_CS, HIGH);
  }
  void fillScreen(uint16_t c) override { fillRect(0, 0, 128, 160, c); }
};

// Fast pin writes for big image transfers (about 10x faster than digitalWrite).
static inline void fastPin(int pin, bool v) {
  if (pin < 32) { if (v) GPIO.out_w1ts = 1u << pin; else GPIO.out_w1tc = 1u << pin; }
  else          { if (v) GPIO.out1_w1ts.val = 1u << (pin - 32); else GPIO.out1_w1tc.val = 1u << (pin - 32); }
}
static inline void fastByte(uint8_t b) {
  for (int i = 7; i >= 0; i--) {
    fastPin(TFT_MOSI, (b >> i) & 1);
    fastPin(TFT_SCLK, 1);
    __asm__ __volatile__("nop; nop; nop; nop; nop; nop; nop; nop;");   // keep the clock under ~10 MHz
    fastPin(TFT_SCLK, 0);
  }
}

static QDTech qd;
static char active = 'A';
static Adafruit_ST7735 st(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);  // software SPI on the same pins

Adafruit_GFX& screenBegin(char driver) {
  // GPIO19/20 are the ESP32-S3's native USB pins. Free them so they can drive the screen's backlight and reset.
  CLEAR_PERI_REG_MASK(USB_SERIAL_JTAG_CONF0_REG, USB_SERIAL_JTAG_USB_PAD_ENABLE);
  pinMode(TFT_BL, OUTPUT); digitalWrite(TFT_BL, HIGH);
  active = driver;
  switch (driver) {
    case 'B': st.initR(INITR_BLACKTAB); return st;
    case 'C': st.initR(INITR_GREENTAB); return st;
    case 'D': st.initR(INITR_REDTAB);   return st;
    default:  qd.begin();               return qd;
  }
}

void screenPushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* px) {
  if (active == 'B' || active == 'C' || active == 'D') {
    st.startWrite();
    st.setAddrWindow(x, y, w, h);
    st.writePixels((uint16_t*)px, (uint32_t)w * h, true, true);   // big-endian pixels
    st.endWrite();
    return;
  }
  qd.win(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
  for (int32_t i = (int32_t)w * h * 2; i > 0; i--) fastByte(*px++);
  digitalWrite(TFT_CS, HIGH);
}
