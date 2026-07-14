# Updated Power Specs (mA)
I_STOP2 = 0.0015
I_ACTIVE_SENSE = 15.0 # MCU + Sensors + Flash Write merged
I_SYNC_TX = 120.0
I_BLE_ADV = 10.0

def model_battery(capacity_mah, sync_window_s, ble_active=False):
    # Daily mAs
    sense_mAs = 144 * (I_ACTIVE_SENSE * 0.1) # 100ms active window
    sync_mAs = 24 * (I_SYNC_TX * sync_window_s)
    ble_mAs = (I_BLE_ADV * 60) if ble_active else 0
    sleep_mAs = I_STOP2 * (86400 - (144*0.1) - (24*sync_window_s))
    
    total_mah = (sense_mAs + sync_mAs + ble_mAs + sleep_mAs) / 3600
    life_months = (capacity_mah * 0.8 / total_mah) / 30.44
    return life_months

print(f"Best Case (5s Sync): {model_battery(19000, 5):.1f} Months")
print(f"Worst Case (30s Sync): {model_battery(19000, 30):.1f} Months")
print(f"BLE Window Impact: -{model_battery(19000, 5) - model_battery(19000, 5, True):.4f} Months")