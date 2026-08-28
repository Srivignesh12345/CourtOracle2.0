#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

// Motor direction
typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_BACKWARD
} motor_direction_t;

// Motor state structure
typedef struct {
    int16_t speed;          // -255 to 255
    motor_direction_t direction;
} motor_state_t;

// Function prototypes
void motor_control_init(void);
void motor_set_left(int16_t speed);
void motor_set_right(int16_t speed);
void motor_stop_all(void);
void motor_set_speeds(int16_t left, int16_t right);
motor_state_t motor_get_left_state(void);
motor_state_t motor_get_right_state(void);

#endif // MOTOR_CONTROL_H
