#include "Device_core.h"
#include "freertos/queue.h"
#include "freertos/FreeRTOS.h"
#include "Servo_driver.h"
#include "RGB_driver.h"
#include <stdbool.h>
#include <stdio.h>

#define INDICATOR_HALF_PERIOD_MS 100u
#define ACTION_TIMEOUT_MS 500u

static QueueHandle_t s_cmd_queue = NULL;

static bool s_has_active_cmd = false;
static app_cmd_t s_active_cmd;
static uint32_t s_active_start_ms;
static bool s_fault_latched = false;

device_status_t device_core_get_status(void)
{
    device_status_t status = {0};

    // 1. 获取等待命令数量
    status.pending = uxQueueMessagesWaiting(s_cmd_queue);

    // 2. 获取在途命令状态
    status.active = s_has_active_cmd;

    // 3. 计算未完成命令数量
    status.unfinished = status.pending + status.active;

    // 4. 获取故障锁定状态
    status.fault = s_fault_latched;

    return status;
}

BaseType_t device_core_init(void)
{
    if (rgb_green_init() != ESP_OK)
    {
        return pdFAIL;
    }
    s_cmd_queue = xQueueCreate(2, sizeof(app_cmd_t));
    return (s_cmd_queue != NULL) ? pdPASS : pdFAIL;
}

BaseType_t device_core_submit(app_cmd_t cmd)
{
    return xQueueSend(s_cmd_queue, &cmd, 0);
}

BaseType_t device_core_debug_try_pop(app_cmd_t *cmd)
{
    return xQueueReceive(s_cmd_queue, cmd, 0);
}

BaseType_t device_core_recover(void)
{
    // 当前没有锁定故障
    if (!s_fault_latched)
    {
        return pdFAIL;
    }

    // 请求 L3 恢复
    if (!servo_recover())
    {
        return pdFAIL;
    }

    // 确认 L3 已经就绪
    if (servo_get_status() != SERVO_READY)
    {
        return pdFAIL;
    }

    // 解除 L4 调度锁定
    s_fault_latched = false;

    return pdPASS;
}

void device_step(uint32_t now_ms)
{
    if (s_fault_latched)
    {
        return;
    }

    // 检查在途命令是否超时
    if (s_has_active_cmd)
    {
        uint32_t elapsed_ms = now_ms - s_active_start_ms;

        if (elapsed_ms >= ACTION_TIMEOUT_MS)
        {
            servo_abort();

            s_has_active_cmd = false;
            s_fault_latched = true;

            printf("TIMEOUT cmd=%u elapsed=%u ms\n",
                   (unsigned)s_active_cmd,
                   (unsigned)elapsed_ms);

            return;
        }
    }

    servo_step(now_ms);

    if (s_has_active_cmd)
    {
        servo_state_t state = servo_get_status();

        if (state == SERVO_FAILED)
        {
            s_has_active_cmd = false;
            s_fault_latched = true;

            printf("FAILED cmd=%u\n",
                   (unsigned)s_active_cmd);
        }
        else if (state == SERVO_READY)
        {
            s_has_active_cmd = false;

            printf("DONE cmd=%u\n",
                   (unsigned)s_active_cmd);
        }

        return;
    }

    app_cmd_t cmd;
    if (xQueuePeek(s_cmd_queue, &cmd, 0) != pdPASS)
    {
        return;
    }

    servo_press_direction_t direction;
    switch (cmd)
    {
    case APP_CMD_ON:
        direction = SERVO_PRESS_LEFT;
        break;
    case APP_CMD_OFF:
        direction = SERVO_PRESS_RIGHT;
        break;
    default:
        xQueueReceive(s_cmd_queue, &cmd, 0);
        printf("REJECTED %u\n", (unsigned)cmd);
        return;
    }

    if (servo_press_start(direction) == SERVO_START_ACCEPTED)
    {
        xQueueReceive(s_cmd_queue, &s_active_cmd, 0);
        s_has_active_cmd = true;
        s_active_start_ms = now_ms;
        printf("START %u\n", (unsigned)s_active_cmd);
    }
}

void indicator_step(uint32_t now_ms)
{
    static bool green_on = false;
    uint32_t elapsed_ms = now_ms - s_active_start_ms;
    bool want_on = s_has_active_cmd && (elapsed_ms / INDICATOR_HALF_PERIOD_MS) % 2u == 0u;

    if (want_on != green_on && rgb_green_set(want_on) == ESP_OK)
    {
        green_on = want_on;
    }
}
