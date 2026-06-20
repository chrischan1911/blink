#include "led.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "led";

/** @brief Bitmask of all LED pins used by this project. */
#define LED_PIN_MASK  ((1ULL << LED_GREEN_PIN) | \
                       (1ULL << LED_YELLOW_PIN) | \
                       (1ULL << LED_RED_PIN))

esp_err_t led_init(void)
{
    gpio_config_t io_conf = {
        .intr_type    = GPIO_INTR_DISABLE,
        .mode         = GPIO_MODE_OUTPUT,
        .pin_bit_mask = LED_PIN_MASK,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
    };

    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "gpio_config failed: %d", ret);
        return ret;
    }

    /* Ensure all LEDs start OFF. */
    gpio_set_level(LED_GREEN_PIN, 0);
    gpio_set_level(LED_YELLOW_PIN, 0);
    gpio_set_level(LED_RED_PIN,   0);

    ESP_LOGI(TAG, "LEDs initialized: G=%d Y=%d R=%d",
             LED_GREEN_PIN, LED_YELLOW_PIN, LED_RED_PIN);
    return ESP_OK;
}

esp_err_t led_set(uint32_t pin, led_state_t state)
{
    return gpio_set_level(pin, (int)state);
}

led_state_t led_toggle(uint32_t pin)
{
    /* Read current level, then write the inverse. */
    int current = gpio_get_level((gpio_num_t)pin);
    int next    = current ? 0 : 1;
    gpio_set_level((gpio_num_t)pin, next);
    return (led_state_t)next;
}
