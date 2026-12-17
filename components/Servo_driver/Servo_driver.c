#include "Servo_driver.h"
#include <stdbool.h>
#include <stdio.h>

#define TEST_PWM_FAILURE 0
#define TEST_ACTION_TIMEOUT 0

/* 软件练习值，实际舵机时长待标定 */
#define SERVO_HOLD_MS 200u
#define SERVO_RETURN_MS 100u

static uint32_t s_phase_start_ms;
static servo_state_t s_state = SERVO_READY;
static servo_press_direction_t s_direction;
static bool s_timeout_injected = false;
static bool s_hold_stalled = false;

bool servo_recover(void)
{
    if (s_state != SERVO_FAILED)
    {
        return false;
    }

    s_state = SERVO_READY;

    return true;
}

void servo_abort(void)
{
    // 解除模拟卡滞
    s_hold_stalled = false;

    // 终止当前动作，进入故障状态
    s_state = SERVO_FAILED;
}

static int test_pwm_set(servo_press_direction_t direction)
{
    static bool injected = false;

    if (TEST_PWM_FAILURE &&
        !injected &&
        direction == SERVO_PRESS_RIGHT)
    {
        injected = true;
        return -1;
    }

    return 0;
}

servo_start_result_t servo_press_start(servo_press_direction_t direction)
{
    if (s_state != SERVO_READY)
    {
        return SERVO_START_BUSY;
    }

    s_direction = direction;
    s_state = SERVO_PRESSING;
    return SERVO_START_ACCEPTED;
}

void servo_step(uint32_t now_ms)
{
    switch (s_state)
    {
    case SERVO_READY:
        return;

    case SERVO_PRESSING:
    {
        int ret = test_pwm_set(s_direction);

        if (ret != 0)
        {
            s_state = SERVO_FAILED;

            printf("PWM ERROR ret=%d\n", ret);

            return;
        }

        s_phase_start_ms = now_ms;
        s_state = SERVO_HOLDING;

        if (TEST_ACTION_TIMEOUT &&
            !s_timeout_injected &&
            s_direction == SERVO_PRESS_RIGHT)
        {
            s_timeout_injected = true;
            s_hold_stalled = true;

            printf("INJECT ACTION STALL\n");
        }

        return;
    }
    case SERVO_HOLDING:

        if (s_hold_stalled)
        {
            return;
        }

        if (now_ms - s_phase_start_ms >= SERVO_HOLD_MS)
        {
            s_phase_start_ms = now_ms;
            s_state = SERVO_RETURNING;
        }

        return;

    case SERVO_RETURNING:
        if (now_ms - s_phase_start_ms >= SERVO_RETURN_MS)
        {
            s_state = SERVO_READY;
        }
        return;

    case SERVO_FAILED:
        return;
    }
}

servo_state_t servo_get_status(void)
{
    return s_state;
}