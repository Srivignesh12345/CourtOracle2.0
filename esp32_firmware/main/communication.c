#include "communication.h"
#include "pin_config.h"
#include "motor_control.h"
#include "imu_sensor.h"
#include "ultrasonic.h"
#include "safety.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "COMMUNICATION";

void update_command_timestamp(void) {
    extern uint32_t last_command_time;
    last_command_time = esp_timer_get_time() / 1000;
}

bool send_telemetry(telemetry_packet_t *tel) {
    uint8_t total_len = tel->length + 5;
    uart_write_bytes(UART_PORT, (const char*)tel, total_len);
    return true;
}

bool send_status(void) {
    telemetry_packet_t tel;
    status_payload_t payload;
    
    motor_state_t left = motor_get_left_state();
    motor_state_t right = motor_get_right_state();
    
    payload.left_speed = left.speed;
    payload.right_speed = right.speed;
    payload.battery_mv = get_battery_voltage();
    payload.uptime_ms = esp_timer_get_time() / 1000;
    
    build_telemetry(&tel, TEL_STATUS, &payload, sizeof(payload));
    return send_telemetry(&tel);
}

bool send_obstacle_alert(uint16_t distance, uint8_t direction) {
    telemetry_packet_t tel;
    obstacle_payload_t payload;
    
    payload.distance_cm = distance;
    payload.direction = direction;
    
    build_telemetry(&tel, TEL_OBSTACLE, &payload, sizeof(payload));
    return send_telemetry(&tel);
}

bool send_imu_data(const imu_data_t *imu) {
    telemetry_packet_t tel;
    
    build_telemetry(&tel, TEL_IMU_DATA, imu, sizeof(imu_data_t));
    return send_telemetry(&tel);
}

bool send_emergency(uint8_t reason_code, const char *reason_str) {
    telemetry_packet_t tel;
    emergency_payload_t payload;
    
    payload.reason_code = reason_code;
    strncpy(payload.reason_str, reason_str, sizeof(payload.reason_str) - 1);
    payload.reason_str[sizeof(payload.reason_str) - 1] = '\0';
    
    build_telemetry(&tel, TEL_EMERGENCY, &payload, sizeof(payload));
    return send_telemetry(&tel);
}

void process_command(const command_packet_t *cmd) {
    update_command_timestamp();
    
    switch (cmd->cmd) {
        case CMD_MOVE_FORWARD: {
            int16_t speed = (int16_t)((cmd->payload[0] << 8) | cmd->payload[1]);
            motor_set_speeds(speed, speed);
            ESP_LOGI(TAG, "MOVE_FORWARD speed=%d", speed);
            break;
        }
        case CMD_MOVE_BACKWARD: {
            int16_t speed = (int16_t)((cmd->payload[0] << 8) | cmd->payload[1]);
            motor_set_speeds(-speed, -speed);
            ESP_LOGI(TAG, "MOVE_BACKWARD speed=%d", speed);
            break;
        }
        case CMD_TURN_LEFT: {
            int16_t speed = (int16_t)((cmd->payload[0] << 8) | cmd->payload[1]);
            motor_set_speeds(-speed, speed);
            ESP_LOGI(TAG, "TURN_LEFT speed=%d", speed);
            break;
        }
        case CMD_TURN_RIGHT: {
            int16_t speed = (int16_t)((cmd->payload[0] << 8) | cmd->payload[1]);
            motor_set_speeds(speed, -speed);
            ESP_LOGI(TAG, "TURN_RIGHT speed=%d", speed);
            break;
        }
        case CMD_STOP:
            motor_stop_all();
            ESP_LOGI(TAG, "STOP");
            break;
        case CMD_SET_SPEED: {
            int16_t left = (int16_t)((cmd->payload[0] << 8) | cmd->payload[1]);
            int16_t right = (int16_t)((cmd->payload[2] << 8) | cmd->payload[3]);
            motor_set_speeds(left, right);
            ESP_LOGI(TAG, "SET_SPEED left=%d right=%d", left, right);
            break;
        }
        case CMD_GET_STATUS:
            send_status();
            ESP_LOGI(TAG, "GET_STATUS");
            break;
        case CMD_EMERGENCY_STOP:
            motor_stop_all();
            trigger_emergency_stop("Laptop command");
            ESP_LOGW(TAG, "EMERGENCY_STOP from laptop");
            break;
        default:
            ESP_LOGW(TAG, "Unknown command: 0x%02X", cmd->cmd);
            break;
    }
}

void communication_init(void) {
    ESP_LOGI(TAG, "Initializing UART communication");
    
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    
    uart_driver_install(UART_PORT, 1024 * 2, 1024 * 2, 0, NULL, 0);
    uart_param_config(UART_PORT, &uart_config);
    uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    
    ESP_LOGI(TAG, "UART communication initialized");
}

void communication_task(void *pvParameters) {
    uint8_t buffer[128];
    
    while (1) {
        int len = uart_read_bytes(UART_PORT, buffer, sizeof(buffer), pdMS_TO_TICKS(100));
        
        if (len > 0) {
            command_packet_t cmd;
            if (parse_command(buffer, len, &cmd) == 0) {
                process_command(&cmd);
            }
        }
    }
}
