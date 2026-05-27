#ifndef CDAY_STATE_H
#define CDAY_STATE_H

#include <stdio.h>

#include "app.h"
#include "problem.h"

typedef struct {
    int cursor;
    char active_problem[CDAY_ID_MAX];
    char last_check_problem[CDAY_ID_MAX];
    char last_check_status[CDAY_STATUS_MAX];
    char last_check_digest[CDAY_DIGEST_MAX];
} CdayState;

typedef struct {
    int total_completed;
    int today_completed;
    int streak;
} HistoryStats;

void state_init(CdayState *state);
void state_normalize(CdayState *state);
int state_load(const char *state_dir, CdayState *state);
int state_save(const char *state_dir, const CdayState *state);
void state_clear_last_check(CdayState *state);

int state_ensure_dir(const char *path);
int state_today(char *out, size_t out_size);
int state_timestamp_now(char *out, size_t out_size);

int history_append_completion(const char *state_dir, const Problem *problem);
int history_get_stats(const char *state_dir, HistoryStats *stats);
int history_print(const char *state_dir, FILE *out);

#endif
