// Flicker-free animation: each frame is drawn in memory, strip by strip, and
// then pushed to the display. Needs about 8 KB of free RAM (not for the Uno).
#include <XY128_Pins.h>
#include <XY128_ST77916.h>

#ifdef __AVR__
#error "SmoothAnimation needs more RAM than AVR boards have. Try TestCard."
#endif

#if defined(ESP32) || defined(ARDUINO_ARCH_RP2040)
const int STRIP_H = 60;  // taller strips are faster but use more RAM
#else
const int STRIP_H = 12;
#endif

XY128_ST77916 lcd(XY128_PINS);
GFXcanvas16 strip(240, STRIP_H);

void centered(const char *text, int16_t y, uint8_t size, uint16_t color) {
  strip.setTextSize(size);
  strip.setTextColor(color);
  strip.setCursor(120 - (int16_t)strlen(text) * 3 * size, y);
  strip.print(text);
}

void setup() {
  lcd.begin();
  strip.setTextWrap(false);
}

void loop() {
  static uint32_t frames = 0, since = millis();
  static unsigned fps = 0;
  uint32_t now = millis();
  float angle = (now % 62832) * 0.002f;
  char seconds[16], rate[16];
  snprintf(seconds, sizeof(seconds), "%lus", (unsigned long)(now / 1000));
  snprintf(rate, sizeof(rate), "%u fps", fps);

  for (int top = 0; top < 240; top += STRIP_H) {
    strip.fillScreen(0x0000);
    strip.drawCircle(120, 120 - top, 118, 0x4208);
    for (int i = 0; i < 24; i++) {  // a comet with a fading tail
      float a = angle - i * 0.07f;
      strip.fillCircle(120 + cosf(a) * 96, 120 + sinf(a) * 96 - top, 9 - i / 3,
                       lcd.color565(0, 255 - i * 10, 255 - i * 6));
    }
    centered(seconds, 96 - top, 4, 0xFFFF);
    centered(rate, 136 - top, 2, 0x07E0);
    lcd.pushImage(0, top, 240, STRIP_H, strip.getBuffer());
  }

  frames++;
  if (now - since >= 1000) {
    fps = frames * 1000 / (now - since);
    frames = 0;
    since = now;
  }
}
