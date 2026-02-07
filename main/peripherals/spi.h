#ifndef PERIPHERALS_SPI_H
#define PERIPHERALS_SPI_H

#include <stdbool.h>
#include <stddef.h>

#include <driver/spi_master.h>

bool spi_init();
bool spi_add_device(int speed_hz, int cs_pin, uint8_t* device_index, transaction_cb_t pre_cb, transaction_cb_t post_cb);
bool spi_write(uint8_t device_index, uint8_t* tx_buffer, size_t lenght_bit);
bool spi_read(uint8_t device_index, uint8_t** rx_buffer, size_t lenght_bit);


#endif /* PERIPHERALS_SPI_H */
