#ifndef NETWORK_INTERFACE_NETIF_MANAGER_H
#define NETWORK_INTERFACE_NETIF_MANAGER_H

#include <stdbool.h>
#include <esp_netif.h>

typedef enum{
    WIFI,
    ETHERNET,
    NONE
} network_interface_type_t;

typedef bool (*network_interface_ctrl_cb_t)(void);

typedef struct {
    network_interface_type_t network_interface_type;
    esp_netif_dns_info_t dns[2];
    bool connected;
    network_interface_ctrl_cb_t interface_init_cb;
    network_interface_ctrl_cb_t interface_connect_cb;
    network_interface_ctrl_cb_t interface_is_connected_cb;
    network_interface_ctrl_cb_t interface_destroy_cb;
} network_interface_t;

bool netif_manager_init();
bool netif_manager_interface_init();
bool netif_manager_initialized();
bool netif_manager_connect();
bool netif_manager_is_connected();
bool netif_manager_deinit();

#endif /* NETWORK_INTERFACE_NETIF_MANAGER_H */
