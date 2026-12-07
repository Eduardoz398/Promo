#pragma once
#include "ui.h"
#include "graphics.h"
typedef enum { ICON_PLAY, ICON_PAUSE, ICON_STOP, ICON_GEAR, ICON_EDIT, ICON_TRASH } ui_icon_t;
uint8_t ui_subject_color(const subject_t *subject);
void ui_icon(int cx, int cy, int size, ui_icon_t icon, uint8_t fg, uint8_t bg);
void ui_icon_button(int cx, int cy, int radius, ui_icon_t icon, uint8_t color, bool selected);
void ui_dial(int cx, int cy, int radius, uint64_t elapsed_ms, uint64_t limit_ms, bool pomodoro,
             uint8_t color);
void ui_title_wrapped(int x, int y, const char *text, int width, uint8_t color);
void ui_render_study(const ui_t *u, bool preview);
void ui_render_settings(const ui_t *u);
void ui_render_pomo(const ui_t *u);
void ui_render_wifi(const ui_t *u);

void ui_panel(int x, int y, int w, int h, uint8_t fill, uint8_t border);
void ui_choice(int x, int y, int w, int h, const char *label, bool selected);
void ui_heading(const char *title, const char *subtitle);
void ui_controls(const ui_t *u);

void ui_vertical_marker(int x, int y, uint8_t color);
void ui_battery_icon(const battery_status_t *battery);
void ui_render_battery(const ui_t *u);
