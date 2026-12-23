// Colour bars, a border and the current speed, shown in all four rotations.
// The bars must match their letters and the red arrow marks the top.
#include <XY128_Pins.h>
#include <XY128_ST77916.h>

XY128_ST77916 lcd(XY128_PINS);

void centered(const char *text, int16_t y, uint8_t size, uint16_t color) {
  lcd.setTextSize(size);
  lcd.setTextColor(color);
  lcd.setCursor(120 - (int16_t)strlen(text) * 3 * size, y);
  lcd.print(text);
}

void testCard() {
  static const uint16_t bars[] = {0xF800, 0x07E0, 0x001F, 0x07FF, 0xF81F, 0xFFE0, 0xFFFF};
  static const char letters[] = "RGBCMYW";
  lcd.fillScreen(0x0000);
  for (uint8_t i = 0; i < 7; i++) {
    lcd.fillRect(29 + i * 26, 92, 26, 56, bars[i]);
    lcd.drawChar(37 + i * 26, 113, letters[i], 0x0000, bars[i], 2);
  }
  lcd.drawCircle(120, 120, 119, 0xFFFF);
  lcd.fillTriangle(120, 8, 110, 24, 130, 24, 0xF800);
  centered("XY128", 36, 3, 0xFFFF);
  centered("ST77916", 66, 2, 0x07FF);

  char text[16];
  snprintf(text, sizeof(text), "%lu MHz", (unsigned long)(lcd.speed() / 1000000));
  centered(text, 160, 2, 0xFFE0);
  snprintf(text, sizeof(text), "rotation %u", lcd.getRotation());
  centered(text, 184, 2, 0xFFE0);
}

void setup() {
  lcd.begin();
  testCard();
}

void loop() {
  delay(4000);
  lcd.setRotation(lcd.getRotation() + 1);
  testCard();
}
