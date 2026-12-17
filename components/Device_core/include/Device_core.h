#pragma once

#include "freertos/FreeRTOS.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    APP_CMD_ON = 0x00,
    APP_CMD_OFF = 0x01,
    APP_CMD_ERROR = 0x05
} app_cmd_t;

typedef struct
{
    uint32_t pending;       // 等待命令数量
    bool active;            // 是否有在途命令
    uint32_t unfinished;    // 未完成命令总数
    bool fault;             // 是否处于故障锁定
} device_status_t;

BaseType_t device_core_init(void);
BaseType_t device_core_recover(void);
device_status_t device_core_get_status(void);

void device_step(uint32_t now_ms);
void indicator_step(uint32_t now_ms);

BaseType_t device_core_submit(app_cmd_t cmd);

BaseType_t device_core_debug_try_pop(app_cmd_t *cmd);
