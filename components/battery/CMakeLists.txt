idf_component_register(SRCS "battery.c" "battery_model.c" INCLUDE_DIRS "include"
                       REQUIRES board esp_adc nvs_flash)
