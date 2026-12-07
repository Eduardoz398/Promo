#include "ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
extern void mock_reset(void);
extern settings_t mock_cfg;
extern study_state_t mock_state;
static int64_t now;
static void press(ui_t *u, int key) {
    now += 40;
    ui_step(u, key, now);
    assert(!u->fatal);
}
int main(void) {
    network_credentials_t c = {.version = PREFERENCES_VERSION, .enabled = 1};
    assert(!network_credentials_valid(&c));
    strcpy(c.ssid, "Rede");
    assert(network_credentials_valid(&c));
    strcpy(c.password, "short");
    assert(!network_credentials_valid(&c));
    strcpy(c.password, "Test!234_");
    assert(network_credentials_valid(&c));
    memset(c.password, 'a', 64);
    c.password[64] = 0;
    assert(network_credentials_valid(&c));
    c.password[0] = 'z';
    assert(!network_credentials_valid(&c));
    mock_reset();
    ui_t u;
    ui_init(&u, &mock_cfg, &mock_state, 0, 0, ESP_OK);
    press(&u, 2);
    press(&u, 1);
    press(&u, 1);
    press(&u, 4);
    assert(u.screen == SCREEN_WIFI);
    press(&u, 4);
    assert(u.screen == SCREEN_KEYBOARD);
    strcpy(u.edit, "My Network");
    u.select = 39;
    press(&u, 4);
    assert(!strcmp(u.network.ssid, "My Network"));
    press(&u, 1);
    press(&u, 4);
    assert(u.keyboard_target == 2);
    strcpy(u.edit, "Test!234_");
    u.select = 39;
    press(&u, 4);
    press(&u, 1);
    press(&u, 1);
    press(&u, 4);
    assert(u.network.enabled && u.network_request);
    app_preferences_t p;
    network_credentials_t saved;
    assert(storage_preferences_load(&p, &saved) == ESP_OK);
    assert(saved.enabled && !strcmp(saved.password, "Test!234_"));
    ui_t reboot;
    ui_init(&reboot, &mock_cfg, &mock_state, 0, 0, ESP_OK);
    assert(reboot.network.enabled && !strcmp(reboot.network.ssid, "My Network"));
    u.network_request = false;
    press(&u, 1);
    press(&u, 4);
    assert(!u.network.enabled && u.network_request);
    network_status_t sync = {.phase = NETWORK_SYNCED,
                             .generation = 7,
                             .local_ms = calendar_ms(2026, 10, 29, 10, 0),
                             .mono_ms = 0};
    ui_network_update(&reboot, sync);
    ui_step(&reboot, -1, 4000);
    assert(reboot.clock_valid && ui_wall(&reboot) == sync.local_ms + 4000);
    puts("PASS: Wi-Fi SSID/password validation, settings keyboard, persistent credentials, "
         "disable, nonblocking time update");
}
