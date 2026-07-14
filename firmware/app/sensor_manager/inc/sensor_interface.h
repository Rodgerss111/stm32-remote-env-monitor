#ifndef SENSOR_INTERFACE_H
#define SENSOR_INTERFACE_H

#include <stdint.h>
#include "telemetry_storage.h"

#define SENSOR_VAL_INVALID  0xFFFF

typedef enum {
    SENSOR_OK = 0,
    SENSOR_ERR_BUSY,
    SENSOR_ERR_AUTH,    
    SENSOR_ERR_COMM,    
    SENSOR_ERR_CRC,     // New: I2C Data Integrity Failure
    SENSOR_ERR_RANGE    
} sensor_status_t;

typedef struct {
    sensor_status_t (*init)(void *ctx);
    sensor_status_t (*read)(void *ctx, telemetry_record_t *out);
    const char *name;
    void *context; 
} sensor_driver_t;

#endif