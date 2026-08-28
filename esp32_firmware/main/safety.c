#include "safety.h"
#include "pin_config.h"
#include "motor_control.h"
#include "imu_sensor.h"
#include "ultrasonic.h"
#include "communication.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_task_wdt.h"
#include <string.h>

static const char *TAG = "SAFETY";

static bool emergency_active = false;
static char emergency_reason[32] = "";
static uint32_t last_command_time = 0;
static const uint32_t COMMAND_TIMEOUT_MS = 2000; // 2 seconds

void safety_init(void) {
    ESP_LOGI(TAG, "Initializing safety systems");

    // Configure emergency stop button
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << EMERGENCY_STOP_BTN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&btn_conf);

    // Configure status LED
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << STATUS_LED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_conf);
    gpio_set_level(STATUS_LED, 0);

    // Initialize watchdog timer
    esp_task_wdt_init(5, true); // 5 second timeout
    esp_task_wdt_add(NULL);

    ESP_LOGI(TAG, "Safety systems initialized");
}

void trigger_emergency_stop(const char *reason) {
    if (!emergency_active) {
        emergency_active = true;
        strncpy(emergency_reason, reason, sizeof(emergency_reason) - 1);
        emergency_reason[sizeof(emergency_reason) - 1] = '\0';
        
        motor_stop_all();
        gpio_set_level(STATUS_LED, 1); // Turn on LED to indicate emergency
        
        ESP_LOGE(TAG, "EMERGENCY STOP triggered: %s", reason);
        send_emergency(EMERGENCY_NONE, reason);
    }
}

bool is_emergency_stop_active(void) {
    return emergency_active;
}

void clear_emergency_stop(void) {
    emergency_active = false;
    emergency_reason[0] = '\0';
    gpio_set_level(STATUS_LED, 0);
    ESP_LOGI(TAG, "Emergency stop cleared");
}

uint16_t get_battery_voltage(void) {
    // Read battery voltage using ADC (assuming ADC1_CHANNEL_0 on GPIO 36)
    // This is a simplified implementation - adjust based on actual hardware
    // Voltage divider: 100k/100k for 3.3V max input
    // Battery voltage = ADC_value * 2 * 3.3 / 4095
    
    // For now, return a simulated value
    // In production, use adc1_get_raw(ADC1_CHANNEL_0) and convert
    return 12000; // 12.0V simulated
}

void update_command_timestamp(void) {
    last_command_time = esp_timer_get_time() / 1000;
}

void safety_task(void *pvParameters) {
    ESP_LOGI(TAG, "Safety monitor task started");

    while (1) {
        // Feed watchdog
        esp_task_wdt_reset();

        // Check emergency stop button
        if (gpio_get_level(EMERGENCY_STOP_BTN) == 0) {
            trigger_emergency_stop("Button pressed");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // Check for obstacles (if moving forward)
        if (!emergency_active) {
            motor_state_t left = motor_get_left_state();
            motor_state_t right = motor_get_right_state();
            
            if ((left.speed > 50 || right.speed > 50) && 
                ultrasonic_obstacle_detected(30)) {
                trigger_emergency_stop("Obstacle detected");
            }
        }

        // Check for tip-over using IMU
        if (!emergency_active) {
            imu_data_t imu;
            if (imu_read_data(&imu)) {
                // If pitch or roll exceeds 45 degrees, consider it tip-over
                if (abs(imu.pitch) > 4500 || abs(imu.roll) > 4500) {
                    trigger_emergency_stop("Tip-over detected");
                }
            }
        }

        // Check battery voltage
        uint16_t battery_mv = get_battery_voltage();
        if (battery_mv < 10000) { // Below 10V
            ESP_LOGW(TAG, "Low battery: %dmV", battery_mv);
            if (battery_mv < 9000) { // Below 9V - critical
                trigger_emergency_stop("Low battery");
            }
        }

        // Check communication timeout
        uint32_t current_time = esp_timer_get_time() / 1000;
        if (current_time - last_command_time > COMMAND_TIMEOUT_MS) {
            ESP_LOGW(TAG, "Communication timeout - stopping motors");
            motor_stop_all();
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
