#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "problem.h"
#include "state.h"
#include "ui.h"

static const char *habit_label(const HistoryStats *stats) {
  if (stats != 0 && stats->today_completed > 0) {
    return "satisfied";
  }

  return "not yet";
}

void ui_print_help(FILE *out) {
  fprintf(out, "Usage: cday [--state-dir PATH] <command>\n");
  fprintf(out, "\n");
  fprintf(out, "Commands:\n");
  fprintf(out, "  cday                  Show today's current problem\n");
  fprintf(out, "  cday today            Show today's current problem\n");
  fprintf(out, "  cday next             Show the next unsolved problem\n");
  fprintf(
      out,
      "  cday status           Show progress, habit, streak, and last check\n");
  fprintf(out, "  cday open             Create/open the current work file or "
               "app target\n");
  fprintf(out, "  cday check            Run the current test; complete and "
               "advance when it passes\n");
  fprintf(out, "  cday sprint [N]       Open/check in a loop for N completions "
               "or until stopped\n");
  fprintf(out,
          "  cday history          Print completion history, newest last\n");
  fprintf(out, "  cday help             Show this help\n");
  fprintf(out,
          "  cday --nag            Print a shell-startup habit reminder\n");
  fprintf(out, "\n");
  fprintf(out, "Environment:\n");
  fprintf(out, "  CDAY_STATE_DIR        Default state directory override\n");
  fprintf(out, "  CDAY_EDITOR           Editor used by open before EDITOR\n");
  fprintf(out, "  EDITOR                Editor fallback used by open\n");
}

void ui_print_problem_summary(FILE *out, const Problem *problem) {
  if (problem == 0) {
    ui_print_no_problem(out);
    return;
  }

  fprintf(out, "Problem: %s - %s\n", problem->id, problem->title);
  fprintf(out, "Kind: %s\n", problem_kind_name(problem->kind));
  fprintf(out, "Chapter: %d\n", problem->chapter);
  fprintf(out, "Section: %s\n", problem->section);
  fprintf(out, "Concepts: %s\n", problem->concepts);
  fprintf(out, "Difficulty: %s\n", problem->difficulty);
  fprintf(out, "Estimated minutes: %d\n", problem->estimated_minutes);
}

void ui_print_list(FILE *out, const CdayState *state) {
  size_t count;
  const Problem *problems = problem_all(&count);
  if (problems == 0)
    ui_print_no_problem(out);

  for (size_t i = state->cursor; i < count; i++) {
    const Problem *current_problem = &problems[i];
    fprintf(out, "%s", current_problem->id);
  }
}

void ui_print_problem_today(FILE *out, const Problem *problem,
                            const HistoryStats *stats) {
  if (problem == 0) {
    ui_print_no_problem(out);
    return;
  }

  ui_print_problem_summary(out, problem);
  fprintf(out, "Prompt:\n");
  fprintf(out, "%s\n", problem->prompt);
  fprintf(out, "Acceptance:\n");
  fprintf(out, "%s\n", problem->acceptance);
  if (problem->source_path[0] != '\0') {
    fprintf(out, "Work file: %s\n", problem->source_path);
  }
  fprintf(out, "Test script: %s\n", problem->test_path);
  fprintf(out, "Completion command: cday check\n");
  fprintf(out, "Today's completed: %d\n",
          stats != 0 ? stats->today_completed : 0);
  fprintf(out, "Daily habit: %s\n", habit_label(stats));
  if (stats != 0 && stats->today_completed > 0) {
    fprintf(
        out,
        "Next action: daily habit is satisfied; the next problem is ready.\n");
  } else {
    fprintf(out, "Next action: complete at least one problem to satisfy "
                 "today's habit.\n");
  }
}

void ui_print_status(FILE *out, const CdayState *state,
                     const HistoryStats *stats) {
  const Problem *problem;
  int total_completed;
  int today_completed;
  int streak;

  total_completed = stats != 0 ? stats->total_completed : 0;
  today_completed = stats != 0 ? stats->today_completed : 0;
  streak = stats != 0 ? stats->streak : 0;
  problem = state != 0 ? problem_at_cursor(state->cursor) : 0;

  fprintf(out, "Status\n");
  fprintf(out, "Total completed: %d\n", total_completed);
  fprintf(out, "Total available: %d\n", (int)problem_count());
  if (problem != 0) {
    fprintf(out, "Current problem: %s - %s\n", problem->id, problem->title);
    fprintf(out, "Current goal: %s\n", problem->prompt);
    fprintf(out, "Acceptance: %s\n", problem->acceptance);
  } else {
    fprintf(out, "Current problem: none\n");
  }
  fprintf(out, "Today's completed: %d\n", today_completed);
  fprintf(out, "Daily habit: %s\n", habit_label(stats));
  fprintf(out, "Streak: %d\n", streak);
  if (state == 0 || state->last_check_status[0] == '\0') {
    fprintf(out, "Last check: none\n");
  } else {
    fprintf(out, "Last check: %s for %s digest %s\n", state->last_check_status,
            state->last_check_problem[0] != '\0' ? state->last_check_problem
                                                 : "unknown",
            state->last_check_digest[0] != '\0' ? state->last_check_digest
                                                : "none");
  }
}

void ui_print_no_problem(FILE *out) {
  fprintf(out, "Curriculum complete: no unsolved problems remain.\n");
}

void ui_print_nag(FILE *out, const Problem *problem,
                  const HistoryStats *stats) {
  if (stats != 0 && stats->today_completed > 0) {
    fprintf(out, "cday: daily habit satisfied.\n");
    return;
  }

  if (problem != 0) {
    fprintf(out,
            "cday: daily habit not yet satisfied. Current problem: %s - %s\n",
            problem->id, problem->title);
  } else {
    fprintf(
        out,
        "cday: daily habit not yet satisfied. No unsolved problems remain.\n");
  }
}
