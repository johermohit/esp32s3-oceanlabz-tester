# Board schematic and confirmed pin map

There is **no official schematic** for this kit. Neither OceanLabz nor the DevKit seller publishes one.
This file lists only what we have **seen on the boards** or **tested**, and says where each fact comes from.

| Mark | Meaning |
|---|---|
| **TESTED** | Printed on the board and proven working with our code |
| **PRINTED** | Printed on the board (silkscreen), not yet proven with our code |
| **GUIDE** | Only from OceanLabz's guide (https://oceanlabz.com/posts/esp32-s3-expansion), not printed, not tested |
| **SELLER** | From the DevKit seller's page or photos (TechShopBD) |

## The kit

| Part | What it is | Source |
|---|---|---|
| Expansion board | OceanLabz AI ESP32-S3 Expansion Board **v1.2**, 7-22 V barrel jack, screen/OLED/mic/amp sockets, GPIO headers | PRINTED |
| DevKit | ESP32-S3-WROOM-1 **N16R8** CAM board (16 MB flash, 8 MB PSRAM), board code V1695, microSD slot on the back | SELLER, PRINTED |
| Camera | **OV3660** (3 MP) on the DevKit's ribbon connector | PRINTED (ribbon), TESTED (`camera_check` picture) |
| Screen | 1.8" 128 x 160 SPI TFT, QDTech-style module with SD slot and solder jumper J1 | PRINTED, TESTED |
| Mic | INMP441 I2S microphone module | PRINTED (socket labels), TESTED (megaphone) |
| Amp | MAX98357A I2S amplifier, 4-8 ohm 3 W speaker | PRINTED, TESTED (megaphone) |

## Block diagram

```
                 USB-UART port (CH343, VID 1A86:55D3)  <-- program + serial monitor here
                 USB-OTG  port (native USB, GPIO19/20)  <-- do NOT use (shared with screen BL/RST)
                          |
   +----------------------+-----------------------------+
   |  ESP32-S3-WROOM-1 N16R8 DevKit (sits in the        |
   |  expansion board: ONE EMPTY HOLE at both ends,     |
   |  on both sides)                                    |
   +--+------+------+------+------+------+-------------+
      |      |      |      |      |      |
      |      |      |      |      |      +-- GPIO48 -> RGB LED on DevKit (SELLER)
      |      |      |      |      +--------- GPIO0  -> BOOT button
      |      |      |      |
      |      |      |      +-- I2S port 1 --> MAX98357A amp  --> speaker
      |      |      |             DIN=41  BCLK=14  LRC=46            (TESTED)
      |      |      |
      |      |      +-- I2S port 0 <-- INMP441 mic
      |      |                SD=42  WS=1  SCK=2                     (TESTED)
      |      |
      |      +-- software SPI --> 1.8" TFT screen
      |               RST=20 CS=3 DC=47 DIN=21 CLK=45 BL=19          (TESTED)
      |               OLED socket shares 21/45 (SDA/SCL)             (PRINTED)
      |
      +-- camera bus (DevKit ribbon) <-- OV3660
               XCLK=15 SDA=4 SCL=5 VSYNC=6 HREF=7 PCLK=13
               D0..D7 = 11 9 8 10 12 18 17 16                       (TESTED)
```

## Pin map

### Screen socket (top to bottom, as printed next to the socket) - TESTED

| Socket pos | Printed label | Screen module pin | GPIO |
|---|---|---|---|
| 1 | IO20/TFT_RST | 1 RST | **20** |
| 2 | IO3 | 2 CS | **3** |
| 3 | IO47 | 3 D/C | **47** |
| 4 | IO21 | 4 DIN (MOSI) | **21** |
| 5 | IO45 | 5 CLK | **45** |
| 6 | + | 6 VCC | power |
| 7 | IO19/TFT_BL | 7 BL | **19** |
| 8 | GND | 8 GND | ground |

- **BL / RST jumpers** (yellow caps, next to "IO19/TFT_BL" and "IO20/TFT_RST"): caps on the **3V3** side = backlight always on, reset held high (how the kit ships, and how it works). Caps on the IO side = GPIO19/20 control them. PRINTED, TESTED.
- Screen driver: **A = QDTech / Samsung S6D02A1** (the code default). TESTED: every program draws correctly with it.

