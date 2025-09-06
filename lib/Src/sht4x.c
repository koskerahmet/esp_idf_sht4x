
#include "sht4x.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

static char* tag_sht4x = "sht4x";

static i2c_master_dev_handle_t dev_handle;

esp_err_t sht4x_init(i2c_master_bus_handle_t bus_handle, sht4x_i2c_address_t address)
{
    esp_err_t ret;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = address,
        .scl_speed_hz    = SHT4X_I2C_SCL_SPEED
    };

    ret = i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_handle);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = i2c_master_probe(bus_handle, address, SHT4X_I2C_TIMEOUT);
    if (ret == ESP_OK) {
        ESP_LOGI(tag_sht4x, "SHT4X is connected");
    } else {
        ESP_LOGW(tag_sht4x, "SHT4X is not connected");
    }

    return ret;
}

static esp_err_t sht4x_i2c_write_read(uint8_t cmd, uint8_t *data, uint8_t len, uint16_t delay)
{
    esp_err_t ret; 

    uint8_t write_buf = cmd;

    ret = i2c_master_transmit(dev_handle, &write_buf, 1, SHT4X_I2C_TIMEOUT);
    if(ret != ESP_OK)
        return ret;
        
    vTaskDelay(pdMS_TO_TICKS(delay));
 
    i2c_master_receive(dev_handle, data, len, SHT4X_I2C_TIMEOUT);
    if(ret != ESP_OK)
        return ret;
 
    return ESP_OK;
}

static uint8_t sht4x_crc8_calc(const uint8_t *data, uint8_t len)
{
    const uint8_t POLYNOMIAL = 0x31;
    uint8_t crc = 0xFF;
    
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ POLYNOMIAL;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

esp_err_t sht4x_get_serial(uint32_t * serial_num)
{
    esp_err_t ret;
    uint8_t data[SHT4X_SERIAL_NUM_LEN];
    uint8_t calculated_crc;

    if (serial_num == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    ret = sht4x_i2c_write_read(SHT4X_SERIAL_NUMBER, data, SHT4X_SERIAL_NUM_LEN, SHT4X_SERIAL_NUM_TIMEOUT_MS);
    if (ret != ESP_OK) {
        return ret;
    }

    calculated_crc = sht4x_crc8_calc(&data[0], SHT4X_WORD_LEN);
    if (calculated_crc != data[SHT4X_CRC1_IDX]) {
        return ESP_ERR_INVALID_CRC;
    }

    calculated_crc = sht4x_crc8_calc(&data[3], SHT4X_WORD_LEN);
    if (calculated_crc != data[SHT4X_CRC2_IDX]) {
        return ESP_ERR_INVALID_CRC;
    }

    *serial_num = ((uint32_t)data[0] << 24U)
                | ((uint32_t)data[1] << 16U)
                | ((uint32_t)data[3] << 8U)
                |  (uint32_t)data[4];

    return ESP_OK;
}

esp_err_t sht4x_read_temp_hum(sht4x_read_mode_t read_mode, float * temperature, float * humidity)
{
    esp_err_t ret = ESP_OK;
    uint8_t data[SHT4X_DATA_LEN];
    uint8_t calculated_crc;
    uint16_t t_ticks;
    uint16_t rh_ticks;

    if ((temperature == NULL) || (humidity == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }

    switch (read_mode) {
        case SHT4X_MODE_HIGH_PRCSN_NO_HEATER:
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_NO_HEATER, data, SHT4X_DATA_LEN, 10U);
            break;

        case SHT4X_MODE_MED_PRCSN_NO_HEATER:
            ret = sht4x_i2c_write_read(SHT4X_MODE_MED_PRCSN_NO_HEATER, data, SHT4X_DATA_LEN, 5U);
            break;

        case SHT4X_MODE_LOW_PRCSN_NO_HEATER: 
            ret = sht4x_i2c_write_read(SHT4X_MODE_LOW_PRCSN_NO_HEATER, data, SHT4X_DATA_LEN, 2U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_1s:
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_1s, data, SHT4X_DATA_LEN, 1100U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_0p1s: 
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_200mW_0p1s, data, SHT4X_DATA_LEN, 110U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_1s:
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_1s, data, SHT4X_DATA_LEN, 1100U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_0p1s:
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_110mW_0p1s, data, SHT4X_DATA_LEN, 110U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_1s:        
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_1s, data, SHT4X_DATA_LEN, 1100U);
            break;

        case SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_0p1s:
            ret = sht4x_i2c_write_read(SHT4X_MODE_HIGH_PRCSN_HEATER_20mW_0p1s, data, SHT4X_DATA_LEN, 110U);
            break;

        default:
            return ESP_ERR_INVALID_ARG;
    }

    if (ret != ESP_OK) {
        return ret;
    }

    calculated_crc = sht4x_crc8_calc(&data[0], SHT4X_WORD_LEN);
    if (calculated_crc != data[SHT4X_CRC1_IDX]) {
        return ESP_ERR_INVALID_CRC;
    }

    calculated_crc = sht4x_crc8_calc(&data[3], SHT4X_WORD_LEN);    
    if (calculated_crc != data[SHT4X_CRC2_IDX]) {
        return ESP_ERR_INVALID_CRC;
    }

    t_ticks = (uint16_t)(((uint16_t)data[0] << 8U) | (uint16_t)data[1]);
    rh_ticks = (uint16_t)(((uint16_t)data[3] << 8U) | (uint16_t)data[4]);

    *temperature = SHT4X_TEMP_OFFSET
                 + (SHT4X_TEMP_SCALE * ((float)t_ticks / SHT4X_TICKS_SCALE));

    *humidity = SHT4X_HUM_OFFSET
              + (SHT4X_HUM_SCALE * ((float)rh_ticks / SHT4X_TICKS_SCALE));

    if (*humidity > 100) {
        *humidity = 100;
    }

    if (*humidity < 0) {
        *humidity = 0;
    }

    return ESP_OK;
}
