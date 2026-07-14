#include "sensor_interface.h"
#include <string.h>

extern sensor_driver_t sht3x_driver;
static sensor_driver_t* sensor_registry[] = { &sht3x_driver };
#define SENSOR_COUNT (sizeof(sensor_registry) / sizeof(sensor_registry[0]))

sensor_status_t Sensor_ReadAll(telemetry_record_t *out) {
    if (out == NULL) return SENSOR_ERR_COMM;

    /* Initialize all sensor fields to 'Invalid' sentinel to prevent stack leakage */
    out->temperature = (int16_t)0x7FFF; // Max positive for int16
    out->humidity    = SENSOR_VAL_INVALID;
    out->air_quality = SENSOR_VAL_INVALID;
    memset(out->reserved, 0x00, sizeof(out->reserved));

    sensor_status_t final_status = SENSOR_OK;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        /* init is called every cycle because the sensor rail is power-gated */
        sensor_status_t stat = sensor_registry[i]->init(sensor_registry[i]->context);
        if (stat == SENSOR_OK) {
            stat = sensor_registry[i]->read(sensor_registry[i]->context, out);
        }

        if (stat != SENSOR_OK) {
            final_status = stat; 
        }
    }
    return final_status;
}