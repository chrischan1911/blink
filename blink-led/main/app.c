/**
 * @file app.c
 * @brief Blink LED application entry point — app_main().
 *
 * Initialization order: L0 (ESP-IDF framework) → L1 (led driver) → L2 (blink scheduler).
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "led.h"
#include "blink_scheduler.h"

static const char *TAG = "app";

void app_main(void)
{
    ESP_LOGI(TAG, "=== Blink LED Project ===");

    /* L1: Initialize GPIO driver — LEDs start OFF. */
    esp_err_t ret = led_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init LEDs, halting.");
        return;
    }

    /* L2: Start blink scheduler — timer-driven LED toggling begins. */
    ret = blink_sched_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start blink scheduler, halting.");
        return;
    }

    ESP_LOGI(TAG, "All done — LEDs are blinking!");
}
