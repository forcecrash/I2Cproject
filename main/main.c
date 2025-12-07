//testen github
/*
#include <stdio.h>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include <portmacro.h>

//Settings
static const i2c_port_num_t i2c_port = 0;   //-1 for auto select
static const gpio_num_t i2c_sda_pin = 21;   //GPIO number for SDA
static const gpio_num_t i2c_scl_pin = 22;   //GPIO number for SCL
static const uint8_t i2c_glitch_ignore_cnt = 7; //Glitch filter voor electrical glitches te kunnen negeren (toch somiggen)
static const uint16_t Trtc_addr = 0x68;     //hexadecimaal adress van mijn Tiny RTC
static const uint32_t Trtc_scl_speed_hz = 100000;   //100Khz(standaard snelheid)
static const uint32_t sleep_time_ms = 1000; //zodat controller niet in 1 keer wordt volgespamd

static const uint8_t Trtc_reg_tijd = 0x00;

void app_main(void)
{
    esp_err_t esp_ret;
    i2c_master_bus_handle_t i2c_bus;
    i2c_master_dev_handle_t Trtc10x_dev;
    uint8_t reg;
    double data[10];
    double time;
    
    //set I2C bus configuration
    i2c_master_bus_config_t bus_config = {
        .i2c_port = i2c_port,
        .sda_io_num = i2c_sda_pin,
        .scl_io_num = i2c_scl_pin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = i2c_glitch_ignore_cnt,
        .flags.enable_internal_pullup = true,
    };

    //intialize the I2C bus
    esp_ret = i2c_new_master_bus(&bus_config, &i2c_bus);
    if (esp_ret != ESP_OK) {
        printf("Error: Failed to initialice I2C bus \r\n");
        abort();
    }

    //set I2C device configuration
    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = Trtc_addr,
        .scl_speed_hz = Trtc_scl_speed_hz,
    };

    //initialize the Trtc10x I2C device on the bus
    esp_ret = i2c_master_bus_add_device(i2c_bus, &dev_config, &Trtc10x_dev);
    if(esp_ret != ESP_OK) {
        printf("error: Failed to initialize I2C device \r\n");
        abort();
    }

    //Superloop
    while (1)
    {
        //Delay
        vTaskDelay(sleep_time_ms / portTICK_PERIOD_MS);

        //store register address in buffer
        reg = Trtc_reg_tijd;

        //Read Time
        esp_ret = i2c_master_transmit_receive(Trtc10x_dev, &reg, 1, data, 10, -1);
        if(esp_ret != ESP_OK) {
            printf("Error: Failed to read time \r\n");
            continue;
        }

        //Convert data to time
    }

    scanf("Testen wat het geeft: %lf \r\n", data);
}
*/
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_mac.h"  // Required in ESP-IDF v5.0+ as it's no longer included by esp_system.h
#include "driver/i2c.h"
#include "sdkconfig.h"
#include "freertos/portmacro.h"

#define I2C_MASTER_SCL_IO 22        // GPIO pin for I2C SCL
#define I2C_MASTER_SDA_IO 21        // GPIO pin for I2C SDA
#define I2C_MASTER_NUM I2C_NUM_0    // I2C port number
#define I2C_MASTER_FREQ_HZ 100000   // I2C frequency
#define I2C_MASTER_TX_BUF_DISABLE 0 // Disable TX buffer
#define I2C_MASTER_RX_BUF_DISABLE 0 // Disable RX buffer
#define I2C_MASTER_TIMEOUT_MS 1000  // Timeout in milliseconds

#define DS1307_ADDR 0x68            // I2C address of DS1307 RTC

// Function to convert BCD to decimal
uint8_t bcd_to_dec(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

// Function to read time from DS1307
esp_err_t ds1307_read_time(uint8_t *seconds, uint8_t *minutes, uint8_t *hours, uint8_t *day, uint8_t *date, uint8_t *month, uint8_t *year) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (DS1307_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, 0x00, true); // Start reading from register 0
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (DS1307_ADDR << 1) | I2C_MASTER_READ, true);
    uint8_t data[7];
    i2c_master_read(cmd, data, 7, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);
    // If pdMS_TO_TICKS still fails, replace with: (I2C_MASTER_TIMEOUT_MS * configTICK_RATE_HZ) / 1000
    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, 1000);
    i2c_cmd_link_delete(cmd);
    if (ret == ESP_OK) {
        *seconds = bcd_to_dec(data[0]);
        *minutes = bcd_to_dec(data[1]);
        *hours = bcd_to_dec(data[2]);
        *day = bcd_to_dec(data[3]);
        *date = bcd_to_dec(data[4]);
        *month = bcd_to_dec(data[5]);
        *year = bcd_to_dec(data[6]);
    }
    return ret;
}

// I2C initialization
esp_err_t i2c_master_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    esp_err_t ret = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (ret != ESP_OK) {
        return ret;
    }
    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

void app_main(void) {
    esp_err_t init_ret = i2c_master_init();
    if (init_ret != ESP_OK) {
        printf("Failed to initialize I2C: %s\n", esp_err_to_name(init_ret));
        return;
    }
    printf("I2C initialized successfully\n");

    while (1) {
        uint8_t seconds, minutes, hours, day, date, month, year;
        if (ds1307_read_time(&seconds, &minutes, &hours, &day, &date, &month, &year) == ESP_OK) {
            printf("Time: %02d:%02d:%02d Date: %02d/%02d/20%02d Day: %d\n", hours, minutes, seconds, date, month, year, day);
        } else {
            printf("Failed to read time from RTC\n");
        }
        // If pdMS_TO_TICKS still fails, replace with: vTaskDelay(1000 * configTICK_RATE_HZ / 1000);
        vTaskDelay(1000); // Delay 1 second
    }
}
