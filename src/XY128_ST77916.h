#pragma once
// Driver for the 1.28" round 240x240 SPI display XY1.28YTFT-S7P. It is sold as
// GC9A01 but contains a Sitronix ST77916. All Adafruit_GFX calls work on it.
// https://github.com/Sakshyam-Upadhayay/XY128_ST77916
#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

class XY128_ST77916 : public Adafruit_GFX {
public:
  // Display on the board's standard SPI pins: SCL to SCK, SDA to MOSI.
  // Pass -1 for cs if it is tied to GND. rst is required.
  XY128_ST77916(int cs, int dc, int rst);

  // Display on pins of your choice. Uses hardware SPI where the board allows it
  // on those pins, otherwise software SPI, which works on any pins but is slow.
  // bus: optional second SPI port, e.g. when SPI is already in use elsewhere.
  XY128_ST77916(int scl, int sda, int cs, int dc, int rst, SPIClass *bus = nullptr);

  // hz = 0 finds the fastest reliable speed. Returns true if the chip answered
  // with its expected ID; the display is started either way.
  bool begin(uint32_t hz = 0);
  uint32_t speed() const { return _hz; }  // requested clock; the board may round it down
  void setSpeed(uint32_t hz) { _hz = hz; }
  bool usesHardwareSPI() const { return _hw; }
  uint32_t readId();                      // 0x7F7F7F on this panel
  uint8_t readRegister(uint8_t command);  // one byte, e.g. 0x0A = power mode

  void setRotation(uint8_t r) override;
  void invertDisplay(bool on) override;
  void sleep(bool on);  // picture off, low power; the backlight stays on

  static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
  }

  // Fast full-colour block from RAM, e.g. a GFXcanvas16 buffer.
  void pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *px);
  using Adafruit_GFX::drawRGBBitmap;
  void drawRGBBitmap(int16_t x, int16_t y, uint16_t *px, int16_t w, int16_t h) { pushImage(x, y, w, h, px); }

  void drawPixel(int16_t x, int16_t y, uint16_t c) override { fillRect(x, y, 1, 1, c); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override;
  void fillScreen(uint16_t c) override { fillRect(0, 0, _width, _height, c); }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override { fillRect(x, y, 1, h, c); }
  void writePixel(int16_t x, int16_t y, uint16_t c) override { fillRect(x, y, 1, 1, c); }
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override { fillRect(x, y, w, h, c); }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override { fillRect(x, y, w, 1, c); }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override { fillRect(x, y, 1, h, c); }

private:
  int _scl, _sda, _cs, _dc, _rst;  // int, because STM32 pin numbers go above 127
  SPIClass *_bus;
  bool _hw = false;
  uint32_t _hz = 4000000;

  bool setupBus();
  void busOn();
  void busOff();
  void controlPins();
  void hardReset();
  void select(bool on);
  void beginWrite();
  void endWrite();
  void writeByte(uint8_t v);
  void writeBuffer(uint8_t *buf, size_t n);  // may overwrite buf
  void send(uint8_t cmd, const uint8_t *data, uint8_t n);
  void command(uint8_t cmd, const uint8_t *data = nullptr, uint8_t n = 0);
  void window(int16_t x, int16_t y, int16_t w, int16_t h);
  uint32_t readSlow(uint8_t cmd, uint8_t dummy, uint8_t bits);
  uint32_t findSpeed();
};
