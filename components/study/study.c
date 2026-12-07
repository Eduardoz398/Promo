#include "study.h"
#include <string.h>
#include <limits.h>
static bool good_name(const char *name) {
    if (!name)
        return false;
    size_t n = strlen(name);
    if (!n || n >= STUDY_NAME_BYTES)
        return false;
    for (size_t i = 0; i < n; i++)
        if ((unsigned char)name[i] > 32)
            return true;
    return false;
}
void settings_default(settings_t *s) {
    memset(s, 0, sizeof(*s));
    s->magic = STUDY_MAGIC;
    s->version = STUDY_SCHEMA;
    s->next_subject = 1;
    s->focus_min = 25;
    s->short_min = 5;
    s->long_min = 15;
    s->cycles = 4;
}
bool settings_valid(const settings_t *s) {
    if (s->magic != STUDY_MAGIC || s->version != STUDY_SCHEMA || !s->next_subject)
        return false;
    if (s->focus_min < 1 || s->focus_min > 180 || s->short_min < 1 || s->short_min > 60 ||
        s->long_min < 1 || s->long_min > 120 || s->cycles < 2 || s->cycles > 8)
        return false;
    for (int i = 0; i < STUDY_SUBJECTS; i++) {
        const subject_t *a = &s->subjects[i];
        if (!memchr(a->name, 0, sizeof(a->name)) || a->color > 5 || a->active > 1)
            return false;
        if (a->id && (!good_name(a->name) || a->id >= s->next_subject))
            return false;
        for (int j = 0; j < i; j++)
            if (a->id && a->id == s->subjects[j].id)
                return false;
    }
    return true;
}
const subject_t *subject_find(const settings_t *s, uint32_t id) {
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (s->subjects[i].id == id && id)
            return &s->subjects[i];
    return NULL;
}
int subject_add(settings_t *s, const char *name) {
    if (!good_name(name) || s->next_subject == UINT32_MAX)
        return -1;
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (!s->subjects[i].id) {
            subject_t *a = &s->subjects[i];
            a->id = s->next_subject++;
            a->active = 1;
            a->color = (a->id - 1) % 6;
            strcpy(a->name, name);
            return i;
        }
    return -1;
}
bool subject_rename(settings_t *s, uint32_t id, const char *name) {
    if (!good_name(name))
        return false;
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (s->subjects[i].id == id && id) {
            strcpy(s->subjects[i].name, name);
            return true;
        }
    return false;
}
bool subject_archive(settings_t *s, uint32_t id) {
    for (int i = 0; i < STUDY_SUBJECTS; i++)
        if (s->subjects[i].id == id && id) {
            s->subjects[i].active = 0;
            return true;
        }
    return false;
}
void study_default(study_state_t *s) {
    memset(s, 0, sizeof(*s));
    s->next_session = 1;
}
uint64_t study_phase_limit(const study_state_t *s, const settings_t *cfg) {
    return (uint64_t)(s->phase == PHASE_FOCUS   ? cfg->focus_min
                      : s->phase == PHASE_SHORT ? cfg->short_min
                                                : cfg->long_min) *
           60000;
}
static void emit(study_state_t *s, study_effect_t *e, int type, int64_t end, uint32_t flags) {
    history_record_t *r = &e->records[e->count++];
    memset(r, 0, sizeof(*r));
    r->magic = RECORD_MAGIC;
    r->version = STUDY_SCHEMA;
    r->type = type;
    r->session_id = s->session_id;
    r->subject_id = s->subject_id;
    r->flags = flags | (s->session_start_ms < VALID_DATE_MIN_MS ? RECORD_UNDATED : 0);
    r->start_ms = type == RECORD_FOCUS ? s->segment_start_ms : s->session_start_ms;
    r->duration_ms = type == RECORD_FOCUS ? s->segment_ms : s->total_ms;
    r->end_ms = type == RECORD_FOCUS ? s->segment_start_ms + (int64_t)s->segment_ms : end;
}
static void close_segment(study_state_t *s, study_effect_t *e) {
    if (s->segment_ms) {
        emit(s, e, RECORD_FOCUS, 0, 0);
        s->segment_ms = 0;
    }
}
bool study_apply(study_state_t *s, const settings_t *cfg, study_action_t action, uint32_t subject,
                 study_mode_t mode, int64_t wall, uint64_t elapsed, study_effect_t *e) {
    memset(e, 0, sizeof(*e));
    if (action == ACTION_START) {
        const subject_t *a = subject_find(cfg, subject);
        if (s->active || !a || !a->active || wall < 0 || !s->next_session ||
            s->next_session == UINT32_MAX)
            return false;
        uint32_t next = s->next_session;
        memset(s, 0, sizeof(*s));
        s->session_id = next;
        s->next_session = next + 1;
        s->subject_id = subject;
        s->active = s->running = 1;
        s->mode = mode;
        s->session_start_ms = s->segment_start_ms = wall;
        e->changed = true;
        return true;
    }
    if (!s->active)
        return action == ACTION_TICK;
    if (action == ACTION_TICK) {
        if (!s->running)
            return true;
        uint64_t step = elapsed;
        if (s->mode == MODE_POMODORO) {
            uint64_t limit = study_phase_limit(s, cfg);
            if (step > limit - s->phase_ms)
                step = limit - s->phase_ms;
        }
        s->phase_ms += step;
        if (s->phase == PHASE_FOCUS) {
            s->segment_ms += step;
            s->total_ms += step;
        }
        if (s->mode == MODE_POMODORO && s->phase_ms >= study_phase_limit(s, cfg)) {
            close_segment(s, e);
            if (s->phase == PHASE_FOCUS) {
                s->focus_count++;
                s->phase = (s->focus_count % cfg->cycles == 0) ? PHASE_LONG : PHASE_SHORT;
            } else
                s->phase = PHASE_FOCUS;
            s->phase_ms = 0;
            s->running = 0;
            e->changed = true;
        }
        return true;
    }
    if (action == ACTION_PAUSE_RESUME) {
        if (s->running) {
            close_segment(s, e);
            s->running = 0;
        } else {
            if (wall < 0)
                return false;
            s->running = 1;
            s->segment_start_ms = wall;
        }
        e->changed = true;
        return true;
    }
    if (action == ACTION_END || action == ACTION_RECOVER) {
        close_segment(s, e);
        emit(s, e, RECORD_SESSION, wall, action == ACTION_RECOVER ? RECORD_INTERRUPTED : 0);
        uint32_t next = s->next_session;
        study_default(s);
        s->next_session = next;
        e->changed = true;
        return true;
    }
    return false;
}
uint32_t record_crc(const history_record_t *r) {
    uint32_t crc = ~0u;
    const uint8_t *p = (const uint8_t *)r;
    for (size_t i = 0; i < offsetof(history_record_t, crc); i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ ((0u - (crc & 1)) & 0xedb88320u);
    }
    return ~crc;
}
bool record_valid(const history_record_t *r) {
    return r->magic == RECORD_MAGIC && r->version == STUDY_SCHEMA &&
           (r->type == RECORD_FOCUS || r->type == RECORD_SESSION) && r->seq && r->subject_id &&
           r->session_id && r->end_ms >= r->start_ms && r->crc == record_crc(r);
}
int calendar_month_days(int y, int m) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12)
        return 0;
    return days[m - 1] + (m == 2 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)));
}
bool calendar_valid(int y, int m, int d, int h, int min) {
    return y >= 2020 && y <= 2099 && m >= 1 && m <= 12 && d >= 1 &&
           d <= calendar_month_days(y, m) && h >= 0 && h < 24 && min >= 0 && min < 60;
}
static int64_t civil_days(int y, int m, int d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yo = y - era * 400;
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yo * 365 + yo / 4 - yo / 100 + doy;
    return era * 146097LL + doe - 719468;
}
int64_t calendar_ms(int y, int m, int d, int h, int min) {
    return civil_days(y, m, d) * DAY_MS + (h * 60LL + min) * 60000;
}
void calendar_parts(int64_t ms, int *y, int *m, int *d, int *h, int *min) {
    int64_t days = ms / DAY_MS;
    int64_t day = ms % DAY_MS;
    if (day < 0) {
        day += DAY_MS;
        days--;
    }
    int64_t z = days + 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = z - era * 146097;
    unsigned yo = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int yy = yo + era * 400;
    unsigned doy = doe - (365 * yo + yo / 4 - yo / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y = yy + (*m <= 2);
    *h = day / 3600000;
    *min = day / 60000 % 60;
}
int calendar_weekday(int64_t ms) {
    int v = (int)((ms / DAY_MS + 3) % 7);
    return v < 0 ? v + 7 : v;
}
uint64_t record_overlap(const history_record_t *r, int64_t from, int64_t to) {
    if (r->type != RECORD_FOCUS || to <= from || !r->duration_ms)
        return 0;
    int64_t start = r->start_ms > from ? r->start_ms : from;
    int64_t end = r->end_ms < to ? r->end_ms : to;
    return end > start ? (uint64_t)(end - start) : 0;
}
