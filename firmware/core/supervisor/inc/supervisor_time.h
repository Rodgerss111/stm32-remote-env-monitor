#ifndef SUPERVISOR_TIME_H
#define SUPERVISOR_TIME_H

#include <stdint.h>

/**
 * @brief Initialise the time base.
 *
 * Reads the RTC and, if necessary, restores the telemetry epoch from
 * the battery‑backed SRAM2 region (see Phase 1). Must be called once
 * after reset, before any other time function.
 */
void Supervisor_InitTime(void);

/**
 * @brief Get the current uptime in seconds.
 *
 * Returns the number of seconds elapsed since the RTC epoch was
 * established. This value is monotonic and survives Stop 2 sleep
 * because the RTC continues running from the LSE.
 *
 * @return Uptime in seconds (wraps after ~136 years).
 */
uint32_t Supervisor_GetUptime(void);

/**
 * @brief Get the absolute epoch timestamp (UTC) if known.
 *
 * The epoch is set once during provisioning (via BLE or LoRaWAN)
 * and persisted in SRAM2. After a power‑on reset, Supervisor_InitTime()
 * restores it. If the epoch has never been set, returns 0.
 *
 * @return Unix epoch seconds, or 0 if invalid.
 */
uint32_t Supervisor_GetEpochSeconds(void);

#endif /* SUPERVISOR_TIME_H */