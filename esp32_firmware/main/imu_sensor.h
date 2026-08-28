#ifndef IMU_SENSOR_H
#define IMU_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

// IMU data structure
typedef struct {
    int16_t pitch;      // degrees * 100
    int16_t roll;       // degrees * 100
    int16_t yaw;        // degrees * 100
    int16_t accel_x;    // m/s^2 * 100
    int16_t accel_y;    // m/s^2 * 100
    int16_t accel_z;    // m/s^2 * 100
} imu_data_t;

// Function prototypes
bool imu_init(void);
bool imu_read_data(imu_data_t *data);
void imu_calibrate(void);

#endif // IMU_SENSOR_H
