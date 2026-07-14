#include "scheduler.h"
#include "power_manager.h"
#include "ble_manager.h"
#include "supervisor_time.h"

void Scheduler_Run(void) {
    /* Pet immediately before entering the loop to clear Init-phase delays */
    HAL_IWDG_Refresh(&hiwdg);

    while (1) {
        /* 1. BLE Commissioning / OTA Priority Window */
        if (BLE_IsActive()) {
            BLE_Process(); 
            
            /* If OTA is transferring, stay in High-Speed mode */
            if (BLE_IsOTAInProgress()) {
                HAL_IWDG_Refresh(&hiwdg);
                continue; 
            }
            /* During advertising, allow the loop to run; arbitration 
               prevents the Radio Rail from being cut by the Sync task. */
        }

        uint32_t now = Supervisor_GetUptime();

        // 2. SENSE TASK (Standard logic)
        // ...
        
        // 3. SYNC TASK
        if (now - last_sync_time >= SYNC_INTERVAL_SEC && !BLE_IsActive()) {
            Scheduler_HandleSyncWindow();
            Supervisor_MarkTaskAlive(TASK_ID_COMMS);
            last_sync_time = now;
        }

        // 4. SAFETY & SLEEP
        Supervisor_RefreshWatchdog();

        if (!BLE_IsActive()) {
            uint32_t sleep_sec = Calculate_Next_Wake(now);
            if (sleep_sec >= 1) {
                Power_EnterStop2(sleep_sec);
            }
        }
    }
}