idf_component_register(SRCS "dht.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_driver_gpio
                    PRIV_REQUIRES esp_common esp_rom esp_timer freertos)
