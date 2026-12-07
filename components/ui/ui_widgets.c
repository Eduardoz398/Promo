#include "ui_widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
uint8_t ui_subject_color(const subject_t *s) {
    static const uint8_t colors[] = {C_ORANGE, C_PURPLE, C_GREEN, C_RED, C_BLUE, C_YELLOW};
    return s && s->color < 6 ? colors[s->color] : C_ORANGE;
}
void ui_icon(int cx, int cy, int size, ui_icon_t icon, uint8_t fg, uint8_t bg) {
    int h = size / 2;
    switch (icon) {
    case ICON_PLAY:
        for (int x = -h / 2; x <= h; x++) {
            int span = (h - x) * 2 / 3;
            gfx_rect(cx + x, cy - span, 1, span * 2 + 1, fg);
        }
        break;
    case ICON_PAUSE:
        gfx_rect(cx - h, cy - h, size / 3, size, fg);
        gfx_rect(cx + h - size / 3, cy - h, size / 3, size, fg);
        break;
    case ICON_STOP:
        gfx_rect(cx - h, cy - h, size, size, fg);
        break;
    case ICON_GEAR: {
        static const unsigned char pixels[9] = {0x38,0x38,0xfe,0x92,0xd6,0x92,0xfe,0x38,0x38};
        for (int y=0;y<9;y++) for (int x=0;x<8;x++)
            if (pixels[y] & (128 >> x)) gfx_rect(cx-8+x*2, cy-9+y*2, 2, 2, fg);
        (void)bg;
        break;
    }
    case ICON_EDIT:
        for (int i = -2; i <= 2; i++)
            gfx_line(cx - h, cy + h + i, cx + h, cy - h + i, fg);
        break;
    case ICON_TRASH:
        gfx_rect(cx - h, cy - h, 2 * h, 2, fg);
        gfx_rect(cx - h / 2, cy - h - 4, h, 2, fg);
        gfx_rect(cx - h + 2, cy - h + 4, 2, size - 2, fg);
        gfx_rect(cx + h - 4, cy - h + 4, 2, size - 2, fg);
        gfx_rect(cx - h + 2, cy + h + 2, size - 4, 2, fg);
        break;
    }
}
void ui_panel(int x, int y, int w, int h, uint8_t fill, uint8_t border) {
    gfx_rect(x, y, w, h, border);
    gfx_rect(x + 2, y + 2, w - 4, h - 4, fill);
}
void ui_choice(int x, int y, int w, int h, const char *label, bool selected) {
    ui_panel(x, y, w, h, selected ? C_WHITE : C_BG, selected ? C_WHITE : C_LINE);
    if (selected) ui_vertical_marker(x + 11, y + h / 2, C_BG);
    gfx_text(x + 23, y + (h - gfx_font_height(F_BODY)) / 2, label, F_BODY,
             selected ? C_BG : C_WHITE, w - 29);
}
void ui_heading(const char *title, const char *subtitle) {
    gfx_rect(16, 10, 288, 2, C_ORANGE);
    int font = gfx_text_width(title, F_TITLE) <= 288 ? F_TITLE : F_BODY;
    gfx_text(16, 20, title, font, C_WHITE, 288);
    gfx_text(16, 52, subtitle, F_SMALL, C_MUTED, 288);
}
void ui_icon_button(int cx, int cy, int radius, ui_icon_t icon, uint8_t color, bool selected) {
    ui_panel(cx - radius, cy - radius, radius * 2, radius * 2,
             selected ? color : C_BG, selected ? C_WHITE : C_LINE);
    ui_icon(cx, cy, radius < 16 ? 16 : 20, icon, selected ? C_BG : color, selected ? color : C_BG);
    if (selected) ui_vertical_marker(cx - radius - 10, cy, C_WHITE);
}
/* Arrow glyphs are drawn as pixels, independent of the text font's character set. */
static void arrow(int x, int y, int direction) {
    for (int i = 0; i < 5; i++) {
        if (direction < 2) gfx_rect(x - i, y + (direction ? -i : i), 2*i+1, 2, C_ORANGE);
        else gfx_rect(x + (direction == 2 ? i : -i), y - i, 2, 2*i+1, C_ORANGE);
    }
}
void ui_controls(const ui_t *u) {
    const char *vertical = "--", *horizontal = "--", *ok = "--", *back = "sair";
    switch (u->screen) {
    case SCREEN_HOME:
        vertical="escolher";
        horizontal="abas";
        ok="abrir";
        back=u->study.active ? "sessão" : "--";
        break;
    case SCREEN_STATS:
        vertical="escolher";
        horizontal="abas";
        ok=u->select==4 ? "sessões" : "alterar";
        back="início";
        break;
    case SCREEN_SETTINGS:
        vertical="escolher";
        horizontal="abas";
        ok=u->select==0 ? "modo" : "abrir";
        back="início";
        break;
    case SCREEN_SUBJECT:
        vertical="escolher";
        ok=u->select==0 ? "iniciar" : u->select==1 ? "editar" : "excluir";
        back="início";
        break;
    case SCREEN_TIMER:
        vertical="escolher";
        ok=u->select==1 ? "encerrar" : u->study.running ? "pausar" : "retomar";
        back="início";
        break;
    case SCREEN_KEYBOARD:
        vertical="linha";
        horizontal="tecla";
        ok=u->select==39 ? "salvar" : u->select==38 ? "apagar" : u->select==36 ? "alfabeto" : "digitar";
        back="cancelar";
        break;
    case SCREEN_CLOCK:
        vertical=u->editing_value ? "valor" : "campo";
        ok=u->clock_field==5 ? "salvar" : u->editing_value ? "pronto" : "editar";
        break;
    case SCREEN_POMO:
        vertical=u->editing_value ? "valor" : "campo";
        ok=u->select==5 ? "salvar" : u->editing_value ? "pronto" : "editar";
        break;
    case SCREEN_CONFIRM:
        vertical="escolher";
        ok="confirmar";
        back="cancelar";
        break;
    case SCREEN_WIFI:
        vertical="escolher";
        ok="abrir";
        break;
    case SCREEN_ARCHIVED:
        vertical="escolher";
        ok="restaurar";
        break;
    case SCREEN_SESSIONS:
        vertical="sessões";
        back="histórico";
        break;
    case SCREEN_BUTTONS:
        vertical="vertical";
        horizontal="horizontal";
        ok="testar";
        break;
    case SCREEN_BATTERY:
        ok=u->battery_config.enabled ? "desativar" : "ativar";
        break;
    case SCREEN_STORAGE:
        break;
    }
    gfx_rect(0, 443, 320, 37, C_BG);
    gfx_rect(16, 443, 288, 1, C_LINE);
    arrow(19, 449, 0); arrow(32, 455, 1);
    gfx_text(43, 448, vertical, F_SMALL, C_WHITE, 106);
    arrow(171, 453, 2); arrow(187, 453, 3);
    gfx_text(198, 448, horizontal, F_SMALL, C_WHITE, 110);
    gfx_text(16, 466, "OK", F_SMALL, C_ORANGE, 24);
    gfx_text(43, 466, ok, F_SMALL, C_WHITE, 106);
    gfx_text(166, 466, "VOL", F_SMALL, C_ORANGE, 27);
    gfx_text(198, 466, back, F_SMALL, C_WHITE, 110);
}
void ui_title_wrapped(int x, int y, const char *name, int max_width, uint8_t color) {
    if (gfx_text_width(name, F_TITLE) <= max_width) {
        gfx_text(x, y, name, F_TITLE, color, max_width);
        return;
    }
    char line[STUDY_NAME_BYTES];
    snprintf(line, sizeof(line), "%s", name);
    size_t cut = strlen(line);
    while (cut && gfx_text_width(line, F_TITLE) > max_width) {
        cut--;
        while (cut && ((unsigned char)line[cut] & 0xc0) == 0x80)
            cut--;
        line[cut] = 0;
    }
    size_t split = cut;
    while (split && name[split] != ' ')
        split--;
    if (split > 0)
        cut = split;
    memcpy(line, name, cut);
    line[cut] = 0;
    gfx_text(x, y, line, F_TITLE, color, max_width);
    const char *rest = name + cut;
    while (*rest == ' ')
        rest++;
    gfx_text(x, y + 28, rest, F_TITLE, color, max_width);
}
void ui_dial(int cx, int cy, int r, uint64_t elapsed, uint64_t limit, bool pomo, uint8_t color) {
    gfx_disc(cx, cy, r - 12, C_CARD);
    gfx_ring(cx, cy, r - 12, 1, 0, 360, C_LINE);
    for (int i = 0; i < 60; i++)
        gfx_radial(cx, cy, i % 5 ? r + 2 : r - 2, r + 8, i * 6, i % 5 ? 1 : 2,
                   i % 5 ? C_LINE : C_MUTED);
    if (pomo) {
        float progress = limit ? (float)elapsed / (float)limit : 0;
        if (progress > 1)
            progress = 1;
        gfx_ring(cx, cy, r - 4, 5, 0, 360, C_LINE);
        gfx_ring(cx, cy, r - 4, 5, 0, progress * 360, color);
        float angle = progress * 6.283185307f;
        int px = cx + lroundf((r - 4) * sinf(angle)), py = cy - lroundf((r - 4) * cosf(angle));
        gfx_disc(px, py, 7, C_ALERT);
        gfx_disc(px, py, 3, C_WHITE);
    } else {
        float angle = (elapsed % 60000) * 0.006f;
        gfx_radial(cx, cy, -12, r - 20, angle, 2, color);
        gfx_disc(cx, cy, 5, color);
    }
}

void ui_vertical_marker(int x, int y, uint8_t color) {
    for (int i=0;i<4;i++) {
        gfx_rect(x-i, y-6+i, 2*i+1, 1, color);
        gfx_rect(x-i, y+6-i, 2*i+1, 1, color);
    }
}
void ui_battery_icon(const battery_status_t *b) {
    char value[8];
    if (b->valid) snprintf(value, sizeof(value), "%u%%", b->percent);
    else snprintf(value, sizeof(value), "--");
    uint8_t color = !b->valid ? C_MUTED : b->percent <= 15 ? C_ALERT : C_MUTED;
    gfx_rect(244, 0, 76, 14, C_BG);
    gfx_text(248, 0, value, F_SMALL, color, 29);
    ui_panel(282, 1, 24, 11, C_BG, color);
    gfx_rect(306, 4, 2, 5, color);
    if (b->valid && b->percent) gfx_rect(285, 4, (18*b->percent+99)/100, 5, color);
}
