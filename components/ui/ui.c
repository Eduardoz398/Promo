#include "ui_internal.h"
#include "default_date.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
void ui_notify(ui_t *u, const char *s) {
    snprintf(u->toast, sizeof(u->toast), "%s", s);
    u->toast_until = u->mono + 3500;
    u->dirty = true;
}
bool ui_fail(ui_t *u, esp_err_t e) {
    if (e == ESP_OK)
        return false;
    u->fatal = true;
    snprintf(u->error, sizeof(u->error), "%s", esp_err_to_name(e));
    u->dirty = true;
    return true;
}
bool ui_save_settings(ui_t *u, const settings_t *next) {
    if (ui_fail(u, storage_settings(next)))
        return false;
    u->cfg = *next;
    u->stats_dirty = true;
    return true;
}
int64_t ui_wall(const ui_t *u) {
    return u->clock_valid ? u->wall_offset + u->mono : u->mono;
}
void ui_duration(char *s, size_t n, uint64_t ms, bool seconds) {
    uint64_t sec = ms / 1000;
    if (seconds)
        snprintf(s, n, "%02llu:%02u:%02u", (unsigned long long)(sec / 3600),
                 (unsigned)(sec / 60 % 60), (unsigned)(sec % 60));
    else
        snprintf(s, n, "%lluh %02umin", (unsigned long long)(sec / 3600),
                 (unsigned)(sec / 60 % 60));
}
int ui_subject_indices(const ui_t *u, int *ids, bool archived) {
    int n = 0;
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (u->cfg.subjects[i].id && u->cfg.subjects[i].active != archived)
            ids[n++] = i;
    return n;
}
void ui_screen(ui_t *u, screen_t s) {
    u->screen = s;
    u->editing_value = false;
    u->select = 0;
    u->scroll = 0;
    if (s == SCREEN_BUTTONS) {
        u->select = 4;
        u->button_count = 0;
        memset(u->button_test_counts, 0, sizeof(u->button_test_counts));
        u->last_button[0] = 0;
    }
    u->dirty = true;
}
static bool apply(ui_t *u, study_action_t a, uint32_t id, study_mode_t mode, uint64_t delta) {
    study_state_t next = u->study;
    study_effect_t effects;
    if (!study_apply(&next, &u->cfg, a, id, mode, ui_wall(u), delta, &effects))
        return false;
    if (effects.changed) {
        if (ui_fail(u, storage_commit(&next, ui_wall(u), &effects)))
            return false;
        u->last_checkpoint = u->mono;
        u->stats_dirty = true;
    }
    u->study = next;
    return true;
}
void ui_init(ui_t *u, const settings_t *cfg, const study_state_t *state, int64_t checkpoint,
             int64_t mono, esp_err_t error) {
    memset(u, 0, sizeof(*u));
    u->cfg = *cfg;
    u->study = *state;
    u->mono = u->last_tick = u->last_checkpoint = mono;
    u->filter_index = -1;
    u->year = DEFAULT_YEAR;
    u->month = DEFAULT_MONTH;
    u->day = DEFAULT_DAY;
    u->hour = DEFAULT_HOUR;
    u->minute = DEFAULT_MINUTE;
    if (checkpoint >= VALID_DATE_MIN_MS)
        calendar_parts(checkpoint, &u->year, &u->month, &u->day, &u->hour, &u->minute);
    if (error != ESP_OK) {
        ui_fail(u, error);
        return;
    }
    if (u->study.active) {
        study_effect_t effects;
        study_state_t next = u->study;
        if (study_apply(&next, &u->cfg, ACTION_RECOVER, 0, MODE_FREE, checkpoint, 0, &effects) &&
            !ui_fail(u, storage_commit(&next, checkpoint, &effects))) {
            u->study = next;
            u->recovered = true;
        }
    }
    if (ui_fail(u, storage_preferences_load(&u->preferences, &u->network)))
        return;
    u->mode = u->preferences.mode;
    u->dirty = u->stats_dirty = true;
}
static int64_t anchor(const ui_t *u) {
    return u->clock_valid ? ui_wall(u) : calendar_ms(u->year, u->month, u->day, 0, 0);
}
static void bounds(ui_t *u) {
    int y, m, d, h, min;
    calendar_parts(anchor(u), &y, &m, &d, &h, &min);
    int64_t day = calendar_ms(y, m, d, 0, 0);
    if (u->period == 0) {
        u->stats.from = day + (int64_t)u->period_offset * DAY_MS;
        u->stats.to = u->stats.from + DAY_MS;
        u->stats.count = 24;
    } else if (u->period == 1) {
        u->stats.from =
            day - calendar_weekday(day) * DAY_MS + (int64_t)u->period_offset * 7 * DAY_MS;
        u->stats.to = u->stats.from + 7 * DAY_MS;
        u->stats.count = 7;
    } else {
        int index = y * 12 + m - 1 + u->period_offset;
        y = index / 12;
        m = index % 12 + 1;
        u->stats.from = calendar_ms(y, m, 1, 0, 0);
        u->stats.to = calendar_ms(y + (m == 12), m == 12 ? 1 : m + 1, 1, 0, 0);
        u->stats.count = calendar_month_days(y, m);
    }
}
static bool aggregate(const history_record_t *r, void *ctx) {
    ui_t *u = ctx;
    stats_t *s = &u->stats;
    if (s->filter && r->subject_id != s->filter)
        return true;
    bool undated = (r->flags & RECORD_UNDATED) != 0;
    if (r->type == RECORD_SESSION) {
        if (undated || (r->start_ms >= s->from && r->start_ms < s->to)) {
            s->sessions++;
            if (s->recent_count < 8)
                s->recent_count++;
            memmove(&s->recent[1], &s->recent[0], (s->recent_count - 1) * sizeof(*r));
            s->recent[0] = *r;
        }
        return true;
    }
    if (undated) {
        s->undated += r->duration_ms;
        return true;
    }
    uint64_t overlap = record_overlap(r, s->from, s->to);
    s->total += overlap;
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (u->cfg.subjects[i].id == r->subject_id)
            s->subjects[i] += overlap;
    int64_t step = u->period == 0 ? 3600000LL : DAY_MS;
    for (int b = 0; b < s->count; b++)
        s->buckets[b] += record_overlap(r, s->from + b * step, s->from + (b + 1) * step);
    return true;
}
void ui_refresh_stats(ui_t *u) {
    memset(&u->stats, 0, sizeof(u->stats));
    bounds(u);
    if (u->filter_index >= 0)
        u->stats.filter = u->cfg.subjects[u->filter_index].id;
    if (u->cache_valid && u->cache_used == storage_used() && u->cache_period == u->period &&
        u->stats_cache.from == u->stats.from && u->stats_cache.to == u->stats.to &&
        u->stats_cache.filter == u->stats.filter) {
        u->stats = u->stats_cache;
    } else {
        if (ui_fail(u, storage_visit(aggregate, u)))
            return;
        u->stats_cache = u->stats;
        u->cache_used = storage_used();
        u->cache_period = u->period;
        u->cache_valid = true;
    }
    if (u->study.active && u->study.segment_ms) {
        history_record_t r = {
            .type = RECORD_FOCUS,
            .flags = u->study.session_start_ms < VALID_DATE_MIN_MS ? RECORD_UNDATED : 0,
            .subject_id = u->study.subject_id,
            .start_ms = u->study.segment_start_ms,
            .end_ms = u->study.segment_start_ms + (int64_t)u->study.segment_ms,
            .duration_ms = u->study.segment_ms};
        aggregate(&r, u);
    }
    u->stats_dirty = false;
}
void ui_period_label(const ui_t *u, char *out, size_t size) {
    int y, m, d, h, n;
    calendar_parts(u->stats.from, &y, &m, &d, &h, &n);
    if (u->period == 0)
        snprintf(out, size, "%02d/%02d/%04d", d, m, y);
    else if (u->period == 2)
        snprintf(out, size, "%02d / %04d", m, y);
    else {
        int yy, mm, dd;
        calendar_parts(u->stats.to - DAY_MS, &yy, &mm, &dd, &h, &n);
        snprintf(out, size, "%02d/%02d a %02d/%02d", d, m, dd, mm);
    }
}
static void root(ui_t *u, int tab) {
    u->tab = (tab + 3) % 3;
    ui_screen(u, (screen_t)u->tab);
    u->stats_dirty = true;
}
int ui_wrap(int value, int count) {
    return (value % count + count) % count;
}
static void key(ui_t *u, int k) {
    int ids[STUDY_SUBJECTS], n = ui_subject_indices(u, ids, false);
    int sel = u->select;
    if (k == 5) {
        switch (u->screen) {
        case SCREEN_HOME:
            if (u->study.active)
                ui_screen(u, SCREEN_TIMER);
            break;
        case SCREEN_STATS:
        case SCREEN_SETTINGS:
            root(u, 0);
            break;
        case SCREEN_CLOCK:
            ui_screen(u, u->return_screen);
            break;
        case SCREEN_KEYBOARD:
            ui_screen(u, u->keyboard_target != KEYBOARD_SUBJECT ? SCREEN_WIFI
                         : u->renaming                          ? SCREEN_SUBJECT
                                                                : SCREEN_HOME);
            break;
        case SCREEN_CONFIRM:
            ui_screen(u, SCREEN_SUBJECT);
            break;
        case SCREEN_BATTERY:
        case SCREEN_WIFI:
        case SCREEN_POMO:
        case SCREEN_STORAGE:
        case SCREEN_ARCHIVED:
        case SCREEN_BUTTONS:
            ui_screen(u, SCREEN_SETTINGS);
            break;
        case SCREEN_SESSIONS:
            ui_screen(u, SCREEN_STATS);
            break;
        default:
            root(u, 0);
            break;
        }
        return;
    }
    if (u->screen <= SCREEN_SETTINGS && (k == 2 || k == 3)) {
        root(u, u->tab + (k == 2 ? -1 : 1));
        return;
    }
    switch (u->screen) {
    case SCREEN_BUTTONS:
        if (k == 0 && sel >= 3) u->select -= 3;
        if (k == 1 && sel < 6) u->select += 3;
        if (k == 2 && sel % 3 > 0) u->select--;
        if (k == 3 && sel % 3 < 2) u->select++;
        break;
    case SCREEN_HOME: {
        int active = u->study.active ? 1 : 0;
        if (k < 2)
            u->select = ui_wrap(sel + (k == 0 ? -1 : 1), n + 1 + active);
        if (k == 4) {
            if (active && sel == 0)
                ui_screen(u, SCREEN_TIMER);
            else if (sel - active == n)
                ui_keyboard_open(u, KEYBOARD_SUBJECT, false);
            else {
                u->subject_index = ids[sel - active];
                ui_screen(u, SCREEN_SUBJECT);
            }
        }
        break;
    }
    case SCREEN_SUBJECT:
        if (k < 2)
            u->select = ui_wrap(sel + (k == 0 ? -1 : 1), 3);
        if (k == 4) {
            if (sel == 0) {
                if (u->study.active) {
                    ui_screen(u, SCREEN_TIMER);
                    break;
                }
                if (storage_capacity() - storage_used() < 4) {
                    ui_notify(u, "Histórico cheio. Consulte Ajustes.");
                    break;
                }
                if (apply(u, ACTION_START, u->cfg.subjects[u->subject_index].id, u->mode, 0))
                    ui_screen(u, SCREEN_TIMER);
            } else if (sel == 1)
                ui_keyboard_open(u, KEYBOARD_SUBJECT, true);
            else {
                if (u->study.active &&
                    u->study.subject_id == u->cfg.subjects[u->subject_index].id) {
                    ui_notify(u, "Encerre a sessão desta disciplina.");
                    break;
                }
                u->confirm_action = 2;
                ui_screen(u, SCREEN_CONFIRM);
            }
        }
        break;
    case SCREEN_TIMER:
        if (k < 2)
            u->select = 1 - sel;
        if (k == 4) {
            if (sel == 0) {
                if (apply(u, ACTION_PAUSE_RESUME, 0, 0, 0) && !u->study.running)
                    ui_notify(u, "Tempo salvo");
            } else if (apply(u, ACTION_END, 0, 0, 0)) {
                root(u, 0);
                ui_notify(u, "Sessão salva");
            }
        }
        break;
    case SCREEN_CONFIRM:
        if (k < 2)
            u->select = 1 - sel;
        if (k == 4) {
            if (sel == 0) {
                ui_screen(u, SCREEN_SUBJECT);
                break;
            }
            {
                settings_t next = u->cfg;
                subject_archive(&next, next.subjects[u->subject_index].id);
                if (ui_save_settings(u, &next)) {
                    root(u, 0);
                    ui_notify(u, "Disciplina excluída. Histórico mantido.");
                }
            }
        }
        break;
    case SCREEN_KEYBOARD:
        ui_keyboard_handle(u, k);
        break;
    case SCREEN_CLOCK:
        ui_settings_handle(u, k);
        break;
    case SCREEN_STATS:
        if (k < 2)
            u->select = ui_wrap(sel + (k == 0 ? -1 : 1), 5);
        if (k == 4) {
            if (sel == 0) {
                u->period = (u->period + 1) % 3;
                u->period_offset = 0;
            } else if (sel == 1) {
                if (u->period_offset > -2400)
                    u->period_offset--;
            } else if (sel == 2) {
                if (u->period_offset < 0)
                    u->period_offset++;
            } else if (sel == 3) {
                int next = u->filter_index + 1;
                while (next < STUDY_SUBJECTS && !u->cfg.subjects[next].id)
                    next++;
                u->filter_index = next == STUDY_SUBJECTS ? -1 : next;
            } else {
                ui_screen(u, SCREEN_SESSIONS);
            }
            u->stats_dirty = true;
        }
        break;
    case SCREEN_BATTERY:
    case SCREEN_SETTINGS:
    case SCREEN_POMO:
    case SCREEN_WIFI:
        ui_settings_handle(u, k);
        break;
    case SCREEN_SESSIONS:
        if (k < 2 && u->stats.recent_count)
            u->select = ui_wrap(sel + (k == 0 ? -1 : 1), u->stats.recent_count);
        break;
    case SCREEN_ARCHIVED:
        n = ui_subject_indices(u, ids, true);
        if (k < 2 && n)
            u->select = ui_wrap(sel + (k == 0 ? -1 : 1), n);
        if (k == 4 && n) {
            settings_t next = u->cfg;
            next.subjects[ids[sel]].active = 1;
            if (ui_save_settings(u, &next)) {
                u->select = 0;
                ui_notify(u, "Disciplina restaurada.");
            }
        }
        break;
    default:
        break;
    }
}
void ui_step(ui_t *u, int k, int64_t mono) {
    u->mono = mono;
    if (u->fatal)
        return;
    ui_apply_pending_time(u);
    if (u->study.active) {
        uint64_t delta = mono - u->last_tick;
        uint8_t phase = u->study.phase;
        bool was_running = u->study.running;
        if (!apply(u, ACTION_TICK, 0, 0, delta))
            return;
        if (phase != u->study.phase && was_running) {
            ui_screen(u, SCREEN_TIMER);
            ui_notify(u, "Etapa concluída. Confirme a próxima.");
        }
        if (u->mono - u->last_checkpoint >= 60000) {
            if (ui_fail(u, storage_commit(&u->study, ui_wall(u), NULL)))
                return;
            u->last_checkpoint = u->mono;
        }
    }
    if (mono / 1000 != u->last_tick / 1000) {
        u->dirty = true;
        if (u->study.active)
            u->stats_dirty = true;
    }
    if (u->screen == SCREEN_TIMER && u->study.running && mono - u->last_frame >= 100) {
        u->dirty = true;
        u->last_frame = mono;
    }
    u->last_tick = mono;
    if (k >= 0 && k < 6) {
        static const char *names[] = {"CIMA",    "BAIXO",     "ESQUERDA",
                                      "DIREITA", "CONFIRMAR", "VOLTAR"};
        snprintf(u->last_button, sizeof(u->last_button), "%s", names[k]);
        u->button_count++;
        if (u->screen == SCREEN_BUTTONS) u->button_test_counts[k]++;
        key(u, k);
        u->dirty = true;
    }
    if (u->toast[0] && mono >= u->toast_until) {
        u->toast[0] = 0;
        u->dirty = true;
    }
    ui_apply_pending_time(u);
    /* Home always shows today's total; the statistics tab retains its own range. */
    if (u->stats_dirty &&
        (u->screen == SCREEN_HOME || u->screen == SCREEN_STATS || u->screen == SCREEN_SESSIONS)) {
        if (u->screen == SCREEN_HOME) {
            int period = u->period, offset = u->period_offset, filter = u->filter_index;
            u->period = 0;
            u->period_offset = 0;
            u->filter_index = -1;
            ui_refresh_stats(u);
            u->period = period;
            u->period_offset = offset;
            u->filter_index = filter;
        } else
            ui_refresh_stats(u);
    }
}
