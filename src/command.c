#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "app.h"
#include "command.h"
#include "problem.h"
#include "runner.h"
#include "state.h"
#include "ui.h"

#define COMMAND_BUFFER_MAX 1024

static int command_done_current(const AppContext *ctx, CdayState *state);

static int load_state_and_stats(const AppContext *ctx, CdayState *state,
                                HistoryStats *stats) {
  if (state_load(ctx->state_dir, state) != 0) {
    fprintf(stderr, "cday: could not load state from %s\n", ctx->state_dir);
    return -1;
  }
  if (history_get_stats(ctx->state_dir, stats) != 0) {
    fprintf(stderr, "cday: could not read history from %s\n", ctx->state_dir);
    return -1;
  }

  return 0;
}

static int shell_quote(const char *input, char *out, size_t out_size) {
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

static int run_editor(const char *target) {
  const char *editor;
  char target_q[CDAY_PATH_MAX * 2];
  char command[COMMAND_BUFFER_MAX];
  int written;
  int status;

  editor = getenv("CDAY_EDITOR");
  if (editor == 0 || editor[0] == '\0') {
    editor = getenv("EDITOR");
  }

  if (editor == 0 || editor[0] == '\0') {
    printf("Editor: not set\n");
    printf("Path: %s\n", target);
    return 0;
  }

  if (shell_quote(target, target_q, sizeof(target_q)) != 0) {
    fprintf(stderr, "cday: target path is too long for editor command\n");
    return 1;
  }

  written = snprintf(command, sizeof(command), "%s %s", editor, target_q);
  if (written < 0 || (size_t)written >= sizeof(command)) {
    fprintf(stderr, "cday: editor command is too long\n");
    return 1;
  }

  status = system(command);
  if (status == -1) {
    return 1;
  }
  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }

  return 1;
}

static void wait_for_editor_ready(const char *target) {
  char line[32];

  if (!isatty(STDIN_FILENO)) {
    printf("Editor prompt: skipped because stdin is not interactive.\n");
    return;
  }

  printf("Press Enter when you are ready to open %s in your editor...", target);
  fflush(stdout);
  if (fgets(line, sizeof(line), stdin) == 0) {
    printf("\n");
  }
}

static int parent_dir(const char *path, char *out, size_t out_size) {
  char *slash;

  if (app_safe_copy(out, out_size, path) != 0) {
    return -1;
  }

  slash = strrchr(out, '/');
  if (slash == 0) {
    return app_safe_copy(out, out_size, ".");
  }
  if (slash == out) {
    slash[1] = '\0';
  } else {
    *slash = '\0';
  }

  return 0;
}

static int ensure_solution_file(const Problem *problem) {
  char dir[CDAY_PATH_MAX];
  FILE *file;

  if (parent_dir(problem->source_path, dir, sizeof(dir)) != 0) {
    fprintf(stderr, "cday: source path is too long\n");
    return 1;
  }
  if (state_ensure_dir(dir) != 0) {
    fprintf(stderr, "cday: could not create %s\n", dir);
    return 1;
  }

  file = fopen(problem->source_path, "r");
  if (file != 0) {
    fclose(file);
    printf("Work file: %s\n", problem->source_path);
    return 0;
  }

  file = fopen(problem->source_path, "w");
  if (file == 0) {
    fprintf(stderr, "cday: could not create %s\n", problem->source_path);
    return 1;
  }

  fprintf(file, "/*\n");
  fprintf(file, " * cday problem: %s - %s\n", problem->id, problem->title);
  fprintf(file, " *\n");
  fprintf(file, " * Goal:\n");
  fprintf(file, " * %s\n", problem->prompt);
  fprintf(file, " *\n");
  fprintf(file, " * Completion conditions:\n");
  fprintf(file, " * %s\n", problem->acceptance);
  fprintf(file, " *\n");
  fprintf(file, " * Complete with: cday check\n");
  fprintf(file, " */\n");
  fprintf(file, "\n");
  fprintf(file, "#include <stdio.h>\n");
  fprintf(file, "\n");
  fprintf(file, "int main(void)\n");
  fprintf(file, "{\n");
  fprintf(file, "    return 0;\n");
  fprintf(file, "}\n");

  if (fclose(file) != 0) {
    fprintf(stderr, "cday: could not finish writing %s\n",
            problem->source_path);
    return 1;
  }

  printf("Created work file: %s\n", problem->source_path);
  return 0;
}

