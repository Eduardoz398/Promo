#pragma once
#include "battery_model.h"
#include "esp_err.h"

esp_err_t battery_init(void);
const battery_config_t *battery_config(void);
esp_err_t battery_configure(const battery_config_t *config);
void battery_poll(int64_t mono_ms);
battery_status_t battery_status(void);
