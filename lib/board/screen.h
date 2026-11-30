#pragma once
#include <Adafruit_GFX.h>

// Which screen driver to use: 'A', 'B', 'C' or 'D'.
// 'A' (QDTech / S6D02A1) is confirmed working on this kit's screen. Only change it for a different screen;
// the "board_check" program shows all four so you can pick.
#ifndef SCREEN_DRIVER
#define SCREEN_DRIVER 'A'
#endif

// Starts the screen and returns it, ready to draw on (128 wide x 160 tall).
//   auto& tft = screenBegin();
//   tft.fillScreen(BLACK); tft.setCursor(10, 10); tft.print("hi");
Adafruit_GFX& screenBegin(char driver = SCREEN_DRIVER);

// Draws a block of pixels fast (for camera images). Pixels are RGB565, 2 bytes each, high byte first
// (the same byte order the camera gives you).
void screenPushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* rgb565);

// Colours (16-bit RGB565)
constexpr uint16_t BLACK = 0x0000, WHITE = 0xFFFF, RED = 0xF800, GREEN = 0x07E0, BLUE = 0x001F,
                   YELLOW = 0xFFE0, CYAN = 0x07FF, MAGENTA = 0xF81F, ORANGE = 0xFD20, GREY = 0x8410;
