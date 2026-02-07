set(COMPONENT_SRCS  "main.c"
                    "network/interface/netif_manager.c"
                    "network/interface/wifi/station.c"
                    "network/http/client.c"
                    "peripherals/gpio.c"
                    "peripherals/led.c"
                    "peripherals/spi.c"
                    "peripherals/display.c"
                    "v_display.c"
)

set(COMPONENT_ADD_INCLUDEDIRS ${CMAKE_SOURCE_DIR}/main)

set(COMPONENT_REQUIRES
    esp_timer
    driver
    nvs_flash
    esp_netif
    esp_wifi
    esp_http_client
    )

register_component()