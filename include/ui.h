#ifndef CDAY_UI_H
#define CDAY_UI_H

#include <stdio.h>

#include "problem.h"
#include "state.h"

void ui_print_help(FILE *out);
void ui_print_list(FILE *out, const CdayState *state);
void ui_print_problem_today(FILE *out, const Problem *problem,
                            const HistoryStats *stats);
void ui_print_problem_summary(FILE *out, const Problem *problem);
void ui_print_status(FILE *out, const CdayState *state,
                     const HistoryStats *stats);
void ui_print_no_problem(FILE *out);
void ui_print_nag(FILE *out, const Problem *problem, const HistoryStats *stats);

#endif