### OLED socket - PRINTED
`GND, 3V3, SCL = IO45, SDA = IO21`. Shares pins with the screen: use one or the other.

### Amp socket (top to bottom) - TESTED (megaphone mode in `full_test` played sound)

| Printed label | MAX98357A pin | GPIO |
|---|---|---|
| + | VIN | power |
| GND | GND | ground |
| NC | SD (shutdown, left unconnected = amp on) | - |
| GAIN | GAIN | - |
| IO41 | DIN | **41** |
| IO14 | BCLK | **14** |
| IO46 | LRC | **46** |

### Mic socket - TESTED (megaphone mode in `full_test` played the mic back)
The socket prints only signal names (L/R, WS, SCK, SD, VDD, GND), no GPIO numbers.
From the guide, now proven working: **SD = 42, WS = 1, SCK = 2**. L/R is tied to GND (left channel). Mount the mic so its SD/VDD/GND row matches the board's SD/V/G marks.
Note: GPIO2 also drives the **IO2 LED** on the DevKit (SELLER photo), so that LED flickers while the mic runs. Harmless.

### Camera (DevKit ribbon) - TESTED
OV3660, ESP32-S3-EYE pin map: XCLK 15, SIOD(SDA) 4, SIOC(SCL) 5, VSYNC 6, HREF 7, PCLK 13, D0-D7 = 11, 9, 8, 10, 12, 18, 17, 16. No PWDN/RESET pins.
`camera_check` read the chip and showed a picture. The OV3660 runs warm; that is normal for it.

### DevKit facts - SELLER / PRINTED
- Back legend: `~` = camera pin, `≈` = SD card pin, `*` = PSRAM pin (marks next to the pin numbers).
- LEDs: ON, TX, RX, **IO2** (single LED on GPIO2), **48** (RGB LED on GPIO48).
- Buttons: BOOT (GPIO0), EN/RST.
- GPIO35, 36, 37 = PSRAM (marked `*` on the DevKit and PSRAM on the expansion board). Never use.
- GPIO38, 39, 40 = microSD slot on the back of the DevKit (marked on the DevKit next to the pin numbers).
- GPIO43/44 = UART TX/RX = the serial monitor through the USB-UART port.

### Fitting and power - TESTED
- DevKit has 20 pins per side, the expansion board 22 holes: leave **one empty hole at both ends on both sides**. Off by one = nothing works.
- Use only the **USB-UART** port with one cable.
- Expansion board has a **VCC RAIL JUMPER (3V3 / 5V)**: it sets the voltage on the "VCC RAIL" row of the GPIO headers (PRINTED; what else it feeds is not confirmed). On this kit the cap is on the **3V3** side.
- Screen module solder jumper **J1**: open = VCC needs 5 V, shorted = 3.3 V. In this kit the screen works as delivered.

## Free pins

Short version for everyday use: [FREE_PINS.md](FREE_PINS.md).

Every GPIO the DevKit brings out, and who uses it:

| GPIO | Used by | Free? |
|---|---|---|
| 0 | BOOT button | Input only (as a button) |
| 1, 2, 42 | Mic | No |
| 3, 19, 20, 21, 45, 47 | Screen (21/45 also OLED) | No |
| 14, 41, 46 | Amp | No |
| 4-13, 15-18 | Camera | **Free when the camera is unplugged** (4-13 are touch pins) |
| 35, 36, 37 | PSRAM | Never |
| 43, 44 | Serial monitor (USB-UART) | Only if you give up the serial monitor |
| **38, 39, 40** | microSD slot on the DevKit (marked on the DevKit, PRINTED) | **Free if the SD card is not used** |
| **48** | RGB LED on the DevKit | **Free as an output**: great as a status light |

**Summary:**
- **With everything running (screen, mic, amp, camera): GPIO38, 39, 40 are free as long as the microSD card is not used, plus GPIO48 for the RGB LED and GPIO0 as a button.**
- **Without the camera:** add GPIO4-13 and 15-18 (14 more pins; 4-13 work as touch pads).

## Still open
