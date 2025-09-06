/*
    idf.py set-target esp32s3
    idf.py build
    idf.py -p PORT build flash monitor
    idf.py -p PORT erase-flash
*/

#include "freertos/FreeRTOS.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

#include "sht4x.h"

#define I2C_MASTER_SCL GPIO_NUM_21
#define I2C_MASTER_SDA GPIO_NUM_47

i2c_master_bus_handle_t bus_handle;
const char* tag_main = "main";

void i2c_init();

void app_main(void)
{
    uint32_t serial_num = 0;
    float temp = 0;
    float hum = 0;

    ESP_LOGI(tag_main, "Hello world!");

    i2c_init();

    sht4x_init(bus_handle, SHT4X_I2C_ADDRESS_1);

    sht4x_get_serial(&serial_num); 
    ESP_LOGI(tag_main, "sht4x serial num : %lx", serial_num);

    vTaskDelay(pdMS_TO_TICKS(1000));
    
    for (;;) {
        sht4x_read_temp_hum(SHT4X_MODE_HIGH_PRCSN_NO_HEATER, &temp, &hum);
        ESP_LOGI(tag_main, "sht4x temp : %.2f  hum : %.2f", temp, hum);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void i2c_init()
{
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = I2C_MASTER_SCL,
        .sda_io_num = I2C_MASTER_SDA,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));
}

