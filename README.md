# OceanLabz ESP32-S3 starter

Ready-to-run programs for the **OceanLabz AI ESP32-S3 Expansion Board** with its 1.8" screen, microphone and speaker.
Open this folder in VS Code, pick a program, press Upload. That's it.

## What's in here

| Program | What it does |
|---|---|
| `full_test` | **Everything on one screen:** mic level, touch pads (GPIO4-7), speaker test, and a megaphone that plays the mic back 2 seconds later. Press **BOOT** to switch mode. |
| `pot_synth` | Turn a 10k pot on GPIO4 to change the pitch of a tone; the screen shows the note. Camera unplugged. |
| `camera_check` | Short, safe camera test: reads the camera chip, takes 3 pictures, shows one, then switches the camera off. **Run this before `camera_mic`.** |
| `camera_live` | Live camera on the whole screen. Press **BOOT** to switch between wide and rotated views. |
| `camera_stream` | Sends the camera picture and mic level to your Mac over the USB cable. See **Watch the camera on your Mac** below. |
| `camera_mic` | Camera picture on the top half, a mic ring on the bottom. Make noise: the picture tints red, glitches, then inverts. |
| `board_check` | Tests the screen. Shows red, green, blue, then a big letter (A, B, C, D) for each screen driver. **Run this first.** |
| `hello_screen` | Writes "Hello!" and a counter on the screen. The simplest program to start editing. |
| `mic_meter` | A sound level bar on the screen. Clap, sing or play near the mic. |
| `speaker_tone` | Plays a C major scale and a short tune through the speaker, with the note name on screen. |

## One-time setup (about 10 minutes)

1. **Install PlatformIO in VS Code.** Open this folder in VS Code. A pop-up suggests installing **PlatformIO IDE**. Click Install. (Or: Extensions panel, search "PlatformIO IDE", Install.) Restart VS Code when it asks.
2. **Wait for PlatformIO to finish.** The first time, it downloads the ESP32 tools. The little ant icon appears in the left bar when it is ready.

## Put the hardware together

1. **Seat the ESP32 board correctly.** The expansion board has 22 holes per side; the ESP32 board has 20 pins per side. Leave **one empty hole at both ends, on both sides**. If it is pushed to one end, every pin is off by one and nothing works.
2. **Screen:** plug it into the screen socket. Leave the OLED socket empty (they share pins).
3. **Jumpers** next to "IO19/TFT_BL" and "IO20/TFT_RST": leave the yellow caps on the **3V3** side.
4. **USB:** use **one** cable, in the ESP32 board's **UART** port (the one your Mac sees as `usbmodem...` / "USB Single Serial"). Do not use the other port.

## Run a program

1. In the bottom blue bar, click the **env:** button and pick a program, for example `env:board_check`.
2. Click the **→ (Upload)** arrow in the bottom bar. Wait for `SUCCESS`.
3. Optional: click the **plug icon (Serial Monitor)** to see what the board prints.

**First time:** run `board_check`, see which letter looks right on the screen, then open `lib/board/screen.h` and set that letter:
```cpp
#define SCREEN_DRIVER 'A'
```
All the other programs use that setting.

## Watch the camera on your Mac

1. Upload `camera_stream` (camera ribbon plugged in).
2. In the terminal, from this folder:
```bash
~/.platformio/penv/bin/python tools/cam_viewer.py
```
3. Your browser opens with the live picture and a mic bar underneath. Stop with Ctrl+C.

Close the PlatformIO serial monitor first: only one program can use the USB port at a time.

## Touch pads

The screen is not a touch screen. But the ESP32 has touch sensing on GPIO4 to GPIO13, which are on the board's side headers.
Plug a jumper wire into GPIO4, 5, 6 or 7 and touch its metal end: `full_test` shows it. Unplug the camera ribbon first; the camera uses the same pins.

## Troubleshooting

| Problem | Fix |
|---|---|
| Screen stays white | Check the ESP32 board has one empty hole at both ends. Run `board_check` again. |
| Upload fails / "no port" | Use the UART USB port, a data cable (not charge-only). Hold BOOT, tap RST, let go of BOOT, then Upload again. |
| Serial monitor shows nothing | Click the plug icon after uploading; set speed 115200. |
| `mic_meter` stays at 0 | The mic pins may differ on your board. Check the labels printed next to the mic socket and compare with `lib/board/board.h`. |
| Megaphone howls or gets loud | Point the speaker away from the mic, or lower `ECHO_GAIN` in `src/full_test/main.cpp`. |
| No sound from `speaker_tone` | Check the speaker is in the amp's green terminal and the amp is seated. Compare the amp pins with the labels on the board. |

## Using Copilot

Copilot already knows this board: `.github/copilot-instructions.md` tells it the pins and the rules. Good things to ask in Copilot Chat:
- "Make hello_screen show my band name in big red letters."
- "Change speaker_tone to play the notes of [a song]."
- "In mic_meter, make the bar more sensitive."

## Files

- `src/<program>/main.cpp`: one folder per program.
- `lib/board/board.h`: every pin on the board.
- `lib/board/screen.h`: the screen driver letter and colours.
- `docs/SCHEMATIC.md`: the confirmed pin map, block diagram and jumpers.
- `docs/FREE_PINS.md`: **which pins you can use** for your own buttons, sensors and LEDs.
- `platformio.ini`: the list of programs.

The screen driver for letter A is based on [Adafruit_QDTech](https://github.com/zigwart/Adafruit_QDTech) (MIT), which is based on Adafruit's ST7735 library.
