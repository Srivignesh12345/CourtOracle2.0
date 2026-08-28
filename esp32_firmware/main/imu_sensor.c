#include "imu_sensor.h"
#include "pin_config.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include <math.h>
#include <string.h>

static const char *TAG = "IMU_SENSOR";

// MPU6050 I2C address
#define MPU6050_ADDR         0x68
#define MPU6050_WHO_AM_I     0x75
#define MPU6050_PWR_MGMT_1   0x6B
#define MPU6050_PWR_MGMT_2   0x6C
#define MPU6050_SMPLRT_DIV   0x19
#define MPU6050_CONFIG       0x1A
#define MPU6050_GYRO_CONFIG  0x1B
#define MPU6050_ACCEL_CONFIG 0x1C
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_TEMP_OUT_H   0x41
#define MPU6050_GYRO_XOUT_H  0x43

// Calibration offsets
static int16_t accel_offset_x = 0;
static int16_t accel_offset_y = 0;
static int16_t accel_offset_z = 0;
static int16_t gyro_offset_x = 0;
static int16_t gyro_offset_y = 0;
static int16_t gyro_offset_z = 0;

static esp_err_t i2c_master_write(uint8_t reg, uint8_t data) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return ret;
}

static esp_err_t i2c_master_read(uint8_t reg, uint8_t *data, size_t len) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (MPU6050_ADDR << 1) | I2C_MASTER_READ, true);
    if (len > 1) {
        i2c_master_read(cmd, data, len - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data + len - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_PORT, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return ret;
}

bool imu_init(void) {
    ESP_LOGI(TAG, "Initializing MPU6050 IMU");

    // Configure I2C
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_FREQ
    };
    i2c_param_config(I2C_PORT, &conf);
    i2c_driver_install(I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);

    // Check WHO_AM_I register
    uint8_t who_am_i = 0;
    i2c_master_read(MPU6050_WHO_AM_I, &who_am_i, 1);
    if (who_am_i != 0x68) {
        ESP_LOGE(TAG, "MPU6050 not found (WHO_AM_I = 0x%02X)", who_am_i);
        return false;
    }

    // Wake up MPU6050
    i2c_master_write(MPU6050_PWR_MGMT_1, 0x00);
    i2c_master_write(MPU6050_PWR_MGMT_2, 0x00);

    // Configure sample rate (100Hz)
    i2c_master_write(MPU6050_SMPLRT_DIV, 9);

    // Configure DLPF (42Hz)
    i2c_master_write(MPU6050_CONFIG, 0x03);

    // Configure gyro (±500 deg/s)
    i2c_master_write(MPU6050_GYRO_CONFIG, 0x08);

    // Configure accelerometer (±4g)
    i2c_master_write(MPU6050_ACCEL_CONFIG, 0x08);

    ESP_LOGI(TAG, "MPU6050 initialized successfully");
    return true;
}

bool imu_read_data(imu_data_t *data) {
    uint8_t buffer[14];
    
    if (i2c_master_read(MPU6050_ACCEL_XOUT_H, buffer, 14) != ESP_OK) {
        return false;
    }

    // Read accelerometer data
    int16_t raw_ax = (int16_t)((buffer[0] << 8) | buffer[1]);
    int16_t raw_ay = (int16_t)((buffer[2] << 8) | buffer[3]);
    int16_t raw_az = (int16_t)((buffer[4] << 8) | buffer[5]);

    // Apply calibration
    raw_ax -= accel_offset_x;
    raw_ay -= accel_offset_y;
    raw_az -= accel_offset_z;

    // Convert to m/s^2 (sensitivity: 8192 LSB/g for ±4g)
    data->accel_x = (int16_t)((raw_ax * 9.81 * 100) / 8192);
    data->accel_y = (int16_t)((raw_ay * 9.81 * 100) / 8192);
    data->accel_z = (int16_t)((raw_az * 9.81 * 100) / 8192);

    // Read gyro data
    int16_t raw_gx = (int16_t)((buffer[8] << 8) | buffer[9]);
    int16_t raw_gy = (int16_t)((buffer[10] << 8) | buffer[11]);
    int16_t raw_gz = (int16_t)((buffer[12] << 8) | buffer[13]);

    // Apply calibration
    raw_gx -= gyro_offset_x;
    raw_gy -= gyro_offset_y;
    raw_gz -= gyro_offset_z;

    // Calculate pitch and roll from accelerometer (simplified)
    float ax = data->accel_x / 100.0f;
    float ay = data->accel_y / 100.0f;
    float az = data->accel_z / 100.0f;

    data->pitch = (int16_t)(atan2(ay, az) * 180.0f / M_PI * 100);
    data->roll = (int16_t)(atan2(-ax, sqrt(ay*ay + az*az)) * 180.0f / M_PI * 100);

    // Yaw from gyro integration (simplified - would need complementary filter in production)
    static float yaw = 0.0f;
    float gz = (raw_gz * 500.0f / 32768.0f) * M_PI / 180.0f; // deg/s to rad/s
    yaw += gz * 0.01f; // Assume 100Hz sampling
    data->yaw = (int16_t)(yaw * 100);

    return true;
}

void imu_calibrate(void) {
    ESP_LOGI(TAG, "Calibrating IMU - keep device still");
    
    int32_t sum_ax = 0, sum_ay = 0, sum_az = 0;
    int32_t sum_gx = 0, sum_gy = 0, sum_gz = 0;
    
    const int samples = 100;
    for (int i = 0; i < samples; i++) {
        uint8_t buffer[14];
        i2c_master_read(MPU6050_ACCEL_XOUT_H, buffer, 14);
        
        sum_ax += (int16_t)((buffer[0] << 8) | buffer[1]);
        sum_ay += (int16_t)((buffer[2] << 8) | buffer[3]);
        sum_az += (int16_t)((buffer[4] << 8) | buffer[5]);
        sum_gx += (int16_t)((buffer[8] << 8) | buffer[9]);
        sum_gy += (int16_t)((buffer[10] << 8) | buffer[11]);
        sum_gz += (int16_t)((buffer[12] << 8) | buffer[13]);
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    
    accel_offset_x = sum_ax / samples;
    accel_offset_y = sum_ay / samples;
    accel_offset_z = (sum_az / samples) - 8192; // Subtract 1g for Z axis
    gyro_offset_x = sum_gx / samples;
    gyro_offset_y = sum_gy / samples;
    gyro_offset_z = sum_gz / samples;
    
    ESP_LOGI(TAG, "Calibration complete - Offsets: AX=%d, AY=%d, AZ=%d, GX=%d, GY=%d, GZ=%d",
             accel_offset_x, accel_offset_y, accel_offset_z, gyro_offset_x, gyro_offset_y, gyro_offset_z);
}
