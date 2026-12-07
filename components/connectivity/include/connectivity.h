#pragma once
#include "preferences.h"
#include "esp_err.h"
esp_err_t connectivity_configure(const network_credentials_t *credentials);
void connectivity_poll(void);
network_status_t connectivity_status(void);
