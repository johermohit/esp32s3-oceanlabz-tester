#pragma once
// Pin map for the OceanLabz AI ESP32-S3 Expansion Board v1.2 with an ESP32-S3 N16R8 (CAM) DevKit plugged in.
//
// Screen pins: printed on the board next to the screen socket, and tested working.
// Mic + speaker pins: from OceanLabz's guide (https://oceanlabz.com/posts/esp32-s3-expansion), not tested yet.

namespace pins {
// 1.8" TFT screen (128 x 160)
constexpr int TFT_RST  = 20;  // also native-USB D+ (see docs/board.md)
constexpr int TFT_CS   = 3;
constexpr int TFT_DC   = 47;
constexpr int TFT_MOSI = 21;  // "DIN" on the screen
constexpr int TFT_SCLK = 45;  // "CLK" on the screen
constexpr int TFT_BL   = 19;  // backlight, also native-USB D- (see docs/board.md)

// INMP441 microphone (I2S)
constexpr int MIC_SD  = 42;
constexpr int MIC_WS  = 1;
constexpr int MIC_SCK = 2;

// MAX98357A speaker amplifier (I2S)
constexpr int SPK_LRC  = 46;
constexpr int SPK_DIN  = 41;
constexpr int SPK_BCLK = 14;
}  // namespace pins
