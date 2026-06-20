#include "wifi_prov.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "nvs_flash.h"

static const char *TAG = "wifi_prov";

/** @brief Connection status tracked via event callbacks. */
static int s_connected = 0;

/* Event handler for WiFi events (connect/disconnect). */
static void s_wifi_event_handler(void *arg, esp_event_base_t event_base,
                                  int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT &&
               event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Disconnected from AP");
        s_connected = 0;
    } else if (event_base == IP_EVENT &&
               event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_connected = 1;
    }
}

/* Initialize NVS (required for WiFi on ESP32). */
static esp_err_t s_nvs_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition needs erase, erasing...");
        nvs_flash_erase();
        ret = nvs_flash_init();
    }
    return ret;
}

/* Initialize WiFi in station mode. */
static esp_err_t s_wifi_init(void)
{
    /* Initialize TCP/IP stack before WiFi events. */
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* Create default WiFi netif. */
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
    if (!sta_netif) return ESP_FAIL;

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) return ret;

    /* Register event handler. */
    ret = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                      s_wifi_event_handler, NULL);
    if (ret != ESP_OK) { esp_wifi_deinit(); return ret; }
    ret = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                      s_wifi_event_handler, NULL);
    if (ret != ESP_OK) { esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, s_wifi_event_handler); esp_wifi_deinit(); return ret; }

    /* Set station mode. */
    wifi_config_t wifi_cfg = {
        .sta = {
            .ssid = WIFI_PROV_SSID,
            .password = WIFI_PROV_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false,
            },
        },
    };

    ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) return ret;

    ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg);
    if (ret != ESP_OK) return ret;

    ret = esp_wifi_start();
    if (ret != ESP_OK) return ret;

    /* Allow some time for connection to complete. */
    vTaskDelay(pdMS_TO_TICKS(100));

    return ESP_OK;
}

/* Set a flag to track connected state. */
int wifi_prov_is_connected(void)
{
    return s_connected;
}

esp_err_t wifi_prov_init(void)
{
    /* Initialize NVS first (required for WiFi). */
    esp_err_t ret = s_nvs_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Initialize WiFi. */
    ret = s_wifi_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Connecting to AP '%s'...", WIFI_PROV_SSID);
    return ESP_OK;
}
