#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SERVO_READY,
    SERVO_PRESSING,
    SERVO_HOLDING,
    SERVO_RETURNING,
    SERVO_FAILED
} servo_state_t;

typedef enum {
    SERVO_PRESS_LEFT,
    SERVO_PRESS_RIGHT
} servo_press_direction_t;

typedef enum {
    SERVO_START_ACCEPTED,
    SERVO_START_BUSY
} servo_start_result_t;

bool servo_recover(void);

void servo_step(uint32_t now_ms);

void servo_abort(void);

servo_state_t servo_get_status(void);

servo_start_result_t servo_press_start(servo_press_direction_t direction);
