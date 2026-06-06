/**
 * EPD 2.13" V3 driver - ESP-IDF (Inland 2.13" / Waveshare 2.13inch V3, 250x122)
 * Based on Waveshare Pico_ePaper_Code EPD_2in13_V3.c
 */
#include "epd_2in13_v3.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "epd";

int EPD_RST_PIN  = 4;
int EPD_DC_PIN   = 2;
int EPD_CS_PIN   = 5;
int EPD_BUSY_PIN = 15;

#define EPD_SPI_CLK_PIN  18
#define EPD_SPI_MOSI_PIN 23

static spi_device_handle_t spi_handle;

/* LUT full refresh for 2.13" V3 */
static const uint8_t WS_20_30_2IN13_V3[159] = {
    0x80, 0x4A, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x40, 0x4A, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x80, 0x4A, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x40, 0x4A, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xF, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xF, 0x0, 0x0, 0xF, 0x0, 0x0, 0x2,
    0xF, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x0, 0x0, 0x0,
    0x22, 0x17, 0x41, 0x0, 0x32, 0x36
};

static void gpio_write(int pin, int value) {
    gpio_set_level((gpio_num_t)pin, value);
}
static int gpio_read(int pin) {
    return gpio_get_level((gpio_num_t)pin);
}

static void spi_write_byte(uint8_t data) {
    spi_transaction_t t = { .length = 8, .tx_buffer = &data };
    spi_device_polling_transmit(spi_handle, &t);
}

static void epd_delay_ms(unsigned int ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static void epd_reset(void) {
    gpio_write(EPD_RST_PIN, 1);
    epd_delay_ms(20);
    gpio_write(EPD_RST_PIN, 0);
    epd_delay_ms(2);
    gpio_write(EPD_RST_PIN, 1);
    epd_delay_ms(20);
}

static void epd_send_cmd(uint8_t reg) {
    gpio_write(EPD_DC_PIN, 0);
    gpio_write(EPD_CS_PIN, 0);
    spi_write_byte(reg);
    gpio_write(EPD_CS_PIN, 1);
}

static void epd_send_data(uint8_t data) {
    gpio_write(EPD_DC_PIN, 1);
    gpio_write(EPD_CS_PIN, 0);
    spi_write_byte(data);
    gpio_write(EPD_CS_PIN, 1);
}

static void epd_read_busy(void) {
    while (gpio_read(EPD_BUSY_PIN) == 1) {
        epd_delay_ms(10);
    }
    epd_delay_ms(10);
}

static void epd_lut_by_host(const uint8_t *lut) {
    epd_send_cmd(0x32);
    for (int i = 0; i < 153; i++)
        epd_send_data(lut[i]);
    epd_read_busy();
    epd_send_cmd(0x3f);
    epd_send_data(lut[153]);
    epd_send_cmd(0x03);
    epd_send_data(lut[154]);
    epd_send_cmd(0x04);
    epd_send_data(lut[155]);
    epd_send_data(lut[156]);
    epd_send_data(lut[157]);
    epd_send_cmd(0x2c);
    epd_send_data(lut[158]);
}

static void epd_set_windows(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end) {
    epd_send_cmd(0x44);
    epd_send_data((x_start >> 3) & 0xFF);
    epd_send_data((x_end >> 3) & 0xFF);
    epd_send_cmd(0x45);
    epd_send_data(y_start & 0xFF);
    epd_send_data((y_start >> 8) & 0xFF);
    epd_send_data(y_end & 0xFF);
    epd_send_data((y_end >> 8) & 0xFF);
}

static void epd_set_cursor(uint16_t x, uint16_t y) {
    epd_send_cmd(0x4E);
    epd_send_data(x & 0xFF);
    epd_send_cmd(0x4F);
    epd_send_data(y & 0xFF);
    epd_send_data((y >> 8) & 0xFF);
}

static void epd_turn_on_display(void) {
    epd_send_cmd(0x22);
    epd_send_data(0xc7);
    epd_send_cmd(0x20);
    epd_read_busy();
}

void epd_2in13_v3_init(void) {
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << EPD_RST_PIN) | (1ULL << EPD_DC_PIN) | (1ULL << EPD_CS_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);
    io.pin_bit_mask = (1ULL << EPD_BUSY_PIN);
    io.mode = GPIO_MODE_INPUT;
    gpio_config(&io);
    gpio_write(EPD_CS_PIN, 1);

    spi_bus_config_t bus = {
        .mosi_io_num = EPD_SPI_MOSI_PIN,
        .miso_io_num = -1,
        .sclk_io_num = EPD_SPI_CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED));
    spi_device_interface_config_t dev = {
        .clock_speed_hz = 4 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = -1,
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &spi_handle));

    epd_reset();
    epd_delay_ms(100);
    epd_read_busy();
    epd_send_cmd(0x12); /* SWRESET */
    epd_read_busy();

    epd_send_cmd(0x01);
    epd_send_data(0xf9);
    epd_send_data(0x00);
    epd_send_data(0x00);
    epd_send_cmd(0x11);
    epd_send_data(0x03);
    epd_set_windows(0, 0, EPD_2IN13_V3_WIDTH - 1, EPD_2IN13_V3_HEIGHT - 1);
    epd_set_cursor(0, 0);
    epd_send_cmd(0x3C);
    epd_send_data(0x05);
    epd_send_cmd(0x21);
    epd_send_data(0x00);
    epd_send_data(0x80);
    epd_send_cmd(0x18);
    epd_send_data(0x80);
    epd_read_busy();
    epd_lut_by_host(WS_20_30_2IN13_V3);
    ESP_LOGI(TAG, "EPD 2.13\" V3 init OK");
}

void epd_2in13_v3_clear(void) {
    const uint16_t width_bytes = (EPD_2IN13_V3_WIDTH % 8 == 0) ? (EPD_2IN13_V3_WIDTH / 8) : (EPD_2IN13_V3_WIDTH / 8 + 1);
    const uint16_t height = EPD_2IN13_V3_HEIGHT;
    epd_send_cmd(0x24);
    for (uint16_t j = 0; j < height; j++) {
        for (uint16_t i = 0; i < width_bytes; i++)
            epd_send_data(0xFF);
    }
    epd_turn_on_display();
}

void epd_2in13_v3_display(const uint8_t *image) {
    const uint16_t width_bytes = (EPD_2IN13_V3_WIDTH % 8 == 0) ? (EPD_2IN13_V3_WIDTH / 8) : (EPD_2IN13_V3_WIDTH / 8 + 1);
    const uint16_t height = EPD_2IN13_V3_HEIGHT;
    epd_send_cmd(0x24);
    for (uint16_t j = 0; j < height; j++) {
        for (uint16_t i = 0; i < width_bytes; i++)
            epd_send_data(image[i + j * width_bytes]);
    }
    epd_turn_on_display();
}

void epd_2in13_v3_sleep(void) {
    epd_send_cmd(0x10);
    epd_send_data(0x01);
    epd_delay_ms(100);
}
