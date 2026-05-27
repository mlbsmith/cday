#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "app.h"
#include "runner.h"

#define FNV_OFFSET 14695981039346656037ULL
#define FNV_PRIME 1099511628211ULL
#define RUNNER_COMMAND_MAX 4096
#define RUNNER_LIST_MAX 1024

static void digest_update_byte(uint64_t *hash, unsigned char byte)
{
    *hash ^= (uint64_t)byte;
    *hash *= FNV_PRIME;
}

static void digest_update_text(uint64_t *hash, const char *text)
{
    size_t i;

    if (text == 0) {
        return;
    }

    for (i = 0; text[i] != '\0'; i++) {
        digest_update_byte(hash, (unsigned char)text[i]);
    }
}

static void digest_update_file(uint64_t *hash, const char *path)
{
    FILE *file;
    int ch;

    digest_update_text(hash, "path:");
    digest_update_text(hash, path);
    digest_update_byte(hash, '\n');

    file = fopen(path, "rb");
    if (file == 0) {
        digest_update_text(hash, "missing\n");
        return;
    }

    while ((ch = fgetc(file)) != EOF) {
        digest_update_byte(hash, (unsigned char)ch);
    }

    fclose(file);
    digest_update_byte(hash, '\n');
}

static int digest_app_patch_files(const Problem *problem, uint64_t *hash)
{
    char files[RUNNER_LIST_MAX];
    char *start;
    char *p;

    if (problem->edit_files == 0 || problem->edit_files[0] == '\0') {
        digest_update_file(hash, "src/main.c");
        digest_update_file(hash, "src/command.c");
        digest_update_file(hash, "src/problem.c");
        digest_update_file(hash, "src/runner.c");
        digest_update_file(hash, "src/state.c");
        digest_update_file(hash, "src/ui.c");
        digest_update_file(hash, "include/app.h");
        digest_update_file(hash, "include/command.h");
        digest_update_file(hash, "include/problem.h");
        digest_update_file(hash, "include/runner.h");
        digest_update_file(hash, "include/state.h");
        digest_update_file(hash, "include/ui.h");
        return 0;
    }

    if (app_safe_copy(files, sizeof(files), problem->edit_files) != 0) {
        return -1;
    }

    start = files;
    for (p = files; ; p++) {
        if (*p == ',' || *p == '\0') {
            char saved;

            saved = *p;
            *p = '\0';
            if (start[0] != '\0') {
                digest_update_file(hash, start);
            }
            if (saved == '\0') {
                break;
            }
            start = p + 1;
        }
    }

    return 0;
}

int runner_compute_digest(const Problem *problem, char *out, size_t out_size)
{
    uint64_t hash;
    int written;

    if (problem == 0 || out == 0 || out_size == 0) {
        return -1;
    }

    hash = FNV_OFFSET;
    digest_update_text(&hash, problem->id);
    digest_update_byte(&hash, '\n');

    if (problem->kind == PROBLEM_STANDALONE) {
        digest_update_file(&hash, problem->source_path);
    } else if (digest_app_patch_files(problem, &hash) != 0) {
        return -1;
    }

    written = snprintf(out, out_size, "%016" PRIx64, hash);
    if (written < 0 || (size_t)written >= out_size) {
        return -1;
    }

    return 0;
}

static int shell_quote(const char *input, char *out, size_t out_size)
{
    size_t i;
    size_t j;

    if (input == 0 || out == 0 || out_size < 3) {
        return -1;
    }

    j = 0;
    out[j++] = '\'';
    for (i = 0; input[i] != '\0'; i++) {
        if (input[i] == '\'') {
            if (j + 4 >= out_size) {
                return -1;
            }
            out[j++] = '\'';
            out[j++] = '\\';
            out[j++] = '\'';
            out[j++] = '\'';
        } else {
            if (j + 1 >= out_size) {
                return -1;
            }
            out[j++] = input[i];
        }
    }
    if (j + 2 > out_size) {
        return -1;
    }
    out[j++] = '\'';
    out[j] = '\0';

    return 0;
}

