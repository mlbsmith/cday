#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "state.h"

#define HISTORY_MAX_DATES 4096

static int state_file_path(const char *state_dir, const char *name, char *out, size_t out_size)
{
    int written;

    written = snprintf(out, out_size, "%s/%s", state_dir, name);
    if (written < 0 || (size_t)written >= out_size) {
        return -1;
    }

    return 0;
}

static void strip_newline(char *text)
{
    size_t len;

    len = strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r')) {
        text[len - 1] = '\0';
        len--;
    }
}

static int ensure_one_dir(const char *path)
{
    struct stat st;

    if (mkdir(path, 0777) == 0) {
        return 0;
    }

    if (errno == EEXIST && stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        return 0;
    }

    return -1;
}

int state_ensure_dir(const char *path)
{
    char buffer[CDAY_PATH_MAX];
    char *p;
    size_t len;

    if (path == 0 || path[0] == '\0') {
        return -1;
    }

    if (app_safe_copy(buffer, sizeof(buffer), path) != 0) {
        return -1;
    }

    len = strlen(buffer);
    while (len > 1 && buffer[len - 1] == '/') {
        buffer[len - 1] = '\0';
        len--;
    }

    for (p = buffer + 1; *p != '\0'; p++) {
        if (*p == '/') {
            *p = '\0';
            if (ensure_one_dir(buffer) != 0) {
                return -1;
            }
            *p = '/';
        }
    }

    return ensure_one_dir(buffer);
}

void state_init(CdayState *state)
{
    if (state == 0) {
        return;
    }

    state->cursor = 0;
    state->active_problem[0] = '\0';
    state->last_check_problem[0] = '\0';
    state->last_check_status[0] = '\0';
    state->last_check_digest[0] = '\0';
    state_normalize(state);
}

void state_normalize(CdayState *state)
{
    const Problem *problem;
    int count;

    if (state == 0) {
        return;
    }

    count = (int)problem_count();
    if (state->cursor < 0) {
        state->cursor = 0;
    }
    if (state->cursor > count) {
        state->cursor = count;
    }

    problem = problem_at_cursor(state->cursor);
    if (problem != 0) {
        (void)app_safe_copy(state->active_problem, sizeof(state->active_problem), problem->id);
    } else {
        state->active_problem[0] = '\0';
    }
}

int state_load(const char *state_dir, CdayState *state)
{
    char path[CDAY_PATH_MAX];
    char line[512];
    FILE *file;

    if (state_dir == 0 || state == 0) {
        return -1;
    }

    state_init(state);
    if (state_file_path(state_dir, "state.txt", path, sizeof(path)) != 0) {
        return -1;
    }

    file = fopen(path, "r");
    if (file == 0) {
        state_normalize(state);
        return 0;
    }

    while (fgets(line, sizeof(line), file) != 0) {
        strip_newline(line);
        if (app_starts_with(line, "cursor=")) {
            state->cursor = atoi(line + 7);
        } else if (app_starts_with(line, "active_problem=")) {
            (void)app_safe_copy(state->active_problem, sizeof(state->active_problem), line + 15);
        } else if (app_starts_with(line, "last_check_problem=")) {
            (void)app_safe_copy(state->last_check_problem, sizeof(state->last_check_problem), line + 19);
        } else if (app_starts_with(line, "last_check_status=")) {
            (void)app_safe_copy(state->last_check_status, sizeof(state->last_check_status), line + 18);
        } else if (app_starts_with(line, "last_check_digest=")) {
            (void)app_safe_copy(state->last_check_digest, sizeof(state->last_check_digest), line + 18);
        }
    }

    if (ferror(file)) {
        fclose(file);
        return -1;
    }

    fclose(file);
    state_normalize(state);
    return 0;
}

