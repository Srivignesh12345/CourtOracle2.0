#include "motor_control.h"
#include "pin_config.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "MOTOR_CTRL";

static motor_state_t left_motor = {0, MOTOR_STOP};
static motor_state_t right_motor = {0, MOTOR_STOP};

// LEDC channels for PWM
#define LEDC_TIMER          LEDC_TIMER_0
#define LEDC_MODE           LEDC_LOW_SPEED_MODE
#define LEDC_CHANNEL_LEFT   LEDC_CHANNEL_0
#define LEDC_CHANNEL_RIGHT  LEDC_CHANNEL_1

void motor_control_init(void) {
    ESP_LOGI(TAG, "Initializing motor control");

    // Configure direction pins
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << MOTOR_LEFT_IN1) | (1ULL << MOTOR_LEFT_IN2) |
                        (1ULL << MOTOR_RIGHT_IN3) | (1ULL << MOTOR_RIGHT_IN4),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // Set initial state (stop)
    gpio_set_level(MOTOR_LEFT_IN1, 0);
    gpio_set_level(MOTOR_LEFT_IN2, 0);
    gpio_set_level(MOTOR_RIGHT_IN3, 0);
    gpio_set_level(MOTOR_RIGHT_IN4, 0);

    // Configure LEDC PWM for speed control
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER,
        .freq_hz = MOTOR_PWM_FREQ,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&timer_conf);

    // Configure LEDC channels
    ledc_channel_config_t left_channel = {
        .channel = LEDC_CHANNEL_LEFT,
        .duty = 0,
        .gpio_num = MOTOR_LEFT_ENA,
        .speed_mode = LEDC_MODE,
        .timer_sel = LEDC_TIMER
    };
    ledc_channel_config(&left_channel);

    ledc_channel_config_t right_channel = {
        .channel = LEDC_CHANNEL_RIGHT,
        .duty = 0,
        .gpio_num = MOTOR_RIGHT_ENB,
        .speed_mode = LEDC_MODE,
        .timer_sel = LEDC_TIMER
    };
    ledc_channel_config(&right_channel);

    ESP_LOGI(TAG, "Motor control initialized");
}

void motor_set_left(int16_t speed) {
    // Clamp speed to valid range
    if (speed > MOTOR_PWM_MAX) speed = MOTOR_PWM_MAX;
    if (speed < -MOTOR_PWM_MAX) speed = -MOTOR_PWM_MAX;

    left_motor.speed = speed;

    if (speed == 0) {
        left_motor.direction = MOTOR_STOP;
        gpio_set_level(MOTOR_LEFT_IN1, 0);
        gpio_set_level(MOTOR_LEFT_IN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_LEFT, 0);
    } else if (speed > 0) {
        left_motor.direction = MOTOR_FORWARD;
        gpio_set_level(MOTOR_LEFT_IN1, 1);
        gpio_set_level(MOTOR_LEFT_IN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_LEFT, speed);
    } else {
        left_motor.direction = MOTOR_BACKWARD;
        gpio_set_level(MOTOR_LEFT_IN1, 0);
        gpio_set_level(MOTOR_LEFT_IN2, 1);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_LEFT, -speed);
    }

    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_LEFT);
}

void motor_set_right(int16_t speed) {
    // Clamp speed to valid range
    if (speed > MOTOR_PWM_MAX) speed = MOTOR_PWM_MAX;
    if (speed < -MOTOR_PWM_MAX) speed = -MOTOR_PWM_MAX;

    right_motor.speed = speed;

    if (speed == 0) {
        right_motor.direction = MOTOR_STOP;
        gpio_set_level(MOTOR_RIGHT_IN3, 0);
        gpio_set_level(MOTOR_RIGHT_IN4, 0);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_RIGHT, 0);
    } else if (speed > 0) {
        right_motor.direction = MOTOR_FORWARD;
        gpio_set_level(MOTOR_RIGHT_IN3, 1);
        gpio_set_level(MOTOR_RIGHT_IN4, 0);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_RIGHT, speed);
    } else {
        right_motor.direction = MOTOR_BACKWARD;
        gpio_set_level(MOTOR_RIGHT_IN3, 0);
        gpio_set_level(MOTOR_RIGHT_IN4, 1);
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL_RIGHT, -speed);
    }

    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL_RIGHT);
}

void motor_stop_all(void) {
    motor_set_left(0);
    motor_set_right(0);
    ESP_LOGI(TAG, "All motors stopped");
}

void motor_set_speeds(int16_t left, int16_t right) {
    motor_set_left(left);
    motor_set_right(right);
}

motor_state_t motor_get_left_state(void) {
    return left_motor;
}

motor_state_t motor_get_right_state(void) {
    return right_motor;
}