static int run_shell(const char *command)
{
    int status;

    status = system(command);
    if (status == -1) {
        return 1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    return 1;
}

static int set_last_check(CdayState *state, const Problem *problem, const char *status, const char *digest)
{
    if (app_safe_copy(state->last_check_problem, sizeof(state->last_check_problem), problem->id) != 0) {
        return -1;
    }
    if (app_safe_copy(state->last_check_status, sizeof(state->last_check_status), status) != 0) {
        return -1;
    }
    if (app_safe_copy(state->last_check_digest, sizeof(state->last_check_digest), digest) != 0) {
        return -1;
    }

    return 0;
}

static int run_standalone_check(const char *state_dir, const Problem *problem)
{
    char command[RUNNER_COMMAND_MAX];
    char source_q[CDAY_PATH_MAX * 2];
    char exe[CDAY_PATH_MAX];
    char exe_q[CDAY_PATH_MAX * 2];
    char test_q[CDAY_PATH_MAX * 2];
    char state_q[CDAY_PATH_MAX * 2];
    char id_q[CDAY_ID_MAX * 2];
    int written;

    if (state_ensure_dir("build") != 0 || state_ensure_dir("build/problems") != 0) {
        fprintf(stderr, "cday: could not create build directories\n");
        return 1;
    }

    written = snprintf(exe, sizeof(exe), "build/problems/%s", problem->id);
    if (written < 0 || (size_t)written >= sizeof(exe)) {
        fprintf(stderr, "cday: executable path is too long\n");
        return 1;
    }

    if (shell_quote(problem->source_path, source_q, sizeof(source_q)) != 0 ||
        shell_quote(exe, exe_q, sizeof(exe_q)) != 0 ||
        shell_quote(problem->test_path, test_q, sizeof(test_q)) != 0 ||
        shell_quote(state_dir, state_q, sizeof(state_q)) != 0 ||
        shell_quote(problem->id, id_q, sizeof(id_q)) != 0) {
        fprintf(stderr, "cday: failed to quote command arguments\n");
        return 1;
    }

    written = snprintf(
        command,
        sizeof(command),
        "cc -std=c99 -Wall -Wextra -pedantic -Werror -Iinclude %s -o %s",
        source_q,
        exe_q);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "cday: compile command is too long\n");
        return 1;
    }

    if (run_shell(command) != 0) {
        return 1;
    }

    written = snprintf(
        command,
        sizeof(command),
        "CDAY_PROBLEM_ID=%s CDAY_SOLUTION=%s CDAY_EXE=%s CDAY_STATE_DIR=%s sh %s",
        id_q,
        source_q,
        exe_q,
        state_q,
        test_q);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "cday: test command is too long\n");
        return 1;
    }

    return run_shell(command);
}

static int run_app_patch_check(const char *state_dir, const Problem *problem)
{
    char command[RUNNER_COMMAND_MAX];
    char candidate[CDAY_PATH_MAX];
    char candidate_q[CDAY_PATH_MAX * 2];
    char test_state[CDAY_PATH_MAX];
    char test_state_q[CDAY_PATH_MAX * 2];
    char test_q[CDAY_PATH_MAX * 2];
    int written;
    (void)state_dir;

    if (state_ensure_dir("build") != 0) {
        fprintf(stderr, "cday: could not create build directory\n");
        return 1;
    }

    if (app_safe_copy(candidate, sizeof(candidate), "build/cday.candidate") != 0) {
        return 1;
    }
    written = snprintf(test_state, sizeof(test_state), "build/app-check-state-%ld", (long)getpid());
    if (written < 0 || (size_t)written >= sizeof(test_state)) {
        fprintf(stderr, "cday: app test state path is too long\n");
        return 1;
    }
    if (state_ensure_dir(test_state) != 0) {
        fprintf(stderr, "cday: could not create app test state directory\n");
        return 1;
    }

    if (shell_quote(candidate, candidate_q, sizeof(candidate_q)) != 0 ||
        shell_quote(test_state, test_state_q, sizeof(test_state_q)) != 0 ||
        shell_quote(problem->test_path, test_q, sizeof(test_q)) != 0) {
        fprintf(stderr, "cday: failed to quote command arguments\n");
        return 1;
    }

    written = snprintf(
        command,
        sizeof(command),
        "cc -std=c99 -Wall -Wextra -pedantic -Werror -Iinclude "
        "src/main.c src/command.c src/problem.c src/runner.c src/state.c src/ui.c -o %s",
        candidate_q);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "cday: candidate build command is too long\n");
        return 1;
    }

    if (run_shell(command) != 0) {
        return 1;
    }

    written = snprintf(
        command,
        sizeof(command),
        "CDAY_BIN=%s CDAY_STATE_DIR=%s sh %s",
        candidate_q,
        test_state_q,
        test_q);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        fprintf(stderr, "cday: app patch test command is too long\n");
        return 1;
    }

    return run_shell(command);
}

int runner_check_problem(const char *state_dir, const Problem *problem, CdayState *state)
{
    char digest[CDAY_DIGEST_MAX];
    int result;

    if (state_dir == 0 || problem == 0 || state == 0) {
        return 1;
    }

    if (runner_compute_digest(problem, digest, sizeof(digest)) != 0) {
        (void)set_last_check(state, problem, "fail", "");
        return 1;
    }

    if (problem->kind == PROBLEM_STANDALONE) {
        result = run_standalone_check(state_dir, problem);
    } else {
        result = run_app_patch_check(state_dir, problem);
    }

    if (set_last_check(state, problem, result == 0 ? "pass" : "fail", digest) != 0) {
        return 1;
    }

    return result == 0 ? 0 : 1;
}
