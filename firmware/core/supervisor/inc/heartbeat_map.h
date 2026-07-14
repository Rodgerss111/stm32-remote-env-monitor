typedef struct {
    uint32_t frequency_ms;      // Expected max interval
    uint32_t last_work_ts;      // Last timestamp task did "actual work"
    bool     is_enabled;        // False if task is dormant (e.g., Radio sleep)
} task_monitor_t;

/* 
 * MONITORING CONTRACT:
 * - TASK_SENSE: last_work_ts updated only after I2C transaction completion.
 * - TASK_LOG: updated after Flash Page Program + Busy-Check.
 * - TASK_COMMS: updated after LoRa TxComplete or RxTimeout.
 */