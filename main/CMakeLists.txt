idf_component_register(SRCS "main.c" "ui.c" "art.c" "wx.c" "gfx.c" "hw.c" "cJSON.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_driver_i2c esp_driver_gpio esp_driver_rmt esp_driver_ledc
                                esp_wifi esp_netif esp_event nvs_flash esp_http_client esp-tls mbedtls esp_timer heap lwip)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-misleading-indentation -Wno-format-truncation)
