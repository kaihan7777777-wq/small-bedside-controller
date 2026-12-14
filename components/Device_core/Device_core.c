#include "Device_core.h"
#include "freertos/queue.h"
#include "freertos/FreeRTOS.h"
#include "Servo_driver.h"
#include "RGB_driver.h"
#include <stdbool.h>
#include <stdio.h>

#define INDICATOR_HALF_PERIOD_MS 100u

static QueueHandle_t s_cmd_queue = NULL;

static bool s_has_active_cmd = false;
static app_cmd_t s_active_cmd;
static uint32_t s_active_start_ms;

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

void device_step(uint32_t now_ms)
{
    servo_step(now_ms);

    if (s_has_active_cmd)
    {
        if (servo_get_status() == SERVO_READY)
        {
            //printf("DONE %u\n", (unsigned)s_active_cmd);
            s_has_active_cmd = false;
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
        //printf("START %u\n", (unsigned)s_active_cmd);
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
