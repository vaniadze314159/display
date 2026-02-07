#include <stdio.h>
#include <string.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_log.h>

#include "network/interface/netif_manager.h"
#include "network/interface/wifi/station.h"

static const char* netif_tag = "netif_manager";

static struct {
    bool initialized;
    bool started;
    bool connected;
    network_interface_type_t current_interface;
    network_interface_t network_primary_interface;
} ctx = {
    .initialized = false,
    .started = false,
    .connected = false,
    .network_primary_interface = {
        .network_interface_type = WIFI,
        .interface_init_cb = wifi_sta_init,
        .interface_connect_cb = wifi_sta_connect,
        .interface_is_connected_cb = wifi_sta_is_connected,
        .interface_destroy_cb = wifi_sta_destroy,
    },
};

bool netif_manager_init() {
    if(ctx.initialized) {
        return true;
    }
    else {
        ESP_LOGD(netif_tag, "Try to initialize netif");
        if(esp_netif_init() != ESP_OK) {
            ESP_LOGE(netif_tag, "Cannot initialize netif");
            return false;
        }
        if(esp_event_loop_create_default() != ESP_OK) {
            ESP_LOGE(netif_tag, "Cannot create default event loop");
            return false;
        }
        ctx.initialized = true;
        ESP_LOGI(netif_tag, "Initialized");
    }
    return ctx.initialized;
}

bool netif_manager_interface_init() {
    if(ctx.initialized && !ctx.started) {
        if(ctx.network_primary_interface.interface_init_cb()) {
            ctx.started = true;
            return true;
        }
    }
    return false;
}

bool netif_manager_initialized() {
    return ctx.initialized;
}

bool netif_manager_connect() {
    if(ctx.initialized) {
        return ctx.network_primary_interface.interface_connect_cb();
    }
    else {
        return false;
    }
}

bool netif_manager_is_connected() {
    ctx.connected = ctx.network_primary_interface.interface_is_connected_cb();
    return ctx.connected;
}

bool netif_manager_deinit() {
    if(!ctx.initialized) {
        return true;
    }
    else {
        ESP_LOGD(netif_tag, "Try to deinitialize netif");
        if(ctx.network_primary_interface.interface_destroy_cb()) {
            ESP_LOGI(netif_tag, "Deinitialized");
        }
        if(esp_event_loop_delete_default() != ESP_OK) {
            ESP_LOGE(netif_tag, "Cannot delete default event loop");
            return false;
        }
        ctx.started = false;
        ctx.initialized = false;
    }
    return !ctx.initialized;
}