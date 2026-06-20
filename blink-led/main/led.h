#pragma once

#include <stdbool.h>
#include "esp_err.h"

/**
 * @file led.h
 * @brief LED abstraction — GPIO push-pull output driver for three LEDs.
 *
 * Wraps ESP-IDF GPIO API so blink logic never touches gpio_set_level() directly.
 */

/* Pin assignments — fixed per ESP32-DevKitC-VE hardware layout */
#define LED_GREEN_PIN  15
#define LED_YELLOW_PIN 14
#define LED_RED_PIN    13

/** LED state enumeration. */
typedef enum {
    LED_STATE_LOW  = 0,   /**< Off — GPIO logic 0 (~0 V) */
    LED_STATE_HIGH = 1,   /**< On  — GPIO logic 1 (~3.3 V) */
} led_state_t;

/**
 * Initialize all three LEDs: configure pins as push-pull outputs with start state LOW.
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t led_init(void);

/**
 * Set the output level of a specific LED pin.
 * @param pin   GPIO pin number (LED_GREEN_PIN / LED_YELLOW_PIN / LED_RED_PIN).
 * @param state LED_STATE_LOW or LED_STATE_HIGH.
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t led_set(uint32_t pin, led_state_t state);

/**
 * Toggle a specific LED pin (HIGH -> LOW or LOW -> HIGH).
 * Returns the new state after toggle.
 */
led_state_t led_toggle(uint32_t pin);
