#include "storage.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_partition.h"
#include "esp_log.h"
#include <string.h>
#define HEADER_MAGIC 0x50524844u
#define HEADER_BYTES 4096u
static const esp_partition_t *partition;
static nvs_handle_t handle;
static unsigned used, capacity, bad;
static uint32_t last_seq;
typedef struct {
    uint32_t magic, version;
    study_state_t state;
    int64_t wall;
    uint32_t pending, reserved;
    history_record_t records[2];
} journal_t;
static journal_t journal;
static esp_err_t blob_save(const char *key, const void *data, size_t size) {
    esp_err_t e = nvs_set_blob(handle, key, data, size);
    return e == ESP_OK ? nvs_commit(handle) : e;
}
static bool erased(const void *p, size_t size) {
    const uint8_t *b = p;
    for (size_t i = 0; i < size; i++)
        if (b[i] != 255)
            return false;
    return true;
}
static esp_err_t append(history_record_t *r) {
    if (r->seq <= last_seq) {
        /* Pending transaction may already have reached flash before a reset. */
        history_record_t prior;
        for (unsigned i = used; i > 0; i--) {
            esp_err_t e = esp_partition_read(partition, HEADER_BYTES + (i - 1) * 64, &prior, 64);
            if (e != ESP_OK)
                return e;
            if (record_valid(&prior) && prior.seq == r->seq)
                return memcmp(&prior, r, 64) == 0 ? ESP_OK : ESP_ERR_INVALID_STATE;
        }
        return ESP_ERR_INVALID_STATE;
    }
    if (used >= capacity)
        return ESP_ERR_NO_MEM;
    size_t offset = HEADER_BYTES + used * 64;
    used++; /* Never reuse a partially programmed slot. */
    esp_err_t e = esp_partition_write(partition, offset, r, 64);
    if (e != ESP_OK)
        return e;
    history_record_t check;
    e = esp_partition_read(partition, offset, &check, 64);
    if (e != ESP_OK)
        return e;
    if (memcmp(r, &check, 64) || !record_valid(&check))
        return ESP_FAIL;
    last_seq = r->seq;
    return ESP_OK;
}
static esp_err_t flush_pending(void) {
    for (unsigned i = 0; i < journal.pending; i++) {
        esp_err_t e = append(&journal.records[i]);
        if (e != ESP_OK)
            return e;
    }
    if (journal.pending) {
        journal.pending = 0;
        return blob_save("journal", &journal, sizeof(journal));
    }
    return ESP_OK;
}
esp_err_t storage_open(settings_t *cfg, study_state_t *state, int64_t *wall) {
    esp_err_t e = nvs_flash_init();
    if (e != ESP_OK)
        return e;
    e = nvs_open("promo", NVS_READWRITE, &handle);
    if (e != ESP_OK)
        return e;
    partition =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "history");
    if (!partition)
        return ESP_ERR_NOT_FOUND;
    capacity = (partition->size - HEADER_BYTES) / 64;
    uint32_t header[4] = {0};
    e = esp_partition_read(partition, 0, header, sizeof(header));
    if (e != ESP_OK)
        return e;
    uint8_t initialized = 0;
    e = nvs_get_u8(handle, "format", &initialized);
    if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND)
        return e;
    bool header_valid = header[0] == HEADER_MAGIC && header[1] == STUDY_SCHEMA && header[2] == 64 &&
                        header[3] == capacity;
    if (initialized != 2 && header_valid) {
        e = nvs_set_u8(handle, "format", 2);
        if (e == ESP_OK)
            e = nvs_commit(handle);
        if (e != ESP_OK)
            return e;
        initialized = 2;
    }
    if (initialized != 2 && header[0] == HEADER_MAGIC)
        return ESP_ERR_INVALID_VERSION;
    if (initialized != 2) {
        ESP_LOGW("storage",
                 "Preparing PROMO history partition; original flash backup retained on host");
        e = nvs_set_u8(handle, "format", 1);
        if (e == ESP_OK)
            e = nvs_commit(handle);
        if (e != ESP_OK)
            return e;
        e = esp_partition_erase_range(partition, 0, partition->size);
        if (e != ESP_OK)
            return e;
        header[0] = HEADER_MAGIC;
        header[1] = STUDY_SCHEMA;
        header[2] = 64;
        header[3] = capacity;
        e = esp_partition_write(partition, 0, header, sizeof(header));
        if (e != ESP_OK)
            return e;
        e = nvs_set_u8(handle, "format", 2);
        if (e == ESP_OK)
            e = nvs_commit(handle);
        if (e != ESP_OK)
            return e;
    }
    if (header[0] != HEADER_MAGIC || header[1] != STUDY_SCHEMA || header[2] != 64 ||
        header[3] != capacity)
        return ESP_ERR_INVALID_VERSION;
    used = bad = last_seq = 0;
    history_record_t block[64];
    for (unsigned base = 0; base < capacity; base += 64) {
        unsigned count = capacity - base < 64 ? capacity - base : 64;
        e = esp_partition_read(partition, HEADER_BYTES + base * 64, block, count * 64);
        if (e != ESP_OK)
            return e;
        for (unsigned j = 0; j < count; j++) {
            history_record_t *r = &block[j];
            if (erased(r, 64))
                continue;
            used = base + j + 1;
            if (record_valid(r) && r->seq > last_seq)
                last_seq = r->seq;
            else
                bad++;
        }
    }
    size_t size = sizeof(*cfg);
    e = nvs_get_blob(handle, "settings", cfg, &size);
    if (e == ESP_ERR_NVS_NOT_FOUND) {
        if (used)
            return ESP_ERR_INVALID_STATE;
        settings_default(cfg);
        e = storage_settings(cfg);
    }
    if (e != ESP_OK)
        return e;
    if (size != sizeof(*cfg) || !settings_valid(cfg))
        return ESP_ERR_INVALID_VERSION;
    size = sizeof(journal);
    e = nvs_get_blob(handle, "journal", &journal, &size);
    if (e == ESP_ERR_NVS_NOT_FOUND) {
        if (used)
            return ESP_ERR_INVALID_STATE;
        memset(&journal, 0, sizeof(journal));
        journal.magic = STUDY_MAGIC;
        journal.version = STUDY_SCHEMA;
        study_default(&journal.state);
        e = blob_save("journal", &journal, sizeof(journal));
    }
    if (e != ESP_OK)
        return e;
    if (size != sizeof(journal) || journal.magic != STUDY_MAGIC ||
        journal.version != STUDY_SCHEMA || journal.pending > 2)
        return ESP_ERR_INVALID_VERSION;
    for (unsigned i = 0; i < journal.pending; i++)
        if (!record_valid(&journal.records[i]))
            return ESP_ERR_INVALID_CRC;
    e = flush_pending();
    if (e != ESP_OK)
        return e;
    *state = journal.state;
    *wall = journal.wall;
    ESP_LOGI("storage", "History: %u/%u slots, %u damaged, last sequence %lu", used, capacity, bad,
             (unsigned long)last_seq);
    return ESP_OK;
}
esp_err_t storage_settings(const settings_t *cfg) {
    if (!settings_valid(cfg))
        return ESP_ERR_INVALID_ARG;
    return blob_save("settings", cfg, sizeof(*cfg));
}
esp_err_t storage_commit(const study_state_t *state, int64_t wall, const study_effect_t *e) {
    esp_err_t err = flush_pending();
    if (err != ESP_OK)
        return err;
    unsigned n = e ? (unsigned)e->count : 0;
    if (n > 2 || used + n > capacity)
        return ESP_ERR_NO_MEM;
    journal.state = *state;
    journal.wall = wall;
    journal.pending = n;
    for (unsigned i = 0; i < n; i++) {
        journal.records[i] = e->records[i];
        journal.records[i].seq = last_seq + i + 1;
        journal.records[i].crc = record_crc(&journal.records[i]);
    }
    err = blob_save("journal", &journal, sizeof(journal));
    if (err != ESP_OK)
        return err;
    return flush_pending();
}
esp_err_t storage_visit(history_visit_t visit, void *ctx) {
    history_record_t block[32];
    for (unsigned base = 0; base < used; base += 32) {
        unsigned n = used - base < 32 ? used - base : 32;
        esp_err_t e = esp_partition_read(partition, HEADER_BYTES + base * 64, block, n * 64);
        if (e != ESP_OK)
            return e;
        for (unsigned j = 0; j < n; j++)
            if (record_valid(&block[j]) && !visit(&block[j], ctx))
                return ESP_OK;
    }
    return ESP_OK;
}
unsigned storage_used(void) {
    return used;
}
unsigned storage_capacity(void) {
    return capacity;
}
unsigned storage_bad_records(void) {
    return bad;
}

