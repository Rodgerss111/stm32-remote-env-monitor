#ifndef SUPERVISOR_TYPES_H
#define SUPERVISOR_TYPES_H

#include <stdint.h>

typedef enum {
    ORIGIN_SENSOR,
    ORIGIN_STORAGE,
    ORIGIN_COMMS,
    ORIGIN_POWER,
    ORIGIN_SYSTEM
} error_origin_t;

typedef enum {
    TASK_ID_SENSE,
    TASK_ID_STORAGE,
    TASK_ID_COMMS,
    TASK_COUNT
} task_id_t;

typedef struct {
    uint32_t interval_sec;
    uint32_t grace_period_sec;
    uint32_t last_activity_ts;
} task_monitor_t;

#endif