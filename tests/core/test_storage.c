#include "storage.h"
#include "nvs.h"
#include "esp_partition.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint8_t flash[8192];
static const esp_partition_t part = {sizeof(flash)};
typedef struct {
    char key[16];
    uint8_t data[4096];
    size_t size;
} kv_t;
static kv_t pending[8], durable[8];
static int fail_write = -1, fail_commit = -1;
static unsigned erase_count;
static kv_t *get(kv_t *entries, const char *key, bool create) {
    for (int i = 0; i < 8; i++)
        if (!strcmp(entries[i].key, key))
            return &entries[i];
    if (create)
        for (int i = 0; i < 8; i++)
            if (!entries[i].key[0]) {
                strcpy(entries[i].key, key);
                return &entries[i];
            }
    return NULL;
}
esp_err_t nvs_flash_init(void) {
    memcpy(pending, durable, sizeof(pending));
    return ESP_OK;
}
esp_err_t nvs_open(const char *name, int mode, nvs_handle_t *h) {
    (void)name;
    (void)mode;
    *h = 1;
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h, const char *k, const void *data, size_t size) {
    (void)h;
    kv_t *v = get(pending, k, true);
    assert(v && size <= sizeof(v->data));
    memcpy(v->data, data, size);
    v->size = size;
    return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h, const char *k, void *data, size_t *size) {
    (void)h;
    kv_t *v = get(pending, k, false);
    if (!v)
        return ESP_ERR_NVS_NOT_FOUND;
    if (*size < v->size)
        return ESP_ERR_INVALID_ARG;
    memcpy(data, v->data, v->size);
    *size = v->size;
    return ESP_OK;
}
esp_err_t nvs_set_u8(nvs_handle_t h, const char *k, uint8_t n) {
    return nvs_set_blob(h, k, &n, 1);
}
esp_err_t nvs_get_u8(nvs_handle_t h, const char *k, uint8_t *n) {
    size_t size = 1;
    return nvs_get_blob(h, k, n, &size);
}
esp_err_t nvs_commit(nvs_handle_t h) {
    (void)h;
    if (fail_commit == 0)
        return ESP_FAIL;
    if (fail_commit > 0)
        fail_commit--;
    memcpy(durable, pending, sizeof(durable));
    return ESP_OK;
}
const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *label) {
    (void)type;
    (void)subtype;
    (void)label;
    return &part;
}
esp_err_t esp_partition_read(const esp_partition_t *p, size_t offset, void *data, size_t size) {
    assert(offset + size <= p->size);
    memcpy(data, flash + offset, size);
    return ESP_OK;
}
esp_err_t esp_partition_write(const esp_partition_t *p, size_t offset, const void *data,
                              size_t size) {
    assert(offset + size <= p->size);
    const uint8_t *b = data;
    size_t count = fail_write == 0 ? size / 2 : size;
    for (size_t i = 0; i < count; i++) {
        assert((flash[offset + i] & b[i]) == b[i]);
        flash[offset + i] &= b[i];
    }
    if (fail_write == 0)
        return ESP_FAIL;
    if (fail_write > 0)
        fail_write--;
    return ESP_OK;
}
esp_err_t esp_partition_erase_range(const esp_partition_t *p, size_t offset, size_t size) {
    assert(offset + size <= p->size);
    memset(flash + offset, 255, size);
    erase_count++;
    return ESP_OK;
}
static history_record_t rec(int type, int session, int64_t start) {
    history_record_t r = {.magic = RECORD_MAGIC,
                          .version = STUDY_SCHEMA,
                          .type = type,
                          .session_id = session,
                          .subject_id = 1,
                          .start_ms = start,
                          .end_ms = start + 60000,
                          .duration_ms = 60000};
    return r;
}
static bool sum(const history_record_t *r, void *ctx) {
    if (r->type == RECORD_FOCUS)
        *(uint64_t *)ctx += r->duration_ms;
    return true;
}
int main(void) {
    memset(flash, 0xa5, sizeof(flash));
    settings_t cfg;
    study_state_t state;
    int64_t wall;
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    assert(erase_count == 1 && storage_used() == 0);
    subject_add(&cfg, "Histórico");
    assert(storage_settings(&cfg) == ESP_OK);
    int64_t start = calendar_ms(2026, 10, 12, 12, 0);
    study_effect_t effects = {.count = 2, .changed = true};
    effects.records[0] = rec(RECORD_FOCUS, 1, start);
    effects.records[1] = rec(RECORD_SESSION, 1, start);
    state.next_session = 2;
    /* Complete first record; partially write second; replay intent after reset. */
    fail_write = 1;
    assert(storage_commit(&state, start + 60000, &effects) == ESP_FAIL);
    fail_write = -1;
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    assert(state.next_session == 2 && storage_used() == 3 && storage_bad_records() == 1 &&
           erase_count == 1);
    uint64_t total = 0;
    storage_visit(sum, &total);
    assert(total == 60000);
    /* Flash succeeds, but clearing the pending intent fails. Reboot deduplicates. */
    effects.records[0] = rec(RECORD_FOCUS, 2, start + 120000);
    effects.records[1] = rec(RECORD_SESSION, 2, start + 120000);
    state.next_session = 3;
    fail_commit = 1;
    assert(storage_commit(&state, start + 180000, &effects) == ESP_FAIL);
    fail_commit = -1;
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    assert(storage_used() == 5 && state.next_session == 3);
    total = 0;
    storage_visit(sum, &total);
    assert(total == 120000);
    /* Failure before durable intent: old state and history survive unchanged. */
    state.next_session = 99;
    fail_commit = 0;
    assert(storage_commit(&state, start + 180000, NULL) == ESP_FAIL);
    fail_commit = -1;
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    assert(state.next_session == 3);
    assert(!strcmp(cfg.subjects[0].name, "Histórico"));
    /* New optional keys preserve schema-1 subjects and history. */
    app_preferences_t prefs;
    network_credentials_t network;
    assert(storage_preferences_load(&prefs, &network) == ESP_OK);
    assert(prefs.mode == MODE_FREE && !network.enabled);
    prefs.mode = MODE_POMODORO;
    assert(storage_preferences_save(&prefs) == ESP_OK);
    strcpy(network.ssid, "Test Network");
    strcpy(network.password, "NotARealPassword!");
    network.enabled = 1;
    assert(storage_network_save(&network) == ESP_OK);
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    assert(storage_preferences_load(&prefs, &network) == ESP_OK && prefs.mode == MODE_POMODORO &&
           network.enabled);
    assert(!strcmp(cfg.subjects[0].name, "Histórico") && storage_used() == 5);
    /* Full partition rejects writes while retaining all committed history. */
    effects.count = 1;
    while (storage_used() < storage_capacity()) {
        effects.records[0] = rec(RECORD_FOCUS, storage_used() + 10, start);
        assert(storage_commit(&state, start, &effects) == ESP_OK);
    }
    total = 0;
    storage_visit(sum, &total);
    uint64_t expected = total;
    assert(storage_commit(&state, start, &effects) == ESP_ERR_NO_MEM);
    assert(storage_open(&cfg, &state, &wall) == ESP_OK);
    total = 0;
    storage_visit(sum, &total);
    assert(total == expected);
    /* A damaged header on an initialized store is never auto-formatted. */
    flash[0] = 0;
    assert(storage_open(&cfg, &state, &wall) == ESP_ERR_INVALID_VERSION);
    assert(erase_count == 1);
    puts("PASS: first format, persistence, torn write, durable intent replay, deduplication, "
         "commit failure, capacity, no automatic erase on corruption");
}
