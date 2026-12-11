#include "Servo_driver.h"

/* 软件练习值，实际舵机时长待标定 */
#define SERVO_HOLD_MS    200u
#define SERVO_RETURN_MS  100u



static uint32_t s_phase_start_ms;
static servo_state_t s_state = SERVO_READY;
static servo_press_direction_t s_direction;

servo_start_result_t servo_press_start(servo_press_direction_t direction)
{
    if (s_state != SERVO_READY) {
        return SERVO_START_BUSY;
    }

    s_direction = direction;
    s_state = SERVO_PRESSING;
    return SERVO_START_ACCEPTED;
}

void servo_step(uint32_t now_ms)
{
    switch (s_state) {
    case SERVO_READY:
        return;

    case SERVO_PRESSING:
        /* 后续在这里按 s_direction 输出按压 PWM */
        s_phase_start_ms = now_ms;
        s_state = SERVO_HOLDING;
        return;

    case SERVO_HOLDING:
        if (now_ms - s_phase_start_ms >= SERVO_HOLD_MS) {
            /* 后续在这里输出回中 PWM */
            s_phase_start_ms = now_ms;
            s_state = SERVO_RETURNING;
        }
        return;

    case SERVO_RETURNING:
        if (now_ms - s_phase_start_ms >= SERVO_RETURN_MS) {
            s_state = SERVO_READY;
        }
        return;
    }
}

servo_state_t servo_get_status(void)
{
    return s_state;
}