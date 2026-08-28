#include "protocol.h"
#include <string.h>

uint8_t calculate_checksum(const uint8_t *data, uint8_t len) {
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

int parse_command(const uint8_t *buffer, uint8_t len, command_packet_t *cmd) {
    if (len < 6) return -1; // Minimum packet size
    
    if (buffer[0] != HEADER_BYTE || buffer[len-1] != FOOTER_BYTE) {
        return -1;
    }
    
    cmd->header = buffer[0];
    cmd->cmd = buffer[1];
    cmd->length = buffer[2];
    
    if (len < cmd->length + 5) return -1;
    
    memcpy(cmd->payload, &buffer[3], cmd->length);
    cmd->checksum = buffer[3 + cmd->length];
    cmd->footer = buffer[4 + cmd->length];
    
    // Verify checksum
    uint8_t calc_checksum = calculate_checksum(buffer, 3 + cmd->length);
    if (calc_checksum != cmd->checksum) {
        return -1;
    }
    
    return 0;
}

int build_telemetry(telemetry_packet_t *tel, uint8_t tel_type, const void *payload, uint8_t payload_len) {
    tel->header = HEADER_BYTE;
    tel->tel_type = tel_type;
    tel->length = payload_len;
    memcpy(tel->payload, payload, payload_len);
    tel->checksum = calculate_checksum((uint8_t*)tel, 3 + payload_len);
    tel->footer = FOOTER_BYTE;
    return 3 + payload_len + 2; // Total length
}
