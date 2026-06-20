#pragma once

#include "esp_err.h"

/**
 * @file udp_log.h
 * @brief UDP logging — sends ESP_LOGI messages over UDP to the workbench.
 */

#define UDP_LOG_WORKBENCH_PORT 5555
#define UDP_LOG_MAX_LINE_LEN   256

/**
 * Initialize UDP logging socket and bind to the workbench IP.
 * Must be called after WiFi is connected.
 * @param workbench_ip IP address of the workbench (e.g., "192.168.4.1").
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t udp_log_init(const char *workbench_ip);

/**
 * Send a log message via UDP to the workbench.
 * This wraps ESP_LOGI so it sends to both UART and UDP.
 * @param tag Log tag (same as ESP_LOGI tag).
 * @param msg The formatted message string.
 */
void udp_log_send(const char *tag, const char *msg);

/**
 * Check if UDP logging socket is initialized and connected.
 * @return 1 if ready to send, 0 otherwise.
 */
int udp_log_is_ready(void);
