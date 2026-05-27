#ifndef CDAY_APP_H
#define CDAY_APP_H

#include <stddef.h>

#define CDAY_VERSION "cday 0.1.0"

#define CDAY_PATH_MAX 512
#define CDAY_ID_MAX 64
#define CDAY_STATUS_MAX 16
#define CDAY_DIGEST_MAX 32
#define CDAY_DATE_MAX 11
#define CDAY_TIMESTAMP_MAX 20

typedef struct {
    char state_dir[CDAY_PATH_MAX];
    char repo_root[CDAY_PATH_MAX];
} AppContext;

int cday_run(int argc, char **argv);

int app_safe_copy(char *dest, size_t dest_size, const char *src);
int app_starts_with(const char *text, const char *prefix);

#endif
