// The smallest working sketch for the XY128 / ST77916 round display.
#include <XY128_Pins.h>
#include <XY128_ST77916.h>

XY128_ST77916 lcd(XY128_PINS);  // or your own wiring: lcd(SCL, SDA, CS, DC, RST)

void setup() {
  lcd.begin();
  lcd.fillScreen(0x0000);
  lcd.drawCircle(120, 120, 118, 0x07FF);
  lcd.setTextColor(0xFFFF);
  lcd.setTextSize(3);
  lcd.setCursor(75, 110);
  lcd.print("Hello");
}

void loop() {}
