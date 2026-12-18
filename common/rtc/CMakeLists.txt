idf_component_register(
    SRCS "crid_rtc.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_i2c nvs_flash
)
