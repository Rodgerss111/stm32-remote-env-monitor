#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define SENSE_INTERVAL_SEC  600   // 10 Minutes
#define SYNC_INTERVAL_SEC   3600  // 1 Hour

void Scheduler_Run(void);

#endif