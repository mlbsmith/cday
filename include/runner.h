#ifndef CDAY_RUNNER_H
#define CDAY_RUNNER_H

#include "problem.h"
#include "state.h"

int runner_check_problem(const char *state_dir, const Problem *problem, CdayState *state);
int runner_compute_digest(const Problem *problem, char *out, size_t out_size);

#endif
