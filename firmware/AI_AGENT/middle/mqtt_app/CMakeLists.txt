idf_component_register(
    SRCS "app_mqtt.c"
    INCLUDE_DIRS "."
    REQUIRES mqtt mbedtls esp_event freertos log
)
