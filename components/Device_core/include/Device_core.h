#pragma once

#include "freertos/FreeRTOS.h"
#include <stdint.h>

typedef enum
{
    APP_CMD_ON = 0x00,
    APP_CMD_OFF = 0x01,
    APP_CMD_ERROR = 0x05
} app_cmd_t;


BaseType_t device_core_init(void);

void device_step(uint32_t now_ms);
void indicator_step(uint32_t now_ms);

BaseType_t device_core_submit(app_cmd_t cmd);

BaseType_t device_core_debug_try_pop(app_cmd_t *cmd);
