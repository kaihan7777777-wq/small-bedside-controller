idf_component_register(
    SRCS  "Device_core.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES Servo_driver RGB_driver
)
