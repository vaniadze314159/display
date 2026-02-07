#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <esp_wifi_he.h>
#include <esp_event.h>
#include <nvs_flash.h>
#include <esp_log.h>

#include "network/interface/wifi/station.h"

#define WIFI_SSID_LEN 32
#define WIFI_PASS_LEN 64
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define EVENT_LIST_MAX 10

static const char* wifi_tag = "wifi";

static void wifi_sta_start_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void wifi_sta_connected_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void wifi_sta_disconnected_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void ip_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void twt_setup_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void twt_teardown_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void twt_suspend_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
static void twt_probe_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);

struct event_handler_cb {
    int32_t event_id;
    esp_event_handler_t event_handler;
};

static struct {
    bool initialized;
    bool connected;
    bool ip_assigned;
    bool disconnect_manually_invoked;
    bool event_handlers_registered;
    esp_netif_t* wifi_netif;
    uint8_t ip[4];
    struct event_handler_cb wifi_event_handler_cb_list[EVENT_LIST_MAX];
    struct event_handler_cb ip_event_handler_cb_list[EVENT_LIST_MAX];
} ctx = {
    .initialized = false,
    .connected = false,
    .wifi_netif = NULL,
    .disconnect_manually_invoked = false,
    .event_handlers_registered = false,
    .wifi_event_handler_cb_list = {
        {WIFI_EVENT_STA_START, wifi_sta_start_event_handler},
        {WIFI_EVENT_STA_CONNECTED, wifi_sta_connected_event_handler},
        {WIFI_EVENT_STA_DISCONNECTED, wifi_sta_disconnected_event_handler},
        {WIFI_EVENT_ITWT_SETUP, twt_setup_event_handler},
        {WIFI_EVENT_ITWT_TEARDOWN, twt_teardown_event_handler},
        {WIFI_EVENT_ITWT_SUSPEND, twt_suspend_event_handler},
        {WIFI_EVENT_ITWT_PROBE, twt_probe_event_handler},
        {0, NULL},
    },
    .ip_event_handler_cb_list = {
        {ESP_EVENT_ANY_ID, ip_event_handler},
        {0, NULL},
    },
};

static bool register_event_handlers() {
    if(ctx.event_handlers_registered) {
        return true;
    }
    uint8_t wifi_handler_index = 0;
    uint8_t ip_handler_undex = 0;
    while(ctx.wifi_event_handler_cb_list[wifi_handler_index].event_handler != NULL) {
        if(esp_event_handler_register(WIFI_EVENT, ctx.wifi_event_handler_cb_list[wifi_handler_index].event_id,
            ctx.wifi_event_handler_cb_list[wifi_handler_index].event_handler, NULL) != ESP_OK) {
                return false;
            }
        wifi_handler_index++;
    }

    while(ctx.ip_event_handler_cb_list[ip_handler_undex].event_handler != NULL) {
        if(esp_event_handler_register(IP_EVENT, ctx.ip_event_handler_cb_list[ip_handler_undex].event_id,
            ctx.ip_event_handler_cb_list[ip_handler_undex].event_handler, NULL) != ESP_OK) {
                return false;
            }
        ip_handler_undex++;
    }
    ctx.event_handlers_registered = true;
    return true;
}

static bool unregister_event_handlers() {
    if(!ctx.event_handlers_registered) {
        return true;
    }
    uint8_t wifi_handler_index = 0;
    uint8_t ip_handler_undex = 0;
    while(ctx.wifi_event_handler_cb_list[wifi_handler_index].event_handler != NULL) {
        if(esp_event_handler_unregister(WIFI_EVENT, ctx.wifi_event_handler_cb_list[wifi_handler_index].event_id,
            ctx.wifi_event_handler_cb_list[wifi_handler_index].event_handler) != ESP_OK) {
                return false;
            }
        wifi_handler_index++;
    }

    while(ctx.ip_event_handler_cb_list[ip_handler_undex].event_handler != NULL) {
        if(esp_event_handler_unregister(IP_EVENT, ctx.ip_event_handler_cb_list[ip_handler_undex].event_id,
            ctx.ip_event_handler_cb_list[ip_handler_undex].event_handler) != ESP_OK) {
                return false;
            }
        ip_handler_undex++;
    }
    ctx.event_handlers_registered = false;
    return true;
}

static void wifi_sta_start_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    esp_wifi_connect();
}

static void wifi_sta_connected_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ctx.connected = true;
}

static void wifi_sta_disconnected_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if(!ctx.disconnect_manually_invoked) {
        esp_wifi_connect();
    }
    else {
        ctx.disconnect_manually_invoked = false;
        ctx.connected = false;
        ctx.ip_assigned = false;
    }
}

static bool twt_request() {
    wifi_phy_mode_t wifi_phy_mode;
    esp_wifi_sta_get_negotiated_phymode(&wifi_phy_mode);
    if(wifi_phy_mode == WIFI_PHY_MODE_HE20) {
        wifi_itwt_setup_config_t twt_setup_config = {
            .setup_cmd = TWT_REQUEST,
            .flow_id = 0,
            .flow_type = 0,
            .min_wake_dura = 100, // 100 * 256us
            .timeout_time_ms = 5000, //5000s
            .twt_id = 0,
            .wake_duration_unit = 0, //256us
            /* TWT Wake Interval = TWT Wake Interval Mantissa * (2 ^ TWT Wake Interval Exponent) */
            .wake_invl_expn = 6,
            .wake_invl_mant = 1831,
            // 1831 * 2^6 & 256us = 29,99s ~= 30s
        };
        if(esp_wifi_sta_itwt_setup(&twt_setup_config) == ESP_OK) {
            return true;
        }
        else {
            return false;
        }
    }
    else {
        return false;
    }
}