int state_save(const char *state_dir, const CdayState *state)
{
    char path[CDAY_PATH_MAX];
    FILE *file;

    if (state_dir == 0 || state == 0) {
        return -1;
    }

    if (state_ensure_dir(state_dir) != 0) {
        return -1;
    }
    if (state_file_path(state_dir, "state.txt", path, sizeof(path)) != 0) {
        return -1;
    }

    file = fopen(path, "w");
    if (file == 0) {
        return -1;
    }

    fprintf(file, "cursor=%d\n", state->cursor);
    fprintf(file, "active_problem=%s\n", state->active_problem);
    fprintf(file, "last_check_problem=%s\n", state->last_check_problem);
    fprintf(file, "last_check_status=%s\n", state->last_check_status);
    fprintf(file, "last_check_digest=%s\n", state->last_check_digest);

    if (fclose(file) != 0) {
        return -1;
    }

    return 0;
}

void state_clear_last_check(CdayState *state)
{
    if (state == 0) {
        return;
    }

    state->last_check_problem[0] = '\0';
    state->last_check_status[0] = '\0';
    state->last_check_digest[0] = '\0';
}

int state_today(char *out, size_t out_size)
{
    time_t now;
    struct tm *local;

    now = time(0);
    local = localtime(&now);
    if (local == 0) {
        return -1;
    }

    if (strftime(out, out_size, "%Y-%m-%d", local) == 0) {
        return -1;
    }

    return 0;
}

int state_timestamp_now(char *out, size_t out_size)
{
    time_t now;
    struct tm *local;

    now = time(0);
    local = localtime(&now);
    if (local == 0) {
        return -1;
    }

    if (strftime(out, out_size, "%Y-%m-%dT%H:%M:%S", local) == 0) {
        return -1;
    }

    return 0;
}

static int history_path(const char *state_dir, char *out, size_t out_size)
{
    return state_file_path(state_dir, "history.txt", out, out_size);
}

int history_append_completion(const char *state_dir, const Problem *problem)
{
    char path[CDAY_PATH_MAX];
    char timestamp[CDAY_TIMESTAMP_MAX];
    FILE *file;

    if (state_dir == 0 || problem == 0) {
        return -1;
    }

    if (state_ensure_dir(state_dir) != 0) {
        return -1;
    }
    if (history_path(state_dir, path, sizeof(path)) != 0) {
        return -1;
    }
    if (state_timestamp_now(timestamp, sizeof(timestamp)) != 0) {
        return -1;
    }

    file = fopen(path, "a");
    if (file == 0) {
        return -1;
    }

    fprintf(file, "%s\tcomplete\t%s\t%s\n", timestamp, problem->id, problem_kind_name(problem->kind));

    if (fclose(file) != 0) {
        return -1;
    }

    return 0;
}

static int parse_completion_date(const char *line, char *date, size_t date_size)
{
    const char *tab1;
    const char *tab2;

    if (line == 0 || strlen(line) < 20 || date_size < CDAY_DATE_MAX) {
        return 0;
    }

    tab1 = strchr(line, '\t');
    if (tab1 == 0) {
        return 0;
    }
    tab2 = strchr(tab1 + 1, '\t');
    if (tab2 == 0) {
        return 0;
    }

    if ((size_t)(tab2 - tab1 - 1) != strlen("complete")) {
        return 0;
    }
    if (strncmp(tab1 + 1, "complete", strlen("complete")) != 0) {
        return 0;
    }
    if (line[4] != '-' || line[7] != '-' || line[10] != 'T') {
        return 0;
    }

    memcpy(date, line, 10);
    date[10] = '\0';
    return 1;
}

static int date_exists(char dates[HISTORY_MAX_DATES][CDAY_DATE_MAX], int count, const char *date)
{
    int i;

    for (i = 0; i < count; i++) {
        if (strcmp(dates[i], date) == 0) {
            return 1;
        }
    }

    return 0;
}

