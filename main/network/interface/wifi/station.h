
#ifndef NETWORK_INTERFACE_WIFI_STATION_H
#define NETWORK_INTERFACE_WIFI_STATION_H

#include <stdint.h>
#include <stdbool.h>

bool wifi_sta_init();
bool wifi_sta_connect();
bool wifi_sta_is_connected();
bool wifi_sta_destroy();

#endif /* NETWORK_INTERFACE_WIFI_STATION_H */
