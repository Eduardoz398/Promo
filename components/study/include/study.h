#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "preferences.h"
#define STUDY_SUBJECTS 32
#define STUDY_NAME_BYTES 49
#define STUDY_SCHEMA 1
#define STUDY_MAGIC 0x50524d31u
#define RECORD_MAGIC 0x50524831u
#define DAY_MS 86400000LL

typedef struct {
    uint32_t id;
    uint8_t active, color;
    uint16_t reserved;
    char name[STUDY_NAME_BYTES];
    uint8_t pad[3];
} subject_t;
typedef struct {
    uint32_t magic, version, next_subject;
    uint16_t focus_min, short_min, long_min, cycles;
    subject_t subjects[STUDY_SUBJECTS];
} settings_t;
typedef enum { MODE_FREE, MODE_POMODORO } study_mode_t;
typedef enum { PHASE_FOCUS, PHASE_SHORT, PHASE_LONG } study_phase_t;
typedef struct {
    uint32_t next_session, session_id, subject_id;
    uint8_t active, running, mode, phase;
    uint32_t focus_count;
    int64_t session_start_ms, segment_start_ms;
    uint64_t segment_ms, total_ms, phase_ms;
} study_state_t;
typedef struct {
    uint32_t magic, version, seq, type, session_id, subject_id;
    int64_t start_ms, end_ms;
    uint64_t duration_ms;
    uint32_t flags, reserved[2], crc;
} history_record_t;
_Static_assert(sizeof(history_record_t) == 64, "history wire size");
enum { RECORD_FOCUS = 1, RECORD_SESSION = 2 };
enum { RECORD_INTERRUPTED = 1, RECORD_UNDATED = 2 };
typedef struct {
    history_record_t records[2];
    size_t count;
    bool changed;
} study_effect_t;
typedef enum {
    ACTION_START,
    ACTION_PAUSE_RESUME,
    ACTION_END,
    ACTION_TICK,
    ACTION_RECOVER
} study_action_t;
void settings_default(settings_t *s);
bool settings_valid(const settings_t *s);
int subject_add(settings_t *s, const char *name);
bool subject_rename(settings_t *s, uint32_t id, const char *name);
bool subject_archive(settings_t *s, uint32_t id);
const subject_t *subject_find(const settings_t *s, uint32_t id);
void study_default(study_state_t *s);
bool study_apply(study_state_t *s, const settings_t *cfg, study_action_t action, uint32_t subject,
                 study_mode_t mode, int64_t wall_ms, uint64_t elapsed_ms, study_effect_t *effect);
uint64_t study_phase_limit(const study_state_t *s, const settings_t *cfg);
uint32_t record_crc(const history_record_t *r);
bool record_valid(const history_record_t *r);
/* Calendar uses civil dates directly: fixed local timezone, no DST/network dependency. */
bool calendar_valid(int y, int m, int d, int hour, int minute);
int calendar_month_days(int y, int m);
int64_t calendar_ms(int y, int m, int d, int hour, int minute);
void calendar_parts(int64_t ms, int *y, int *m, int *d, int *hour, int *minute);
int calendar_weekday(int64_t ms); /* Monday=0 */
uint64_t record_overlap(const history_record_t *r, int64_t from_ms, int64_t to_ms);
