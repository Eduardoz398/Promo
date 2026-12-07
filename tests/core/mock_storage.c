#include "storage.h"
#include <string.h>
#include <assert.h>
static history_record_t records[10000];
static unsigned count;
settings_t mock_cfg;
study_state_t mock_state;
int64_t mock_wall;
esp_err_t mock_failure;
static app_preferences_t saved_preferences;
static network_credentials_t saved_network;
esp_err_t storage_open(settings_t *cfg, study_state_t *s, int64_t *wall) {
    *cfg = mock_cfg;
    *s = mock_state;
    *wall = mock_wall;
    return ESP_OK;
}
esp_err_t storage_settings(const settings_t *cfg) {
    if (mock_failure)
        return mock_failure;
    mock_cfg = *cfg;
    return ESP_OK;
}
esp_err_t storage_commit(const study_state_t *s, int64_t wall, const study_effect_t *effects) {
    if (mock_failure)
        return mock_failure;
    mock_state = *s;
    mock_wall = wall;
    if (effects)
        for (size_t i = 0; i < effects->count; i++) {
            assert(count < 10000);
            records[count] = effects->records[i];
            records[count].seq = count + 1;
            records[count].crc = record_crc(&records[count]);
            count++;
        }
    return ESP_OK;
}
esp_err_t storage_visit(history_visit_t fn, void *ctx) {
    for (unsigned i = 0; i < count; i++)
        if (!fn(&records[i], ctx))
            break;
    return ESP_OK;
}
unsigned storage_used(void) {
    return count;
}
unsigned storage_capacity(void) {
    return 10000;
}
unsigned storage_bad_records(void) {
    return 0;
}
void mock_reset(void) {
    count = 0;
    mock_failure = 0;
    settings_default(&mock_cfg);
    study_default(&mock_state);
    mock_wall = 0;
    memset(&saved_preferences, 0, sizeof(saved_preferences));
    saved_preferences.version = PREFERENCES_VERSION;
    memset(&saved_network, 0, sizeof(saved_network));
    saved_network.version = PREFERENCES_VERSION;
}

esp_err_t storage_preferences_load(app_preferences_t *p, network_credentials_t *n) {
    *p = saved_preferences;
    *n = saved_network;
    return ESP_OK;
}
esp_err_t storage_preferences_save(const app_preferences_t *p) {
    if (mock_failure)
        return mock_failure;
    saved_preferences = *p;
    return ESP_OK;
}
esp_err_t storage_network_save(const network_credentials_t *n) {
    if (!network_credentials_valid(n))
        return ESP_ERR_INVALID_ARG;
    if (mock_failure)
        return mock_failure;
    saved_network = *n;
    return ESP_OK;
}
