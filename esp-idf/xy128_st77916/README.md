# XY128 / ST77916 round display for ESP-IDF

Native ESP-IDF driver for the 1.28" round 240x240 display **XY1.28YTFT-S7P**. It is
sold as GC9A01 but contains a Sitronix ST77916. Needs ESP-IDF 5.4 or newer.

```c
const xy128_config_t config = {.host = SPI2_HOST, .scl = 12, .sda = 11, .cs = 10, .dc = 9, .rst = 8};
esp_lcd_panel_handle_t panel;
ESP_ERROR_CHECK(xy128_new_panel(&config, NULL, &panel));
esp_lcd_panel_draw_bitmap(panel, 0, 0, 240, 60, pixels);  // RGB565, high byte first
```

It returns a standard `esp_lcd` panel handle, so it also works with `esp_lvgl_port`
(set `swap_bytes`). Wiring, schematic, the Arduino/PlatformIO version and the
technical background are in the
[main repository](https://github.com/Sakshyam-Upadhayay/XY128_ST77916).

Tested on hardware so far: the panel settings, on an ESP32-S3 with the Arduino
version. This ESP-IDF version compiles, but has not run on hardware yet.
