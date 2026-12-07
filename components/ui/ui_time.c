#include "ui_internal.h"

void ui_network_update(ui_t *u, network_status_t status) {
    if (u->network_status.phase != status.phase)
        u->dirty = true;
    u->network_status = status;
    if (status.generation && status.generation != u->network_generation &&
        status.local_ms >= VALID_DATE_MIN_MS) {
        u->network_generation = status.generation;
        u->pending_offset = status.local_ms - status.mono_ms;
        u->pending_time = true;
    }
}
void ui_apply_pending_time(ui_t *u) {
    /* Never move the calendar origin of a session already being recorded. */
    if (!u->pending_time || u->study.active || u->fatal)
        return;
    u->wall_offset = u->pending_offset;
    u->clock_valid = true;
    u->pending_time = false;
    if (ui_fail(u, storage_commit(&u->study, ui_wall(u), NULL)))
        return;
    u->stats_dirty = u->dirty = true;
}
