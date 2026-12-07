#include "battery.h"
#include "board.h"
#include "nvs.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned char saved[32], staged[32];
static size_t saved_size, staged_size;
static int reads, units, commits, sample_mv = 1800;
static bool read_failure, conversion_failure, commit_failure, spikes, saturated;
esp_err_t nvs_open(const char *name, int mode, nvs_handle_t *handle) {
    assert(!strcmp(name, "battery") && mode == NVS_READWRITE);
    *handle = 1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, void *out, size_t *size) {
    assert(handle == 1 && !strcmp(key, "config"));
    if (!saved_size) return ESP_ERR_NVS_NOT_FOUND;
    assert(*size >= saved_size);
    memcpy(out, saved, saved_size); *size = saved_size; return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const void *in, size_t size) {
    assert(handle == 1 && !strcmp(key, "config") && size <= sizeof(staged));
    memcpy(staged, in, size); staged_size = size; return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t handle) {
    assert(handle == 1); commits++;
    if (commit_failure) return ESP_FAIL;
    memcpy(saved, staged, staged_size); saved_size = staged_size; return ESP_OK;
}
esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *cfg, adc_oneshot_unit_handle_t *handle) {
    assert(cfg->unit_id == ADC_UNIT_1); units++; *handle = &units; return ESP_OK;
}
esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t handle, int channel, const adc_oneshot_chan_cfg_t *cfg) {
    assert(handle && channel == 6 && BOARD_BATTERY_GPIO == 34);
    assert(cfg->atten == ADC_ATTEN_DB_12 && cfg->bitwidth == ADC_BITWIDTH_12); return ESP_OK;
}
esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t handle, int channel, int *raw) {
    assert(handle && channel == 6);
    int index = reads++ % 16;
    if (read_failure) return ESP_FAIL;
    *raw = saturated ? 4095 : sample_mv;
    if (spikes) *raw = index < 4 ? 300 : index >= 12 ? 2800 : sample_mv;
    return ESP_OK;
}
esp_err_t adc_cali_scheme_line_fitting_check_efuse(adc_cali_line_fitting_efuse_val_t *source) {
    *source = ADC_CALI_LINE_FITTING_EFUSE_VAL_EFUSE_VREF; return ESP_OK;
}
esp_err_t adc_cali_create_scheme_line_fitting(const adc_cali_line_fitting_config_t *cfg, adc_cali_handle_t *handle) {
    assert(cfg->unit_id == ADC_UNIT_1 && cfg->default_vref == 1100);
    *handle = &reads; return ESP_OK;
}
esp_err_t adc_cali_raw_to_voltage(adc_cali_handle_t handle, int raw, int *mv) {
    assert(handle);
    if (conversion_failure) return ESP_FAIL;
    *mv = raw; return ESP_OK;
}
int main(void) {
    battery_config_t cfg = {.enabled = true, .empty_mv = 3000, .full_mv = 4200};
    assert(battery_percent(3000, &cfg) == 0 && battery_percent(4200, &cfg) == 100);
    assert(battery_percent(3600, &cfg) == 50 && battery_percent(3700, &cfg) == 58);
    assert(battery_percent(-100, &cfg) == 0 && battery_percent(5000, &cfg) == 100);
    assert(battery_percent(3500, NULL) == -1);
    battery_filter_t filter = {0};
    assert(battery_filter_update(&filter, 1800) == 1800);
    assert(battery_filter_update(&filter, 2000) == 1850);
    assert(battery_filter_update(&filter, 1650) == 1800);
    battery_filter_reset(&filter);
    assert(battery_filter_update(&filter, 2100) == 2100);

    assert(battery_init() == ESP_OK && !battery_config()->enabled);
    battery_poll(0); assert(!reads && !units && !commits && !battery_status().valid);
    assert(battery_configure(&cfg) == ESP_OK && commits == 1);
    spikes = true;
    battery_poll(0);
    assert(reads == 16 && units == 1 && battery_status().valid);
    assert(battery_status().adc_mv == 1800 && battery_status().battery_mv == 3600);
    assert(battery_status().percent == 50 && battery_status().calibrated);
    battery_poll(1999); assert(reads == 16);
    spikes = false; sample_mv = 2000;
    battery_poll(2000); assert(battery_status().adc_mv == 1850);
    read_failure = true;
    battery_poll(4000); assert(!battery_status().valid && battery_status().error == ESP_FAIL);
    read_failure = false; sample_mv = 2100;
    battery_poll(6000); assert(battery_status().valid && battery_status().percent == 100);
    saturated = true;
    battery_poll(8000); assert(!battery_status().valid && battery_status().error == ESP_ERR_INVALID_RESPONSE);
    saturated = false; conversion_failure = true;
    battery_poll(10000); assert(!battery_status().valid);
    conversion_failure = false; sample_mv = 1500;
    battery_poll(12000); assert(battery_status().valid && battery_status().percent == 0);
    cfg.enabled = false; commit_failure = true;
    assert(battery_configure(&cfg) == ESP_FAIL && battery_config()->enabled);
    commit_failure = false;
    assert(battery_configure(&cfg) == ESP_OK && !battery_status().valid);
    int previous_reads = reads;
    battery_poll(14000); assert(reads == previous_reads);
    assert(battery_init() == ESP_OK && !battery_config()->enabled);
    cfg.enabled = true;
    assert(battery_configure(&cfg) == ESP_OK);
    assert(battery_init() == ESP_OK && battery_config()->enabled);
    battery_poll(0); assert(battery_status().valid && battery_status().calibrated);
    cfg.empty_mv = 4200;
    assert(battery_configure(&cfg) == ESP_ERR_INVALID_ARG);
    saved[0] = 99;
    int previous_commits = commits;
    assert(battery_init() == ESP_ERR_INVALID_STATE && !battery_status().valid);
    battery_poll(2000);
    assert(!battery_config()->enabled && commits == previous_commits);
    puts("PASS: battery bounds, seeded filter, disabled ADC, trimmed samples, polling, calibration, read errors, saturation, persistence and commit failure");
}
