#pragma once
// Pin map for the OceanLabz AI ESP32-S3 Expansion Board v1.2 with an ESP32-S3 N16R8 (CAM) DevKit plugged in.
//
// Screen pins: printed on the board next to the screen socket, and tested working.
// Speaker pins: printed on the board next to the amp socket (+, GND, NC, GAIN, IO41, IO14, IO46), tested working.
// Mic pins: from OceanLabz's guide (not printed at the mic socket), tested working (full_test megaphone).

namespace pins {
// 1.8" TFT screen (128 x 160)
constexpr int TFT_RST  = 20;  // also native-USB D+ (see docs/SCHEMATIC.md)
constexpr int TFT_CS   = 3;
constexpr int TFT_DC   = 47;
constexpr int TFT_MOSI = 21;  // "DIN" on the screen
constexpr int TFT_SCLK = 45;  // "CLK" on the screen
constexpr int TFT_BL   = 19;  // backlight, also native-USB D- (see docs/SCHEMATIC.md)

// INMP441 microphone (I2S)
constexpr int MIC_SD  = 42;
constexpr int MIC_WS  = 1;
constexpr int MIC_SCK = 2;

// MAX98357A speaker amplifier (I2S). Amp socket, top to bottom: +, GND, NC (SD), GAIN, DIN=IO41, BCLK=IO14, LRC=IO46
constexpr int SPK_LRC  = 46;
constexpr int SPK_DIN  = 41;
constexpr int SPK_BCLK = 14;

// Camera on the ESP32-S3 CAM DevKit (yours is an OV3660). ESP32-S3-EYE pinout; confirmed by camera_check (picture OK).
// NOTE: the camera uses GPIO4-13 and 15-18, so those cannot be touch pads while the camera runs.
constexpr int CAM_XCLK = 15, CAM_SIOD = 4, CAM_SIOC = 5, CAM_VSYNC = 6, CAM_HREF = 7, CAM_PCLK = 13;
constexpr int CAM_D0 = 11, CAM_D1 = 9, CAM_D2 = 8, CAM_D3 = 10, CAM_D4 = 12, CAM_D5 = 18, CAM_D6 = 17, CAM_D7 = 16;

// DevKit extras (seller photo): RGB LED on GPIO48, single LED on GPIO2 (shared with MIC_SCK), BOOT button on GPIO0.
constexpr int RGB_LED = 48;
constexpr int BOOT_BUTTON = 0;

// Free for your own parts (see docs/FREE_PINS.md): GPIO38, 39, 40, only while the DevKit's microSD card is not used
// (those three also go to the card slot).
// Also free when the camera is unplugged: GPIO4-13 (touch-capable) and GPIO15-18.
}  // namespace pins
