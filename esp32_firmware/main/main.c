#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "motor_control.h"
#include "imu_sensor.h"
#include "ultrasonic.h"
#include "communication.h"
#include "safety.h"
#include "protocol.h"

static const char *TAG = "MAIN";

void app_main(void) {
    ESP_LOGI(TAG, "CourtOracle Robot Firmware Starting...");
    
    // Initialize hardware components
    motor_control_init();
    
    if (!imu_init()) {
        ESP_LOGE(TAG, "Failed to initialize IMU");
    } else {
        imu_calibrate();
    }
    
    if (!ultrasonic_init()) {
        ESP_LOGE(TAG, "Failed to initialize ultrasonic sensor");
    }
    
    safety_init();
    communication_init();
    
    ESP_LOGI(TAG, "All hardware initialized");
    
    // Create tasks
    xTaskCreate(communication_task, "communication", 4096, NULL, 5, NULL);
    xTaskCreate(safety_task, "safety", 4096, NULL, 6, NULL);
    
    // Main telemetry loop
    imu_data_t imu_data;
    uint32_t last_imu_send = 0;
    uint32_t last_status_send = 0;
    
    while (1) {
        uint32_t current_time = esp_timer_get_time() / 1000;
        
        // Send IMU data every 100ms
        if (current_time - last_imu_send > 100) {
            if (imu_read_data(&imu_data)) {
                send_imu_data(&imu_data);
            }
            last_imu_send = current_time;
        }
        
        // Send status every 500ms
        if (current_time - last_status_send > 500) {
            send_status();
            last_status_send = current_time;
        }
        
        // Check ultrasonic for obstacles
        uint16_t distance = ultrasonic_read_distance();
        if (distance > 0 && distance < 50) {
            send_obstacle_alert(distance, 0);
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
