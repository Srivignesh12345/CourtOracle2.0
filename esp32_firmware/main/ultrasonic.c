#include "ultrasonic.h"
#include "pin_config.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "ULTRASONIC";

bool ultrasonic_init(void) {
    ESP_LOGI(TAG, "Initializing HC-SR04 ultrasonic sensor");

    // Configure trigger pin as output
    gpio_config_t trigger_conf = {
        .pin_bit_mask = (1ULL << ULTRASONIC_TRIGGER),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&trigger_conf);
    gpio_set_level(ULTRASONIC_TRIGGER, 0);

    // Configure echo pin as input
    gpio_config_t echo_conf = {
        .pin_bit_mask = (1ULL << ULTRASONIC_ECHO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&echo_conf);

    ESP_LOGI(TAG, "Ultrasonic sensor initialized");
    return true;
}

uint16_t ultrasonic_read_distance(void) {
    // Send 10us trigger pulse
    gpio_set_level(ULTRASONIC_TRIGGER, 0);
    esp_rom_delay_us(2);
    gpio_set_level(ULTRASONIC_TRIGGER, 1);
    esp_rom_delay_us(10);
    gpio_set_level(ULTRASONIC_TRIGGER, 0);

    // Wait for echo to go high
    int64_t start_time = esp_timer_get_time();
    while (gpio_get_level(ULTRASONIC_ECHO) == 0) {
        if ((esp_timer_get_time() - start_time) > 30000) {
            ESP_LOGW(TAG, "Ultrasonic timeout waiting for echo high");
            return 0;
        }
    }

    // Measure echo pulse width
    int64_t echo_start = esp_timer_get_time();
    while (gpio_get_level(ULTRASONIC_ECHO) == 1) {
        if ((esp_timer_get_time() - echo_start) > 30000) {
            ESP_LOGW(TAG, "Ultrasonic timeout waiting for echo low");
            return 0;
        }
    }
    int64_t echo_end = esp_timer_get_time();

    // Calculate distance (speed of sound = 343 m/s)
    // Distance = (echo_time_us * 343) / (2 * 10000) cm
    uint16_t distance_cm = (uint16_t)((echo_end - echo_start) * 343 / 20000);

    return distance_cm;
}

bool ultrasonic_obstacle_detected(uint16_t threshold_cm) {
    uint16_t distance = ultrasonic_read_distance();
    return (distance > 0 && distance < threshold_cm);
}
