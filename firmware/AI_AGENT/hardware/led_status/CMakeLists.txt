idf_component_register(
    SRCS "led_status.c"
    INCLUDE_DIRS "."
    REQUIRES led_strip log
)