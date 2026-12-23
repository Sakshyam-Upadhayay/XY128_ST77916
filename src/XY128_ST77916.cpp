#include "XY128_ST77916.h"

#if defined(__AVR__) || defined(ESP8266)
#define XY128_ROM PROGMEM
#define ROM_BYTE(p) pgm_read_byte(p)
#else
#define ROM_BYTE(p) (*(p))
#endif
#include "panel_init.h"

#if defined(ARDUINO_ARCH_STM32) && defined(STM32_CORE_VERSION)
#define XY128_STM32DUINO
#include <PeripheralPins.h>
#include <pinmap.h>
#elif defined(ARDUINO_ARCH_RP2040) && !defined(ARDUINO_ARCH_MBED)
#define XY128_PICO
#endif

static const uint32_t SAFE_HZ = 4000000;  // confirmed on the real panel

#ifdef __AVR__
static const uint8_t CHUNK = 32;  // pixels sent at once; saves RAM
#else
static const uint8_t CHUNK = 64;
#endif

XY128_ST77916::XY128_ST77916(int cs, int dc, int rst) : XY128_ST77916(SCK, MOSI, cs, dc, rst) {}

XY128_ST77916::XY128_ST77916(int scl, int sda, int cs, int dc, int rst, SPIClass *bus)
    : Adafruit_GFX(240, 240), _scl(scl), _sda(sda), _cs(cs), _dc(dc), _rst(rst), _bus(bus) {}

// ----------------------------------------------------------------- start-up

bool XY128_ST77916::begin(uint32_t hz) {
  _hw = setupBus();
  controlPins();
  select(false);
  hardReset();

  bool known = readId() == 0x7F7F7F;
  _hz = hz ? hz : (known ? findSpeed() : SAFE_HZ);

  const uint8_t *t = XY128_INIT;
  for (;;) {
    uint8_t cmd = ROM_BYTE(t), n = ROM_BYTE(t + 1);
    t += 2;
    if (cmd == 0x00 && n == 0xFF) break;
    bool wait = n & XY128_WAIT;
    n &= ~XY128_WAIT;
    uint8_t data[16];
    for (uint8_t i = 0; i < n; i++) data[i] = ROM_BYTE(t++);
    command(cmd, data, n);
    if (wait) delay(ROM_BYTE(t++));
  }
  uint8_t rgb565 = 0x55;
  command(0x3A, &rgb565, 1);
  setRotation(rotation);
  delay(30);
  fillScreen(0x0000);  // clear the memory before the picture is switched on
  command(0x29);
  delay(20);
  return known;
}

void XY128_ST77916::hardReset() {
  digitalWrite(_rst, HIGH);
  delay(10);
  digitalWrite(_rst, LOW);
  delay(50);
  digitalWrite(_rst, HIGH);
  delay(150);
}

// The board has 1k in series with each signal, which limits the speed. Write
// test values at each speed, read them back slowly, and keep one step below
// the fastest that never fails.
uint32_t XY128_ST77916::findSpeed() {
  if (!_hw) return SAFE_HZ;
  static const uint32_t steps[] = {4000000, 8000000, 10000000, 16000000, 20000000, 26666666, 40000000, 80000000};
  static const uint8_t values[] = {0xA8, 0x54, 0xFC, 0x00, 0x90, 0x6C, 0x28, 0xD4};
  int best = -1;
  for (uint8_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
    _hz = steps[i];
    bool ok = true;
    for (uint8_t round = 0; ok && round < 5; round++)
      for (uint8_t v : values) {
        command(0x36, &v, 1);
        if (readRegister(0x0B) != v) {
          ok = false;
          break;
        }
      }
    if (!ok) break;
    best = i;
  }
  hardReset();  // a failed burst may have left junk in other registers
  uint32_t hz = best < 1 ? SAFE_HZ : steps[best - 1];
#ifdef __AVR__
  if (hz > F_CPU / 2) hz = F_CPU / 2;
#endif
  return hz;
}

void XY128_ST77916::setRotation(uint8_t r) {
  static const uint8_t madctl[4] = {0x00, 0x60, 0xC0, 0xA0};
  Adafruit_GFX::setRotation(r);
  command(0x36, &madctl[rotation], 1);
}

