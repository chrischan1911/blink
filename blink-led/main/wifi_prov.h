#pragma once

#include "esp_err.h"

/**
 * @file wifi_prov.h
 * @brief WiFi provisioning — connects ESP32 to the workbench AP for UDP logging.
 */

#define WIFI_PROV_SSID      "BlinkTest"
#define WIFI_PROV_PASS      "blink123456"
#define WIFI_PROV_TIMEOUT   15    /**< Seconds to wait for STA connection */

/**
 * Initialize WiFi in station mode and connect to the configured AP.
 * Must be called before any UDP logging operations.
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t wifi_prov_init(void);

/**
 * Check if WiFi is currently connected.
 * @return 1 if connected, 0 otherwise.
 */
int wifi_prov_is_connected(void);
