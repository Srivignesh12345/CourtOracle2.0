#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// Command Codes (Laptop -> ESP32)
#define CMD_MOVE_FORWARD    0x01
#define CMD_MOVE_BACKWARD   0x02
#define CMD_TURN_LEFT       0x03
#define CMD_TURN_RIGHT      0x04
#define CMD_STOP            0x05
#define CMD_SET_SPEED       0x06
#define CMD_GET_STATUS      0x07
#define CMD_EMERGENCY_STOP  0x08

// Telemetry Codes (ESP32 -> Laptop)
#define TEL_STATUS          0x10
#define TEL_OBSTACLE        0x11
#define TEL_IMU_DATA        0x12
#define TEL_EMERGENCY       0x13
#define TEL_ACK             0x14

// Protocol Constants
#define MAX_PAYLOAD_LEN     32
#define HEADER_BYTE         0xAA
#define FOOTER_BYTE         0x55

// Command Packet Structure
typedef struct __attribute__((packed)) {
    uint8_t header;
    uint8_t cmd;
    uint8_t length;
    uint8_t payload[MAX_PAYLOAD_LEN];
    uint8_t checksum;
    uint8_t footer;
} command_packet_t;

// Telemetry Packet Structure
typedef struct __attribute__((packed)) {
    uint8_t header;
    uint8_t tel_type;
    uint8_t length;
    uint8_t payload[MAX_PAYLOAD_LEN];
    uint8_t checksum;
    uint8_t footer;
} telemetry_packet_t;

// Specific Payload Structures
typedef struct __attribute__((packed)) {
    int16_t left_speed;
    int16_t right_speed;
    uint16_t battery_mv;
    uint32_t uptime_ms;
} status_payload_t;

typedef struct __attribute__((packed)) {
    uint16_t distance_cm;
    uint8_t direction;  // 0=front, 1=left, 2=right
} obstacle_payload_t;

typedef struct __attribute__((packed)) {
    int16_t pitch;
    int16_t roll;
    int16_t yaw;
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
} imu_payload_t;

typedef struct __attribute__((packed)) {
    uint8_t reason_code;
    char reason_str[16];
} emergency_payload_t;

// Function Prototypes
uint8_t calculate_checksum(const uint8_t *data, uint8_t len);
int parse_command(const uint8_t *buffer, uint8_t len, command_packet_t *cmd);
int build_telemetry(telemetry_packet_t *tel, uint8_t tel_type, const void *payload, uint8_t payload_len);

#endif // PROTOCOL_H