static void ip_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ip_event_got_ip_t* ip_data = event_data; 

    switch(event_id) {
        case IP_EVENT_STA_GOT_IP:
            ctx.ip[3] = (ip_data->ip_info.ip.addr>>24)&0xFF;
            ctx.ip[2] = (ip_data->ip_info.ip.addr>>16)&0xFF;
            ctx.ip[1] = (ip_data->ip_info.ip.addr>>8)&0xFF;
            ctx.ip[0] = (uint8_t)ip_data->ip_info.ip.addr&0xFF;
            ESP_LOGI(wifi_tag, "Got IP %d.%d.%d.%d", ctx.ip[0], ctx.ip[1], ctx.ip[2], ctx.ip[3]);
            ctx.ip_assigned = true;
            break;
        default:
            ESP_LOGI(wifi_tag, "IP event %ld", event_id);;
            break;
    }
}

static void twt_setup_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ESP_LOGI(wifi_tag, "twt setup");
}

static void twt_teardown_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ESP_LOGI(wifi_tag, "twt teardown");
    
}

static void twt_suspend_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ESP_LOGI(wifi_tag, "twt suspend");
    
}

static void twt_probe_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    ESP_LOGI(wifi_tag, "twt probe");
    
}

static bool wifi_sta_try_to_connect() {
    wifi_config_t wifi_config;
    uint8_t wifi_protocol_mask = WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_11AX;
    memset(&wifi_config, 0, sizeof(wifi_config_t));
    sprintf((char*)wifi_config.sta.ssid, CONFIG_WIFI_SSID);
    sprintf((char*)wifi_config.sta.password, CONFIG_WIFI_PASS);
    if(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) != ESP_OK) {
        return false;
    }
    esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
    esp_wifi_set_protocol(WIFI_IF_STA, wifi_protocol_mask);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    if(!register_event_handlers()) {
        return false;
    }
    if(esp_wifi_start() != ESP_OK) {
        return false;
    }
    return true;
}

static bool wifi_sta_scan() {
    if(!ctx.initialized) {
        return false;
    }
    uint16_t discovered_ap_number;
    wifi_ap_record_t* discovered_ap_list;
    uint8_t wifi_protocol_mask = WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_11AX;
    esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
    esp_wifi_set_protocol(WIFI_IF_STA, wifi_protocol_mask);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    if(esp_wifi_start() != ESP_OK) {
        return false;
    }
    esp_wifi_scan_start(NULL, true);
    if(esp_wifi_scan_get_ap_num(&discovered_ap_number) != ESP_OK) {
        return false;
    }
    discovered_ap_list = malloc(discovered_ap_number * sizeof(wifi_ap_record_t));
    if(esp_wifi_scan_get_ap_records(&discovered_ap_number, discovered_ap_list) != ESP_OK) {
        return false;
    }
    for(uint16_t ap = 0; ap < discovered_ap_number; ap++) {
        ESP_LOGI(wifi_tag, "SSID: %s --- MAC: %02x:%02x:%02x:%02x:%02x:%02x --- RSSI: %d", (char*)discovered_ap_list[ap].ssid,
        discovered_ap_list[ap].bssid[0], discovered_ap_list[ap].bssid[1],discovered_ap_list[ap].bssid[2],
        discovered_ap_list[ap].bssid[3],discovered_ap_list[ap].bssid[4],discovered_ap_list[ap].bssid[5],
        discovered_ap_list[ap].rssi);
    }
    esp_wifi_stop();
    return true;
}

static bool wifi_sta_disconnect() {
    if(esp_wifi_disconnect() != ESP_OK) {
        return false;
    }
    if(esp_wifi_stop() != ESP_OK) {
        return false;
    }
    return true;
}

bool wifi_sta_init() {
    if(ctx.initialized) {
        return true;
    }
    if(nvs_flash_init() != ESP_OK) {
        return false;
    }
    ctx.disconnect_manually_invoked = false;
    wifi_init_config_t wifi_init_config = WIFI_INIT_CONFIG_DEFAULT();
    esp_netif_inherent_config_t wifi_netif_config = ESP_NETIF_INHERENT_DEFAULT_WIFI_STA();

    ctx.wifi_netif = esp_netif_create_wifi(WIFI_IF_STA, &wifi_netif_config);
    if(ctx.wifi_netif == NULL) {
        return false;
    }
    if(esp_wifi_set_default_wifi_sta_handlers() != ESP_OK) {
        return false;
    }

    if(esp_wifi_init(&wifi_init_config) != ESP_OK) {
        return false;
    }

    if(esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK) {
        return false;
    }
    ctx.initialized = true;
    return true;
}

bool wifi_sta_connect() {
    return wifi_sta_try_to_connect();
}

bool wifi_sta_is_connected() {
    return ctx.connected && ctx.ip_assigned;
}

bool wifi_sta_destroy() {
    if(!ctx.initialized) {
        return true;
    }
    else {
        ctx.disconnect_manually_invoked = true;
        if(ctx.connected) {
            ESP_LOGI(wifi_tag, "disconnecting wifi...");
            wifi_sta_disconnect();
        }
        esp_netif_action_disconnected(ctx.wifi_netif, 0, 0, 0);
        esp_netif_action_stop(ctx.wifi_netif, 0, 0, 0);
        if(esp_wifi_deinit() != ESP_OK) {
            return false;
        }
        unregister_event_handlers();
        esp_netif_destroy_default_wifi(ctx.wifi_netif);
        ctx.initialized = false;
        return true;
    }
}
