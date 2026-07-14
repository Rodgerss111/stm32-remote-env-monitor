#include "sensor_interface.h"
#include "stm32l4xx_hal.h"

extern I2C_HandleTypeDef hi2c1;
#define SHT3X_ADDR (0x44 << 1)
#define SHT3X_SINGLE_HIGH 0x2C06 

/**
 * @brief SHT3x CRC8 Calculation (Poly: 0x31, Init: 0xFF)
 */
static uint8_t SHT3x_CRC8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) crc = (crc << 1) ^ 0x31;
            else crc <<= 1;
        }
    }
    return crc;
}

static sensor_status_t sht3x_init(void *ctx) {
    /* Rail gating provides a clean Power-On-Reset. 
       SOFT_RESET is omitted to save ~2ms of active-current per 10min cycle. */
    return SENSOR_OK; 
}

static sensor_status_t sht3x_read(void *ctx, telemetry_record_t *out) {
    uint8_t cmd[2] = { (SHT3X_SINGLE_HIGH >> 8), (SHT3X_SINGLE_HIGH & 0xFF) };
    uint8_t data[6]; 

    if (HAL_I2C_Master_Transmit(&hi2c1, SHT3X_ADDR, cmd, 2, 50) != HAL_OK) return SENSOR_ERR_COMM;
    HAL_Delay(15); // Wait for conversion
    if (HAL_I2C_Master_Receive(&hi2c1, SHT3X_ADDR, data, 6, 50) != HAL_OK) return SENSOR_ERR_COMM;

    /* Verify CRC for Temperature and Humidity words independently */
    if (SHT3x_CRC8(&data[0], 2) != data[2]) return SENSOR_ERR_CRC;
    if (SHT3x_CRC8(&data[3], 2) != data[5]) return SENSOR_ERR_CRC;

    uint16_t raw_t = (data[0] << 8) | data[1];
    uint16_t raw_h = (data[3] << 8) | data[4];

    /* T_scaled = ((17500 * raw) / 65535) - 4500 */
    out->temperature = (int16_t)(((17500 * (uint32_t)raw_t) / 65535) - 4500);
    /* H_scaled = (10000 * raw) / 65535 */
    out->humidity    = (uint16_t)((10000 * (uint32_t)raw_h) / 65535);

    /* Range/Plausibility Check */
    if (out->temperature < -4500 || out->temperature > 12500) return SENSOR_ERR_RANGE;
    if (out->humidity > 10000) return SENSOR_ERR_RANGE;

    return SENSOR_OK;
}

sensor_driver_t sht3x_driver = {
    .init = sht3x_init,
    .read = sht3x_read,
    .name = "SHT3x",
    .context = NULL
};