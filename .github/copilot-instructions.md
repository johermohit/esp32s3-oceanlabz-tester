# Copilot instructions for this repo

The user is a musician learning electronics, not a programmer. Explain changes in plain words, keep code short and simple, and change as little as needed. Prefer editing an existing program over adding new files.

## Project
- PlatformIO + Arduino framework, ESP32-S3 (`board = esp32-s3-devkitc-1`, 16 MB flash, OPI PSRAM). Do not change the platform version in `platformio.ini`.
- Each program is a folder in `src/` with one `main.cpp`, and an `[env:NAME]` in `platformio.ini` with `build_src_filter = +<NAME/>`. To add a program: add both.
- Shared code is in `lib/board/`: `board.h` (pins), `screen.h` / `screen.cpp` (screen driver and colours).

## Hardware rules (important)
- The full confirmed pin map is in `docs/SCHEMATIC.md`, the free pins in `docs/FREE_PINS.md`. Read it before choosing pins.
- Free pins for new parts: GPIO38, 39, 40 (they also go to the DevKit's microSD slot: never use both); GPIO48 is the DevKit's RGB LED; GPIO4-13 and 15-18 only when the camera is unplugged.
- Always use the pin names from `lib/board/board.h` (`pins::TFT_CS`, `pins::MIC_SD`, ...). Never hard-code other GPIO numbers for the screen, mic or speaker.
- Screen: call `auto& tft = screenBegin();` then use Adafruit_GFX calls (`fillScreen`, `setCursor`, `print`, `fillRect`, `drawLine`...). Size 128 x 160, portrait. Colours are in `screen.h`. Drawing is slow (software SPI): redraw only the parts that change, not the whole screen every frame.
- Do not use hardware SPI or TFT_eSPI for the screen; the driver in `screen.cpp` is the one that works on this board.
- Mic = INMP441 on I2S port 0 (RX). Speaker = MAX98357A on I2S port 1 (TX). Use the legacy `driver/i2s.h` API as in `src/mic_meter` and `src/speaker_tone`.
- Analog input (ADC) only exists on GPIO1-20; 38-40 have no ADC. For pots use GPIO4-10 (ADC1) with the camera unplugged.
- Do not use GPIO35, 36, 37 (PSRAM), or GPIO19/20 for anything except the screen backlight and reset.
- Serial monitor: `Serial` at 115200 on the UART USB port.
- Keep speaker volume low by default (`VOLUME` around 0.05).