static void print_app_patch_files(const Problem *problem) {
  char files[COMMAND_BUFFER_MAX];
  char *start;
  char *p;

  printf("Edit files:\n");
  if (problem->edit_files == 0 || problem->edit_files[0] == '\0') {
    printf("  src/\n");
    printf("  include/\n");
    return;
  }

  if (app_safe_copy(files, sizeof(files), problem->edit_files) != 0) {
    printf("  %s\n", problem->edit_files);
    return;
  }

  start = files;
  for (p = files;; p++) {
    if (*p == ',' || *p == '\0') {
      char saved;

      saved = *p;
      *p = '\0';
      if (start[0] != '\0') {
        printf("  %s\n", start);
      }
      if (saved == '\0') {
        break;
      }
      start = p + 1;
    }
  }
}

static int first_edit_target(const Problem *problem, char *out,
                             size_t out_size) {
  const char *comma;
  size_t len;

  if (problem->edit_files == 0 || problem->edit_files[0] == '\0') {
    return app_safe_copy(out, out_size, ".");
  }

  comma = strchr(problem->edit_files, ',');
  len = comma == 0 ? strlen(problem->edit_files)
                   : (size_t)(comma - problem->edit_files);
  if (len + 1 > out_size) {
    return -1;
  }
  memcpy(out, problem->edit_files, len);
  out[len] = '\0';

  return 0;
}

static int command_open_current(const Problem *problem) {
  char target[CDAY_PATH_MAX];

  if (problem == 0) {
    ui_print_no_problem(stdout);
    return 0;
  }

  if (problem->kind == PROBLEM_STANDALONE) {
    if (ensure_solution_file(problem) != 0) {
      return 1;
    }
    return run_editor(problem->source_path);
  }

  printf("App patch problem\n");
  printf("-----------------\n");
  printf("Problem: %s - %s\n", problem->id, problem->title);
  printf("Goal: %s\n", problem->prompt);
  printf("Acceptance: %s\n", problem->acceptance);
  printf("\n");
  print_app_patch_files(problem);

  if (first_edit_target(problem, target, sizeof(target)) != 0) {
    fprintf(stderr, "cday: edit target path is too long\n");
    return 1;
  }

  printf("\n");
  printf("Opening: %s\n", target);
  printf("Why: this is the first suggested edit file for this app patch. The "
         "other listed files may also need changes.\n");
  wait_for_editor_ready(target);

  return run_editor(target);
}

static int command_check_current(const AppContext *ctx, CdayState *state,
                                 const Problem *problem) {
  int result;

  if (problem == 0) {
    ui_print_no_problem(stdout);
    return 1;
  }

  printf("Checking: %s\n", problem->id);
  printf("Goal: %s\n", problem->prompt);
  printf("Acceptance: %s\n", problem->acceptance);
  fflush(stdout);
  result = runner_check_problem(ctx->state_dir, problem, state);
  if (result != 0) {
    if (state_save(ctx->state_dir, state) != 0) {
      fprintf(stderr, "cday: could not save check status\n");
      return 1;
    }
    printf("Check: fail\n");
    return 1;
  }

  printf("Check: pass\n");
  return command_done_current(ctx, state);
}

