#include "supervisor_types.h"
#include "fault_manager.h"
#include "power_manager.h"
#include "supervisor_time.h"
#include "stm32l4xx_hal.h"

extern IWDG_HandleTypeDef hiwdg;

static task_monitor_t task_table[TASK_COUNT] = {
    [TASK_ID_SENSE]   = { .interval_sec = 600,  .grace_period_sec = 60 },
    [TASK_ID_STORAGE] = { .interval_sec = 600,  .grace_period_sec = 60 },
    [TASK_ID_COMMS]   = { .interval_sec = 3600, .grace_period_sec = 300 }
};

/**
 * @brief Marks that a task is still alive. 
 * Call this even if the task returns an error code.
 */
void Supervisor_MarkTaskAlive(task_id_t task) {
    if (task < TASK_COUNT) {
        task_table[task].last_activity_ts = Supervisor_GetUptime();
    }
}

/**
 * @brief Evaluates health based on elapsed time since last activity.
 */
void Supervisor_RefreshWatchdog(void) {
    uint32_t now = Supervisor_GetUptime();
    bool system_healthy = true;

    for (int i = 0; i < TASK_COUNT; i++) {
        uint32_t elapsed = now - task_table[i].last_activity_ts;
        uint32_t max_allowed = task_table[i].interval_sec + task_table[i].grace_period_sec;

        /* Skip check if system just booted (uptime < max_allowed) */
        if (now > max_allowed && elapsed > max_allowed) {
            system_healthy = false;
            Fault_Log(FAULT_WATCHDOG_RESET, (uint16_t)i);
            break; 
        }
    }

    if (system_healthy) {
        if (Power_GetVoltageMV() > 2850) {
            HAL_IWDG_Refresh(&hiwdg);
        } else {
            /* Low battery: stop petting and enter safe state. */
            Supervisor_EnterSafeState();
        }
    }
}