#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include "sensor_interface.h"   // sensor_status_t, sensor_driver_t
#include "telemetry_storage.h"  // telemetry_record_t

/**
 * @brief Read all registered sensors and populate a telemetry record.
 *
 * The function iterates over the internal sensor registry, calls each
 * driver's init() and read() methods, and fills the provided record.
 * Unused fields are set to sentinel values (e.g. 0xFFFF) by the manager.
 *
 * @param out  Pointer to the telemetry record to fill. Must not be NULL.
 * @return     SENSOR_OK if at least one driver succeeded (or registry empty),
 *             otherwise the last encountered error.
 */
sensor_status_t Sensor_ReadAll(telemetry_record_t *out);

#endif /* SENSOR_MANAGER_H */