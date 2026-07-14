#include "ble_manager.h"
#include "nvm_record.h"
#include "power_manager.h"

static ble_state_t ble_state = BLE_IDLE;

/**
 * @brief Handles GATT write for Provisioning.
 * Expects: [DevEUI(8) | JoinEUI(8) | AppKey(16) | Interval(4)]
 */
void BLE_OnProvisioningWrite(uint8_t* data, uint16_t len) {
    if (len < 36) return;

    nvm_record_t nvm;
    if (NVM_GetLatest(&nvm)) {
        // Update NVM structure with new credentials
        // memcpy(nvm.lora_eui, &data[0], 8); ...
        nvm.sequence_number++;
        // NVM_WriteRecord is used to persist across reboots
        // NVM_WriteRecord(target_addr, &nvm);
    }
}

void BLE_StartAdvertising(uint16_t timeout_sec) {
    // Power on BLE Radio rail
    Power_SetRadioRail(true); 
    // Initialize Stack (Vendor specific: BlueNRG/nRF52/etc)
    // Stack_Start_Adv(timeout_sec);
    ble_state = BLE_ADVERTISING;
}

void BLE_Stop(void) {
    // Stack_Stop();
    Power_SetRadioRail(false);
    ble_state = BLE_IDLE;
}