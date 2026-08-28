#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdint.h>
#include <stdbool.h>

// Ultrasonic sensor data
typedef struct {
    uint16_t distance_cm;
    uint8_t direction;  // 0=front
} ultrasonic_data_t;

// Function prototypes
bool ultrasonic_init(void);
uint16_t ultrasonic_read_distance(void);
bool ultrasonic_obstacle_detected(uint16_t threshold_cm);

#endif // ULTRASONIC_H
