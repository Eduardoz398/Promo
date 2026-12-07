#include "ui_internal.h"
#include <string.h>
#include <stdio.h>
const char *ui_keyboard_key(int page, int index) {
    static const char *upper[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L",
                                  "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X",
                                  "Y", "Z", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
    static const char *lower[] = {"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l",
                                  "m", "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x",
                                  "y", "z", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
    static const char *accent[] = {"Á", "À", "Â", "Ã", "É", "Ê", "Í", "Ó", "Ô", "Õ", "Ú", "Ü",
                                   "Ç", "á", "à", "â", "ã", "é", "ê", "í", "ó", "ô", "õ", "ú",
                                   "ü", "ç", "-", ".", "/", "&", "(", ")", "!", "?", "+", ","};
    static const char *symbols[] = {"!", "\"", "#", "$", "%", "&", "'", "(", ")", "*", "+", ",",
                                    "-", ".",  "/", ":", ";", "<", "=", ">", "?", "@", "[", "\\",
                                    "]", "^",  "_", "`", "{", "|", "}", "~", "0", "1", "2", "3"};
    return page == 0   ? upper[index]
           : page == 1 ? lower[index]
           : page == 2 ? accent[index]
                       : symbols[index];
}
void ui_keyboard_open(ui_t *u, int target, bool rename) {
    u->keyboard_target = target;
    u->renaming = rename;
    u->keyboard_page = 0;
    memset(u->edit, 0, sizeof(u->edit));
    const char *initial = target == KEYBOARD_SSID       ? u->network.ssid
                          : target == KEYBOARD_PASSWORD ? u->network.password
                          : rename                      ? u->cfg.subjects[u->subject_index].name
                                                        : "";
    snprintf(u->edit, sizeof(u->edit), "%s", initial);
    ui_screen(u, SCREEN_KEYBOARD);
}
static void save(ui_t *u) {
    if (u->keyboard_target == KEYBOARD_SSID) {
        if (!u->edit[0]) {
            ui_notify(u, "Informe o nome da rede");
            return;
        }
        memcpy(u->network.ssid, u->edit, strlen(u->edit) + 1);
        ui_screen(u, SCREEN_WIFI);
    } else if (u->keyboard_target == KEYBOARD_PASSWORD) {
        memcpy(u->network.password, u->edit, strlen(u->edit) + 1);
        ui_screen(u, SCREEN_WIFI);
    } else {
        settings_t next = u->cfg;
        bool ok = u->renaming ? subject_rename(&next, next.subjects[u->subject_index].id, u->edit)
                              : subject_add(&next, u->edit) >= 0;
        if (!ok) {
            ui_notify(u, "Nome vazio ou limite de disciplinas");
            return;
        }
        if (!ui_save_settings(u, &next))
            return;
        ui_screen(u, SCREEN_HOME);
        u->tab = 0;
        ui_notify(u, "Disciplina salva");
    }
    memset(u->edit, 0, sizeof(u->edit));
}
void ui_keyboard_handle(ui_t *u, int key) {
    int sel = u->select;
    if (key == 0)
        u->select = sel >= 36 ? 30 + sel - 36 : sel >= 6 ? sel - 6 : 36 + sel % 4;
    if (key == 1)
        u->select = sel >= 36 ? sel - 36 : sel >= 30 ? 36 + sel % 4 : sel + 6;
    if (key == 2)
        u->select = sel >= 36 ? 36 + ui_wrap(sel - 37, 4) : sel / 6 * 6 + ui_wrap(sel % 6 - 1, 6);
    if (key == 3)
        u->select = sel >= 36 ? 36 + ui_wrap(sel - 35, 4) : sel / 6 * 6 + ui_wrap(sel % 6 + 1, 6);
    if (key != 4)
        return;
    size_t len = strlen(u->edit);
    if (sel < 36 || sel == 37) {
        const char *c = sel == 37 ? " " : ui_keyboard_key(u->keyboard_page, sel);
        size_t max = u->keyboard_target == KEYBOARD_SSID       ? 32
                     : u->keyboard_target == KEYBOARD_PASSWORD ? 64
                                                               : 48;
        unsigned chars = 0;
        for (size_t i = 0; i < len; i++)
            if (((unsigned char)u->edit[i] & 0xc0) != 0x80)
                chars++;
        if (len + strlen(c) <= max && (u->keyboard_target != KEYBOARD_SUBJECT || chars < 24))
            strcat(u->edit, c);
        else
            ui_notify(u, "Limite de texto atingido");
    } else if (sel == 36) {
        u->keyboard_page = (u->keyboard_page + 1) % 4;
    } else if (sel == 38 && len) {
        len--;
        while (len && ((unsigned char)u->edit[len] & 0xc0) == 0x80)
            len--;
        u->edit[len] = 0;
    } else if (sel == 39)
        save(u);
}
