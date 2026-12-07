#pragma once
#include "study.h"
#include "esp_err.h"
typedef bool (*history_visit_t)(const history_record_t *, void *);
esp_err_t storage_open(settings_t *cfg, study_state_t *state, int64_t *checkpoint_wall);
esp_err_t storage_settings(const settings_t *cfg);
esp_err_t storage_commit(const study_state_t *state, int64_t wall, const study_effect_t *effects);
esp_err_t storage_visit(history_visit_t visit, void *ctx);
unsigned storage_used(void);
unsigned storage_capacity(void);
unsigned storage_bad_records(void);

esp_err_t storage_preferences_load(app_preferences_t *prefs, network_credentials_t *network);
esp_err_t storage_preferences_save(const app_preferences_t *prefs);
esp_err_t storage_network_save(const network_credentials_t *network);
