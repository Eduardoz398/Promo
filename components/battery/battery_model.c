#include "battery_model.h"

bool battery_config_valid(const battery_config_t *c) {
    return c && c->empty_mv >= 2000 && c->empty_mv <= 4000 && c->full_mv == 4200;
}
int battery_percent(int mv, const battery_config_t *c) {
    if (!battery_config_valid(c)) return -1;
    if (mv <= c->empty_mv) return 0;
    if (mv >= c->full_mv) return 100;
    return ((mv - c->empty_mv) * 100 + (c->full_mv - c->empty_mv) / 2) /
           (c->full_mv - c->empty_mv);
}
void battery_filter_reset(battery_filter_t *f) {
    *f = (battery_filter_t){0};
}
int battery_filter_update(battery_filter_t *f, int adc_mv) {
    /* Seed from the first valid reading; avoid a fake ramp from zero on boot. */
    if (!f->seeded) {
        f->filtered_mv = adc_mv;
        f->seeded = true;
    } else {
        int delta = adc_mv - f->filtered_mv;
        f->filtered_mv += delta > 0 ? (delta + 3) / 4 : (delta - 3) / 4;
    }
    return f->filtered_mv;
}
