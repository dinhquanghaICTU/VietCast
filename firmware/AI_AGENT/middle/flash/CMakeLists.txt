idf_component_register(
    SRCS "flash.c"
    INCLUDE_DIRS "."
    REQUIRES nvs_flash log
)
