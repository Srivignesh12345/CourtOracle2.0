#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

// Function prototypes
void communication_init(void);
void communication_task(void *pvParameters);
bool send_telemetry(telemetry_packet_t *tel);
bool send_status(void);
bool send_obstacle_alert(uint16_t distance, uint8_t direction);
bool send_imu_data(const imu_data_t *imu);
bool send_emergency(uint8_t reason_code, const char *reason_str);
void process_command(const command_packet_t *cmd);
void update_command_timestamp(void);

#endif // COMMUNICATION_H