static int add_unique_date(char dates[HISTORY_MAX_DATES][CDAY_DATE_MAX], int *count, const char *date)
{
    if (*count >= HISTORY_MAX_DATES) {
        return 0;
    }
    if (date_exists(dates, *count, date)) {
        return 0;
    }

    (void)app_safe_copy(dates[*count], CDAY_DATE_MAX, date);
    (*count)++;
    return 1;
}

static int previous_date(const char *date, char *out, size_t out_size)
{
    int year;
    int month;
    int day;
    struct tm tm_value;
    time_t normalized;

    if (sscanf(date, "%d-%d-%d", &year, &month, &day) != 3) {
        return -1;
    }

    memset(&tm_value, 0, sizeof(tm_value));
    tm_value.tm_year = year - 1900;
    tm_value.tm_mon = month - 1;
    tm_value.tm_mday = day - 1;
    tm_value.tm_isdst = -1;

    normalized = mktime(&tm_value);
    if (normalized == (time_t)-1) {
        return -1;
    }

    if (strftime(out, out_size, "%Y-%m-%d", &tm_value) == 0) {
        return -1;
    }

    return 0;
}

static int compute_streak(char dates[HISTORY_MAX_DATES][CDAY_DATE_MAX], int date_count, const char *today)
{
    char cursor[CDAY_DATE_MAX];
    int streak;

    if (date_count == 0) {
        return 0;
    }

    if (date_exists(dates, date_count, today)) {
        (void)app_safe_copy(cursor, sizeof(cursor), today);
    } else if (previous_date(today, cursor, sizeof(cursor)) != 0) {
        return 0;
    }

    streak = 0;
    while (date_exists(dates, date_count, cursor)) {
        streak++;
        if (previous_date(cursor, cursor, sizeof(cursor)) != 0) {
            break;
        }
    }

    return streak;
}

int history_get_stats(const char *state_dir, HistoryStats *stats)
{
    char path[CDAY_PATH_MAX];
    char line[512];
    char date[CDAY_DATE_MAX];
    char today[CDAY_DATE_MAX];
    char dates[HISTORY_MAX_DATES][CDAY_DATE_MAX];
    int date_count;
    FILE *file;

    if (state_dir == 0 || stats == 0) {
        return -1;
    }

    stats->total_completed = 0;
    stats->today_completed = 0;
    stats->streak = 0;
    date_count = 0;

    if (state_today(today, sizeof(today)) != 0) {
        return -1;
    }
    if (history_path(state_dir, path, sizeof(path)) != 0) {
        return -1;
    }

    file = fopen(path, "r");
    if (file == 0) {
        return 0;
    }

    while (fgets(line, sizeof(line), file) != 0) {
        if (parse_completion_date(line, date, sizeof(date))) {
            stats->total_completed++;
            if (strcmp(date, today) == 0) {
                stats->today_completed++;
            }
            if (strcmp(date, today) <= 0) {
                (void)add_unique_date(dates, &date_count, date);
            }
        }
    }

    if (ferror(file)) {
        fclose(file);
        return -1;
    }

    fclose(file);
    stats->streak = compute_streak(dates, date_count, today);
    return 0;
}

int history_print(const char *state_dir, FILE *out)
{
    char path[CDAY_PATH_MAX];
    char line[512];
    int saw_line;
    FILE *file;

    if (state_dir == 0 || out == 0) {
        return -1;
    }
    if (history_path(state_dir, path, sizeof(path)) != 0) {
        return -1;
    }

    file = fopen(path, "r");
    if (file == 0) {
        fprintf(out, "Completion history (newest last):\n");
        fprintf(out, "No completions yet.\n");
        return 0;
    }

    fprintf(out, "Completion history (newest last):\n");
    saw_line = 0;
    while (fgets(line, sizeof(line), file) != 0) {
        fputs(line, out);
        saw_line = 1;
    }

    if (ferror(file)) {
        fclose(file);
        return -1;
    }

    fclose(file);
    if (!saw_line) {
        fprintf(out, "No completions yet.\n");
    }

    return 0;
}
