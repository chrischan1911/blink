idf_component_register(
    SRCS "app.c" "led.c" "blink_scheduler.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_timer log
)
