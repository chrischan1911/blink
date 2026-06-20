/**
 * @file app.c
 * @brief Blink LED application entry point — app_main().
 *
 * Initialization order: L0 (ESP-IDF framework) → L1 (WiFi + UDP logging) → L2 (LED driver) → L3 (blink scheduler).
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "wifi_prov.h"
#include "udp_log.h"
#include "led.h"
#include "blink_scheduler.h"

static const char *TAG = "app";

void app_main(void)
{
    ESP_LOGI(TAG, "=== Blink LED Project ===");

    /* L1: Initialize WiFi station mode (connects to workbench AP for UDP logging). */
    esp_err_t ret = wifi_prov_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "WiFi init failed (%s), continuing without UDP logs",
                 esp_err_to_name(ret));
    }

    /* Wait briefly for WiFi to connect. */
    vTaskDelay(pdMS_TO_TICKS(3000));

    /* Initialize UDP logging if WiFi connected and workbench IP is known (192.168.4.1). */
    if (ret == ESP_OK) {
        udp_log_init("192.168.4.1");
    }

    /* L2: Initialize GPIO driver — LEDs start OFF. */
    ret = led_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init LEDs, halting.");
        return;
    }

    /* Log LED state via UDP (and UART) for verification. */
    udp_log_send("app", "LEDs initialized: G=15 Y=14 R=13");

    /* L3: Start blink scheduler — timer-driven LED toggling begins. */
    ret = blink_sched_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start blink scheduler, halting.");
        return;
    }

    udp_log_send("app", "All done — LEDs are blinking!");
}
