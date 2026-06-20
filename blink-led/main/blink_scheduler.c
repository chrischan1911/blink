#include "blink_scheduler.h"
#include "led.h"
#include "esp_log.h"

static const char *TAG = "blink";

/** @brief Periodic timer handle (created by blink_sched_init). */
static esp_timer_handle_t s_tick_timer = NULL;

/* ---- Per-LED state tracked in the timer callback ---- */

static struct {
    uint32_t pin;
    uint32_t period_ms;   /**< Full blink period in ms */
    uint32_t half_period_ms;/**< Half-period (high or low time) in ms */
    uint32_t tick_count;  /**< Accumulated ticks since last toggle */
} s_leds[] = {
    { LED_GREEN_PIN, GREEN_PERIOD_MS,     GREEN_PERIOD_MS / 2 },
    { LED_YELLOW_PIN,YELLOW_PERIOD_MS,    YELLOW_PERIOD_MS / 2 },
    { LED_RED_PIN,   RED_PERIOD_MS,        RED_PERIOD_MS / 2 },
};

/* Track previous green state for UART duplicate suppression (FR-3.3). */
static led_state_t s_green_prev_state = LED_STATE_LOW;

/**
 * esp_timer periodic callback — fires every TICK_INTERVAL_US (1 ms).
 * Increments each LED's tick counter; when it reaches half_period, toggles the pin.
 */
static void s_tick_callback(void *arg)
{
    (void)arg;

    /* Walk all LEDs and toggle when threshold reached. */
    for (size_t i = 0; i < sizeof(s_leds) / sizeof(s_leds[0]); i++) {
        s_leds[i].tick_count++;
        if (s_leds[i].tick_count >= s_leds[i].half_period_ms) {
            led_state_t new_state = led_toggle(s_leds[i].pin);
            s_leds[i].tick_count = 0;

            /* FR-3.1 / FR-3.2: Print only on green edge change, once per transition. */
            if (i == 0) {
                if (new_state != s_green_prev_state) {
                    ESP_LOGI(TAG, "Green LED is now %s.",
                             new_state == LED_STATE_HIGH ? "on" : "off");
                    s_green_prev_state = new_state;
                }
            }
        }
    }
}

esp_err_t blink_sched_init(void)
{
    esp_timer_create_args_t timer_conf = {
        .callback      = &s_tick_callback,
        .name          = "blink_scheduler",
        .arg           = NULL,
        .dispatch_method = ESP_TIMER_TASK,  /* Fires in background FreeRTOS task (not raw ISR) */
    };

    esp_err_t ret = esp_timer_create(&timer_conf, &s_tick_timer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_timer_create failed: %d", ret);
        return ret;
    }

    ret = esp_timer_start_periodic(s_tick_timer, TICK_INTERVAL_US);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_timer_start_periodic failed: %d", ret);
        esp_timer_delete(s_tick_timer);
        s_tick_timer = NULL;
        return ret;
    }

    ESP_LOGI(TAG, "Blink scheduler started — tick every 1 ms");
    ESP_LOGI(TAG, "  Green:  %u Hz (%u ms period)",
             GREEN_PERIOD_MS > 0 ? 1000 / GREEN_PERIOD_MS : 0, GREEN_PERIOD_MS);
    ESP_LOGI(TAG, "  Yellow: %u Hz (~%u ms period)",
             YELLOW_PERIOD_MS > 0 ? 1000 / YELLOW_PERIOD_MS : 0, YELLOW_PERIOD_MS);
    ESP_LOGI(TAG, "  Red:    ~%d Hz (~%u ms period)",
             RED_PERIOD_MS > 0 ? 1000 / RED_PERIOD_MS : 0, RED_PERIOD_MS);
    return ESP_OK;
}
