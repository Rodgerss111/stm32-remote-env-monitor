#ifndef COMMS_INTERFACE_H
#define COMMS_INTERFACE_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    COMMS_OK = 0,
    COMMS_ERR_BUSY,
    COMMS_ERR_NO_NETWORK,
    COMMS_ERR_PARAM,
    COMMS_ERR_RADIO
} comms_status_t;

/**
 * @brief Transport-agnostic API for Application Layer
 */
comms_status_t Comms_Init(void);
comms_status_t Comms_Process(void); // To be called in Superloop
comms_status_t Comms_SendTelemetry(const uint8_t *data, uint8_t len);
bool Comms_IsReady(void);

#endif