idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    PRIV_REQUIRES freertos
                                  esp_driver_usb_serial_jtag
                                  Device_core
                                  Servo_driver
                                  esp_timer)