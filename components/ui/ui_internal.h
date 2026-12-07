#pragma once
#include "ui.h"
enum { KEYBOARD_SUBJECT, KEYBOARD_SSID, KEYBOARD_PASSWORD };
void ui_notify(ui_t *u, const char *text);
bool ui_fail(ui_t *u, esp_err_t error);
bool ui_save_settings(ui_t *u, const settings_t *settings);
void ui_screen(ui_t *u, screen_t screen);
int ui_wrap(int value, int count);
void ui_keyboard_open(ui_t *u, int target, bool rename);
void ui_keyboard_handle(ui_t *u, int key);
void ui_settings_handle(ui_t *u, int key);
void ui_apply_pending_time(ui_t *u);