// This is an IPS panel, so its normal state is "inverted" in the chip's terms.
void XY128_ST77916::invertDisplay(bool on) { command(on ? 0x20 : 0x21); }

void XY128_ST77916::sleep(bool on) {
  if (on) command(0x28);
  command(on ? 0x10 : 0x11);
  delay(120);
  if (!on) command(0x29);
}

// ----------------------------------------------------------------- SPI pins

// Points the SPI port at our pins. Returns false if this board has no hardware
// SPI on them; the driver then toggles the pins itself.
bool XY128_ST77916::setupBus() {
#if defined(ESP32)
  if (!_bus) _bus = &SPI;
  return true;

#elif defined(XY128_STM32DUINO)
  if (!_bus) _bus = &SPI;
  PinName mosi = digitalPinToPinName(_sda), sck = digitalPinToPinName(_scl);
  void *port = (void *)pinmap_peripheral(mosi, PinMap_SPI_MOSI);
  if (!port || port != (void *)pinmap_peripheral(sck, PinMap_SPI_SCLK)) return false;
  // The STM32 core will not start SPI without a MISO pin on the same port, so
  // give it one that the display is not using.
  for (const PinMap *m = PinMap_SPI_MISO; m->pin != NC; m++) {
    if (m->peripheral != port) continue;
    if (_cs >= 0 && m->pin == digitalPinToPinName(_cs)) continue;
    if (m->pin == digitalPinToPinName(_dc) || m->pin == digitalPinToPinName(_rst)) continue;
    _bus->setMOSI(mosi);
    _bus->setMISO(m->pin);
    _bus->setSCLK(sck);
    return true;
  }
  return false;

#elif defined(XY128_PICO)
  // SCK is on GPIO 2, 6, 10 ... and MOSI on 3, 7, 11 ...; each group of eight
  // GPIOs belongs to SPI and SPI1 in turn.
  if (_scl % 4 != 2 || _sda % 4 != 3 || (_scl / 8 - _sda / 8) % 2) return false;
  bool second = (_scl / 8) % 2;
  SPIClassRP2040 *port = second ? &SPI1 : &SPI;
  for (int miso = second ? 8 : 16; miso != (second ? 16 : 24); miso += 4) {
    if (miso == _cs || miso == _dc || miso == _rst) continue;
    port->end();
    port->setSCK(_scl);
    port->setTX(_sda);
    port->setRX(miso);
    _bus = port;
    return true;
  }
  return false;

#else
  if (_bus) return true;
  _bus = &SPI;
  return _scl == (int)SCK && _sda == (int)MOSI;
#endif
}

void XY128_ST77916::controlPins() {
  if (_cs >= 0) pinMode(_cs, OUTPUT);
  pinMode(_dc, OUTPUT);
  pinMode(_rst, OUTPUT);
}

void XY128_ST77916::busOn() {
  if (!_hw) return;
#if defined(ESP32)
  _bus->begin(_scl, -1, _sda, -1);
#else
  _bus->begin();
#endif
}

void XY128_ST77916::busOff() {
  if (_hw) _bus->end();
  pinMode(_scl, OUTPUT);
  digitalWrite(_scl, LOW);
  pinMode(_sda, OUTPUT);
}

void XY128_ST77916::select(bool on) {
  if (_cs >= 0) digitalWrite(_cs, on ? LOW : HIGH);
}

// ----------------------------------------------------------------- writing

void XY128_ST77916::beginWrite() {
  if (_hw) _bus->beginTransaction(SPISettings(_hz, MSBFIRST, SPI_MODE0));
  select(true);
}

void XY128_ST77916::endWrite() {
  select(false);
  if (_hw) _bus->endTransaction();
}

void XY128_ST77916::writeByte(uint8_t v) {
  if (_hw) {
    _bus->transfer(v);
    return;
  }
  for (uint8_t m = 0x80; m; m >>= 1) {
    digitalWrite(_sda, (v & m) ? HIGH : LOW);
    digitalWrite(_scl, HIGH);
    digitalWrite(_scl, LOW);
  }
}

void XY128_ST77916::writeBuffer(uint8_t *buf, size_t n) {
  if (_hw) {
#if defined(ESP32)
    _bus->writeBytes(buf, n);
#else
    _bus->transfer(buf, n);
#endif
    return;
  }
  while (n--) writeByte(*buf++);
}

