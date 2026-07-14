#ifndef ERROR_CODES_H
#define ERROR_CODES_H

#include <stdint.h>

typedef enum {
    ORIGIN_SENSOR  = 1,
    ORIGIN_STORAGE = 2,
    ORIGIN_COMMS   = 3,
    ORIGIN_SYSTEM  = 4
} error_origin_t;

/* Storage Error Codes */
#define STORAGE_ERR_INIT      1
#define STORAGE_ERR_WRITE     2

/* Sensor Error Codes */
#define SENSOR_ERR_READ_FAIL  10
#define SENSOR_ERR_BUS_STUCK  11

#endif