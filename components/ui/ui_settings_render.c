#include "ui_widgets.h"
#include <stdio.h>
#include <string.h>
static void heading(const char *title, const char *subtitle) {
    ui_heading(title, subtitle);
    ui_icon(292, 31, 18, ICON_GEAR, C_ORANGE, C_BG);
}
static void item(int y, const char *label, const char *value, bool selected) {
    ui_panel(16, y, 288, 40, selected ? C_WHITE : C_BG, selected ? C_WHITE : C_LINE);
    if (selected) ui_vertical_marker(28, y + 18, C_BG);
    gfx_text(42, y + (value ? 5 : 12), label, F_BODY, selected ? C_BG : C_WHITE, 254);
    if (value) gfx_text(42, y + 25, value, F_SMALL, selected ? C_BG : C_MUTED, 254);
}
void ui_render_settings(const ui_t *u) {
    heading("Preferências", "Modo de estudo, conexão e relógio");
    const char *labels[] = {
        "Modo de estudo",        "Pomodoro",         "Wi-Fi",        "Data e hora",
        "Disciplinas excluídas", "Teste dos botões", "Armazenamento", "Bateria"};
    int first = u->select >= 7 ? 1 : 0;
    for (int i = first; i < first + 7; i++) {
        const char *value = i == 0   ? (u->mode == MODE_POMODORO ? "Pomodoro" : "Cronômetro livre")
                            : i == 2 ? network_phase_text(u->network_status.phase)
                                     : NULL;
        item(78 + (i-first) * 46, labels[i], value, u->select == i);
    }
}
void ui_render_pomo(const ui_t *u) {
    heading("Pomodoro", u->editing_value ? "Cima/baixo: valor · OK: concluir" : "OK: editar o campo selecionado");
    const char *labels[] = {"Preset de foco", "Foco", "Pausa curta", "Pausa longa",
                            "Focos até pausa longa"};
    for (int i = 0; i < 5; i++) {
        char value[40];
        if (i == 0)
            snprintf(value, sizeof(value),
                     u->pomo[0] == 25   ? "25 min   /   50 min"
                     : u->pomo[0] == 50 ? "50 min   /   25 min"
                                        : "Personalizado · escolha 25 / 50");
        else
            snprintf(value, sizeof(value), i == 4 ? "%d focos" : "%d minutos", u->pomo[i - 1]);
        item(83 + i * 50, labels[i], value, u->select == i);
    }
    item(348, "Salvar", NULL, u->select == 5);
    gfx_text(18, 411, "A próxima etapa começa com seu OK.", F_SMALL, C_MUTED, 284);
}
void ui_render_wifi(const ui_t *u) {
    heading("Wi-Fi", "Rede de 2,4 GHz · hora em segundo plano");
    gfx_rect(20, 84, 8, 8, u->network_status.phase == NETWORK_SYNCED ? C_GREEN : C_ORANGE);
    gfx_text(38, 82, network_phase_text(u->network_status.phase), F_BODY, C_WHITE, 260);
    item(126, "Nome da rede (SSID)", u->network.ssid[0] ? u->network.ssid : "Não configurada",
         u->select == 0);
    item(181, "Senha", u->network.password[0] ? "********" : "Vazia: rede aberta", u->select == 1);
    item(249, "Salvar e conectar", NULL, u->select == 2);
    item(304, "Desligar Wi-Fi", NULL, u->select == 3);
    gfx_text(18, 363, "Reconecta ao ligar o dispositivo.", F_SMALL, C_MUTED, 284);
    gfx_text(18, 385, "Sem internet, o estudo continua salvo.", F_SMALL, C_MUTED, 284);
    if (u->pending_time)
        gfx_text(18, 408, "Nova hora será usada após a sessão.", F_SMALL, C_ORANGE, 284);
}

void ui_render_battery(const ui_t *u) {
    heading("Bateria", "Estimativa por tensão · divisor 1:2");
    item(85, u->battery_config.enabled ? "Desativar medição" : "Ativar medição", NULL, true);
    char line[64];
    if (u->battery.valid) {
        snprintf(line, sizeof(line), "Carga estimada: %u%%", u->battery.percent);
        gfx_text(20, 153, line, F_BODY, C_WHITE, 284);
        snprintf(line, sizeof(line), "Bateria: %d.%03d V", u->battery.battery_mv/1000, u->battery.battery_mv%1000);
        gfx_text(20, 191, line, F_BODY, C_WHITE, 284);
        snprintf(line, sizeof(line), "ADC: %d.%03d V", u->battery.adc_mv/1000, u->battery.adc_mv%1000);
        gfx_text(20, 220, line, F_BODY, C_MUTED, 284);
        gfx_text(20, 250, u->battery.calibrated ? "ADC: calibração de fábrica" : "ADC: referência nominal", F_SMALL, C_MUTED, 284);
    } else gfx_text(20, 153, u->battery.error ? "Leitura indisponível" : u->battery.enabled ? "Aguardando leitura..." : "Medição desativada", F_BODY, C_MUTED, 284);
    gfx_text(20, 294, "0%: 3,00 V  |  100%: 4,20 V", F_SMALL, C_MUTED, 284);
    gfx_text(20, 325, "Divisor no GPIO34 · GND comum", F_SMALL, C_WHITE, 284);
    gfx_text(20, 353, "Ative após conectar o divisor.", F_SMALL, C_WHITE, 284);
    gfx_text(20, 390, "Indicador; não desliga a bateria.", F_SMALL, C_MUTED, 284);
}
