#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "esp_http_client.h"

#include "peripherals/display.h"


static void http_client_task(void* arg) {
    while(1) {
        display_test();
        vTaskDelay(5000/portTICK_PERIOD_MS);
    }
}

bool http_client_init() {
    xTaskCreate(&http_client_task, "http_client", 8291, NULL, 4, NULL);
    return true;
}