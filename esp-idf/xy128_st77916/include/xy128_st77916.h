#pragma once
// ESP-IDF driver for the 1.28" round 240x240 display XY1.28YTFT-S7P (ST77916).
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

#define XY128_WIDTH 240
#define XY128_HEIGHT 240

typedef struct {
    spi_host_device_t host;  // e.g. SPI2_HOST; the bus is set up for you
    int scl;
    int sda;
    int cs;
    int dc;
    int rst;
    int clock_hz;          // 0 = 4 MHz, confirmed on the real panel; try up to 40 MHz
    size_t max_transfer;   // largest draw_bitmap() block in bytes; 0 = 240 x 60 pixels
    esp_lcd_panel_io_color_trans_done_cb_t on_done;  // optional, e.g. for LVGL
    void *user_ctx;        // passed to on_done
} xy128_config_t;

// Starts the display and switches it on. Then draw with
// esp_lcd_panel_draw_bitmap(). Pixels are RGB565, high byte first.
// io may be NULL if you do not need it.
esp_err_t xy128_new_panel(const xy128_config_t *config, esp_lcd_panel_io_handle_t *io,
                          esp_lcd_panel_handle_t *panel);

#ifdef __cplusplus
}
#endif
