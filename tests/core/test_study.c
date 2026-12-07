#include "study.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    settings_t cfg;
    settings_default(&cfg);
    assert(settings_valid(&cfg));
    assert(subject_add(&cfg, "") == -1);
    assert(subject_add(&cfg, "  ") == -1);
    int i = subject_add(&cfg, "Eletrônica I");
    assert(i == 0);
    uint32_t id = cfg.subjects[i].id;
    assert(subject_rename(&cfg, id, "Sinais e Sistemas"));
    assert(subject_find(&cfg, id));
    study_state_t s;
    study_default(&s);
    study_effect_t e;
    int64_t start = calendar_ms(2026, 10, 12, 23, 59);
    assert(!study_apply(&s, &cfg, ACTION_START, id, MODE_FREE, -1, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_START, id, MODE_FREE, start, 0, &e));
    assert(!study_apply(&s, &cfg, ACTION_START, id, MODE_FREE, start, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 90000, 90000, &e));
    assert(s.total_ms == 90000);
    assert(study_apply(&s, &cfg, ACTION_PAUSE_RESUME, 0, 0, start + 90000, 0, &e));
    assert(e.count == 1 && e.records[0].duration_ms == 90000);
    history_record_t r = e.records[0];
    int64_t midnight = calendar_ms(2026, 10, 13, 0, 0);
    assert(record_overlap(&r, start, midnight) == 60000);
    assert(record_overlap(&r, midnight, midnight + DAY_MS) == 30000);
    r.seq = 1;
    r.crc = record_crc(&r);
    assert(record_valid(&r));
    r.duration_ms++;
    assert(!record_valid(&r));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 600000, 510000, &e));
    assert(s.total_ms == 90000);
    assert(study_apply(&s, &cfg, ACTION_PAUSE_RESUME, 0, 0, start + 600000, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 610000, 10000, &e));
    assert(study_apply(&s, &cfg, ACTION_END, 0, 0, start + 610000, 0, &e));
    assert(e.count == 2 && e.records[1].duration_ms == 100000 && !s.active);
    assert(subject_archive(&cfg, id));
    assert(!study_apply(&s, &cfg, ACTION_START, id, MODE_FREE, start, 0, &e));
    assert(subject_find(&cfg, id));
    cfg.subjects[0].active = 1;
    cfg.focus_min = 1;
    cfg.short_min = 1;
    cfg.long_min = 2;
    cfg.cycles = 2;
    assert(study_apply(&s, &cfg, ACTION_START, id, MODE_POMODORO, start, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 70000, 70000, &e));
    assert(s.total_ms == 60000 && s.phase == PHASE_SHORT && !s.running && e.count == 1);
    assert(study_apply(&s, &cfg, ACTION_PAUSE_RESUME, 0, 0, start + 70000, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 140000, 70000, &e));
    assert(s.total_ms == 60000 && s.phase == PHASE_FOCUS && !s.running && e.count == 0);
    assert(study_apply(&s, &cfg, ACTION_PAUSE_RESUME, 0, 0, start + 140000, 0, &e));
    assert(study_apply(&s, &cfg, ACTION_TICK, 0, 0, start + 200000, 60000, &e));
    assert(s.phase == PHASE_LONG && s.total_ms == 120000);
    assert(study_apply(&s, &cfg, ACTION_RECOVER, 0, 0, start + 200000, 0, &e));
    assert(!s.active && e.records[e.count - 1].flags == RECORD_INTERRUPTED);
    assert(calendar_valid(2024, 2, 29, 23, 59));
    assert(!calendar_valid(2025, 2, 29, 0, 0));
    assert(!calendar_valid(2026, 4, 31, 0, 0));
    assert(calendar_weekday(calendar_ms(2026, 10, 12, 0, 0)) == 0);
    for (int y = 2020; y < 2100; y++)
        for (int m = 1; m <= 12; m++)
            for (int d = 1; d <= calendar_month_days(y, m); d++) {
                int yy, mm, dd, h, min;
                calendar_parts(calendar_ms(y, m, d, 23, 59), &yy, &mm, &dd, &h, &min);
                assert(y == yy && m == mm && d == dd && h == 23 && min == 59);
            }
    puts("PASS: CRUD, stable IDs, pause exclusion, midnight split, Pomodoro phases, recovery, CRC, "
         "calendar 2020–2099");
}
