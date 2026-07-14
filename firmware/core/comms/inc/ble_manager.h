#ifndef BLE_MANAGER_H
#define BLE_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_interface.h"

typedef enum {
    BLE_IDLE,
    BLE_ADVERTISING,
    BLE_CONNECTED,
    BLE_OTA_BUSY
} ble_state_t;

/* GATT Characteristic UUIDs (Placeholders for 128-bit UUIDs) */
#define CHAR_UUID_PROVISIONING    0x0001 // Write: LoRaWAN Keys/Intervals
#define CHAR_UUID_OTA_CONTROL     0x0002 // Write: Start/Abort/Commit
#define CHAR_UUID_OTA_DATA        0x0003 // Write: Firmware Chunks

void BLE_Init(void);
void BLE_StartAdvertising(uint16_t timeout_sec);
void BLE_Process(void);
void BLE_Stop(void);
bool BLE_IsOTAInProgress(void);

#endif