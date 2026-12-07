#include "display.h"
#include "board.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "graphics.h"
#include <string.h>
static spi_device_handle_t lcd;
static uint8_t pixels[BOARD_LCD_WIDTH * 2];
static uint32_t row_hash[BOARD_LCD_HEIGHT];
static bool first_frame = true;
static void tx(int dc, const void *data, size_t len) {
    gpio_set_level(BOARD_LCD_DC, dc);
    spi_transaction_t t = {.length = len * 8, .tx_buffer = data};
    ESP_ERROR_CHECK(spi_device_polling_transmit(lcd, &t));
}
static void cmd(uint8_t c, const uint8_t *d, size_t n) {
    tx(0, &c, 1);
    if (n)
        tx(1, d, n);
}
static void reg(uint8_t c, uint8_t d) {
    cmd(c, &d, 1);
}
void display_init(void) {
    gpio_config_t g = {.pin_bit_mask = (1ULL << BOARD_LCD_DC) | (1ULL << BOARD_LCD_RST),
                       .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&g));
    spi_bus_config_t b = {.mosi_io_num = BOARD_LCD_MOSI,
                          .miso_io_num = -1,
                          .sclk_io_num = BOARD_LCD_SCLK,
                          .quadwp_io_num = -1,
                          .quadhd_io_num = -1,
                          .max_transfer_sz = sizeof(pixels)};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO));
    spi_device_interface_config_t d = {
        .clock_speed_hz = BOARD_LCD_HZ, .mode = 0, .spics_io_num = BOARD_LCD_CS, .queue_size = 1};
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &d, &lcd));
    gpio_set_level(BOARD_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(30));
    gpio_set_level(BOARD_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(150));
    cmd(0x01, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(150));
    reg(0xf0, 0xc3);
    reg(0xf0, 0x96);
    reg(0xc5, 0x1c);
    reg(0x36, 0x48);
    reg(0x3a, 0x55);
    reg(0xb0, 0x80);
    reg(0xb4, 0x00);
    const uint8_t df[] = {0x80, 0x02, 0x3b};
    cmd(0xb6, df, sizeof(df));
    reg(0xb7, 0xc6);
    reg(0xf0, 0x69);
    reg(0xf0, 0x3c);
    /* Physical panel showed complementary colors with INVON (0x21). */
    cmd(0x20, NULL, 0);
    cmd(0x11, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(150));
    cmd(0x29, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(150));
}

void display_present(void) {
    const uint8_t *frame = gfx_pixels();
    for (int row = 0; row < BOARD_LCD_HEIGHT; row++) {
        const uint8_t *src = frame + row * (BOARD_LCD_WIDTH / 2);
        uint32_t hash = 2166136261u;
        for (int x = 0; x < BOARD_LCD_WIDTH / 2; x++)
            hash = (hash ^ src[x]) * 16777619u;
        if (!first_frame && hash == row_hash[row])
            continue;
        row_hash[row] = hash;
        uint8_t a[] = {0, 0, (BOARD_LCD_WIDTH - 1) >> 8, (BOARD_LCD_WIDTH - 1) & 255};
        uint8_t b[] = {row >> 8, row, row >> 8, row};
        cmd(0x2a, a, 4);
        cmd(0x2b, b, 4);
        cmd(0x2c, NULL, 0);
        for (int x = 0; x < BOARD_LCD_WIDTH; x++) {
            uint16_t c = gfx_rgb565((x & 1) ? (src[x / 2] & 15) : (src[x / 2] >> 4));
            pixels[x * 2] = c >> 8;
            pixels[x * 2 + 1] = c;
        }
        tx(1, pixels, sizeof(pixels));
    }
    first_frame = false;
}