static int command_done_current(const AppContext *ctx, CdayState *state) {
  const Problem *problem;
  const Problem *next_problem;
  HistoryStats stats;
  char digest[CDAY_DIGEST_MAX];

  problem = problem_at_cursor(state->cursor);
  if (problem == 0) {
    ui_print_no_problem(stdout);
    return 1;
  }

  if (strcmp(state->last_check_status, "pass") != 0) {
    fprintf(stderr,
            "cday: latest check has not passed for the current problem\n");
    return 1;
  }
  if (strcmp(state->last_check_problem, problem->id) != 0) {
    fprintf(stderr, "cday: latest check belongs to %s, not %s\n",
            state->last_check_problem, problem->id);
    return 1;
  }
  if (runner_compute_digest(problem, digest, sizeof(digest)) != 0) {
    fprintf(stderr, "cday: could not compute source digest\n");
    return 1;
  }
  if (strcmp(state->last_check_digest, digest) != 0) {
    fprintf(
        stderr,
        "cday: source changed since the passing check; run cday check again\n");
    return 1;
  }

  if (history_append_completion(ctx->state_dir, problem) != 0) {
    fprintf(stderr, "cday: could not append completion history\n");
    return 1;
  }

  state->cursor++;
  state_normalize(state);
  state_clear_last_check(state);

  if (state_save(ctx->state_dir, state) != 0) {
    fprintf(stderr, "cday: could not save state\n");
    return 1;
  }

  printf("\nCompleted problem\n");
  printf("-----------------\n");
  printf("Completed: %s\n", problem->id);
  if (history_get_stats(ctx->state_dir, &stats) == 0) {
    printf("Today's completed: %d\n", stats.today_completed);
    printf("Daily habit: satisfied\n");
  }

  next_problem = problem_at_cursor(state->cursor);
  printf("\n");
  if (next_problem != 0) {
    printf("Next problem\n");
    printf("------------\n");
    ui_print_problem_summary(stdout, next_problem);
  } else {
    ui_print_no_problem(stdout);
  }

  return 0;
}
static int command_list(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  ui_print_list(stdout, &state);
  return 0;
}

static int command_find(const char *id, const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;
  size_t count;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  const Problem *problems = problem_all(&count);

  for (size_t i = 0; i < count; i++) {
    const Problem *current_problem = &problems[i];
    if (strcmp(current_problem->id, id) == 0) {
      printf("%s %s\n", current_problem->id, current_problem->title);
      return 0;
    }
  }
  return 1;
}

static int command_version(void) {
  printf(CDAY_VERSION);
  printf("\n");
  return 0;
}

static int command_today(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  ui_print_problem_today(stdout, problem_at_cursor(state.cursor), &stats);
  return 0;
}

static int command_next(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  ui_print_problem_today(stdout, problem_at_cursor(state.cursor), &stats);
  return 0;
}

static int command_status(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  ui_print_status(stdout, &state, &stats);
  return 0;
}

static int command_open(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }
  (void)stats;

  return command_open_current(problem_at_cursor(state.cursor));
}

static int command_check(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }
  (void)stats;

  return command_check_current(ctx, &state, problem_at_cursor(state.cursor));
}

static int command_done(const AppContext *ctx, int open_next) {
  printf("cday done is no longer needed; cday check completes the current "
         "problem when it passes.\n");
  if (open_next) {
    return command_open(ctx);
  }

  return 0;
}

static int command_sprint(const AppContext *ctx, int target) {
  int completed;

  completed = 0;
  while (target == 0 || completed < target) {
    CdayState state;
    HistoryStats stats;
    const Problem *problem;
    char answer[16];

    if (load_state_and_stats(ctx, &state, &stats) != 0) {
      return 1;
    }
    (void)stats;

    problem = problem_at_cursor(state.cursor);
    if (problem == 0) {
      ui_print_no_problem(stdout);
      return 0;
    }

    if (command_open_current(problem) != 0) {
      return 1;
    }
    if (command_check_current(ctx, &state, problem) != 0) {
      return 1;
    }

    completed++;
    if (target == 0) {
      printf("Continue sprint? [y/N]: ");
      fflush(stdout);
      if (fgets(answer, sizeof(answer), stdin) == 0) {
        break;
      }
      if (answer[0] != 'y' && answer[0] != 'Y') {
        break;
      }
    }
  }

  return 0;
}

static int command_history(const AppContext *ctx) {
  if (history_print(ctx->state_dir, stdout) != 0) {
    fprintf(stderr, "cday: could not read history\n");
    return 1;
  }

  return 0;
}

static int command_nag(const AppContext *ctx) {
  CdayState state;
  HistoryStats stats;

  if (load_state_and_stats(ctx, &state, &stats) != 0) {
    return 1;
  }

  ui_print_nag(stdout, problem_at_cursor(state.cursor), &stats);
  return 0;
}

static int parse_positive_int(const char *text, int *value) {
  char *end;
  long parsed;

  if (text == 0 || text[0] == '\0' || value == 0) {
    return -1;
  }

  parsed = strtol(text, &end, 10);
  if (*end != '\0' || parsed <= 0 || parsed > 100000) {
    return -1;
  }

  *value = (int)parsed;
  return 0;
}

