#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool enabled;
    uint16_t empty_mv; /* Battery-side voltage, before the fixed 1:2 divider. */
    uint16_t full_mv;
} battery_config_t;

typedef struct {
    bool enabled, valid, calibrated;
    uint8_t percent;
    int adc_mv, battery_mv;
    int error;
} battery_status_t;

typedef struct {
    bool seeded;
    int filtered_mv;
} battery_filter_t;

bool battery_config_valid(const battery_config_t *config);
int battery_percent(int battery_mv, const battery_config_t *config);
void battery_filter_reset(battery_filter_t *filter);
int battery_filter_update(battery_filter_t *filter, int adc_mv);
