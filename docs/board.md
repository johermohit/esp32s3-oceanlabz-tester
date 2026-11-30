# Board notes

**Hardware:** OceanLabz AI ESP32-S3 Expansion Board v1.2, an ESP32-S3-WROOM-1 N16R8 CAM DevKit (16 MB flash, 8 MB PSRAM, two USB-C ports), a 1.8" 128x160 SPI TFT, an INMP441 mic and a MAX98357A amp.

## Pins

| Part | Signal | GPIO | Source |
|---|---|---|---|
| Screen | RST | 20 | Printed next to the screen socket, tested |
| Screen | CS | 3 | Printed, tested |
| Screen | D/C | 47 | Printed, tested |
| Screen | DIN (MOSI) | 21 | Printed, tested |
| Screen | CLK | 45 | Printed, tested |
| Screen | BL (backlight) | 19 | Printed, tested |
| Mic | SD / WS / SCK | 42 / 1 / 2 | OceanLabz guide only (no GPIO numbers printed at the mic socket), not tested yet |
| Speaker amp | LRC / DIN / BCLK | 46 / 41 / 14 | Printed next to the amp socket (+, GND, NC, GAIN, IO41, IO14, IO46) |

Source guide: https://oceanlabz.com/posts/esp32-s3-expansion (Oct 2026). The **older** guide (oceanlabz.in) and the OceanLabz "AI Explorer S3" GitHub repo list **different, wrong pins for this board**: do not use them.

## Things that will bite you

- **Seating:** the DevKit has 20 pins per side, the expansion board 22 holes. Leave one empty hole at both ends of each side.
- **Two USB ports:** program through the **UART** port only. The other (native USB) port uses GPIO19/20, which this board also wires to the screen backlight and reset.
- **BL/RST jumpers:** next to "IO19/TFT_BL" and "IO20/TFT_RST". Caps on the **3V3** side (default) = backlight always on, reset held high. Caps on the IO side = the code controls them.
- **Screen and OLED share pins.** Use one at a time.
- **Do not use** GPIO35, 36, 37 (used by the PSRAM inside the module).
- GPIO43/44 are the serial console (TX/RX). They are free with this pinout, so the serial monitor works while the screen runs.
- The screen module has a solder jumper J1 on its back: open = VCC needs 5 V, shorted = VCC 3.3 V. On this board it works as delivered.

## Screen drivers

The screen controller can be one of two chip families, so `board_check` tries four drivers:
A = QDTech / Samsung S6D02A1, B/C/D = Sitronix ST7735 (black / green / red tab). Set the one that works in `lib/board/screen.h`.
The driver uses software SPI (plain pin toggling): slower than hardware SPI, but simple and reliable.
