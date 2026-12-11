#include "RGB_driver.h"
#include "driver/gpio.h"

#define RGB_GREEN_PIN GPIO_NUM_20

esp_err_t rgb_green_set(bool on)
{
    return gpio_set_level(RGB_GREEN_PIN, on ? 0 : 1);
}

esp_err_t rgb_green_init(void)
{
    esp_err_t err = rgb_green_set(false);
    if (err != ESP_OK) {
        return err;
    }

    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << RGB_GREEN_PIN,
        .mode = GPIO_MODE_OUTPUT,
    };
    return gpio_config(&config);
}