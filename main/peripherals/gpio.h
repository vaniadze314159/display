#ifndef PERIPHERALS_GPIO_H
#define PERIPHERALS_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    IN,
    OUT
} gpio_dir;

typedef enum {
    POS_EDGE,
    NEG_EDGE,
    ANY_EDGE
} gpio_interrupt_type;

typedef void (*gpio_interrupt_cb_t)(void* arg);

typedef struct {
    gpio_interrupt_cb_t cb;
    gpio_interrupt_type int_type;
} gpio_interrupt_config_t;

bool gpio_init(uint8_t gpio_num, gpio_dir gpio_direction, gpio_interrupt_config_t* gpio_interrupt_config);
bool gpio_out_set(uint8_t gpio_num, uint32_t level);
bool gpio_in_get(uint8_t gpio_num);

#endif /* PERIPHERALS_GPIO_H */
