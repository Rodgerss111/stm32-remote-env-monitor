#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SYS_STATE_IDLE,      // Stop 2; Waiting for next event
    SYS_STATE_SENSE,     // Powering sensors, sampling I2C
    SYS_STATE_LOG,       // Writing to External Flash
    SYS_STATE_SYNC,      // LoRaWAN TX/RX window
    SYS_STATE_COMMISSION // BLE Active (OTA/Provisioning)
} system_state_t;

/* Peripheral Power Rails (GPIO-controlled MOSFETs/Load Switches) */
#define SENSOR_RAIL_GPIO_PORT  GPIOC
#define SENSOR_RAIL_PIN        GPIO_PIN_10
#define RADIO_RAIL_GPIO_PORT   GPIOC
#define RADIO_RAIL_PIN         GPIO_PIN_11

void Power_Init(void);
void Power_EnterStop2(uint32_t timeout_sec);
void Power_SetSensorRail(bool enable);
void Power_SetRadioRail(bool enable);
uint16_t Power_GetVoltageMV(void);

#endif