#include "supervisor.h"
#include <stdatomic.h>

/* Atomic bitmask of healthy tasks */
static atomic_uint_least32_t healthy_tasks_mask = 0;

/* Defined in supervisor.h: #define REQUIRED_TASKS ((1<<TASK_SENSE) | (1<<TASK_COMMS) | (1<<TASK_LOG)) */

void Supervisor_ReportTaskHealthy(uint32_t task_bit) {
    atomic_fetch_or(&healthy_tasks_mask, task_bit);
}

/**
 * Main Supervision Logic - Executed in the Superloop or via High-Priority Timer
 */
void Supervisor_Process(void) {
    uint32_t current_mask = atomic_exchange(&healthy_tasks_mask, 0);

    // 1. Verify all required tasks reported in since the last check
    if ((current_mask & REQUIRED_TASKS) == REQUIRED_TASKS) {
        // 2. Perform Voltage Check before petting Watchdog/allowing Flash writes
        if (Power_GetVoltageMV() > BROWNOUT_THRESHOLD_MV) {
            HAL_IWDG_Refresh(&hiwdg);
        } else {
            // Voltage critical: Stop petting, allow watchdog to trigger hardware reset
            System_HandleBrownout();
        }
    } else {
        // 3. FAULT: A task has hung. We DO NOT pet the watchdog. 
        // The system will hardware-reset when IWDG timeout is reached.
        System_LogFault(FAULT_TASK_DEADLOCK, current_mask);
    }
}