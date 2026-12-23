// Colour bars on the XY128 round display. Pins are for an ESP32-S3.
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "xy128_st77916.h"

#define ROWS 24

void app_main(void)
{
    const xy128_config_t config = {
        .host = SPI2_HOST,
        .scl = 12,
        .sda = 11,
        .cs = 10,
        .dc = 9,
        .rst = 8,
    };
    esp_lcd_panel_handle_t panel;
    ESP_ERROR_CHECK(xy128_new_panel(&config, NULL, &panel));

    static const uint16_t bars[8] = {0xF800, 0x07E0, 0x001F, 0x07FF, 0xF81F, 0xFFE0, 0xFFFF, 0x0000};
    uint16_t *rows = heap_caps_malloc(XY128_WIDTH * ROWS * 2, MALLOC_CAP_DMA);
    assert(rows);
    for (int i = 0; i < XY128_WIDTH * ROWS; i++) {
        uint16_t c = bars[(i % XY128_WIDTH) / 30];
        rows[i] = (c >> 8) | (c << 8);  // high byte first
    }
    for (int y = 0; y < XY128_HEIGHT; y += ROWS) {
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, y, XY128_WIDTH, y + ROWS, rows));
    }
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
