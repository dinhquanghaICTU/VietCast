idf_component_register(
    SRCS "app.c"
    INCLUDE_DIRS "."
    REQUIRES ble wifi mqtt_app flash led_status esp_wifi esp_timer freertos log
)
