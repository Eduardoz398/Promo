#include "ui_internal.h"
#include <string.h>
static void open_clock(ui_t *u) {
    if (u->study.active) {
        ui_notify(u, "Encerre a sessão para ajustar a hora");
        return;
    }
    u->return_screen = SCREEN_SETTINGS;
    if (u->clock_valid)
        calendar_parts(ui_wall(u), &u->year, &u->month, &u->day, &u->hour, &u->minute);
    u->clock_field = 0;
    ui_screen(u, SCREEN_CLOCK);
}
static void clock_key(ui_t *u, int k) {
    if (k < 2 && !u->editing_value)
        u->clock_field = ui_wrap(u->clock_field + (k == 0 ? -1 : 1), 6);
    else if (k < 2 && u->clock_field < 5) {
        int step = k == 0 ? 1 : -1;
        switch (u->clock_field) {
        case 0:
            u->day = 1 + ui_wrap(u->day - 1 + step, calendar_month_days(u->year, u->month));
            break;
        case 1:
            u->month = 1 + ui_wrap(u->month - 1 + step, 12);
            break;
        case 2:
            u->year = 2020 + ui_wrap(u->year - 2020 + step, 80);
            break;
        case 3:
            u->hour = ui_wrap(u->hour + step, 24);
            break;
        case 4:
            u->minute = ui_wrap(u->minute + step, 60);
            break;
        }
        int max = calendar_month_days(u->year, u->month);
        if (u->day > max)
            u->day = max;
    }
    if (k != 4)
        return;
    if (u->clock_field < 5) {
        u->editing_value = !u->editing_value;
        return;
    }
    if (!calendar_valid(u->year, u->month, u->day, u->hour, u->minute))
        return;
    u->clock_valid = true;
    u->pending_time = false;
    u->wall_offset = calendar_ms(u->year, u->month, u->day, u->hour, u->minute) - u->mono;
    if (!ui_fail(u, storage_commit(&u->study, ui_wall(u), NULL))) {
        u->stats_dirty = true;
        ui_screen(u, SCREEN_SETTINGS);
        ui_notify(u, "Data e hora salvas");
    }
}
static void pomo_key(ui_t *u, int k) {
    int sel = u->select;
    if (k < 2 && !u->editing_value)
        u->select = ui_wrap(sel + (k == 0 ? -1 : 1), 6);
    else if (k < 2 && sel < 5) {
        if (sel == 0) u->pomo[0] = u->pomo[0] == 25 ? 50 : 25;
        else {
            int field = sel - 1;
            const int max[] = {180, 60, 120, 8};
            int min = field == 3 ? 2 : 1;
            u->pomo[field] = min + ui_wrap(u->pomo[field] - min + (k == 0 ? 1 : -1), max[field] - min + 1);
        }
    }
    if (k != 4) return;
    if (sel < 5) { u->editing_value = !u->editing_value; return; }
    settings_t next = u->cfg;
    next.focus_min = u->pomo[0];
    next.short_min = u->pomo[1];
    next.long_min = u->pomo[2];
    next.cycles = u->pomo[3];
    if (ui_save_settings(u, &next)) {
        ui_screen(u, SCREEN_SETTINGS);
        ui_notify(u, "Pomodoro salvo");
    }
}
static void wifi_key(ui_t *u, int k) {
    if (k < 2)
        u->select = ui_wrap(u->select + (k == 0 ? -1 : 1), 4);
    if (k != 4)
        return;
    if (u->select < 2) {
        ui_keyboard_open(u, u->select ? KEYBOARD_PASSWORD : KEYBOARD_SSID, false);
        return;
    }
    network_credentials_t next = u->network;
    next.enabled = u->select == 2;
    if (!network_credentials_valid(&next)) {
        ui_notify(u, "Confira SSID e senha da rede");
        return;
    }
    esp_err_t e = storage_network_save(&next);
    if (e != ESP_OK) {
        ui_notify(u, "Não foi possível salvar a rede");
        return;
    }
    u->network = next;
    u->network_request = true;
    ui_notify(u, next.enabled ? "Conectando em segundo plano" : "Wi-Fi desligado");
}
void ui_settings_handle(ui_t *u, int k) {
    if (u->screen == SCREEN_BATTERY) {
        if (k == 4) {
            u->battery_config.enabled = !u->battery_config.enabled;
            u->battery_request = true;
        }
        return;
    }
    if (u->screen == SCREEN_CLOCK) {
        clock_key(u, k);
        return;
    }
    if (u->screen == SCREEN_POMO) {
        pomo_key(u, k);
        return;
    }
    if (u->screen == SCREEN_WIFI) {
        wifi_key(u, k);
        return;
    }
    int sel = u->select;
    if (k < 2)
        u->select = ui_wrap(sel + (k == 0 ? -1 : 1), 8);
    if (k != 4)
        return;
    switch (sel) {
    case 0: {
        if (u->study.active) {
            ui_notify(u, "Encerre a sessão para mudar o modo");
            break;
        }
        app_preferences_t next = u->preferences;
        next.mode = !next.mode;
        if (!ui_fail(u, storage_preferences_save(&next))) {
            u->preferences = next;
            u->mode = next.mode;
        }
        break;
    }
    case 1:
        if (u->study.active) {
            ui_notify(u, "Encerre a sessão para configurar");
            break;
        }
        u->pomo[0] = u->cfg.focus_min;
        u->pomo[1] = u->cfg.short_min;
        u->pomo[2] = u->cfg.long_min;
        u->pomo[3] = u->cfg.cycles;
        ui_screen(u, SCREEN_POMO);
        break;
    case 2:
        ui_screen(u, SCREEN_WIFI);
        break;
    case 3:
        open_clock(u);
        break;
    case 4:
        ui_screen(u, SCREEN_ARCHIVED);
        break;
    case 5:
        ui_screen(u, SCREEN_BUTTONS);
        break;
    case 6:
        ui_screen(u, SCREEN_STORAGE);
        break;
    case 7:
        ui_screen(u, SCREEN_BATTERY);
        break;
    }
}
