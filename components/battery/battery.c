#include "battery.h"
#include "board.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "nvs.h"
#include <stdlib.h>

static battery_config_t config;
static battery_status_t status;
static battery_filter_t filter;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t calibration;
static nvs_handle_t nvs;
static bool nvs_ready, factory_calibrated;
typedef struct {
    uint32_t version;
    uint16_t empty_mv;
    uint8_t enabled, reserved;
} saved_config_t;
static int64_t next_sample;

static esp_err_t setup_adc(void) {
    if (calibration) return ESP_OK;
    if (!adc) {
        adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
        esp_err_t e = adc_oneshot_new_unit(&unit, &adc);
        if (e != ESP_OK) return e;
    }
    adc_oneshot_chan_cfg_t channel = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    esp_err_t e = adc_oneshot_config_channel(adc, BOARD_BATTERY_ADC_CHANNEL, &channel);
    if (e != ESP_OK) return e;
    adc_cali_line_fitting_efuse_val_t source;
    e = adc_cali_scheme_line_fitting_check_efuse(&source);
    if (e != ESP_OK) return e;
    adc_cali_line_fitting_config_t cal = {.unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12, .default_vref = 1100};
    e = adc_cali_create_scheme_line_fitting(&cal, &calibration);
    if (e == ESP_OK) factory_calibrated = source != ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF;
    return e;
}
esp_err_t battery_init(void) {
    config = (battery_config_t){.empty_mv = BOARD_BATTERY_EMPTY_MV, .full_mv = 4200};
    esp_err_t e = nvs_open("battery", NVS_READWRITE, &nvs);
    if (e != ESP_OK) { status.error = e; return e; }
    nvs_ready = true;
    status = (battery_status_t){0};
    battery_filter_reset(&filter);
    next_sample = 0;
    saved_config_t disk = {.version = 1, .empty_mv = config.empty_mv};
    size_t bytes = sizeof(disk);
    e = nvs_get_blob(nvs, "config", &disk, &bytes);
    if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND) { status.error = e; return e; }
    battery_config_t saved = {.enabled = disk.enabled == 1, .empty_mv = disk.empty_mv, .full_mv = 4200};
    if ((e == ESP_OK && bytes != sizeof(disk)) || disk.version != 1 ||
        disk.enabled > 1 || !battery_config_valid(&saved)) {
        status.error = ESP_ERR_INVALID_STATE;
        return status.error;
    }
    config = saved;
    status.enabled = config.enabled;
    return ESP_OK;
}
const battery_config_t *battery_config(void) { return &config; }
esp_err_t battery_configure(const battery_config_t *next) {
    if (!battery_config_valid(next)) return ESP_ERR_INVALID_ARG;
    if (!nvs_ready) return ESP_ERR_INVALID_STATE;
    saved_config_t disk = {.version = 1, .enabled = next->enabled, .empty_mv = next->empty_mv};
    esp_err_t e = nvs_set_blob(nvs, "config", &disk, sizeof(disk));
    if (e == ESP_OK) e = nvs_commit(nvs);
    if (e != ESP_OK) return e;
    config = *next;
    status.enabled = config.enabled;
    status.valid = false;
    status.error = 0;
    battery_filter_reset(&filter);
    next_sample = 0;
    return ESP_OK;
}
static int compare_int(const void *a, const void *b) {
    return (*(const int *)a > *(const int *)b) - (*(const int *)a < *(const int *)b);
}
void battery_poll(int64_t mono) {
    if (!config.enabled || mono < next_sample) return;
    next_sample = mono + 2000;
    esp_err_t e = setup_adc();
    int samples[16];
    /* A trimmed mean removes isolated ADC spikes before the slow display filter. */
    for (int i = 0; e == ESP_OK && i < 16; i++) {
        int raw;
        e = adc_oneshot_read(adc, BOARD_BATTERY_ADC_CHANNEL, &raw);
        if (e == ESP_OK && raw >= 4090) e = ESP_ERR_INVALID_RESPONSE;
        if (e == ESP_OK) e = adc_cali_raw_to_voltage(calibration, raw, &samples[i]);
    }
    if (e != ESP_OK) {
        status.valid = false;
        status.error = e;
        battery_filter_reset(&filter);
        return;
    }
    qsort(samples, 16, sizeof(samples[0]), compare_int);
    int sum = 0;
    for (int i = 4; i < 12; i++) sum += samples[i];
    status.adc_mv = battery_filter_update(&filter, (sum + 4) / 8);
    status.battery_mv = status.adc_mv * 2;
    status.calibrated = factory_calibrated;
    status.percent = battery_percent(status.battery_mv, &config);
    status.error = 0;
    status.valid = true;
}
battery_status_t battery_status(void) { return status; }
