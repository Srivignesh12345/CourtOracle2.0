#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include <stdint.h>

// Motor Driver (L298N/TB6612FNG) Pin Assignments
#define MOTOR_LEFT_IN1      GPIO_NUM_16
#define MOTOR_LEFT_IN2      GPIO_NUM_17
#define MOTOR_RIGHT_IN3     GPIO_NUM_18
#define MOTOR_RIGHT_IN4     GPIO_NUM_19
#define MOTOR_LEFT_ENA      GPIO_NUM_21  // PWM
#define MOTOR_RIGHT_ENB     GPIO_NUM_22  // PWM

// MPU6050 I2C Pin Assignments (using GPIO 25/26 to avoid motor pin conflicts)
#define I2C_SDA             GPIO_NUM_25
#define I2C_SCL             GPIO_NUM_26

// HC-SR04 Ultrasonic Sensor Pin Assignments
#define ULTRASONIC_TRIGGER  GPIO_NUM_4
#define ULTRASONIC_ECHO    GPIO_NUM_5

// Status LED
#define STATUS_LED         GPIO_NUM_2

// Emergency Stop Button
#define EMERGENCY_STOP_BTN GPIO_NUM_0

// PWM Configuration
#define MOTOR_PWM_FREQ     1000    // Hz
#define MOTOR_PWM_RESOLUTION  8    // 8-bit resolution (0-255)
#define MOTOR_PWM_MAX      255

// I2C Configuration
#define I2C_PORT           I2C_NUM_0
#define I2C_FREQ            400000 // 400kHz

// UART Configuration
#define UART_PORT           UART_NUM_0
#define UART_BAUD_RATE      115200
#define UART_TX_PIN         GPIO_NUM_1
#define UART_RX_PIN         GPIO_NUM_3

#endif // PIN_CONFIG_H
