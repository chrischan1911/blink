idf_component_register(
    SRCS "app.c" "led.c" "blink_scheduler.c"
         "wifi_prov.c" "udp_log.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_timer log esp_wifi nvs_flash esp_netif
)
