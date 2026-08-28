#ifndef SAFETY_H
#define SAFETY_H

#include <stdint.h>
#include <stdbool.h>

// Emergency stop reasons
#define EMERGENCY_NONE           0
#define EMERGENCY_OBSTACLE       1
#define EMERGENCY_TIP_OVER       2
#define EMERGENCY_LOW_BATTERY    3
#define EMERGENCY_WATCHDOG       4
#define EMERGENCY_BUTTON         5
#define EMERGENCY_COMM_LOST      6

// Function prototypes
void safety_init(void);
void safety_task(void *pvParameters);
void trigger_emergency_stop(const char *reason);
bool is_emergency_stop_active(void);
void clear_emergency_stop(void);
uint16_t get_battery_voltage(void);
void update_command_timestamp(void);

#endif // SAFETY_H
