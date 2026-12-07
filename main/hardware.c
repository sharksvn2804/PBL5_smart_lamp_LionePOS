#include "hardware.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "led_strip.h"
#include "esp_check.h"
static led_strip_handle_t strip;
static i2c_master_dev_handle_t light;
static bool light_ready;
static bool color_valid;
static uint8_t last_r, last_g, last_b;
static int64_t light_ready_at, light_retry_at;
void hardware_init(void) {
    gpio_config_t inputs = {.pin_bit_mask = (1ULL << PIR_GPIO) | (1ULL << TOUCH_GPIO),
        .mode = GPIO_MODE_INPUT, .pull_down_en = GPIO_PULLDOWN_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&inputs));
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0, .sda_io_num = LIGHT_SDA_GPIO,
        .scl_io_num = LIGHT_SCL_GPIO, .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true};
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));
    i2c_device_config_t dev_cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LIGHT_I2C_ADDRESS, .scl_speed_hz = 100000};
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_cfg, &light));
    led_strip_config_t cfg = {.strip_gpio_num = LED_GPIO, .max_leds = LED_COUNT,
        .led_model = LED_MODEL_WS2812, .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB};
    led_strip_rmt_config_t rmt = {
        .clk_src = RMT_CLK_SRC_XTAL,
        .resolution_hz = 10000000,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&cfg, &rmt, &strip));
    ESP_ERROR_CHECK(led_strip_clear(strip));
    color_valid = true;
    last_r = last_g = last_b = 0;
}
bool hardware_motion(void) { return gpio_get_level(PIR_GPIO); }
bool hardware_touch(void) { return gpio_get_level(TOUCH_GPIO); }
float hardware_lux(void) {
    int64_t now = esp_timer_get_time();
    if (now < light_retry_at) return -1;
    esp_err_t err = ESP_OK;
    if (!light_ready) {
        // Explicitly restore default MTreg (69), then continuous H-resolution mode.
        const uint8_t commands[] = {0x01, 0x07, 0x42, 0x65, 0x10};
        for (unsigned i = 0; i < sizeof(commands); ++i) {
            err = i2c_master_transmit(light, &commands[i], 1, 50);
            if (err != ESP_OK) break;
        }
        if (err == ESP_OK) {
            light_ready = true;
            light_ready_at = esp_timer_get_time() + 180000;
            return -1;
        }
    } else {
        if (now < light_ready_at) return -1;
        uint8_t data[2];
        err = i2c_master_receive(light, data, sizeof(data), 50);
        if (err == ESP_OK) return ((data[0] << 8) | data[1]) / 1.2f;
    }
    light_ready = false;
    light_retry_at = esp_timer_get_time() + 5000000;
    ESP_LOGW("BH1750", "Read/init failed: %s; retry in 5s", esp_err_to_name(err));
    return -1;
}
void hardware_rgb(uint8_t r, uint8_t g, uint8_t b) {
    // WS2812 retains its last frame: no periodic retransmission is required.
    if (color_valid && r == last_r && g == last_g && b == last_b) return;
    for (int i = 0; i < LED_COUNT; ++i) ESP_ERROR_CHECK(led_strip_set_pixel(strip, i, r, g, b));
    // led_strip's blocking RMT refresh must disable RMT after transmission,
    // releasing the driver's PM lock. Check this in the installed component.
    ESP_ERROR_CHECK(led_strip_refresh(strip));
    last_r = r; last_g = g; last_b = b;
    color_valid = true;
}