static int init_context(AppContext *ctx, int argc, char **argv,
                        int *command_index) {
  const char *env_state;
  int i;

  env_state = getenv("CDAY_STATE_DIR");
  if (env_state != 0 && env_state[0] != '\0') {
    if (app_safe_copy(ctx->state_dir, sizeof(ctx->state_dir), env_state) != 0) {
      fprintf(stderr, "cday: CDAY_STATE_DIR is too long\n");
      return -1;
    }
  } else if (app_safe_copy(ctx->state_dir, sizeof(ctx->state_dir), ".cday") !=
             0) {
    return -1;
  }

  if (getcwd(ctx->repo_root, sizeof(ctx->repo_root)) == 0) {
    (void)app_safe_copy(ctx->repo_root, sizeof(ctx->repo_root), ".");
  }

  i = 1;
  while (i < argc) {
    if (strcmp(argv[i], "--state-dir") == 0) {
      if (i + 1 >= argc) {
        fprintf(stderr, "cday: --state-dir requires a path\n");
        return -1;
      }
      if (app_safe_copy(ctx->state_dir, sizeof(ctx->state_dir), argv[i + 1]) !=
          0) {
        fprintf(stderr, "cday: state directory path is too long\n");
        return -1;
      }
      i += 2;
    } else {
      break;
    }
  }

  *command_index = i;
  return 0;
}

int command_execute(int argc, char **argv) {
  AppContext ctx;
  int index;
  int default_command;
  const char *command;

  if (init_context(&ctx, argc, argv, &index) != 0) {
    return 1;
  }

  default_command = index >= argc;
  command = default_command ? "today" : argv[index];

  if (strcmp(command, "find") == 0) {
    if (index + 2 == argc) {
      command_find(argv[index + 1], &ctx);
      return 0;
    }
    fprintf(stderr, "cday: find requires 1 argument\n");
    return 1;
  }
  if (strcmp(command, "list") == 0) {
    if (!default_command && index + 1 != argc) {
      fprintf(stderr, "cday: list does not take arguments\n");
      return 1;
    }
    return command_list(&ctx);
  }
  if (strcmp(command, "version") == 0) {
    if (!default_command && index + 1 != argc) {
      fprintf(stderr, "cday: version does not take arguments\n");
      return 1;
    }
    return command_version();
  }
  if (strcmp(command, "today") == 0) {
    if (!default_command && index + 1 != argc) {
      fprintf(stderr, "cday: today does not take arguments\n");
      return 1;
    }
    return command_today(&ctx);
  }
  if (strcmp(command, "next") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: next does not take arguments\n");
      return 1;
    }
    return command_next(&ctx);
  }
  if (strcmp(command, "status") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: status does not take arguments\n");
      return 1;
    }
    return command_status(&ctx);
  }
  if (strcmp(command, "open") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: open does not take arguments\n");
      return 1;
    }
    return command_open(&ctx);
  }
  if (strcmp(command, "check") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: check does not take arguments\n");
      return 1;
    }
    return command_check(&ctx);
  }
  if (strcmp(command, "done") == 0) {
    if (index + 1 == argc) {
      return command_done(&ctx, 0);
    }
    if (index + 2 == argc && strcmp(argv[index + 1], "--next") == 0) {
      return command_done(&ctx, 1);
    }
    fprintf(stderr, "cday: usage is cday done [--next]\n");
    return 1;
  }
  if (strcmp(command, "sprint") == 0) {
    int target;

    target = 0;
    if (index + 2 == argc) {
      if (parse_positive_int(argv[index + 1], &target) != 0) {
        fprintf(stderr, "cday: sprint count must be a positive integer\n");
        return 1;
      }
    } else if (index + 1 != argc) {
      fprintf(stderr, "cday: usage is cday sprint [N]\n");
      return 1;
    }
    return command_sprint(&ctx, target);
  }
  if (strcmp(command, "history") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: history does not take options yet\n");
      return 1;
    }
    return command_history(&ctx);
  }
  if (strcmp(command, "help") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: help does not take arguments\n");
      return 1;
    }
    ui_print_help(stdout);
    return 0;
  }
  if (strcmp(command, "--nag") == 0) {
    if (index + 1 != argc) {
      fprintf(stderr, "cday: --nag does not take arguments\n");
      return 1;
    }
    return command_nag(&ctx);
  }

  fprintf(stderr, "cday: unknown command: %s\n\n", command);
  ui_print_help(stderr);
  return 1;
}
