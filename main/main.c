#include "display.h"
#include <stdio.h>
#include "buttons.h"
#include "battery.h"
#include "connectivity.h"
#include "storage.h"
#include "ui.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static ui_t ui;
void app_main(void) {
    ESP_LOGI("PROMO", "Application 0.5, battery ADC1 and vertical controls");
    display_init();
    buttons_init();
    settings_t cfg;
    study_state_t state;
    settings_default(&cfg);
    study_default(&state);
    int64_t wall = 0;
    esp_err_t error = storage_open(&cfg, &state, &wall);
    if (error != ESP_OK)
        ESP_LOGE("PROMO", "Storage initialization: %s", esp_err_to_name(error));
    ui_init(&ui, &cfg, &state, wall, esp_timer_get_time() / 1000, error);
#ifdef CONFIG_PROMO_BOOT_BUTTON_TEST
    ui.screen = SCREEN_BUTTONS;
    ui.select = 4;
#endif
    if (!ui.fatal)
        connectivity_configure(&ui.network);
    if (!ui.fatal) {
        esp_err_t e = battery_init();
        if (e != ESP_OK) ESP_LOGW("PROMO", "Battery init: %s", esp_err_to_name(e));
        ui.battery_config = *battery_config();
    }
    int64_t log_at = 0;
    while (1) {
        int64_t now = esp_timer_get_time() / 1000;
        int key = buttons_poll();
        if (key >= 0)
            ESP_LOGI("PROMO", "button=%d", key);
        connectivity_poll();
        ui_network_update(&ui, connectivity_status());
        ui_step(&ui, key, now);
        if (ui.network_request) {
            ui.network_request = false;
            connectivity_configure(&ui.network);
        }
        if (ui.battery_request) {
            ui.battery_request = false;
            esp_err_t e = battery_configure(&ui.battery_config);
            ui.battery_config = *battery_config();
            if (e != ESP_OK) {
                snprintf(ui.toast, sizeof(ui.toast), "Falha ao salvar bateria");
                ui.toast_until = now + 3500;
                ESP_LOGW("PROMO", "Battery config: %s", esp_err_to_name(e));
            }
            ui.dirty = true;
        }
        battery_poll(now);
        battery_status_t b = battery_status();
        if (b.valid != ui.battery.valid || b.enabled != ui.battery.enabled ||
            b.percent != ui.battery.percent || b.error != ui.battery.error ||
            (ui.screen == SCREEN_BATTERY && b.adc_mv != ui.battery.adc_mv)) ui.dirty = true;
        ui.battery = b;
        if (ui.dirty) {
            ui_render(&ui);
            display_present();
            ui.dirty = false;
        }
        if (now - log_at >= 10000) {
            log_at = now;
            ESP_LOGI("PROMO", "screen=%d active=%d running=%d clock=%d heap=%lu min=%lu stack=%u",
                     ui.screen, ui.study.active, ui.study.running, ui.clock_valid,
                     (unsigned long)esp_get_free_heap_size(),
                     (unsigned long)esp_get_minimum_free_heap_size(),
                     (unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