static esp_err_t optional_blob(const char *key, void *out, size_t bytes) {
    size_t size = bytes;
    esp_err_t e = nvs_get_blob(handle, key, out, &size);
    if (e == ESP_ERR_NVS_NOT_FOUND)
        return ESP_OK;
    if (e != ESP_OK)
        return e;
    return size == bytes ? ESP_OK : ESP_ERR_INVALID_VERSION;
}
esp_err_t storage_preferences_load(app_preferences_t *prefs, network_credentials_t *network) {
    memset(prefs, 0, sizeof(*prefs));
    prefs->version = PREFERENCES_VERSION;
    memset(network, 0, sizeof(*network));
    network->version = PREFERENCES_VERSION;
    esp_err_t e = optional_blob("ui_prefs", prefs, sizeof(*prefs));
    if (e != ESP_OK)
        return e;
    e = optional_blob("wifi_creds", network, sizeof(*network));
    if (e != ESP_OK)
        return e;
    return prefs->version == PREFERENCES_VERSION && prefs->mode <= MODE_POMODORO &&
                   network_credentials_valid(network)
               ? ESP_OK
               : ESP_ERR_INVALID_VERSION;
}
esp_err_t storage_preferences_save(const app_preferences_t *prefs) {
    if (prefs->version != PREFERENCES_VERSION || prefs->mode > MODE_POMODORO)
        return ESP_ERR_INVALID_ARG;
    return blob_save("ui_prefs", prefs, sizeof(*prefs));
}
esp_err_t storage_network_save(const network_credentials_t *network) {
    if (!network_credentials_valid(network))
        return ESP_ERR_INVALID_ARG;
    return blob_save("wifi_creds", network, sizeof(*network));
}