void XY128_ST77916::send(uint8_t cmd, const uint8_t *data, uint8_t n) {
  digitalWrite(_dc, LOW);
  writeByte(cmd);
  digitalWrite(_dc, HIGH);
  while (n--) writeByte(*data++);
}

void XY128_ST77916::command(uint8_t cmd, const uint8_t *data, uint8_t n) {
  beginWrite();
  send(cmd, data, n);
  endWrite();
}

void XY128_ST77916::window(int16_t x, int16_t y, int16_t w, int16_t h) {
  uint8_t cx[4] = {0, uint8_t(x), 0, uint8_t(x + w - 1)};
  uint8_t cy[4] = {0, uint8_t(y), 0, uint8_t(y + h - 1)};
  send(0x2A, cx, 4);
  send(0x2B, cy, 4);
  send(0x2C, nullptr, 0);
}

void XY128_ST77916::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  if (w < 0) { x += w + 1; w = -w; }
  if (h < 0) { y += h + 1; h = -h; }
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (w > _width - x) w = _width - x;
  if (h > _height - y) h = _height - y;
  if (w <= 0 || h <= 0) return;

  uint8_t buf[CHUNK * 2];
  uint32_t left = uint32_t(w) * h;
  beginWrite();
  window(x, y, w, h);
  while (left) {
    uint8_t n = left < CHUNK ? left : CHUNK;
    for (uint8_t i = 0; i < n; i++) {  // refilled each time: transfer() overwrites it
      buf[i * 2] = c >> 8;
      buf[i * 2 + 1] = c;
    }
    writeBuffer(buf, n * 2);
    left -= n;
  }
  endWrite();
}

void XY128_ST77916::pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *px) {
  // Part of the picture that is on the screen
  int16_t left = x < 0 ? -x : 0, top = y < 0 ? -y : 0;
  int16_t cols = (w > _width - x ? _width - x : w) - left;
  int16_t rows = (h > _height - y ? _height - y : h) - top;
  if (cols <= 0 || rows <= 0) return;

  beginWrite();
  window(x + left, y + top, cols, rows);
  for (int16_t r = 0; r < rows; r++) {
    const uint16_t *p = px + int32_t(top + r) * w + left;
#if defined(ESP32)
    _bus->writePixels(p, cols * 2);  // sends each pixel high byte first
#else
    uint8_t buf[CHUNK * 2];
    for (int16_t todo = cols; todo > 0;) {
      uint8_t n = todo < CHUNK ? todo : CHUNK;
      for (uint8_t i = 0; i < n; i++, p++) {
        buf[i * 2] = *p >> 8;
        buf[i * 2 + 1] = *p;
      }
      writeBuffer(buf, n * 2);
      todo -= n;
    }
#endif
  }
  endWrite();
}

// ----------------------------------------------------------------- reading

uint32_t XY128_ST77916::readId() { return readSlow(0x04, 1, 24); }
uint8_t XY128_ST77916::readRegister(uint8_t cmd) { return readSlow(cmd, 0, 8); }

// SDA works in both directions, so registers can be read by toggling the pins.
uint32_t XY128_ST77916::readSlow(uint8_t cmd, uint8_t dummy, uint8_t bits) {
  busOff();
  select(true);
  digitalWrite(_dc, LOW);
  delayMicroseconds(5);
  for (uint8_t m = 0x80; m; m >>= 1) {
    digitalWrite(_scl, LOW);
    digitalWrite(_sda, (cmd & m) ? HIGH : LOW);
    delayMicroseconds(3);
    digitalWrite(_scl, HIGH);
    delayMicroseconds(3);
  }
  pinMode(_sda, INPUT_PULLUP);
  digitalWrite(_dc, HIGH);
  uint32_t v = 0;
  for (uint8_t i = 0; i < dummy + bits; i++) {
    digitalWrite(_scl, LOW);
    delayMicroseconds(3);
    if (i >= dummy) v = (v << 1) | (digitalRead(_sda) ? 1 : 0);
    digitalWrite(_scl, HIGH);
    delayMicroseconds(3);
  }
  digitalWrite(_scl, LOW);
  select(false);
  pinMode(_sda, OUTPUT);
  busOn();
  return v;
}
