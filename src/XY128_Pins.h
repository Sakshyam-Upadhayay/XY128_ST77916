#pragma once
// Suggested wiring for common boards, used by the examples:
//   XY128_ST77916 lcd(XY128_PINS);
// Any other wiring: XY128_ST77916 lcd(SCL, SDA, CS, DC, RST);
#include <Arduino.h>

//                 SCL   SDA   CS   DC   RST
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32S2
#define XY128_PINS 12,   11,   10,  9,   8
#elif CONFIG_IDF_TARGET_ESP32
#define XY128_PINS 18,   23,   15,  2,   4
#elif CONFIG_IDF_TARGET_ESP32C3
#define XY128_PINS 4,    6,    7,   3,   10
#elif CONFIG_IDF_TARGET_ESP32C5
#define XY128_PINS 10,   8,    6,   9,   4
#elif CONFIG_IDF_TARGET_ESP32C6
#define XY128_PINS 6,    7,    18,  19,  20
#elif defined(ESP8266)
#define XY128_PINS 14,   13,   15,  5,   4    // D5, D7, D8, D1, D2
#elif defined(ARDUINO_ARCH_STM32)
#define XY128_PINS PA5,  PA7,  PA4, PB0, PB1
#elif defined(ARDUINO_ARCH_RP2040) && !defined(ARDUINO_ARDUINO_NANO_RP2040_CONNECT)
#define XY128_PINS 18,   19,   17,  20,  21
#elif defined(PIN_SPI_SCK) && PIN_SPI_SCK == 9  // Arduino MKR
#define XY128_PINS SCK,  MOSI, 7,   6,   5
#else                                           // Uno, Nano, Mega, Teensy, ...
#define XY128_PINS SCK,  MOSI, 10,  9,   8
#endif
