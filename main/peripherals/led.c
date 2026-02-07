#include <freertos/FreeRTOS.h>
#include <freertos/timers.h>
#include <freertos/task.h>

#include "peripherals/gpio.h"

#define DEFAULT_LED_BLINK_PERIOD_MS 500
#define BLOCK_TIME 20/portTICK_PERIOD_MS

static struct {
    bool initialized;
    uint8_t led_pin;
    bool inverse_polarity;
    bool static_state;
    bool current_state;
    bool blinking;
    uint16_t blinking_period_ms;
    TimerHandle_t blink_timer;
} ctx = {
    .initialized = false,
    .inverse_polarity = false,
    .static_state = false,
    .current_state = false,
    .blinking = false,
};

static inline uint32_t get_pin_level(bool on) {
    return (ctx.inverse_polarity ? (on ? 0 : 1) : (on ? 1 : 0));
}

static void led_refresh_cb(TimerHandle_t xTimer) {
    gpio_out_set(ctx.led_pin, get_pin_level(ctx.current_state));
    ctx.current_state = !ctx.current_state;
}

bool led_init(uint8_t pin, bool inverse_polarity) {
    ctx.led_pin = pin;
    ctx.inverse_polarity = inverse_polarity;
    if(!gpio_init(ctx.led_pin, OUT, NULL)) {
        return false;
    }
    ctx.blink_timer = xTimerCreate("led_timer", DEFAULT_LED_BLINK_PERIOD_MS/portTICK_PERIOD_MS, true, NULL, led_refresh_cb);
    ctx.initialized = true;
    return true;
}

void led_static(bool on) {
    if(!ctx.initialized) {
        return;
    }
    if(ctx.blinking) {
        xTimerStop(ctx.blink_timer, BLOCK_TIME);
        ctx.blinking = false;
    }
    ctx.static_state = on;
    gpio_out_set(ctx.led_pin, get_pin_level(ctx.static_state));
}

void led_blink(uint16_t period_ms) {
    if(!ctx.initialized) {
        return;
    }
    if(ctx.blinking_period_ms != period_ms) {
        xTimerStop(ctx.blink_timer, 50/portTICK_PERIOD_MS);
        ctx.blinking_period_ms = period_ms;
        xTimerChangePeriod(ctx.blink_timer, ctx.blinking_period_ms / portTICK_PERIOD_MS, BLOCK_TIME);
    }
    if(!ctx.blinking) {
        ctx.blinking = true;
    }
    ctx.current_state = true;
    xTimerStart(ctx.blink_timer, BLOCK_TIME);
}
