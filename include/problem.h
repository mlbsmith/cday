#ifndef CDAY_PROBLEM_H
#define CDAY_PROBLEM_H

#include <stddef.h>

typedef enum {
    PROBLEM_STANDALONE,
    PROBLEM_APP_PATCH
} ProblemKind;

typedef struct {
    int seq;
    const char *id;
    ProblemKind kind;
    int chapter;
    const char *section;
    const char *title;
    const char *concepts;
    const char *difficulty;
    int estimated_minutes;
    const char *prompt;
    const char *acceptance;
    const char *source_path;
    const char *test_path;
    const char *edit_files;
} Problem;

const Problem *problem_all(size_t *count);
size_t problem_count(void);
const Problem *problem_at_cursor(int cursor);
const Problem *problem_find_by_id(const char *id);
int problem_index_by_id(const char *id);
const char *problem_kind_name(ProblemKind kind);

#endif
