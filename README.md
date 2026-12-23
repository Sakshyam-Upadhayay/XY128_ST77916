# XY128_ST77916: driver for the round "GC9A01" display XY1.28YTFT-S7P

**1.28" round 240x240 SPI TFT, sold as GC9A01 but really an ST77916. For Arduino IDE, PlatformIO and ESP-IDF.**

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Does your round "GC9A01" display light up but stay black, whichever library you try?
It may not be a GC9A01 at all. Check the print on the back of the blue board:

```
XY1.28YTFT-S7P
240*240
IC:GC9A01
```

Despite that print, this module contains a **Sitronix ST77916**, set up for 240x240.
GC9A01 drivers cannot start it, and the usual ST77916 drivers are written for 360-line
panels, so they fail too.

This library has the right settings, worked out on the real panel.

- All [Adafruit GFX](https://learn.adafruit.com/adafruit-gfx-graphics-library) drawing, text and font functions
- ESP32 family, STM32, Raspberry Pi Pico, ESP8266 and Arduino Uno/Mega, plus other Arduino boards
- Hardware SPI where the board supports it on your pins, software SPI on any others
- Tests the wiring at start-up and picks the fastest reliable SPI speed
- `PanelCheck` example that tells you which chip your module really has

## Install

**Arduino IDE:** open the Library Manager, search for `GC9A01` or `XY128` and install
**XY128_ST77916**. If it is not listed yet, use *Code > Download ZIP* on this page, then
*Sketch > Include Library > Add .ZIP Library*, and install *Adafruit GFX Library* as well.

**PlatformIO:** add this to `platformio.ini`:

```ini
lib_deps = https://github.com/Sakshyam-Upadhayay/XY128_ST77916.git
```

**ESP-IDF:** use the native component in [`esp-idf/xy128_st77916`](esp-idf/xy128_st77916).

## Wiring

`SCL` and `SDA` on the module are SPI clock and data, not I2C.

| Display | ESP32-S3 | ESP32 | ESP32-C3 | ESP32-C5 | ESP32-C6 | STM32 | Pico / Pico 2 | ESP8266 | Uno / Nano* |
|---|---|---|---|---|---|---|---|---|---|
| VCC | 3V3 | 3V3 | 3V3 | 3V3 | 3V3 | 3V3 | 3V3 | 3V3 | 3V3 |
| GND | GND | GND | GND | GND | GND | GND | GND | GND | GND |
| SCL | 12 | 18 | 4 | 10 | 6 | PA5 | GP18 | D5 | 13 |
| SDA | 11 | 23 | 6 | 8 | 7 | PA7 | GP19 | D7 | 11 |
| DC | 9 | 2 | 3 | 9 | 19 | PB0 | GP20 | D1 | 9 |
| CS | 10 | 15 | 7 | 6 | 18 | PA4 | GP17 | D8 | 10 |
| RST | 8 | 4 | 10 | 4 | 20 | PB1 | GP21 | D2 | 8 |

\* 5 V boards need a level shifter on all five signals. The display's inputs are 3.3 V.

These are the defaults in [`XY128_Pins.h`](src/XY128_Pins.h). You can use other pins; just
pass them in. Avoid the board's MISO pin for DC, CS and RST.
The module's print says CS and RST may be left unconnected, but this library needs RST. The backlight has no pin and
is always on.

Schematic of the module: [docs/schematic.pdf](docs/schematic.pdf). It follows the seller's drawing, so
part numbers differ from the print on the XY1.28YTFT-S7P board (the CS pull-down is R8 in the
drawing and R7 on the board).

## Use

```cpp
#include <XY128_ST77916.h>

XY128_ST77916 lcd(12, 11, 10, 9, 8);  // SCL, SDA, CS, DC, RST

void setup() {
  lcd.begin();
  lcd.fillScreen(0x0000);
  lcd.setTextColor(0xFFFF);
  lcd.setTextSize(3);
  lcd.setCursor(75, 110);
  lcd.print("Hello");
}

void loop() {}
```

| Function | What it does |
|---|---|
| `begin()` | Starts the display and finds the best SPI speed. `begin(10000000)` sets a fixed speed. Returns `true` if the chip answered with the expected ID. |
| `pushImage(x, y, w, h, pixels)` | Sends a block of RGB565 pixels, e.g. a `GFXcanvas16` buffer. The fast way to animate. |
| `setRotation(0..3)` | Turns the picture in steps of 90 degrees. |
| `setSpeed(hz)`, `speed()` | Changes or reads the SPI speed. |
| `sleep(true)` | Switches the picture off and saves power. The backlight stays on. |
| `readId()` | Reads the chip ID: `0x7F7F7F` on this panel. |
| `usesHardwareSPI()` | `false` means software SPI, which is slow. Move SCL and SDA to SPI pins. |

Everything else comes from Adafruit GFX: `drawLine`, `fillCircle`, `print`, `setFont` and so on.

To use a second SPI port, for example when an SD card is on the first one, pass it last:
`XY128_ST77916 lcd(12, 11, 10, 9, 8, &mySPI);` (ESP32 and STM32).

## Status

| | |
|---|---|
| Panel settings | Confirmed on a real display with an ESP32-S3 |
| Compiles for | ESP32, S2, S3, C3, C5, C6, H2; STM32 F1, F4, G0, H7; Pico (RP2040), Pico 2 (RP2350); ESP8266; Uno, Mega |
| Not yet tried on hardware | Every board except the ESP32-S3, and rotations 1 to 3 |
| Should work | Other boards with a standard Arduino SPI library (SAMD, Uno R4, Teensy, nRF52, ...) |

If you run it on another board, please [open an issue](https://github.com/Sakshyam-Upadhayay/XY128_ST77916/issues)
and say how it went.

## Troubleshooting

- **I have a real GC9A01:** use a GC9A01 library, such as Adafruit_GC9A01A. This one is only for
  the ST77916 version.
- **Black screen, backlight on:** run the `PanelCheck` example. It reads the chip's ID and
  tells you whether this is the right library.
- **Noise or wrong pixels:** use shorter wires or a fixed lower speed, e.g. `lcd.begin(4000000)`.
- **STM32H7 does not compile:** Adafruit GFX 2.0.1 has a problem on that series. Use
  `adafruit/Adafruit GFX Library @ 1.12.1`.

How the chip was identified and what the settings mean: [docs/technical-notes.md](docs/technical-notes.md).

## Author and licence

Made by **Sakshyam Upadhayay** ([@Sakshyam-Upadhayay](https://github.com/Sakshyam-Upadhayay)). MIT licence.

The panel settings started from the 1.5" ST77916 table in
[Arduino_GFX](https://github.com/moononournation/Arduino_GFX), which is under the BSD licence
in [LICENSE-Arduino_GFX.txt](LICENSE-Arduino_GFX.txt).
