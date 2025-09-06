
/**
 * @file    sht4x.h
 * @brief   SHT4x sensor driver for temperature and humidity via I2C.
 * @note    Provides init, read, and serial number functions.
 * @author  Ahmet KOSKER
 * @date    2025-09-06
 */

#pragma once

#include "driver/i2c_master.h"

#define SHT4X_I2C_TIMEOUT            100
#define SHT4X_I2C_SCL_SPEED          100000

#define SHT4X_WORD_LEN               (2U)
#define SHT4X_DATA_LEN               (6U)
#define SHT4X_CRC1_IDX               (2U)
#define SHT4X_CRC2_IDX               (5U)

#define SHT4X_TICKS_SCALE            (65535.0f)
#define SHT4X_TEMP_OFFSET            (-45.0f)
#define SHT4X_TEMP_SCALE             (175.0f)
#define SHT4X_HUM_OFFSET             (-6.0f)
#define SHT4X_HUM_SCALE              (125.0f)

#define SHT4X_SERIAL_NUM_LEN         (6U)
#define SHT4X_SERIAL_NUM_TIMEOUT_MS  (10U)

#define SHT4X_SERIAL_NUMBER          (0x89)
#define SHT4X_SOFT_RESET             (0x94)

typedef enum {
    SHT4X_MODE_HIGH_PRCSN_NO_HEATER         = 0xFD, // measure T & RH with high precision (high repeatability)
    SHT4X_MODE_MED_PRCSN_NO_HEATER          = 0xF6, // measure T & RH with medium precision (medium repeatability) 
    SHT4X_MODE_LOW_PRCSN_NO_HEATER          = 0xE0, // measure T & RH with lowest precision (low repeatability)
    SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_1s   = 0x39, // activate heater with 200mW for 1s, including a high precision measurement just before deactivation
    SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_0p1s = 0x32, // activate heater with 200mW for 0.1s including a high precision measurement just before deactivation
    SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_1s   = 0x2F, // activate heater with 110mW for 1s including a high precision measurement just before deactivation
    SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_0p1s = 0x24, // activate heater with 110mW for 0.1s including a high precision measurement just before deactivation
    SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_1s    = 0x1E, // activate heater with 20mW for 1s including a high precision measurement just before deactivation
    SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_0p1s  = 0x15  // activate heater with 20mW for 0.1s including a high precision measurement just before deactivation
} sht4x_read_mode_t;

typedef enum {
    SHT4X_I2C_ADDRESS_1 =  0x44,
    SHT4X_I2C_ADDRESS_2 =  0x45,
    SHT4X_I2C_ADDRESS_3 =  0x46
} sht4x_i2c_address_t;

/**
 * @brief   Initializes the SHT4x sensor on the given I2C bus.
 *
 * This function creates the I2C device configuration, adds the device 
 * to the I2C bus, and probes the device to check if it is connected.
 *
 * @param[in]   bus_handle   Handle to the I2C master bus.
 * @param[in]   address      I2C address of the SHT4x device.
 *
 * @return  ESP_OK on success, or an error code on failure.
 */
esp_err_t sht4x_init(i2c_master_bus_handle_t bus_handle, sht4x_i2c_address_t address);

/**
 * @brief   Reads the serial number of the SHT4x sensor.
 *
 * @param[out] serial_num  Pointer to store the serial number.
 *
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for NULL pointer,
 *          ESP_ERR_INVALID_CRC if CRC check fails, or I2C errors from driver.
 */
esp_err_t sht4x_get_serial(uint32_t * serial_num);

/**
 * @brief   Reads temperature and humidity from SHT4x sensor.
 *
 * @param[in]   read_mode    Measurement mode.
 * @param[out]  temperature  Pointer to store temperature in Celsius.
 * @param[out]  humidity     Pointer to store relative humidity in %.
 *
 * @return  ESP_OK on success, or error code on failure.
 */
esp_err_t sht4x_read_temp_hum(sht4x_read_mode_t read_mode, float *temperature, float *humidity);


