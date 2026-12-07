#include "ui_widgets.h"
#include "ui_internal.h"
#include "graphics.h"
#include <stdio.h>
#include <string.h>
static void text(int x, int y, const char *s, int font, uint8_t color) {
    gfx_text(x, y, s, font, color, 320 - x - 16);
}
static void center(int y, const char *s, int font, uint8_t color) {
    int w = gfx_text_width(s, font);
    gfx_text((320 - w) / 2, y, s, font, color, 304);
}
static void button(int x, int y, int w, int h, const char *s, bool focus) {
    ui_choice(x, y, w, h, s, focus);
}
static void top(const char *title, const char *subtitle) {
    ui_heading(title, subtitle);
}
static void tabs(int active) {
    const char *names[] = {"Estudar", "Histórico"};
    for (int i = 0; i < 3; i++) {
        int x = 12 + i * 101;
        ui_panel(x, 410, 94, 30, C_BG, i == active ? C_ORANGE : C_LINE);
        if (i < 2)
            gfx_text(x + (94 - gfx_text_width(names[i], F_SMALL)) / 2, 419, names[i], F_SMALL,
                     i == active ? C_ORANGE : C_MUTED, 92);
        else
            ui_icon(x + 47, 426, 18, ICON_GEAR, i == active ? C_ORANGE : C_MUTED,
                    i == active ? C_SELECT : C_BG);
        if (i == active)
            gfx_rect(x + 30, 440, 34, 2, C_ORANGE);
    }
}
static void home(const ui_t *u) {
    char date[64], duration[40];
    if (u->clock_valid) {
        int y, m, d, h, n;
        calendar_parts(ui_wall(u), &y, &m, &d, &h, &n);
        snprintf(date, sizeof(date), "%02d/%02d/%04d  ·  %02d:%02d", d, m, y, h, n);
    } else
        snprintf(date, sizeof(date), "Hora pendente · estudo disponível");
    text(16, 16, "PROMO", F_TITLE, C_ORANGE);
    text(16, 47, date, F_SMALL, C_MUTED);
    ui_panel(16, 73, 288, 105, C_BG, C_LINE);
    text(30, 87, u->clock_valid ? "ESTUDADO HOJE" : "ESTUDO SEM DATA", F_SMALL, C_MUTED);
    ui_duration(duration, sizeof(duration), u->clock_valid ? u->stats.total : u->stats.undated,
                true);
    gfx_text(28, 116, duration, gfx_text_width(duration, F_TIMER) <= 266 ? F_TIMER : F_LARGE,
             C_WHITE, 266);
    text(18, 193, u->mode == MODE_POMODORO ? "POMODORO" : "CRONÔMETRO", F_SMALL, C_MUTED);
    int ids[STUDY_SUBJECTS], n = ui_subject_indices(u, ids, false),
                             active = u->study.active ? 1 : 0;
    char position[24];
    snprintf(position, sizeof(position), "%02d/%02d", u->select + 1, n + active + 1);
    gfx_text(260, 193, position, F_SMALL, C_MUTED, 44);
    int first = u->select >= 4 ? u->select - 3 : 0;
    for (int row = 0; row < 4; row++) {
        int item = first + row;
        if (item > n + active)
            break;
        int y = 218 + row * 47;
        bool selected = u->select == item;
        ui_panel(16, y, 288, 42, C_BG, selected ? C_WHITE : C_LINE);
        if (selected) {
            gfx_rect(18, y + 2, 26, 38, C_ORANGE);
            ui_vertical_marker(30, y + 21, C_BG);
        }
        if (active && item == 0) {
            const subject_t *subject = subject_find(&u->cfg, u->study.subject_id);
            if (!selected) ui_icon(31, y + 21, 13, u->study.running ? ICON_PAUSE : ICON_PLAY,
                    ui_subject_color(subject), C_BG);
            gfx_text(51, y + 6, "Sessão em andamento", F_BODY, C_WHITE, 240);
            ui_duration(duration, sizeof(duration), u->study.total_ms, true);
            gfx_text(51, y + 27, duration, F_SMALL, C_MUTED, 240);
            continue;
        }
        int index = item - active;
        if (index == n) {
            gfx_text(51, y + 12, "+ Nova disciplina", F_BODY, C_WHITE, 255);
            continue;
        }
        const subject_t *subject = &u->cfg.subjects[ids[index]];
        if (!selected) ui_icon(31, y + 21, 13, ICON_PLAY, ui_subject_color(subject), C_BG);
        gfx_text(51, y + 6, subject->name, F_BODY, ui_subject_color(subject), 237);
        ui_duration(duration, sizeof(duration), u->stats.subjects[ids[index]], false);
        gfx_text(51, y + 27, duration, F_SMALL, C_MUTED, 237);
    }
    tabs(0);
}
static void stats(const ui_t *u) {
    char value[64], period[64];
    top("Seu histórico", "Consistência construída ao longo do tempo");
    const char *periods[] = {"Período: dia", "Período: semana", "Período: mês"};
    button(16, 72, 288, 32, periods[u->period], u->select == 0);
    button(16, 108, 288, 26, "Período anterior", u->select == 1);
    button(16, 140, 288, 26, "Próximo período", u->select == 2);
    const char *name =
        u->filter_index < 0 ? "Todas as disciplinas" : u->cfg.subjects[u->filter_index].name;
    button(16, 172, 288, 28, name, u->select == 3);
    ui_period_label(u, period, sizeof(period));
    text(20, 208, period, F_SMALL, C_MUTED);
    ui_duration(value, sizeof(value), u->stats.total, false);
    text(18, 231, value, F_LARGE, C_WHITE);
    gfx_rect(22, 344, 276, 1, C_LINE);
    uint64_t max = 0;
    for (int i = 0; i < u->stats.count; i++)
        if (u->stats.buckets[i] > max)
            max = u->stats.buckets[i];
    if (max) {
        int step = 276 / u->stats.count;
        for (int i = 0; i < u->stats.count; i++) {
            int h = (int)(u->stats.buckets[i] * 73 / max);
            if (u->stats.buckets[i] && h < 2)
                h = 2;
            gfx_rect(22 + i * step, 344 - h, step > 5 ? step - 3 : step - 1, h, C_ORANGE);
        }
    } else
        center(297, "Nenhum foco registrado neste período", F_SMALL, C_MUTED);
    text(22, 351, u->period == 0 ? "00h" : u->period == 1 ? "seg" : "dia 1", F_SMALL, C_MUTED);
    gfx_text(260, 351,
             u->period == 0   ? "23h"
             : u->period == 1 ? "dom"
                              : "fim",
             F_SMALL, C_MUTED, 40);
    if (u->stats.undated) {
        char missing[64], amount[32];
        ui_duration(amount, sizeof(amount), u->stats.undated, false);
        snprintf(missing, sizeof(missing), "Sem data (total): %s", amount);
        gfx_rect(16, 350, 288, 23, C_BG);
        text(20, 353, missing, F_SMALL, C_MUTED);
    }
    button(16, 376, 288, 28, "Ver sessões", u->select == 4);
    tabs(1);
}
static void keyboard(const ui_t *u) {
    bool secret = u->keyboard_target == KEYBOARD_PASSWORD;
    top(u->keyboard_target == KEYBOARD_SSID ? "Nome da rede"
        : secret                            ? "Senha do Wi-Fi"
        : u->renaming                       ? "Editar disciplina"
                                            : "Nova disciplina",
        u->keyboard_target == KEYBOARD_SSID ? "Até 32 bytes · nome exato da rede"
        : secret                            ? "8-63 caracteres ou 64 hex · vazia: aberta"
                                            : "Até 24 caracteres · acentos disponíveis");
    ui_panel(16, 77, 288, 55, C_BG, C_LINE);
    char masked[65];
    memset(masked, '*', strlen(u->edit));
    masked[strlen(u->edit)] = 0;
    const char *entry = secret ? masked : u->edit;
    const char *visible = entry;
    bool clipped = false;
    while (*visible && gfx_text_width(visible, F_BODY) > 244) {
        visible++;
        while (((unsigned char)*visible & 0xc0) == 0x80)
            visible++;
        clipped = true;
    }
    if (clipped)
        gfx_text(24, 94, "...", F_BODY, C_MUTED, 24);
    gfx_text(clipped ? 48 : 28, 94, u->edit[0] ? visible : "Digite aqui", F_BODY,
             u->edit[0] ? C_WHITE : C_MUTED, clipped ? 240 : 264);
    for (int i = 0; i < 36; i++) {
        int x = 16 + (i % 6) * 49, y = 146 + (i / 6) * 32;
        bool focus = u->select == i;
        ui_panel(x, y, 43, 27, focus ? C_WHITE : C_BG, focus ? C_WHITE : C_LINE);
        const char *s = ui_keyboard_key(u->keyboard_page, i);
        gfx_text(x + (43 - gfx_text_width(s, F_BODY)) / 2, y + 5, s, F_BODY, focus ? C_BG : C_WHITE,
                 40);
    }
    const char *names[] = {u->keyboard_page == 0   ? "abc"
                           : u->keyboard_page == 1 ? "áéç"
                           : u->keyboard_page == 2 ? "#+="
                                                   : "ABC",
                           "Espaço", "Apagar", "Salvar"};
    for (int i = 0; i < 4; i++) {
        int x = 16 + i * 74;
        bool focus = u->select == 36 + i;
        ui_panel(x, 351, 66, 38, focus ? C_WHITE : C_BG, focus ? C_WHITE : C_LINE);
        gfx_text(x + (66 - gfx_text_width(names[i], F_SMALL)) / 2, 364, names[i], F_SMALL,
                 focus ? C_BG : C_WHITE, 64);
    }
    text(20, 407,
         u->keyboard_target == KEYBOARD_SUBJECT ? "Salvar confirma o nome."
                                                : "Salvar retorna à configuração da rede.",
         F_SMALL, C_MUTED);
}
static void clock_screen(const ui_t *u) {
    top("Data e hora", u->editing_value ? "Cima/baixo: valor · OK: concluir" : "OK: editar o campo selecionado");
    const char *labels[] = {"Dia", "Mês", "Ano", "Hora", "Minuto"};
    int values[] = {u->day, u->month, u->year, u->hour, u->minute};
    for (int i = 0; i < 5; i++) {
        bool focus = u->clock_field == i;
        int y = 83 + i * 49;
        ui_panel(16, y, 288, 40, focus ? C_WHITE : C_BG, focus ? C_WHITE : C_LINE);
        if (focus) ui_vertical_marker(28, y + 20, C_BG);
        text(44, y + 12, labels[i], F_BODY, focus ? C_BG : C_WHITE);
        char value[16];
        snprintf(value, sizeof(value), i == 2 ? "%04d" : "%02d", values[i]);
        gfx_text(230, y + 8, value, F_TITLE, focus ? C_BG : C_WHITE, 65);
    }
    button(16, 346, 288, 43, "Confirmar data e hora", u->clock_field == 5);
    text(20, 408, "Horário local · Fortaleza (UTC-3)", F_SMALL, C_MUTED);
}
static void confirm(const ui_t *u) {
    top("Excluir disciplina?", "Escolha uma opção para continuar");
    ui_panel(16, 112, 288, 128, C_BG, C_LINE);
    text(30, 135, "A disciplina sai da lista.", F_BODY, C_WHITE);
    text(30, 180, "O histórico será preservado.", F_SMALL, C_MUTED);
    button(16, 279, 288, 46, "Cancelar", u->select == 0);
    button(16, 341, 288, 46, "Excluir", u->select == 1);
}
static void sessions(const ui_t *u) {
    top("Sessões registradas", "Últimas 8 do período e disciplina filtrados");
    if (!u->stats.recent_count) {
        center(192, "Nenhuma sessão concluída", F_BODY, C_MUTED);
            return;
    }
    int first = u->select >= 4 ? u->select - 3 : 0;
    for (int i = 0; i < 4 && i + first < u->stats.recent_count; i++) {
        int index = first + i;
        const history_record_t *r = &u->stats.recent[index];
        int y = 82 + i * 84;
        ui_panel(16, y, 288, 74, C_BG, index == u->select ? C_WHITE : C_LINE);
        if (index == u->select) ui_vertical_marker(26, y + 19, C_ORANGE);
        const subject_t *s = subject_find(&u->cfg, r->subject_id);
        gfx_text(38, y + 10, s ? s->name : "Disciplina", F_BODY, ui_subject_color(s), 258);
        int yy, m, d, h, min;
        calendar_parts(r->start_ms, &yy, &m, &d, &h, &min);
        char date[64], duration[48];
        if (r->flags & RECORD_UNDATED)
            snprintf(date, sizeof(date), "Sem data · duração preservada");
        else
            snprintf(date, sizeof(date), "%02d/%02d/%04d  %02d:%02d", d, m, yy, h, min);
        text(28, y + 35, date, F_SMALL, C_MUTED);
        ui_duration(duration, sizeof(duration), r->duration_ms, true);
        text(28, y + 54, duration, F_SMALL, C_ORANGE);
        if (r->flags & RECORD_INTERRUPTED)
            gfx_text(145, y + 54, "Interrompida", F_SMALL, C_MUTED, 142);
    }
}
static void archive(const ui_t *u) {
    top("Disciplinas excluídas", "OK restaura uma disciplina para a lista");
    int ids[STUDY_SUBJECTS], n = ui_subject_indices(u, ids, true);
    if (!n)
        center(190, "Nenhuma disciplina excluída", F_BODY, C_MUTED);
    int first = u->select >= 5 ? u->select - 4 : 0;
    for (int i = 0; i < 5 && i + first < n; i++)
        button(16, 89 + i * 56, 288, 45, u->cfg.subjects[ids[first + i]].name,
               u->select == first + i);
}
static void storage(const ui_t *u) {
    top("Armazenamento", "Histórico persistente na flash");
    char line[64];
    ui_panel(16, 86, 288, 114, C_BG, C_LINE);
    text(30, 106, "REGISTROS UTILIZADOS", F_SMALL, C_MUTED);
    snprintf(line, sizeof(line), "%u / %u", storage_used(), storage_capacity());
    text(30, 139, line, F_TITLE, C_WHITE);
    int percent = storage_capacity() ? storage_used() * 100 / storage_capacity() : 0;
    gfx_rect(30, 176, 260, 5, C_LINE);
    gfx_rect(30, 176, 260 * percent / 100, 5, C_ORANGE);
    text(20, 224, "Checkpoint: a cada 60 segundos.", F_SMALL, C_WHITE);
    text(20, 252, "Ao faltar energia, recupera o último", F_SMALL, C_MUTED);
    text(20, 272, "checkpoint e encerra a sessão.", F_SMALL, C_MUTED);
    text(20, 311, "Ao lotar, novos registros são bloqueados.", F_SMALL, C_MUTED);
    text(20, 331, "O histórico existente é preservado.", F_SMALL, C_MUTED);
    if (u->recovered)
        text(20, 367, "Uma sessão foi recuperada neste início.", F_SMALL, C_ORANGE);
    snprintf(line, sizeof(line), "Registros danificados: %u", storage_bad_records());
    text(20, 399, line, F_SMALL, C_MUTED);
}
void ui_render(const ui_t *u) {
    gfx_clear(C_BG);
    if (u->fatal) {
        top("Armazenamento indisponível", "O registro de estudo foi interrompido");
        text(16, 117, u->error, F_BODY, C_ORANGE);
        text(16, 171, "Os dados não foram apagados.", F_BODY, C_WHITE);
        text(16, 211, "Anote o erro e reinicie o dispositivo.", F_SMALL, C_MUTED);
        ui_battery_icon(&u->battery);
        return;
    }
    switch (u->screen) {
    case SCREEN_HOME:
        home(u);
        break;
    case SCREEN_STATS:
        stats(u);
        break;
    case SCREEN_SETTINGS:
        ui_render_settings(u);
        tabs(2);
        break;
    case SCREEN_SUBJECT:
        ui_render_study(u, true);
        break;
    case SCREEN_TIMER:
        ui_render_study(u, false);
        break;
    case SCREEN_KEYBOARD:
        keyboard(u);
        break;
    case SCREEN_CLOCK:
        clock_screen(u);
        break;
    case SCREEN_POMO:
        ui_render_pomo(u);
        break;
    case SCREEN_CONFIRM:
        confirm(u);
        break;
    case SCREEN_SESSIONS:
        sessions(u);
        break;
    case SCREEN_ARCHIVED:
        archive(u);
        break;
    case SCREEN_STORAGE:
        storage(u);
        break;
    case SCREEN_BATTERY:
        ui_render_battery(u);
        break;
    case SCREEN_WIFI:
        ui_render_wifi(u);
        break;
    case SCREEN_BUTTONS: {
        gfx_rect(12, 12, 296, 3, C_GREEN);
        text(20, 25, "[ TESTE D-PAD ]", F_TITLE, C_GREEN);
        text(20, 59, "1 aperto = 1 movimento", F_BODY, C_WHITE);
        text(20, 83, "Soltar não conta; segurar não repete", F_SMALL, C_MUTED);
        char line[64];
        snprintf(line, sizeof(line), "EVENTOS: %u", u->button_count);
        text(20, 110, line, F_BODY, C_GREEN);
        for (int i = 0; i < 9; i++) {
            int x = 78 + (i % 3) * 56, y = 148 + (i / 3) * 50;
            bool active = u->select == i;
            gfx_rect(x, y, 50, 44, active ? C_GREEN : C_LINE);
            if (!active) gfx_rect(x + 2, y + 2, 46, 40, C_BG);
            if (active) gfx_text(x + 16, y + 10, ">", F_TITLE, C_BG, 30);
        }
        snprintf(line, sizeof(line), "ULTIMO: %s", u->last_button[0] ? u->last_button : "--");
        text(20, 310, line, F_BODY, C_WHITE);
        snprintf(line, sizeof(line), "CIM %u  BAI %u  ESQ %u  DIR %u",
                 u->button_test_counts[0], u->button_test_counts[1],
                 u->button_test_counts[2], u->button_test_counts[3]);
        text(20, 340, line, F_SMALL, C_GREEN);
        snprintf(line, sizeof(line), "OK %u   |   GPIOs: 32 33 25 26", u->button_test_counts[4]);
        text(20, 362, line, F_SMALL, C_MUTED);
        break;
    }
    }
    ui_controls(u);
    ui_battery_icon(&u->battery);
    if (u->toast[0] && u->mono < u->toast_until) {
        ui_panel(8, 397, 304, 43, C_BG, C_ORANGE);
        gfx_text(17, 412, u->toast, F_SMALL, C_WHITE, 286);
    }
}
