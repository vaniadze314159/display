#ifndef PERIPHERALS_DISPLAY_H
#define PERIPHERALS_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

bool display_init();
void display_reset();
void display_test();
void display_background_light(bool enable);
bool display_update_frame(uint8_t* frame_buffer, int buffer_len);


#endif /* PERIPHERALS_DISPLAY_H */
