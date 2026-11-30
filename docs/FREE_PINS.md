# Free pins: what you can use

For the OceanLabz AI ESP32-S3 Expansion Board v1.2 with the ESP32-S3 N16R8 CAM DevKit.
Full details and sources: [SCHEMATIC.md](SCHEMATIC.md).

## With everything running (screen, mic, speaker, camera)

| GPIO | Use it for |
|---|---|
| **38, 39, 40** | Buttons, knobs, sensors, LEDs, MIDI, **as long as you do not use the microSD card**. The DevKit marks these three as SD card pins (they also go to the card slot on its back). |
| **48** | The RGB LED on the DevKit. Use it as a status light; do not wire anything else to it. |
| **0** | The BOOT button. Read it as an extra button in your programs. |

So with everything running, the only pins with nothing on them are 38, 39, 40, and only while no SD card is in use.

## With the camera unplugged, you also get

| GPIO | Use it for |
|---|---|
| **4 to 13** | 10 pins, all **touch-sensitive**. Plug a jumper wire in and touch its end: drum pads, a mini keyboard. |
| **15, 16, 17, 18** | 4 normal pins. |

## Analog pins (pots, light sensors, anything that gives a voltage)

Only **GPIO1 to GPIO20** can read analog values (ADC). **38, 39, 40 cannot.**
With everything running, all of 1-20 are taken, so for a pot you need to **unplug the camera**. Then:

| GPIO | Analog? | Notes |
|---|---|---|
| **4, 5, 6, 7, 8, 9, 10** | Yes, ADC1 | **Best choice.** Works with Wi-Fi on. |
| 11, 12, 13, 15, 16, 17, 18 | Yes, ADC2 | Does not work while Wi-Fi is on. |

Pot wiring: outer legs to **VCC** (rail jumper on 3V3) and **GND**, middle leg to the GPIO. `analogRead(4)` gives 0 to 4095.
Example program: `pot_synth` (pot on GPIO4 sets the pitch).

## Do not use

| GPIO | Why |
|---|---|
| 35, 36, 37 | Used inside the chip for memory (PSRAM), marked `*` on the DevKit |
| 43, 44 | Serial monitor (only usable if you give up the monitor) |
| 1, 2, 42 | Mic |
| 14, 41, 46 | Speaker amp |
| 3, 19, 20, 21, 45, 47 | Screen (21 and 45 also go to the OLED socket) |

## Where to plug in

- The free pins are on the expansion board's side headers. Each GPIO there has a row of three pins: **GPIO, VCC, GND**, so a sensor plugs straight in.
- The **VCC RAIL JUMPER** (3V3 or 5V) sets the voltage on the VCC row. Keep it on **3V3** unless a part needs 5 V.
- **38, 39, 40 also go to the DevKit's microSD slot** (marked on the DevKit next to the pin numbers). Use them for your own parts, or for the SD card, not both. Leave the card slot empty when you use them.

## In code

The pin names are in `lib/board/board.h`:
```cpp
#include "board.h"
pinMode(38, INPUT_PULLUP);        // a button between GPIO38 and GND
int pressed = digitalRead(38) == LOW;
// pins::RGB_LED (48) and pins::BOOT_BUTTON (0) are named there too
```
