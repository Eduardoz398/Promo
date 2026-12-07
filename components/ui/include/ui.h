#pragma once
#include "study.h"
#include "storage.h"
#include "battery_model.h"
#include <stdbool.h>
typedef enum {
    SCREEN_HOME,
    SCREEN_STATS,
    SCREEN_SETTINGS,
    SCREEN_SUBJECT,
    SCREEN_TIMER,
    SCREEN_KEYBOARD,
    SCREEN_CLOCK,
    SCREEN_POMO,
    SCREEN_CONFIRM,
    SCREEN_SESSIONS,
    SCREEN_BUTTONS,
    SCREEN_STORAGE,
    SCREEN_ARCHIVED,
    SCREEN_WIFI,
    SCREEN_BATTERY
} screen_t;
typedef struct {
    int64_t from, to;
    uint32_t filter;
    uint64_t total, undated, buckets[31], subjects[STUDY_SUBJECTS];
    int count;
    uint32_t sessions;
    history_record_t recent[8];
    int recent_count;
} stats_t;
typedef struct {
    settings_t cfg;
    study_state_t study;
    screen_t screen, return_screen;
    int tab, select, scroll, subject_index, mode, keyboard_page;
    char edit[65];
    int keyboard_target;
    app_preferences_t preferences;
    network_credentials_t network;
    network_status_t network_status;
    bool network_request, pending_time;
    int64_t pending_offset;
    uint32_t network_generation;
    battery_status_t battery;
    battery_config_t battery_config;
    bool battery_request, editing_value;
    bool renaming, clock_valid, recovered, dirty, stats_dirty, fatal;
    int64_t mono, wall_offset, last_tick, last_checkpoint, toast_until;
    char toast[80], error[64], last_button[20];
    unsigned button_count;
    unsigned button_test_counts[6];
    int year, month, day, hour, minute;
    int clock_field, period, period_offset, filter_index, confirm_action;
    int pomo[4];
    int64_t last_frame;
    stats_t stats, stats_cache;
    unsigned cache_used;
    int cache_period;
    bool cache_valid;
} ui_t;
void ui_init(ui_t *ui, const settings_t *cfg, const study_state_t *state, int64_t checkpoint_wall,
             int64_t mono, esp_err_t error);
void ui_step(ui_t *ui, int key, int64_t mono);
void ui_render(const ui_t *ui);
int64_t ui_wall(const ui_t *ui);
void ui_refresh_stats(ui_t *ui);
int ui_subject_indices(const ui_t *ui, int *indices, bool archived);
void ui_duration(char *out, size_t size, uint64_t ms, bool seconds);
const char *ui_keyboard_key(int page, int index);
void ui_period_label(const ui_t *ui, char *out, size_t size);

void ui_network_update(ui_t *ui, network_status_t status);
