#pragma once

#include <stdint.h>
#include <config.h>

typedef enum {
    EVENT_NONE = 0,
    EVENT_ROTATE_CW,
    EVENT_ROTATE_CCW,
    EVENT_BUTTON_PRESS
} InputEvent_t;

typedef struct {
    uint8_t data[History_buffer_LEN];
    uint8_t head_index;
    uint8_t data_count;
} History_t;

typedef struct {
    uint8_t  cpu_usage;    // %
    uint8_t  ram_usage;    // %
    uint8_t  gpu_usage;
    uint8_t    gpu_temp;
    float    temperature;  // C
    float    humidity;     // %
    uint32_t uptime_sec;   // s
    bool     wifi_connected;
    bool     alarm_overheat;

    History_t cpu_usage_history;
    History_t gpu_usage_history;
} SystemData_t;