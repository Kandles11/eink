idf_component_register(SRCS "epd_2in13_v3.c" "font_6x8_idispatch.c" "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver esp_wifi esp_http_client nvs_flash mbedtls)
