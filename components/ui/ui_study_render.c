#include "ui_widgets.h"
#include <stdio.h>
#include <string.h>
static void centered(int y, const char *text, int font, uint8_t color) {
    gfx_text((320 - gfx_text_width(text, font)) / 2, y, text, font, color, 300);
}
void ui_render_study(const ui_t *u, bool preview) {
    const study_state_t *s = &u->study;
    const subject_t *subject =
        preview ? &u->cfg.subjects[u->subject_index] : subject_find(&u->cfg, s->subject_id);
    uint8_t color = ui_subject_color(subject);
    bool pomo = (preview ? u->mode : s->mode) == MODE_POMODORO;
    bool running = !preview && s->running;
    gfx_text(18, 18, pomo ? "POMODORO" : "CRONÔMETRO", F_SMALL, C_MUTED, 270);
    gfx_rect(289, 20, 8, 8, running ? C_GREEN : C_LINE);
    if (subject)
        ui_title_wrapped(18, 51, subject->name, 284, color);
    uint64_t elapsed = preview ? 0 : pomo ? s->phase_ms : s->total_ms;
    uint64_t limit = preview ? (uint64_t)u->cfg.focus_min * 60000 : study_phase_limit(s, &u->cfg);
    ui_dial(160, 228, 96, elapsed, limit, pomo, color);
    uint64_t value = pomo ? (limit > elapsed ? limit - elapsed : 0) : elapsed;
    char digits[32];
    if (!pomo && value >= 3600000)
        ui_duration(digits, sizeof(digits), value, true);
    else
        snprintf(digits, sizeof(digits), "%02llu:%02u", (unsigned long long)(value / 60000),
                 (unsigned)(value / 1000 % 60));
    int font = strlen(digits) > 6 ? F_LARGE : F_TIMER;
    int width = gfx_text_width(digits, font);
    gfx_rect(160 - width / 2 - 4, 174, width + 8, 46, C_CARD);
    centered(175, digits, font, C_WHITE);
    if (!pomo) {
        char fraction[16];
        snprintf(fraction, sizeof(fraction), ",%02u", (unsigned)(value / 10 % 100));
        centered(254, fraction, F_BODY, color);
    } else
        centered(254,
                 preview || s->phase == PHASE_FOCUS ? "FOCO"
                 : s->phase == PHASE_SHORT          ? "PAUSA CURTA"
                                                    : "PAUSA LONGA",
                 F_SMALL, color);
    centered(288, preview ? "PRONTO" : running ? "EM CURSO" : "PAUSADO", F_SMALL, C_MUTED);
    if (preview) {
        ui_icon_button(160, 354, 13, ICON_PLAY, color, u->select == 0);
        ui_icon_button(160, 389, 13, ICON_EDIT, color, u->select == 1);
        ui_icon_button(160, 424, 13, ICON_TRASH, color, u->select == 2);
    } else {
        ui_icon_button(160, 365, 19, running ? ICON_PAUSE : ICON_PLAY, color, u->select == 0);
        ui_icon_button(160, 415, 19, ICON_STOP, color, u->select == 1);
    }
}
