#include <driver/gpio.h>

#include "peripherals/gpio.h"

static struct {
    bool isr_service_installed;
} ctx = {
    .isr_service_installed = false,
};

bool gpio_init(uint8_t gpio_num, gpio_dir gpio_direction, gpio_interrupt_config_t* gpio_interrupt_config) {
    gpio_config_t gpio_cfg = {
        .mode = (gpio_direction == IN ? GPIO_MODE_INPUT : GPIO_MODE_OUTPUT),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pin_bit_mask = 1ULL<<gpio_num,
    };

    if(gpio_config(&gpio_cfg) == ESP_OK) {
        if(gpio_direction == IN && gpio_interrupt_config != NULL) {
            gpio_int_type_t int_type = GPIO_INTR_ANYEDGE;
            if(gpio_interrupt_config->int_type == POS_EDGE) {
                int_type = GPIO_INTR_POSEDGE;
            }
            else if(gpio_interrupt_config->int_type == NEG_EDGE) {
                int_type = GPIO_INTR_NEGEDGE;
            }
            gpio_set_intr_type(gpio_num, int_type);
            if(!ctx.isr_service_installed) {
                if (gpio_install_isr_service(0) == ESP_OK) {
                    ctx.isr_service_installed = true;
                }
                else {
                    return false;
                }
            }
            gpio_isr_handler_add(gpio_num, gpio_interrupt_config->cb, NULL);
        }
        return true;
    }
    else {
        return false;
    }
}

bool gpio_out_set(uint8_t gpio_num, uint32_t level) {
    if(gpio_set_level((gpio_num_t) gpio_num, level) == ESP_OK) {
        return true;
    }
    else {
        return false;
    }
}

bool gpio_in_get(uint8_t gpio_num) {
    return (gpio_get_level((gpio_num_t) gpio_num) == 0 ? false : true);
}
