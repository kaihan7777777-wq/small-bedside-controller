idf_component_register(
    SRCS "RGB_driver.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_gpio
)