idf_component_register(
    SRCS "crid_rtc.c"
    INCLUDE_DIRS "."
    REQUIRES panel esp_driver_i2c nvs_flash
)
