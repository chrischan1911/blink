#pragma once

#include "esp_timer.h"

/**
 * @file blink_scheduler.h
 * @brief Blink scheduler — drives LED blink rates via a periodic esp_timer.
 *
 * A 1 ms timer tick callback increments per-LED counters and toggles outputs
 * when the elapsed half-period is reached. No busy-wait delays.
 */

/* ---- Timing constants (FR-1.1 to FR-1.3) ---- */
#define GREEN_PERIOD_MS     1000   /**< Green LED period in milliseconds (1 Hz) */
#define YELLOW_PERIOD_MS     500   /**< Yellow LED period in milliseconds (2 Hz) */
#define RED_PERIOD_MS        333   /**< Red LED period in milliseconds (~3 Hz, 1 ms quantized) */

#define TICK_INTERVAL_US    1000   /**< Timer tick interval in microseconds (1 ms) */

/**
 * Initialize the blink scheduler: creates the periodic timer that will drive all LEDs.
 * Must be called after led_init().
 * @return ESP_OK on success, error code on failure.
 */
esp_err_t blink_sched_init(void);
