#ifndef PERIPHERALS_LED_H
#define PERIPHERALS_LED_H

#include <stdint.h>
#include <stdbool.h>

bool led_init(uint8_t pin, bool inverse_polarity);
void led_static(bool on);
void led_blink(uint16_t period_ms);

#endif /* PERIPHERALS_LED_H */
