#include "xy128_st77916.h"
#include "esp_check.h"
#include "esp_lcd_panel_vendor.h"
#include "xy128_init_cmds.h"

static const char *TAG = "xy128";

esp_err_t xy128_new_panel(const xy128_config_t *config, esp_lcd_panel_io_handle_t *io,
                          esp_lcd_panel_handle_t *panel)
{
    ESP_RETURN_ON_FALSE(config && panel, ESP_ERR_INVALID_ARG, TAG, "config and panel are required");
    esp_err_t ret = ESP_OK;
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_handle_t panel_handle = NULL;

    const spi_bus_config_t bus = {
        .sclk_io_num = config->scl,
        .mosi_io_num = config->sda,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = config->max_transfer ? config->max_transfer : XY128_WIDTH * 60 * 2,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(config->host, &bus, SPI_DMA_CH_AUTO), TAG, "SPI bus");

    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = config->cs,
        .dc_gpio_num = config->dc,
        .spi_mode = 0,
        .pclk_hz = config->clock_hz ? config->clock_hz : 4000000,
        .trans_queue_depth = 10,
        .on_color_trans_done = config->on_done,
        .user_ctx = config->user_ctx,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)config->host, &io_config, &io_handle),
                      fail, TAG, "panel IO");

    st77916_vendor_config_t vendor = {
        .init_cmds = XY128_INIT_CMDS,
        .init_cmds_size = sizeof(XY128_INIT_CMDS) / sizeof(XY128_INIT_CMDS[0]),
    };
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = config->rst,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = &vendor,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_st77916(io_handle, &panel_config, &panel_handle), fail, TAG, "panel");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(panel_handle), fail, TAG, "reset");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel_handle), fail, TAG, "init");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(panel_handle, true), fail, TAG, "display on");

    if (io) {
        *io = io_handle;
    }
    *panel = panel_handle;
    return ESP_OK;

fail:
    if (panel_handle) {
        esp_lcd_panel_del(panel_handle);
    }
    if (io_handle) {
        esp_lcd_panel_io_del(io_handle);
    }
    spi_bus_free(config->host);
    return ret;
}
