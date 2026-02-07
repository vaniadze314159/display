#include <string.h>
#include <stdio.h>

#include <driver/spi_master.h>

#include "peripherals/spi.h"

#define MAX_SPI_DEVICES 1


static struct {
    bool initialized;
    spi_device_handle_t devices[MAX_SPI_DEVICES];
    uint8_t devices_qty;
} ctx = {
    .initialized = false,
};

bool spi_init() {
    if(ctx.initialized) {
        return true;
    }
    esp_err_t ret;
    spi_bus_config_t spi_bus_config = {
        .mosi_io_num = 9,
        .miso_io_num = -1,
        .sclk_io_num = 7,
        .quadhd_io_num = -1,
        .quadwp_io_num = -1,
    };
    ret = spi_bus_initialize(SPI2_HOST, &spi_bus_config, SPI_DMA_CH_AUTO);
    // printf("ret: %s\n", esp_err_to_name(ret));
    if(ret == ESP_OK) {
        ctx.initialized = true;
    }
    return ctx.initialized;
}

bool spi_add_device(int speed_hz, int cs_pin, uint8_t* device_index, transaction_cb_t pre_cb, transaction_cb_t post_cb) {
    if(!ctx.initialized || ctx.devices_qty >= MAX_SPI_DEVICES) {
        return false;
    }
    esp_err_t ret;
    spi_device_interface_config_t device_config = {
        .clock_speed_hz = speed_hz,
        .spics_io_num = cs_pin,
        .queue_size = 7,
    };
    if(pre_cb != NULL) {
        device_config.pre_cb = pre_cb;
    }
    if(post_cb != NULL) {
        device_config.post_cb = post_cb;
    }
    ret = spi_bus_add_device(SPI2_HOST, &device_config, &ctx.devices[ctx.devices_qty]);
    if(ret != ESP_OK) {
        return false;
    }
    *device_index = ctx.devices_qty;
    ctx.devices_qty++;
    return true;
}

bool spi_write(uint8_t device_index, uint8_t* tx_buffer, size_t lenght_bit) {
    // printf("spi write\n");
    if(!ctx.initialized) {
        return false;
    }
    esp_err_t ret;
    spi_transaction_t spi_transaction;
    memset(&spi_transaction, 0, sizeof(spi_transaction));
    spi_transaction.length = lenght_bit;
    spi_transaction.tx_buffer = tx_buffer;
    ret = spi_device_polling_transmit(ctx.devices[device_index], &spi_transaction);
    // printf("ret: %s len: %d\n", esp_err_to_name(ret), lenght_bit);    
    return (ret == ESP_OK);
}

bool spi_read(uint8_t device_index, uint8_t** rx_buffer, size_t lenght_bit) {
    // printf("spi read\n");
    if(!ctx.initialized) {
        return false;
    }
    esp_err_t ret;
    spi_transaction_t spi_transaction;
    memset(&spi_transaction, 0, sizeof(spi_transaction));
    spi_transaction.length = lenght_bit;
    ret = spi_device_polling_transmit(ctx.devices[device_index], &spi_transaction);
    *rx_buffer = spi_transaction.rx_buffer;
    if(rx_buffer == NULL) {
        ret = ESP_FAIL;
    }
    // printf("ret: %s\n", esp_err_to_name(ret));
    return (ret == ESP_OK);
}
