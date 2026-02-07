#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <esp_log.h>

#include "network/interface/netif_manager.c"
#include "network/http/client.h"
#include "peripherals/led.h"
#include "peripherals/display.h"

static const char* tag = "v-display";

static bool v_display_init() {
    if(!led_init(21, true)) {
        ESP_LOGE(tag, "LED init fail");
        return false;
    }
    if(!display_init()) {
        ESP_LOGE(tag, "Display init fail");
        return false;
    }
    display_test();
    if(!netif_manager_init()) {
        ESP_LOGE(tag, "Netif manager init fail");
        return false;
    }
    if(!netif_manager_interface_init()) {
        ESP_LOGE(tag, "Netif interface init fail");
        return false;
    }
    netif_manager_connect();
    led_blink(200);
    while(!netif_manager_is_connected()) {
        vTaskDelay(3000/portTICK_PERIOD_MS);
    }
    led_static(true);
    http_client_init();
    return true;
}

bool v_display_run() {
    return v_display_init();
}