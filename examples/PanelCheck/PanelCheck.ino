// Is your "GC9A01" module really this ST77916 display? Open the serial monitor
// at 115200 baud: this sketch reads the chip's ID back over the SDA wire.
#include <XY128_Pins.h>
#include <XY128_ST77916.h>

XY128_ST77916 lcd(XY128_PINS);

void setup() {
  Serial.begin(115200);
  delay(2000);
  lcd.begin();
  lcd.fillScreen(0x07E0);
}

void loop() {
  uint32_t id = lcd.readId();
  Serial.print(F("Chip ID: 0x"));
  Serial.println(id, HEX);
  if (id == 0x7F7F7F)
    Serial.println(F("This is the ST77916 display. This library is the right one."));
  else if (id == 0x009A01)
    Serial.println(F("This is a real GC9A01. Use a GC9A01 library instead."));
  else if (id == 0 || id == 0xFFFFFF)
    Serial.println(F("No answer. Check the wiring; a level shifter also blocks reading."));
  else
    Serial.println(F("Unknown chip. Please open an issue on GitHub with this ID."));
  Serial.print(F("SPI: "));
  Serial.print(lcd.usesHardwareSPI() ? F("hardware, ") : F("software, "));
  Serial.print(lcd.speed() / 1000000);
  Serial.println(F(" MHz requested\n"));
  delay(3000);
}
