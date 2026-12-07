#include "ui.h"
#include <assert.h>
#include <stdio.h>
extern void mock_reset(void);
extern settings_t mock_cfg;
extern study_state_t mock_state;
extern int64_t mock_wall;
static int64_t now;
static void press(ui_t *u, int key) {
    now += 50;
    ui_step(u, key, now);
    assert(!u->fatal);
}
int main(void) {
    mock_reset();
    subject_add(&mock_cfg, "Eletrônica");
    ui_t u;
    ui_init(&u, &mock_cfg, &mock_state, 0, 0, ESP_OK);
    press(&u, 2);
    assert(u.screen == SCREEN_SETTINGS);
    press(&u, 4);
    assert(u.mode == MODE_POMODORO);
    press(&u, 1);
    press(&u, 4);
    assert(u.screen == SCREEN_POMO);
    press(&u, 3); assert(u.pomo[0] == 25);
    press(&u, 4); assert(u.editing_value);
    press(&u, 0); assert(u.pomo[0] == 50);
    press(&u, 1); assert(u.pomo[0] == 25);
    press(&u, 4); assert(!u.editing_value);
    for (int i = 0; i < 5; i++) press(&u, 1);
    press(&u, 4);
    assert(u.screen == SCREEN_SETTINGS && u.cfg.focus_min == 25);
    press(&u, 3);
    press(&u, 4);
    press(&u, 4);
    assert(u.screen == SCREEN_TIMER && u.study.running && !u.clock_valid);
    now += 1000;
    ui_step(&u, -1, now);
    assert(u.study.total_ms == 1000);
    press(&u, 4);
    assert(!u.study.running && storage_used() == 1);
    uint64_t paused = u.study.total_ms;
    now += 10000;
    ui_step(&u, -1, now);
    assert(u.study.total_ms == paused);
    press(&u, 4);
    now += study_phase_limit(&u.study, &u.cfg);
    ui_step(&u, -1, now);
    assert(u.study.phase == PHASE_SHORT && !u.study.running);
    uint64_t focus = u.study.total_ms;
    press(&u, 4);
    now += study_phase_limit(&u.study, &u.cfg);
    ui_step(&u, -1, now);
    assert(u.study.phase == PHASE_FOCUS && !u.study.running && u.study.total_ms == focus);
    press(&u, 4);
    now += 1000;
    ui_step(&u, -1, now);
    assert(u.study.total_ms == focus + 1000);
    network_status_t synced = {.phase = NETWORK_SYNCED,
                               .generation = 1,
                               .local_ms = calendar_ms(2026, 10, 29, 13, 0),
                               .mono_ms = now};
    ui_network_update(&u, synced);
    ui_step(&u, -1, now);
    assert(u.pending_time && !u.clock_valid);
    press(&u, 1);
    press(&u, 4);
    assert(!u.study.active && u.clock_valid && !u.pending_time);
    assert(u.stats.total == 0 && u.stats.undated >= focus + 1000);
    press(&u, 3);
    assert(u.stats.recent_count == 1 && (u.stats.recent[0].flags & RECORD_UNDATED));
    press(&u, 2);
    press(&u, 4);
    press(&u, 4);
    assert(u.study.session_start_ms >= VALID_DATE_MIN_MS);
    ui_t reboot;
    ui_init(&reboot, &mock_cfg, &mock_state, mock_wall, 0, ESP_OK);
    assert(reboot.mode == MODE_POMODORO);
    press(&reboot, 2);
    assert(reboot.screen == SCREEN_SETTINGS);
    press(&reboot, 0);
    assert(reboot.select == 7);
    press(&reboot, 4);
    assert(reboot.screen == SCREEN_BATTERY);
    press(&reboot, 3);
    assert(!reboot.battery_request && !reboot.battery_config.enabled);
    press(&reboot, 4);
    assert(reboot.battery_request && reboot.battery_config.enabled);
    reboot.battery_request = false;
    press(&reboot, 4);
    assert(reboot.battery_request && !reboot.battery_config.enabled);
    press(&reboot, 5);
    assert(reboot.screen == SCREEN_SETTINGS);
    puts("PASS: presets 25/50 in gear, offline start, immediate saves, pause exclusion, deferred "
         "SNTP, honest undated totals, persistent mode, vertical battery settings");
}
